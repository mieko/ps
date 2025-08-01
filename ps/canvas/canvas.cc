#include "canvas.hh"

#include <cstdint>
#include <cassert>
#include <algorithm>

namespace Ps {

  struct Canvas::Impl
  {
    Impl(Canvas* inst)
      : inst(inst) {}

    Canvas*        inst         = nullptr;
    Size           size         = Size::zero();
    Format         format       = FORMAT_ARGB8888;
    size_t         pixel_stride = 0;
    Pixel*         data         = nullptr;
    bool           owns_data    = true;
  };


  Canvas::Canvas(const Size& size, Format format)
    : impl(new Impl(this))
  {
    assert(size == size.ceil());
    assert(format == FORMAT_ARGB8888);

    /* round to integer bounds */
    impl->size         = size;
    impl->format       = format;

    /* One of our backends require a byte stride alignment of 4 bytes.  Lets 
     * make it 8 to be safe.  Without knowing about the backend (been there,
     * bad idea), we can't query.
     */
    impl->pixel_stride = size.w();
    impl->data         = new Pixel[(size_t)size.h() * impl->pixel_stride];
    impl->owns_data    = true;    

    /* Clear it to transparent.  That's where we get out of the image
     * processing game. */
    clear();
  }

  Canvas::Canvas(Pixel*      data,
                 const Size& size,
                 size_t      pixel_stride,
                 Format      format)
   : impl(new Impl(this))
  {
    impl->data         = data;
    impl->size         = size;
    impl->format       = format;
    impl->pixel_stride = pixel_stride;
    impl->owns_data    = false;
  }

  Canvas::Canvas(const Canvas& rhs)
   : impl(new Impl(this))
  {
    impl->data         = rhs.impl->data;
    impl->size         = rhs.impl->size;
    impl->format       = rhs.impl->format;
    impl->pixel_stride = rhs.impl->pixel_stride;
    impl->owns_data    = false;
  }

  Canvas& Canvas::operator=(const Canvas& rhs)
  {
    if (&rhs == this) {
      return *this;
    }

    if (impl->data && impl->owns_data) {
      delete[] impl->data;
      impl->data = nullptr;
    }

    impl->data         = rhs.impl->data;
    impl->size         = rhs.impl->size;
    impl->format       = rhs.impl->format;
    impl->pixel_stride = rhs.impl->pixel_stride;
    impl->owns_data    = false;

    return *this;
  }

  Canvas::~Canvas()
  {
    if (impl->owns_data) {
      delete[] impl->data;
    }

    delete impl;
  }

  void Canvas::create_copy(size_t dst_stride)
  {
    if (dst_stride == 0) {
      dst_stride = impl->size.w();
    }

    assert(dst_stride >= impl->size.w());

    Pixel* data = new Pixel[(size_t)impl->size.h() * dst_stride];

    Pixel* dst_row = data;
    Pixel* src_row = impl->data;

    for (size_t y = 0; y != impl->size.h(); ++y) {
      std::copy(src_row, src_row + (size_t)impl->size.w(), dst_row);
      dst_row += dst_stride;
      src_row += impl->pixel_stride;
    }

    if (impl->owns_data) {
      delete[] impl->data;
    }
    impl->data         = data;
    impl->pixel_stride = dst_stride;
    impl->owns_data    = true;
  }

  void Canvas::set_owns_data(bool b)
  {
    impl->owns_data = b;
  }

  bool Canvas::owns_data() const
  {
    return impl->owns_data;
  }


  Size Canvas::size() const
  {
    return impl->size;
  }

  Canvas::Format Canvas::format() const
  {
    return impl->format;
  }

  size_t Canvas::pixel_stride() const
  {
    return impl->pixel_stride;
  }

  Canvas::Pixel* Canvas::pixels() const
  {
    return impl->data;
  }

  void Canvas::clear()
  {
    assert(impl->format == FORMAT_ARGB8888);
    
    size_t n_pixels = ((size_t)impl->size.h()) * pixel_stride();
    std::fill(impl->data, impl->data + n_pixels, 0x00000000);
  }

  Canvas::Pixel Canvas::pixel_at(Point p)
  {
    assert(p.x() >= 0 && p.y() >= 0);
    assert(p.x() < impl->size.w() && p.y() < impl->size.h());
    p = p.floor();

    int x = p.x();
    int y = p.y();

    assert(x < impl->size.w() && y < impl->size.h());

    return impl->data[(y * pixel_stride()) + x];
  }

  Canvas Canvas::subview(const Rect& r) const
  {
    assert(Rect(impl->size).includes(r));
    Size rsize = Size(r);
    assert(rsize == rsize.ceil());

    Pixel* data = pixels()
       + (size_t)((pixel_stride() * r.top_left().y()) + r.top_left().x());

    return Canvas(data, rsize, pixel_stride(), impl->format);
    
  }
}