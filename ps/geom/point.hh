#ifndef PS_GEOM_POINT_HH
#define PS_GEOM_POINT_HH

#include <cmath>
#include <cfloat>
#include <iosfwd>

#include <Box2D/Box2D.h>

namespace Ps {

  class Point
  {
  public:
    Float x, y;

  public:
    Point();
    Point(Float x, Float y);
    Point(const Point& rhs);

    static Point  zero();
    static Point  one();
    static Point  inf();
    static Point  both(Float v);


    bool          valid() const;
    bool          is_normalized() const;

    static Point  from_angle(Float rads);
    Float         to_angle() const;

    Point& operator=(const Point& rhs);

    bool   operator==(const Point& rhs) const;
    bool   operator!=(const Point& rhs) const;
    bool   operator< (const Point& rhs) const;
    bool   operator> (const Point& rhs) const;
    bool   operator<=(const Point& rhs) const;
    bool   operator>=(const Point& rhs) const;

    Point  operator-() const;

    Point  operator+(const Point& rhs) const;
    Point  operator+(Float d) const;
    Point  operator-(const Point& rhs) const;
    Point  operator-(Float d) const;

    Point  operator*(const Point& rhs) const;
    Point  operator*(Float rhs) const;

    Point operator/(const Point& rhs) const;
    Point operator/(Float f) const;

    Float  dist(const Point& rhs) const;
    Float  distsq(const Point& rhs) const;
    Float  dot(const Point& rhs) const;
    Float  cross(const Point& rhs) const;
    Float  length() const;
    Float  lengthsq() const;

    bool   collinear(const Point& a, const Point& c,
                     Float threshold = PS_PIXEL_EPSILON) const;

    bool   on_segment(const Point& a, const Point& c,
                      Float threshold = PS_PIXEL_EPSILON) const;

    Float  dist_from_line(const Point& a, const Point& c) const;
    Float  signed_dist_from_line(const Point& a, const Point& b) const;

    Point  slerp(const Point& dst, Float t) const;
    Point  slerpconst(const Point& dst, Float a) const;
    Point  lerp(const Point& dst, Float t) const;
    Point  lerpconst(const Point& dst, Float d) const;
    Point  vclamp(Float len) const;
    Point  normalize() const;

    Point  floor() const;
    Point  ceil() const;
    Point  round();

    bool   either_axis_greater(const Point&) const;

    operator b2Vec2() { return b2Vec2(x,y); }
    Point(const b2Vec2& rhs)
     : x(rhs.x), y(rhs.y) {}
  };

  typedef Point Vec2;

  inline Point::Point()
    : x(0), y(0)
  {
    ;
  }

  inline Point::Point(Float x, Float y)
    : x(x), y(y)
  {
    ;
  }

  inline Point::Point(const Point& rhs)
    : x(rhs.x), y(rhs.y)
  {
    ;
  }

  inline Point Point::zero()
  {
    return Point(0, 0);
  }

  inline Point Point::one()
  {
    return Point(1.0, 1.0);
  }

  inline Point Point::inf()
  {
    return both(std::numeric_limits<Float>::infinity());
  }

  inline Point Point::both(Float v)
  {
    return Point(v, v);
  }

  inline bool Point::valid() const
  {
    return std::isfinite(x) && std::isfinite(y);
  }

  inline bool Point::is_normalized() const
  {
    return *this >= Point::zero() && *this <= Point::one();
  }

  inline Point Point::from_angle(Float rads)
  {
    return Point(std::cos(rads), std::sin(rads));
  }

  inline Float Point::to_angle() const
  {
    return std::atan2(y, x);
  }


  inline Point& Point::operator=(const Point& rhs)
  {
    this->x = rhs.x;
    this->y = rhs.y;
    return *this;
  }


  inline bool Point::operator==(const Point& rhs) const
  {
    return x == rhs.x && y == rhs.y;
  }

  inline bool Point::operator!=(const Point& rhs) const
  {
    return !(*this == rhs);
  }

  inline bool Point::operator<(const Point& rhs) const
  {
    return (x < rhs.x || (x == rhs.x && y < rhs.y));
  }

  inline bool Point::operator>(const Point& rhs) const
  {
    return (rhs < *this);
  }

  inline bool Point::operator<=(const Point& rhs) const
  {
    return *this == rhs || *this < rhs;
  }

  inline bool Point::operator>=(const Point& rhs) const
  {
    return rhs <= *this;
  }

