#include "gpu-texture-ref.hh"
#include "gl.hh"

#include <ps/geom/rect.hh>
#include <ps/canvas/canvas.hh>

namespace Ps {

  class GpuTextureRef::Impl
  {
  public:
    Impl();

    void         ref_up();
    void         ref_down();

    void         initialize(const Size& size);
    static void  assert_integral(const Size& size);

    void         clear();


    void         download(Ps::Canvas* dst,
                          const Ps::Rect& dst_rect,
                          const Ps::Rect& src_rect);

    void         upload(const GpuTextureRef& src,
                        const Rect& src_rect,
                        const Rect& dst_rect);
    
    void         upload(Ps::Canvas* src,
                        const Ps::Rect& src_rect,
                        const Ps::Rect& dst_rect);

  public:
    size_t       refct          = 1;
    Size         size;
    GLuint       handle         = 0;
    bool         initial_buffer = false;
  };

  GpuTextureRef::Impl::Impl()
  {
    ;
  }

  void GpuTextureRef::Impl::ref_up()
  {
    ++refct;
  }

  void GpuTextureRef::Impl::ref_down()
  {
    if (--refct == 0) {
      glDeleteTextures(1, &handle);
      delete this;
    }
  }

  void GpuTextureRef::Impl::initialize(const Ps::Size& size)
  {
    assert(handle == 0);
    assert_integral(size);

    this->size = size;
    glGenTextures(1, &handle);
    glBindTexture(GL_TEXTURE_2D, handle);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  }

  void GpuTextureRef::Impl::assert_integral(const Ps::Size& size)
  {
    assert(size == size.ceil());
  }

  void GpuTextureRef::Impl::clear()
  {
    Canvas canvas(size);
    upload(&canvas, Rect(size), Rect(size));
  }


  void GpuTextureRef::Impl::download(Ps::Canvas* dst,
                                     const Ps::Rect& dst_rect,
                                     const Ps::Rect& src_rect)
  {
    assert_integral(dst_rect);
    assert_integral(src_rect);

    assert(Rect(size).includes(src_rect));
    assert(Rect(dst->size()).includes(dst_rect));
    assert(Size(dst_rect) == Size(src_rect));

    assert(handle != 0);

    GLuint old_fbo = 0;
    GLsizei old_viewport[4];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint*)&old_fbo);
    glGetIntegerv(GL_VIEWPORT, &old_viewport[0]);


    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    assert(fbo != 0);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, handle, 0);
    glViewport(0, 0, size.w(), size.h());

    glReadPixels(src_rect.x(), src_rect.y(),
                 src_rect.w(), src_rect.h(), GL_BGRA, GL_UNSIGNED_BYTE,
                 dst->pixels());

    /* Reset */
    glBindFramebuffer(GL_FRAMEBUFFER, old_fbo);
    glViewport(old_viewport[0], old_viewport[1],
               old_viewport[2], old_viewport[3]);

    glDeleteFramebuffers(1, &fbo);
    
  }


  void GpuTextureRef::Impl::upload(const GpuTextureRef& src,
                                   const Rect& src_rect,
                                   const Rect& dst_rect)
  {
    assert_integral(src_rect);
    assert_integral(dst_rect);

    assert(Size(src_rect) == Size(dst_rect));
    assert(Rect(src.size()).includes(src_rect));
    assert(Rect(size).includes(dst_rect));

    /* TODO: optimize GPU->GPU transfers with glCopyTexSubImage2D */
    Canvas canvas = Canvas(Size(src_rect));
    src.download(&canvas, Rect(canvas.size()), src_rect);
    upload(&canvas, Rect(canvas.size()), dst_rect);
  }

  void GpuTextureRef::Impl::upload(Ps::Canvas* src,
                                   const Ps::Rect& src_rect,
                                   const Ps::Rect& dst_rect)
  {
    assert_integral(src_rect);
    assert_integral(dst_rect);

    assert(Size(src_rect) == Size(dst_rect));
    assert(Rect(src->size()).includes(src_rect));
    assert(Rect(size).includes(dst_rect));

    if (! initial_buffer) {
      assert(dst_rect == Rect(size));
    }

    Canvas c = src->subview(src_rect);

    glBindTexture(GL_TEXTURE_2D, handle);

    /* We can't supply a stride in ES, so we create a stride-less copy. */
    /* I'll add the endian dance later. */
    if (c.pixel_stride() != c.size().width()) {
      c.create_copy(c.size().w());
    }

    if (dst_rect == Rect(size)) {
      glTexImage2D(GL_TEXTURE_2D, 0,
                   GL_RGBA,
                   c.size().w(), c.size().h(),
                   0,
                   GL_BGRA, GL_UNSIGNED_BYTE, c.pixels());
      initial_buffer = true;
    } else {
      assert(initial_buffer);
      glTexSubImage2D(GL_TEXTURE_2D, 0,
                      dst_rect.x(), dst_rect.y(),
                      dst_rect.w(), dst_rect.h(), GL_BGRA, GL_UNSIGNED_BYTE,
                      c.pixels());
    }
  }


  GpuTextureRef::GpuTextureRef(const Size& size)
    : impl(new Impl)
  {
    impl->assert_integral(size);
    
    impl->initialize(size);
    impl->clear();
    assert(impl->initial_buffer);
  }

  GpuTextureRef::GpuTextureRef(Canvas* src, const Rect& src_rect)
    : impl(new Impl)
  {
    impl->assert_integral(src_rect);
    impl->initialize(Size(src_rect));
    
    upload(src, src_rect, Rect(impl->size));
    assert(impl->initial_buffer);
  }

  GpuTextureRef::GpuTextureRef(const GpuTextureRef& src, const Rect& src_rect)
    : impl(new Impl)
  {
    impl->assert_integral(src_rect);
    impl->initialize(Size(src_rect));

    Canvas canvas(impl->size);
    src.download(&canvas, Rect(impl->size), src_rect);
    this->upload(&canvas, Rect(canvas.size()), Rect(size()));
    assert(impl->initial_buffer);
  }

  GpuTextureRef::GpuTextureRef(const GpuTextureRef& rhs)
   : impl(rhs.impl)
  {
    rhs.impl->ref_up();
  }

  GpuTextureRef& GpuTextureRef::operator=(const GpuTextureRef& rhs)
  {
    rhs.impl->ref_up();
    impl->ref_down();
    this->impl = rhs.impl;
    return *this;
  }


  GpuTextureRef::~GpuTextureRef()
  {
    impl->ref_down();
  }

  void GpuTextureRef::upload(const GpuTextureRef& src,
                             const Rect& src_rect,
                             const Rect& dst_rect)
  {
    impl->upload(src, src_rect, dst_rect);
  }

  void GpuTextureRef::upload(Canvas* src,
                             const Rect& src_rect,
                             const Rect& dst_rect)
  {
    impl->upload(src, src_rect, dst_rect);
  }

  /* Copies GPU data into the canvas at dst */
  void GpuTextureRef::download(Canvas* dst,
                               const Rect& dst_rect,
                               const Rect& src_rect) const
  {
    impl->download(dst, dst_rect, src_rect);
  }


  Size GpuTextureRef::size() const
  {
    return impl->size;
  }

  unsigned GpuTextureRef::handle() const
  {
    return impl->handle;
  }


}