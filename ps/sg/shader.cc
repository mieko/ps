#include "shader.hh"

#include <ps/backend/gl.hh>
#include <ps/geom/matrix4.hh>
#include <ps/geom/color.hh>
#include <ps/geom/point.hh>

#include <ps/sg/texture.hh>

#include <cassert>
#include <map>
#include <string>

namespace Ps {
  namespace Sg {

    namespace {

      struct RefCountedShader
      {
        RefCountedShader(const std::string& vertex, const std::string& fragment);
        ~RefCountedShader();

        GLuint handle() const;

        void   add_ref() const;
        void   drop_ref() const;
        
        GLint  get_attribute_location(const char* s);
        GLint  get_uniform_location(const char* s);

      public:
        GLint mvp_location              = -1;
        GLint texture_location          = -1;
        std::map<std::string, GLint> locations;

        GLuint           shader_name    = 0;
        mutable size_t   refct          = 1;
        GLuint           active_texture = -1;

        static GLuint    last_texture;
        static GLuint    bound_program;

      private:
        RefCountedShader(const RefCountedShader&) = delete;
        RefCountedShader& operator=(const RefCountedShader&) = delete;
      };
      
      GLuint RefCountedShader::last_texture(-1);
      GLuint RefCountedShader::bound_program(0);

      
      RefCountedShader::RefCountedShader(const std::string& vertex_source,
                                         const std::string& fragment_source)
      {
        DEBUG_CLEAR_GL_ERROR();

        #ifndef NDEBUG
        char buf[1024 * 10];
        GLsizei error_size;
        #endif
        this->shader_name = glCreateProgram();
        DEBUG_ASSERT_NO_GL_ERROR();
        assert(this->shader_name != 0);

        const GLchar* vertex_source_c = vertex_source.c_str();
        GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vertex_source_c, 0);
        glCompileShader(vertex);

        #ifndef NDEBUG
          glGetShaderInfoLog(vertex, sizeof(buf), &error_size, buf);
          if (strlen(buf) != 0) {
            D.log("Shader info (vertex): ", buf);
          }
        #endif

        DEBUG_ASSERT_NO_GL_ERROR();
        glAttachShader(shader_name, vertex);
        glDeleteShader(vertex);
        DEBUG_ASSERT_NO_GL_ERROR();

        const GLchar* fragment_source_c = fragment_source.c_str();
        GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fragment_source_c, 0);
        glCompileShader(fragment);

        #ifndef NDEBUG
          glGetShaderInfoLog(fragment, sizeof(buf), &error_size, buf);
          if (strlen(buf) != 0) {
            D.log("Shader info (fragment): ", buf);
          }
        #endif

        DEBUG_ASSERT_NO_GL_ERROR();
        glAttachShader(shader_name, fragment);
        glDeleteShader(fragment);
        DEBUG_ASSERT_NO_GL_ERROR();


        glBindAttribLocation(shader_name, Shader::ATTRIB_VERTEX,   "position");
        glBindAttribLocation(shader_name, Shader::ATTRIB_COLOR,    "color");
        glBindAttribLocation(shader_name, Shader::ATTRIB_TEXCOORD, "texcoord");
        glLinkProgram(shader_name);
        DEBUG_ASSERT_NO_GL_ERROR();        

        #ifndef NDEBUG
        GLint status;
        glGetProgramiv(shader_name, GL_LINK_STATUS, &status);
        if (! status) {
          glGetProgramInfoLog(shader_name, sizeof(buf), &error_size, buf);
          D.log("Shader info (link): ", buf);
        }
        DEBUG_ASSERT_NO_GL_ERROR();
        #endif
        
        this->mvp_location     = glGetUniformLocation(shader_name, "mvp");
        assert(this->mvp_location != -1);

        this->texture_location = glGetUniformLocation(shader_name, "texture");

        DEBUG_ASSERT_NO_GL_ERROR();
      }

      RefCountedShader::~RefCountedShader()
      {
        D.log("~RefCountedShader");
        glDeleteProgram(shader_name);
      }

      GLint RefCountedShader::get_attribute_location(const char *s)
      {
        auto it = locations.find(s);
        if (it != end(locations)) {
          return it->second;
        }
        GLint r = glGetAttribLocation(shader_name, s);
        locations.insert(std::make_pair(s, r));
        return r;
      }

