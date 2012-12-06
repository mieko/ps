#ifndef PS_CANVAS_CANVAS_HH
#define PS_CANVAS_CANVAS_HH

#include <ps/geom/point.hh>
#include <ps/geom/size.hh>
#include <ps/geom/rect.hh>
#include <ps/geom/color.hh>
#include <cstddef>
#include <cstdint>

namespace Ps {
  
  class Canvas
  {
  public:
    enum Format {
      FORMAT_ARGB8888
    };

  public:
    typedef uint32_t Pixel;

    /* creates and owns its own backing store. */
    Canvas(const Size& size,
           Format format = FORMAT_ARGB8888);

    /* does not copy */
    Canvas(unsigned char* data,
           const Size&    size,
           size_t         byte_stride,
           Format         format = FORMAT_ARGB8888);
    
    ~Canvas();

    Size            size() const;
    Format          format() const;

    size_t          byte_stride() const;
    size_t          pixel_stride() const;
    
    unsigned char*  data() const;
    Pixel*          pixels() const;

    void            clear();
    Pixel           pixel_at(Point p);
    Canvas          subview(const Rect& r) const;

  private:
    struct Impl;
    Impl* impl;
  };
  
}

#endif
