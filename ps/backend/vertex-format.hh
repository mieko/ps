#ifndef PS_BACKEND_VERTEX_FORMAT_HH
#define PS_BACKEND_VERTEX_FORMAT_HH

#include "gl.hh"
#include "shader-ref.hh"
#include <ps/geom/point.hh>

#define BUFFER_OFFSET(i)        (reinterpret_cast<char*>(0 + (i)))
#define SIZEOF_MEMBER(st, mem)  (sizeof(st :: mem))

namespace Ps {

  /* In the past, we supported quite a range of vertex formats, but batching has
   * led us to standardize on t2f_c4f_v2f.
   */

  enum class FormatCode
  {
    INVALID      = -1,
    T2F_C4F_V2F,
  };

  class t2f_c4f_v2f
  {
  public:
    GLfloat s, t;
    GLfloat r, g, b, a;
    GLfloat x, y;

    t2f_c4f_v2f(Vec2 st, const Color& c, Point p)
      : s(st.x()), t(st.y()),
        r(c.r()), g(c.g()), b(c.b()), a(c.a()),
        x(p.x()), y(p.y())
    {
      static_assert(sizeof(Float) == sizeof(GLfloat),
                    "t2f_c4f_v2f incompatible");
      static_assert(sizeof(Color) == sizeof(GLfloat) * 4,
                    "t2f_c4f_v2f incompatible");
      static_assert(sizeof(Vec2) == 2 * sizeof(GLfloat),
                    "t2f_c4f_v2f incompatible");
      static_assert(sizeof(*this) == sizeof(GLfloat) * 8,
                    "t2f_c4f_v2f incompatible");
    }

    t2f_c4f_v2f() = default;
    t2f_c4f_v2f(const t2f_c4f_v2f&) = default;

    static size_t   stride();
    static void*    texcoord_offset();
    static void*    color_offset();
    static void*    vertex_offset();
    static void     bind();

    static const FormatCode format_code = FormatCode::T2F_C4F_V2F;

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
    return BUFFER_OFFSET(TEXCOORD_COMPONENTS * SIZEOF_MEMBER(t2f_c4f_v2f, s));
  }

  inline void* t2f_c4f_v2f::vertex_offset()
  {
    return BUFFER_OFFSET(TEXCOORD_COMPONENTS * SIZEOF_MEMBER(t2f_c4f_v2f, s)
                         + COLOR_COMPONENTS  * SIZEOF_MEMBER(t2f_c4f_v2f, r));
  }

  inline void t2f_c4f_v2f::bind()
  {
    PS_DEBUG_CLEAR_GL_ERROR();

    glEnableVertexAttribArray(ShaderRef::ATTRIB_TEXCOORD);
    glEnableVertexAttribArray(ShaderRef::ATTRIB_COLOR);
    glEnableVertexAttribArray(ShaderRef::ATTRIB_VERTEX);

    glVertexAttribPointer(ShaderRef::ATTRIB_TEXCOORD,
                          TEXCOORD_COMPONENTS,
                          GL_FLOAT,
                          GL_FALSE,
                          stride(),
                          texcoord_offset());


    glVertexAttribPointer(ShaderRef::ATTRIB_COLOR,
                          COLOR_COMPONENTS,
                          GL_FLOAT,
                          GL_TRUE,
                          stride(),
                          color_offset());

    glVertexAttribPointer(ShaderRef::ATTRIB_VERTEX,
                          VERTEX_COMPONENTS,
                          GL_FLOAT,
                          GL_FALSE,
                          stride(),
                          vertex_offset());
    PS_DEBUG_ASSERT_NO_GL_ERROR();
  }

}

#undef BUFFER_OFFSET
#undef SIZEOF_MEMBER

#endif

