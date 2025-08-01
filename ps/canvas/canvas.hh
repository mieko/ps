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
    typedef uint32_t Pixel;

    enum Format {
      FORMAT_ARGB8888
    };

  public:
    /* creates and owns its own backing store. */
    Canvas(const Size& size,
           Format format = FORMAT_ARGB8888);

    /* does not copy */
    Canvas(Pixel*        data,
           const Size&   size,
           size_t        pixel_stride,
           Format        format = FORMAT_ARGB8888);

    Canvas(const Canvas&);
    Canvas& operator=(const Canvas&);

    ~Canvas();

    /* Creates a copy.  After this, the canvas owns its data */
    void            create_copy(size_t dst_stride = 0);

    void            set_owns_data(bool b);
    bool            owns_data() const;

    Size            size() const;
    Format          format() const;

    Pixel*          pixels() const;
    size_t          pixel_stride() const;

    void            clear();
    Pixel           pixel_at(Point p);

    Canvas          subview(const Rect& r) const;

  private:
    struct Impl;
    Impl* impl;
  };
  
}

#endif
