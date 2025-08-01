#ifndef PS_GEOM_SIZE_HH
#define PS_GEOM_SIZE_HH

#include <iosfwd>
#include <cmath>

#include "point.hh"

namespace Ps {

  class Rect;

  class Size
  {
  public:
    Size();
    Size(Float width, Float height);
    Size(const Rect&); /* implicit */

    static const Size from_vec2(Vec2 v);
    const Vec2        to_vec2() const;

    static const Size zero();


    bool        operator==(const Size& rhs) const;
    bool        operator!=(const Size& rhs) const;
    bool        operator<(const Size& rhs) const;
    bool        operator<=(const Size& rhs) const;
    bool        operator>(const Size& rhs) const;
    bool        operator>=(const Size& rhs) const;

    const Size  operator-(const Size&) const;
    const Size  operator+(const Size&) const;

    const Size  operator+(Float d) const;
    const Size  operator-(Float d) const;
    const Size  operator*(Float d) const;
    const Size  operator/(Float d) const;


    Float       area() const;

    Float       width() const;
    Float       height() const;

    Float       w() const;
    Float       h() const;

    bool        integer() const;
    bool        empty() const;

    bool        can_fit(const Size& r) const;
    const Size  ceil() const;
    const Size  floor() const;

  private:
    Float w_, h_;
  };

  inline Size::Size()
    : w_(0), h_(0)
  {
    ;
  }

  inline Size::Size(Float width, Float height)
    : w_(width), h_(height)
  {
    ;
  }

  inline const Size Size::from_vec2(Vec2 v)
  {
    return Size(v.x(), v.y());
  }

  inline const Vec2 Size::to_vec2() const
  {
    return Vec2(w_, h_);
  }

  inline const Size Size::zero()
  {
    return Size();
  }

  inline bool Size::operator==(const Size& rhs) const
  {
    return w_ == rhs.w_ && h_ == rhs.h_;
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

  inline const Size Size::operator-(const Size& rhs) const
  {
    return Size(w_ - rhs.w_, h_ - rhs.h_);
  }

  inline const Size Size::operator+(const Size& rhs) const
  {
    return Size(w_ + rhs.w_, h_ + rhs.h_);
  }

  inline const Size Size::operator+(Float d) const
  {
    return Size(w_ + d, h_ + d);
  }

  inline const Size Size::operator-(Float d) const
  {
    return Size(w_ - d, h_ - d);
  }

  inline const Size Size::operator*(Float d) const
  {
    return Size(w_ * d, h_ * d);
  }

  inline const Size Size::operator/(Float d) const
  {
    return Size(w_ / d, h_ / d);
  }

  inline Float Size::area() const
  {
    return w_ * h_;
  }

  inline Float Size::width() const
  {
    return w_;
  }

  inline Float Size::height() const
  {
    return h_;
  }

  inline Float Size::w() const
  {
    return width();
  }

  inline Float Size::h() const
  {
    return height();
  }

  inline bool Size::integer() const
  {
    return (*this == ceil());
  }

  inline bool Size::empty() const
  {
    return w_ == 0 && h_ == 0;
  }

  inline bool Size::can_fit(const Size& r) const
  {
    return w_ >= r.w_ && h_ >= r.h_;
  }

  inline const Size Size::ceil() const
  {
    return Size(std::ceil(w_), std::ceil(h_));
  }

  inline const Size Size::floor() const
  {
    return Size(std::floor(w_), std::floor(h_));
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Size& sz);  
}

#endif