      GLint RefCountedShader::get_uniform_location(const char *s)
      {
        auto it = locations.find(s);
        if (it != end(locations)) {
          return it->second;
        }
        GLint r = glGetUniformLocation(shader_name, s);
        locations.insert(std::make_pair(s, r));
        return r;
      }

      GLuint RefCountedShader::handle() const
      {
        return shader_name;
      }

      void RefCountedShader::add_ref() const
      {
        assert(refct > 0);
        ++refct;
      }

      void RefCountedShader::drop_ref() const
      {
        assert(refct > 0);
        
        if (--refct == 0) {
          delete this;
        }
      }
    }

    struct Shader::Impl
    {
      Impl(Shader* inst);
      Impl(const Impl& rhs);
      Impl& operator=(const Impl& rhs);
      ~Impl();

      static GLuint  white_texture();

    public:
      Shader*           inst        = nullptr;
      RefCountedShader* ref_shader  = nullptr;
      bool              binds_white = false;

      static GLuint     white_texture_handle;
    };

    GLuint Shader::Impl::white_texture_handle(0);

    Shader::Impl::Impl(Shader* inst)
      : inst(inst)
    {
      ;
    }

    Shader::Impl::Impl(const Impl& rhs)
      : inst(nullptr), ref_shader(rhs.ref_shader), binds_white(rhs.binds_white)
    {
      ref_shader->add_ref();      
    }

    Shader::Impl::~Impl()
    {
      ref_shader->drop_ref();
    }

    Shader::Impl& Shader::Impl::operator=(const Impl& rhs)
    {
      this->inst = nullptr;

      rhs.ref_shader->add_ref();
      this->ref_shader->drop_ref();
      this->ref_shader = rhs.ref_shader;
      this->binds_white = rhs.binds_white;

      return *this;
    }

    GLuint Shader::Impl::white_texture()
    {
      if (! white_texture_handle) {
        DEBUG_CLEAR_GL_ERROR();
        uint32_t data[] = {
          0xffffffff, 0xffffffff,
          0xffffffff, 0xffffffff,
        };

        GLint old;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &old);

        glGenTextures(1, &white_texture_handle);
        glBindTexture(GL_TEXTURE_2D, white_texture_handle);

        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, data);

        glBindTexture(GL_TEXTURE_2D, old);
        DEBUG_ASSERT_NO_GL_ERROR();
      }

      return white_texture_handle;
    }



    Shader::Shader(const std::string& vertex, const std::string& fragment)
      : impl(new Impl(this))
    {
      impl->ref_shader = new RefCountedShader(vertex, fragment);
    }

    Shader::Shader(const Shader& rhs)
      : impl(new Impl(*rhs.impl))
    {
      impl->inst = this;
    }

    Shader& Shader::operator=(const Shader& rhs)
    {
      this->impl = rhs.impl;
      return *this;
    }

    Shader::~Shader()
    {
      delete impl;
    }

    void Shader::unbind_all()
    {
      RefCountedShader::bound_program = 0;
      D.incr("use-program");
      glUseProgram(0);
    }

    void Shader::bind() const
    {
      DEBUG_CLEAR_GL_ERROR();
      if (RefCountedShader::bound_program != handle()) {
        D.log("swap: % -> %", RefCountedShader::bound_program, handle());
        D.incr("use-program");
        glUseProgram(handle());
        RefCountedShader::bound_program = handle();
      }

      if (binds_white()) {
        bind_texture(Impl::white_texture());
      }
      DEBUG_ASSERT_NO_GL_ERROR();
    }


    void Shader::bind_mvp(const Matrix4& m) const
    {
      DEBUG_CLEAR_GL_ERROR();
      assert(impl->ref_shader->mvp_location != -1);
      glUniformMatrix4fv(impl->ref_shader->mvp_location, 1, GL_FALSE, m.array());
      DEBUG_ASSERT_NO_GL_ERROR();
    }

    void Shader::bind_texture(const Texture& t) const
    {
      bind_texture(t.handle());
    }

    void Shader::bind_texture(unsigned handle) const
    {
      if (impl->ref_shader->last_texture == handle)
        return;
      assert(impl->ref_shader->texture_location != -1);

      if (impl->ref_shader->active_texture != 0) {
        impl->ref_shader->active_texture = 0;
        glUniform1i(impl->ref_shader->texture_location, 0);
      }
      glBindTexture(GL_TEXTURE_2D, handle);
      impl->ref_shader->last_texture = handle;
    }

    unsigned Shader::handle() const
    {
      return impl->ref_shader->handle();
    }

    void Shader::bind_uniform(const char* key, Float f) const
    {
      DEBUG_CLEAR_GL_ERROR();
      GLint p = impl->ref_shader->get_uniform_location(key);
      assert(p != -1);
      glUniform1f(p, f);
      DEBUG_ASSERT_NO_GL_ERROR();
    }

    void Shader::bind_uniform(const char* key, const Matrix4& m) const
    {
      DEBUG_CLEAR_GL_ERROR();
      GLint p = impl->ref_shader->get_uniform_location(key);
      assert(p != -1);
      glUniformMatrix4fv(p, 1, GL_FALSE, m.array());
      DEBUG_ASSERT_NO_GL_ERROR();
    }

    void Shader::bind_uniform(const char* key, Point pt) const
    {
      DEBUG_CLEAR_GL_ERROR();
      GLint p = impl->ref_shader->get_uniform_location(key);
      assert(p != -1);
      glUniform4f(p, pt.x, pt.y, 0, 0);
      DEBUG_ASSERT_NO_GL_ERROR();
    }

    void Shader::bind_uniform(const char* key, const Color& c) const
    {
      DEBUG_CLEAR_GL_ERROR();
      GLint p = impl->ref_shader->get_uniform_location(key);
      assert(p != -1);
      glUniform4f(p, c.r(), c.g(), c.b(), c.a());
      DEBUG_ASSERT_NO_GL_ERROR();
    }

    bool Shader::binds_white() const
    {
      return impl->binds_white;
    }

    void Shader::set_binds_white(bool b)
    {
      impl->binds_white = b;
    }

    const Shader& Shader::c4f_v2f()
    {
      #if PS_ENABLE_SHARED_SHADER
        /* This ends up having a different Shader, but the actual program handle
         * is the same. */
        static Shader r(t4f_c4f_v2f());
        static bool called = false;
        if (! called) {
          called = true;
          r.set_binds_white(true);
        }

        assert(r.binds_white());

        return r;
      #else
       static Shader r = Shader(
         /* vertex */
         "uniform   mat4 mvp; \n"
         "attribute vec4 position; \n"
         "attribute vec4 color; \n"

         "#ifdef GL_ES \n"
           "varying lowp vec4 vcolor; \n"
         "#else \n"
           "varying vec4 vcolor; \n"
         "#endif \n"
         
         "void main() {\n"
         "  gl_Position = mvp * position; \n"
         "  vcolor = color; \n"
         "} \n",

         /* fragment */
         "#ifdef GL_ES \n"
         "  precision lowp float; \n"
         "#endif\n"
         
         "varying vec4 vcolor; \n"

         "void main() {\n"
         "  gl_FragColor = vcolor; \n"
         "} \n"
      );
      return r;
      #endif
    }

    const Shader& Shader::t4f_c4f_v2f()
    {
      static Shader r = Shader(
        /* vertex */
        "uniform   mat4 mvp; \n"
        "attribute vec4 position; \n"
        "attribute vec4 color; \n"
        "attribute vec2 texcoord; \n"

        "#ifdef GL_ES \n"
          "varying lowp    vec4 vcolor; \n"
          "varying mediump vec2 vtexcoord; \n"
        "#else \n"
          "varying vec4 vcolor; \n"
          "varying vec2 vtexcoord; \n"
        "#endif \n"

        "void main() { \n"
        "  gl_Position = mvp * position; \n"
        "  vcolor    = color; \n"
        "  vtexcoord = texcoord; \n"
        "} \n",

        /* fragment  */
        "#ifdef GL_ES \n"
        "  precision lowp float; \n"
        "#endif \n"

        "varying vec4      vcolor; \n"
        "varying vec2      vtexcoord; \n"
        "uniform sampler2D texture; \n"

        "void main() { \n"
          " gl_FragColor = vcolor * texture2D(texture, vtexcoord); \n"
        "} \n"
      );
      return r;
    }

  }
}