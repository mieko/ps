#ifndef PS_BACKEND_GL_HH
#define PS_BACKEND_GL_HH

#include <ps/geom/color.hH>
#include <ps/geom/point.hh>
#include <ps/sg/shader.hh>
#include <cassert>


#if defined(__APPLE__)
  #include <TargetConditionals.h>
  #if TARGET_OS_IPHONE
    #include <OpenGLES/ES2/gl.h>
    #include <OpenGLES/ES2/glext.h>
    #define glBindVertexArray    glBindVertexArrayOES
    #define glGenVertexArrays    glGenVertexArraysOES
    #define glDeleteVertexArrays glDeleteVertexArraysOES
  #else
    #include <OpenGL/gl.h>
  #endif
#else
  #include <GL/glew.h>
#endif


#ifndef NDEBUG
  #define DEBUG_CLEAR_GL_ERROR()     do { } while (glGetError() != 0)
  #define DEBUG_ASSERT_NO_GL_ERROR() \
  do {                               \
    GLenum e = glGetError();         \
    if (e != GL_NO_ERROR) {          \
      D.warn("GL error: ", e);       \
    }                                \
    assert(e == GL_NO_ERROR);        \
  } while(false)
#else
  #define DEBUG_CLEAR_GL_ERROR()
  #define DEBUG_ASSERT_NO_GL_ERROR()
#endif


#define BUFFER_OFFSET(i)        (reinterpret_cast<char*>(0 + (i)))
#define SIZEOF_MEMBER(st, mem)  (sizeof(st :: mem))

namespace Ps {

  /** Provides a very-low-level set of OpenGL abstractions and utilities. */
  namespace Gl {
    enum FormatCode {
      FORMAT_CODE_INVALID     = -1,
      FORMAT_CODE_NONE         = 0,
      FORMAT_CODE_T2F_C4F_V2F,
      FORMAT_CODE_C4F_V2F
    };

    class t2f_c4f_v2f
    {
    public:
      GLfloat s, t;
      GLfloat r, g, b, a;
      GLfloat x, y;

      t2f_c4f_v2f(Vec2 st, const Color& c, Point p)
       : s(st.x), t(st.y),
         r(c.r()), g(c.g()), b(c.b()), a(c.a()),
         x(p.x), y(p.y)
      {
        ;
      }
      
      t2f_c4f_v2f() = default;
      t2f_c4f_v2f(const t2f_c4f_v2f&) = default;

      static size_t   stride();
      static void*    texcoord_offset();
      static void*    color_offset();
      static void*    vertex_offset();
      static void     bind();

      static const FormatCode format_code = FORMAT_CODE_T2F_C4F_V2F;

      enum {
        TEXCOORD_COMPONENTS = 2,
        COLOR_COMPONENTS    = 4,
        VERTEX_COMPONENTS   = 2
      };
    };

    inline size_t t2f_c4f_v2f::stride()
    {
      return sizeof(t2f_c4f_v2f);
    }

    inline void* t2f_c4f_v2f::texcoord_offset()
    {
      return BUFFER_OFFSET(0);
    }

    inline void* t2f_c4f_v2f::color_offset()
    {
      return BUFFER_OFFSET(TEXCOORD_COMPONENTS
                            * SIZEOF_MEMBER(t2f_c4f_v2f, s));
    }

    inline void* t2f_c4f_v2f::vertex_offset()
    {
      return BUFFER_OFFSET(TEXCOORD_COMPONENTS
                              * SIZEOF_MEMBER(t2f_c4f_v2f, s)
                            + COLOR_COMPONENTS
                              * SIZEOF_MEMBER(t2f_c4f_v2f, r));
    }

    inline void t2f_c4f_v2f::bind()
    {
      DEBUG_CLEAR_GL_ERROR();
      glEnableVertexAttribArray(Sg::Shader::ATTRIB_TEXCOORD);
      glVertexAttribPointer(Sg::Shader::ATTRIB_TEXCOORD,
                            TEXCOORD_COMPONENTS,
                            GL_FLOAT,
                            GL_FALSE,
                            stride(),
                            texcoord_offset());
      
      glEnableVertexAttribArray(Sg::Shader::ATTRIB_COLOR);
      glVertexAttribPointer(Sg::Shader::ATTRIB_COLOR,
                            COLOR_COMPONENTS,
                            GL_FLOAT,
                            GL_TRUE,
                            stride(),
                            color_offset());
      
      glEnableVertexAttribArray(Sg::Shader::ATTRIB_VERTEX);
      glVertexAttribPointer(Sg::Shader::ATTRIB_VERTEX,
                            VERTEX_COMPONENTS,
                            GL_FLOAT,
                            GL_FALSE,
                            stride(),
                            vertex_offset());
      DEBUG_ASSERT_NO_GL_ERROR();
    }


#if PS_ENABLE_SHARED_SHADER
    class c4f_v2f: public t2f_c4f_v2f
    {
    public:
      c4f_v2f(const Color& c, Point p)
        : t2f_c4f_v2f(Point(0.0, 0.0), c, p) {}
    };
#else
    /* Represents the GL_C4F_V2F interleaved vertex format.  This is
     *  preferred for 2D drawing. */
    class c4f_v2f
    {
    public:
      GLfloat r, g, b, a;
      GLfloat x, y;

      c4f_v2f(const Color& c, Point p)
        : r(c.r()), g(c.g()), b(c.b()), a(c.a()),
          x(p.x), y(p.y)
      {
        ;
      }
      c4f_v2f() = default;
      c4f_v2f(const c4f_v2f&) = default;


      static size_t   stride();
      static void*    texcoord_offset();
      static void*    color_offset();
      static void*    vertex_offset();
      static void     bind();

      static const FormatCode format_code = FORMAT_CODE_C4F_V2F;

      enum {
        TEXCOORD_COMPONENTS = 0,
        COLOR_COMPONENTS    = 4,
        VERTEX_COMPONENTS   = 2
      };
    };


    inline size_t c4f_v2f::stride()
    {
      return sizeof(c4f_v2f);
    }

    inline void* c4f_v2f::color_offset()
    {
      return BUFFER_OFFSET(0);
    }

    inline void* c4f_v2f::vertex_offset()
    {
      return BUFFER_OFFSET(COLOR_COMPONENTS * SIZEOF_MEMBER(c4f_v2f, r));
    }

    inline void c4f_v2f::bind()
    {
      DEBUG_CLEAR_GL_ERROR();

      glDisableVertexAttribArray(Sg::Shader::ATTRIB_TEXCOORD);
      glEnableVertexAttribArray(Sg::Shader::ATTRIB_COLOR);

      glVertexAttribPointer(Sg::Shader::ATTRIB_COLOR,
                            COLOR_COMPONENTS,
                            GL_FLOAT,
                            GL_TRUE,
                            stride(),
                            color_offset());

      glEnableVertexAttribArray(Sg::Shader::ATTRIB_VERTEX);
      glVertexAttribPointer(Sg::Shader::ATTRIB_VERTEX,
                            VERTEX_COMPONENTS,
                            GL_FLOAT,
                            GL_FALSE,
                            stride(),
                            vertex_offset());
      DEBUG_ASSERT_NO_GL_ERROR();
    }
    #endif

  }
}

#undef BUFFER_OFFSET
#undef SIZEOF_MEMBER

#endif

