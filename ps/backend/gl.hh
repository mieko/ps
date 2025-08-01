#ifndef PS_BACKEND_GL_HH
#define PS_BACKEND_GL_HH

#include <ps/geom/color.hH>
#include <ps/geom/point.hh>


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
  #define PS_DEBUG_CLEAR_GL_ERROR()     do { } while (glGetError() != 0)
  #define PS_DEBUG_ASSERT_NO_GL_ERROR() \
  do {                                  \
    GLenum e = glGetError();            \
    if (e != GL_NO_ERROR) {             \
      D.warn("GL error: ", e);          \
    }                                   \
    assert(e == GL_NO_ERROR);           \
  } while(false)
#else
  #define PS_DEBUG_CLEAR_GL_ERROR()
  #define PS_DEBUG_ASSERT_NO_GL_ERROR()
#endif

namespace Ps {
  class GlErrorCheck {
  public:
    GlErrorCheck();
    ~GlErrorCheck();

    void test() const;
    void clear() const;
  };

  inline GlErrorCheck::GlErrorCheck()
  {
    clear();
  }

  inline GlErrorCheck::~GlErrorCheck()
  {
    test();
  }

  inline void GlErrorCheck::test() const
  {
    PS_DEBUG_ASSERT_NO_GL_ERROR();
  }

  inline void GlErrorCheck::clear() const
  {
    PS_DEBUG_CLEAR_GL_ERROR();
  }
}

#endif

