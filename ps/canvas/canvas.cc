#include "canvas.hh"

#include <cstdint>
#include <cassert>
#include <algorithm>

namespace Ps {

  struct Canvas::Impl
  {
    Impl(Canvas* inst)
      : inst(inst) {}

    Canvas*        inst        = nullptr;
    Size           size        = Size::zero();
    Format         format      = FORMAT_ARGB8888;
    size_t         byte_stride = 0;
    unsigned char* data        = nullptr;
    bool           owns_data   = true;
  };


  Canvas::Canvas(const Size& size,  Format format)
    : impl(new Impl(this))
  {
    assert(format == FORMAT_ARGB8888);
    
    /* round to integer bounds */
    impl->size = size.ceil();
    impl->format = format;

    /* One of our backends require a byte stride alignment of 4 bytes.  Lets 
     * make it 8 to be safe.  Without knowing about the backend (been there,
     * bad idea), we can't query.
     */
    impl->byte_stride = sizeof(Pixel) * ((((size_t)impl->size.w) + 7) & ~0x07);

    size_t byte_size = ((size_t)impl->size.h) * impl->byte_stride;
    impl->data = new unsigned char[byte_size];


    /* Clear it to transparent.  That's where we get out of the image
     * processing game. */
    clear();
  }

  Canvas::Canvas(unsigned char* data,
                 const Size& size,
                 size_t byte_stride,
                 Format format)
   : impl(new Impl(this))
  {
    assert(byte_stride % sizeof(Pixel) == 0);
    
    impl->data        = data;
    impl->size        = size;
    impl->format      = format;
    impl->byte_stride = byte_stride;
    impl->owns_data   = false;
  }


  Canvas::~Canvas()
  {
    if (impl->owns_data) {
      delete[] impl->data;
    }

    delete impl;
  }


  Size Canvas::size() const
  {
    return impl->size;
  }

  Canvas::Format Canvas::format() const
  {
    return impl->format;
  }

  size_t Canvas::byte_stride() const
  {
    return impl->byte_stride;
  }

  size_t Canvas::pixel_stride() const
  {
    return impl->byte_stride / sizeof(Pixel);
  }

  unsigned char* Canvas::data() const
  {
    return impl->data;
  }

  Canvas::Pixel* Canvas::pixels() const
  {
    return (Canvas::Pixel*) data();
  }

  void Canvas::clear()
  {
    assert(impl->format == FORMAT_ARGB8888);
    
    size_t n_pixels = ((size_t)impl->size.h) * pixel_stride();
    std::fill(pixels(), pixels() + n_pixels, 0x00000000);
  }

  Canvas::Pixel Canvas::pixel_at(Point p)
  {
    assert(p >= Point::zero());
    p = p.floor();
    int x = p.x, y = p.y;

    assert(x < impl->size.w && y < impl->size.h);

    return pixels()[y * pixel_stride() + x];
  }

  Canvas Canvas::subview(const Rect& r) const
  {
    assert (Rect(impl->size).includes(r));
    Size rsize = Size(r).floor();

    Pixel* data = pixels()
      + (size_t)((pixel_stride() * r.top_left().y) + r.top_left().x);

    return Canvas((unsigned char*) data, rsize, byte_stride(), FORMAT_ARGB8888);
    
  }
}