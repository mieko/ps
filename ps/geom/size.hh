#ifndef PS_GEOM_SIZE_HH
#define PS_GEOM_SIZE_HH

#include <iosfwd>
#include <cmath>

namespace Ps {

  class Rect;

  class Size
  {
  public:
    Float w, h;

  public:
    Size();
    Size(Float width, Float height);
    Size(const Rect&); /* implicit */

    static Size zero();

    bool    operator==(const Size& rhs) const;
    bool    operator!=(const Size& rhs) const;
    bool    operator<(const Size& rhs) const;
    bool    operator<=(const Size& rhs) const;
    bool    operator>(const Size& rhs) const;
    bool    operator>=(const Size& rhs) const;

    Size    operator-(const Size&) const;
    Size    operator+(const Size&) const;

    Size    operator+(Float d) const;
    Size    operator-(Float d) const;
    Size    operator*(Float d) const;
    Size    operator/(Float d) const;


    Float   area() const;
    Float   width() const;
    Float   height() const;
    bool    empty() const;

    bool    can_fit(const Size& r) const;
    Size    ceil() const;
    Size    floor() const;
  };

  inline Size::Size()
    : w(0), h(0)
  {
    ;
  }

  inline Size::Size(Float width, Float height)
    : w(width), h(height)
  {
    ;
  }

  inline Size Size::zero()
  {
    return Size();
  }

  inline bool Size::operator==(const Size& rhs) const
  {
    return w == rhs.w && h == rhs.h;
  }

  inline bool Size::operator!=(const Size& rhs) const
  {
    return !(*this == rhs);
  }

  inline bool Size::operator<(const Size& rhs) const
  {
    return area() < rhs.area();
  }


  inline bool Size::operator<=(const Size& rhs) const
  {
    return *this < rhs || *this == rhs;
  }

  inline bool Size::operator>(const Size& rhs) const
  {
    return !(*this <= rhs);
  }

  inline bool Size::operator>=(const Size& rhs) const
  {
    return !(*this < rhs);
  }

  inline Size Size::operator-(const Size& rhs) const
  {
    return Size(w - rhs.w, h - rhs.h);
  }

  inline Size Size::operator+(const Size& rhs) const
  {
    return Size(w + rhs.w, h + rhs.h);
  }

  inline Size Size::operator+(Float d) const
  {
    return Size(w + d, h + d);
  }

  inline Size Size::operator-(Float d) const
  {
    return Size(w - d, h - d);
  }

  inline Size Size::operator*(Float d) const
  {
    return Size(w * d, h * d);
  }

  inline Size Size::operator/(Float d) const
  {
    return Size(w / d, h / d);
  }

  inline Float Size::area() const
  {
    return w * h;
  }

  inline Float Size::width() const
  {
    return w;
  }

  inline Float Size::height() const
  {
    return h;
  }

  inline bool Size::empty() const
  {
    return w == 0 && h == 0;
  }

  inline bool Size::can_fit(const Size& r) const
  {
    return w >= r.w && h >= r.h;
  }

  inline Size Size::ceil() const
  {
    return Size(std::ceil(w), std::ceil(h));
  }

  inline Size Size::floor() const
  {
    return Size(std::floor(w), std::floor(h));
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Size& sz);  
}

#endif