  inline Point Point::operator-() const
  {
    return Point(-x, -y);
  }

  inline Point Point::operator+(const Point& rhs) const
  {
    return Point(x + rhs.x, y + rhs.y);
  }

  inline Point Point::operator+(Float d) const
  {
    return Point(x+d, y+d);
  }

  inline Point Point::operator-(const Point& rhs) const
  {
    return Point(x - rhs.x, y - rhs.y);
  }

  inline Point Point::operator-(Float d) const
  {
    return Point(x-d, y-d);
  }

  inline Point Point::operator*(const Point& rhs) const
  {
    return Point(x * rhs.x, y * rhs.y);
  }

  inline Point Point::operator*(const Float rhs) const
  {
    return Point(x * rhs, y * rhs);
  }

  inline Point Point::operator/(const Point& rhs) const
  {
    assert(rhs.x != 0 && rhs.y != 0);
    return Point(x / rhs.x, y / rhs.y);
  }

  inline Point Point::operator/(Float f) const
  {
    assert(f != 0);
    return Point(x/f, y/f);
  }

  inline Float Point::dist(const Point& rhs) const
  {
    return (*this - rhs).length();
  }

  inline Float Point::distsq(const Point& rhs) const
  {
    return (*this - rhs).lengthsq();
  }

  inline Float Point::dot(const Point& rhs) const
  {
    return (x * rhs.x) + (y * rhs.y);
  }

  inline Float Point::cross(const Point& rhs) const
  {
    return x * rhs.x - y * rhs.y;
  }

  inline Float Point::length() const
  {
    return std::sqrt(lengthsq());
  }

  inline Float Point::lengthsq() const
  {
    return x * x + y * y;
  }

  inline bool Point::collinear(const Point& a, const Point& c,
                               Float threshold) const
  {
    const Point& b = *this;

    return fabs((b-a).cross(c-a)) < threshold;
  }

  inline bool Point::on_segment(const Point& a, const Point& c,
                                Float threshold) const
  {
    const Point& b = *this;
    return b.collinear(a, c, threshold)
      && b.x >= std::min(a.x, c.x) && b.x <= std::max(a.x, c.x);
  }

  inline Float Point::signed_dist_from_line(const Point& a,
                                            const Point& b) const
  {
    Point t = Point(b.x - a.x, b.y - a.y);
    Float dd = std::sqrt(std::pow(t.x, 2) + std::pow(t.y, 2));
    t = Point(t.x / dd, t.y / dd);
    Point n(-t.y, t.x);
    Point ac(this->x - a.x, this->y - a.y);
    return ac.x * n.x + ac.y * n.y;
  }

  inline Float Point::dist_from_line(const Point& a, const Point& c) const
  {
    return fabs(signed_dist_from_line(a, c));
  }

  /* Credit to Chipmunk for the following four */
  inline Point Point::slerp(const Point& dst, Float t) const
  {
    if (Float omega = std::acos(this->dot(dst))) {
      Float denom = 1.0 / std::sin(omega);
      return (*this * (std::sin((1.0 - t) * omega) * denom))
                + (dst * (std::sin(t * omega) * denom));
    } else {
      return *this;
    }
  }

  inline Point Point::slerpconst(const Point& dst, Float a) const
  {
    Float angle = std::acos(this->dot(dst));
    return this->slerp(dst, std::min(a, angle) / angle);
  }

  inline Point Point::lerp(const Point& dst, Float t) const
  {
    return (*this * (1.0 - t)) + (dst * t);
  }

  inline Point Point::lerpconst(const Point& dst, Float d) const
  {
    return *this +  (dst - *this).vclamp(d);
  }

  inline Point Point::vclamp(Float len) const
  {
    return this->dot(*this) > (len*len)
              ? this->normalize() * len
              : *this;
  }

  inline Point Point::normalize() const
  {
    return *this * (1.0 / this->length());
  }


  inline Point Point::floor() const
  {
    return Point(std::floor(x), std::floor(y));
  }
  
  inline Point Point::ceil() const
  {
    return Point(std::ceil(x), std::ceil(y));
  }

  inline Point Point::round()
  {
    return Point(std::round(x), std::round(y));
  }

  inline bool Point::either_axis_greater(const Point& rhs) const
  {
    return x > rhs.x || y > rhs.y;
  }

  ::std::ostream& operator<<(::std::ostream& os, const Point& pt);
}


#endif
