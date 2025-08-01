#include "shader-ref.hh"

#include <ps/backend/gl.hh>
#include <ps/geom/matrix4.hh>
#include <ps/geom/color.hh>
#include <ps/geom/point.hh>

#include "texture-ref.hh"

#include <cassert>
#include <map>
#include <string>

namespace Ps {
  namespace {

    struct RefCountedShader
    {
      RefCountedShader(const std::string& vertex, const std::string& fragment);
      ~RefCountedShader();

      GLuint handle() const;

      void   ref_up() const;
      void   ref_down() const;
      
    public:
      GLint            mvp_location     = -1;
      GLint            texture_location = -1;

      GLuint           shader_name      = 0;
      mutable size_t   refct            = 1;
      GLuint           active_texture   = -1;

      static GLuint    last_texture;
      static GLuint    bound_program;

    private:
      RefCountedShader(const RefCountedShader&) = delete;
      RefCountedShader& operator=(const RefCountedShader&) = delete;
    };
    
    GLuint RefCountedShader::last_texture(-1);
    GLuint RefCountedShader::bound_program(-1);

    
    RefCountedShader::RefCountedShader(const std::string& vertex_source,
                                       const std::string& fragment_source)
    {
      PS_DEBUG_CLEAR_GL_ERROR();

      #ifndef NDEBUG
      char buf[1024 * 10];
      GLsizei error_size;
      #endif
      this->shader_name = glCreateProgram();
      PS_DEBUG_ASSERT_NO_GL_ERROR();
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

      PS_DEBUG_ASSERT_NO_GL_ERROR();
      glAttachShader(shader_name, vertex);
      glDeleteShader(vertex);
      PS_DEBUG_ASSERT_NO_GL_ERROR();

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

      PS_DEBUG_ASSERT_NO_GL_ERROR();
      glAttachShader(shader_name, fragment);
      glDeleteShader(fragment);
      PS_DEBUG_ASSERT_NO_GL_ERROR();


      glBindAttribLocation(shader_name, ShaderRef::ATTRIB_VERTEX,   "position");
      glBindAttribLocation(shader_name, ShaderRef::ATTRIB_COLOR,    "color");
      glBindAttribLocation(shader_name, ShaderRef::ATTRIB_TEXCOORD, "texcoord");
      glLinkProgram(shader_name);
      PS_DEBUG_ASSERT_NO_GL_ERROR();

      #ifndef NDEBUG
      PS_DEBUG_CLEAR_GL_ERROR();
      GLint status;
      glGetProgramiv(shader_name, GL_LINK_STATUS, &status);
      if (! status) {
        glGetProgramInfoLog(shader_name, sizeof(buf), &error_size, buf);
        D.log("Shader info (link): ", buf);
      }
      PS_DEBUG_ASSERT_NO_GL_ERROR();
      #endif
      
      this->mvp_location     = glGetUniformLocation(shader_name, "mvp");
      assert(this->mvp_location != -1);

      this->texture_location = glGetUniformLocation(shader_name, "texture");

      PS_DEBUG_ASSERT_NO_GL_ERROR();
    }

    RefCountedShader::~RefCountedShader()
    {
      glDeleteProgram(shader_name);
    }


    GLuint RefCountedShader::handle() const
    {
      return shader_name;
    }

    void RefCountedShader::ref_up() const
    {
      assert(refct > 0);
      ++refct;
    }

    void RefCountedShader::ref_down() const
    {
      assert(refct > 0);
      
      if (--refct == 0) {
        delete this;
      }
    }
  }

  struct ShaderRef::Impl
  {
    Impl(ShaderRef* inst);
    Impl(const Impl& rhs);
    Impl& operator=(const Impl& rhs);
    ~Impl();

  public:
    ShaderRef*        inst        = nullptr;
    RefCountedShader* ref_shader  = nullptr;
  };


  ShaderRef::Impl::Impl(ShaderRef* inst)
    : inst(inst)
  {
    ;
  }

  ShaderRef::Impl::Impl(const Impl& rhs)
    : inst(nullptr), ref_shader(rhs.ref_shader)
  {
    ref_shader->ref_up();
  }

  ShaderRef::Impl::~Impl()
  {
    ref_shader->ref_down();
  }

  ShaderRef::Impl& ShaderRef::Impl::operator=(const Impl& rhs)
  {
    this->inst = nullptr;

    rhs.ref_shader->ref_up();
    this->ref_shader->ref_down();
    this->ref_shader = rhs.ref_shader;

    return *this;
  }


  ShaderRef::ShaderRef(const std::string& vertex, const std::string& fragment)
    : impl(new Impl(this))
  {
    impl->ref_shader = new RefCountedShader(vertex, fragment);
  }

  ShaderRef::ShaderRef(const ShaderRef& rhs)
    : impl(new Impl(*rhs.impl))
  {
    impl->inst = this;
  }

  ShaderRef& ShaderRef::operator=(const ShaderRef& rhs)
  {
    this->impl = rhs.impl;
    return *this;
  }

  ShaderRef::~ShaderRef()
  {
    delete impl;
  }

  void ShaderRef::unbind_all()
  {
    RefCountedShader::bound_program = -1;
    D.incr("use-program");
    glUseProgram(0);
  }

  void ShaderRef::bind() const
  {
    PS_DEBUG_CLEAR_GL_ERROR();
    if (RefCountedShader::bound_program != handle()) {
      D.incr("use-program");
      glUseProgram(handle());
      RefCountedShader::bound_program = handle();
    }
    PS_DEBUG_ASSERT_NO_GL_ERROR();
  }


  void ShaderRef::bind_mvp(const Matrix4& m) const
  {
    PS_DEBUG_CLEAR_GL_ERROR();
    assert(impl->ref_shader->mvp_location != -1);
    glUniformMatrix4fv(impl->ref_shader->mvp_location, 1, GL_FALSE, m.array());
    PS_DEBUG_ASSERT_NO_GL_ERROR();
  }

  void ShaderRef::bind_texture(const TextureRef& t) const
  {
    PS_DEBUG_CLEAR_GL_ERROR();
    if (impl->ref_shader->last_texture == t.handle()) {
      return;
    }
    
    assert(impl->ref_shader->texture_location != -1);

    if (impl->ref_shader->active_texture != 0) {
      impl->ref_shader->active_texture = 0;
      glUniform1i(impl->ref_shader->texture_location, 0);
    }
    glBindTexture(GL_TEXTURE_2D, t.handle());
    impl->ref_shader->last_texture = t.handle();
    PS_DEBUG_ASSERT_NO_GL_ERROR();
  }

  unsigned ShaderRef::handle() const
  {
    return impl->ref_shader->handle();
  }

  const ShaderRef& ShaderRef::t4f_c4f_v2f()
  {
    static ShaderRef r = ShaderRef(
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
      "  vcolor      = color; \n"
      "  vtexcoord   = texcoord; \n"
      "} \n",

      /* fragment  */
      "#ifdef GL_ES \n"
      "  precision lowp  float; \n"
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