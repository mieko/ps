#include "mesh-ref.hh"

#include "gl.hh"
#include "vertex-format.hh"

namespace Ps {

  struct MeshRef::Impl
  {
  public:
    void ref_up();
    void ref_down();

  public:
    FormatCode  format_code = FormatCode::INVALID;
    GLuint      vbo         = 0;
    GLuint      vao         = 0;
    size_t      n_verts     = 0;
    size_t      refct       = 1;
  };

  void MeshRef::Impl::ref_up()
  {
    ++refct;
  }

  void MeshRef::Impl::ref_down()
  {
    if (--refct == 0) {
      glDeleteVertexArrays(1, &vao);
      glDeleteBuffers(1, &vbo);
      assert(refct == 0);
      delete this;
    }
  }

  /* Implementation */
  MeshRef::MeshRef()
    : impl(new Impl)
  {
    ;
  }


  MeshRef::MeshRef(const MeshRef& rhs)
    : impl(rhs.impl)
  {
    impl->ref_up();
  }

  void MeshRef::initialize_impl()
  {
    assert(impl == 0);
    this->impl = new Impl;
  }

  MeshRef::~MeshRef()
  {
    impl->ref_down();
  }

  MeshRef& MeshRef::operator=(const MeshRef& rhs)
  {
    rhs.impl->ref_up();
    impl->ref_down();
    this->impl = rhs.impl;
    return *this;
  }

  void MeshRef::submit_generic(size_t      n_verts,
                               const void* data,
                               FormatCode  format_code,
                               size_t      component_size,
                               void        (*binder)())
  {
    impl->format_code = format_code;
    impl->n_verts     = n_verts;

    if (! impl->vao) {
      glGenVertexArrays(1, &impl->vao);
    }
    glBindVertexArray(impl->vao);

    if (! impl->vbo) {
      glGenBuffers(1, &impl->vbo);
    }
    glBindBuffer(GL_ARRAY_BUFFER, impl->vbo);

    binder();

    D.incr("submit");
    glBufferData(GL_ARRAY_BUFFER,
                 component_size * n_verts,
                 data,
                 GL_STATIC_DRAW);
    impl->n_verts = n_verts;
    
  }

  void MeshRef::draw() const
  {
    if (impl->vao) {
      D.incr("draw");
      D.incr("verts", impl->n_verts);
      glBindVertexArray(impl->vao);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, impl->n_verts);
    }
  }

  FormatCode MeshRef::format_code() const
  {
    return impl->format_code;
  }
}