#ifndef PS_GEOM_POINT_HH
#define PS_GEOM_POINT_HH

#include <cmath>
#include <cfloat>
#include <iosfwd>

namespace Ps {

  class Point
  {
  public:
    Point();
    Point(Float x, Float y);
    Point(const Point& rhs);

    void                set_x(Float x);
    Float               x() const;
    Float&              x();

    void                set_y(Float y);
    Float               y() const;
    Float&              y();


    static const Point  zero();
    static const Point  one();
    static const Point  inf();
    static const Point  max_finite();
    static const Point  both(Float v);

    bool         valid() const;
    bool         is_normalized() const;

    static
    const Point  from_angle(Float rads);
    
    Float        to_angle() const;

    Point&       operator=(const Point& rhs);

    bool         operator==(const Point& rhs) const;
    bool         operator!=(const Point& rhs) const;
    bool         operator< (const Point& rhs) const;
    bool         operator> (const Point& rhs) const;
    bool         operator<=(const Point& rhs) const;
    bool         operator>=(const Point& rhs) const;

    const Point  operator-() const;

    const Point  operator+(const Point& rhs) const;
    const Point  operator+(Float d) const;
    const Point  operator-(const Point& rhs) const;
    const Point  operator-(Float d) const;

    const Point  operator*(const Point& rhs) const;
    const Point  operator*(Float rhs) const;

    const Point  operator/(const Point& rhs) const;
    const Point  operator/(Float f) const;

    Float        dist(const Point& rhs) const;
    Float        distsq(const Point& rhs) const;
    Float        dot(const Point& rhs) const;
    Float        cross(const Point& rhs) const;
    Float        length() const;
    Float        lengthsq() const;

    bool         collinear(const Point& a, const Point& c,
                           Float threshold = PS_PIXEL_EPSILON) const;

    bool         on_segment(const Point& a, const Point& c,
                            Float threshold = PS_PIXEL_EPSILON) const;

    Float        dist_from_line(const Point& a, const Point& c) const;
    Float        signed_dist_from_line(const Point& a, const Point& b) const;

    const Point  slerp(const Point& dst, Float t) const;
    const Point  slerpconst(const Point& dst, Float a) const;
    const Point  lerp(const Point& dst, Float t) const;
    const Point  lerpconst(const Point& dst, Float d) const;
    const Point  vclamp(Float len) const;
    const Point  normalize() const;

    const Point  floor() const;
    const Point  ceil() const;
    const Point  round() const;

    bool         either_axis_greater(const Point&) const;

  public:
    Float x_, y_;
  };

  typedef Point Vec2;

  inline Point::Point()
    : x_(0.0f), y_(0.0f)
  {
    ;
  }

  inline Point::Point(Float x, Float y)
    : x_(x), y_(y)
  {
    ;
  }

  inline Point::Point(const Point& rhs)
    : x_(rhs.x_), y_(rhs.y_)
  {
    ;
  }

  inline void Point::set_x(Float x)
  {
    x_ = x;
  }

  inline Float Point::x() const
  {
    return x_;
  }

  inline Float& Point::x()
  {
    return x_;
  }

  inline void Point::set_y(Float y)
  {
    y_ = y;
  }

  inline Float Point::y() const
  {
    return y_;
  }

  inline Float& Point::y()
  {
    return y_;
  }


  inline const Point Point::zero()
  {
    return Point(0.0f, 0.0f);
  }

  inline const Point Point::one()
  {
    return Point(1.0f, 1.0f);
  }

  inline const Point Point::inf()
  {
    return both(std::numeric_limits<Float>::infinity());
  }

  inline const Point Point::max_finite()
  {
    return both(std::numeric_limits<Float>::max());
  }

  inline const Point Point::both(Float v)
  {
    return Point(v, v);
  }


  inline bool Point::valid() const
  {
    return std::isfinite(x_) && std::isfinite(y_);
  }

  inline bool Point::is_normalized() const
  {
    return *this >= Point::zero() && *this <= Point::one();
  }

  inline const Point Point::from_angle(Float rads)
  {
    return Point(std::cos(rads), std::sin(rads));
  }

  inline Float Point::to_angle() const
  {
    return std::atan2(y_, x_);
  }


  inline Point& Point::operator=(const Point& rhs)
  {
    this->x_ = rhs.x_;
    this->y_ = rhs.y_;
    return *this;
  }


  inline bool Point::operator==(const Point& rhs) const
  {
    return x_ == rhs.x_ && y_ == rhs.y_;
  }

  inline bool Point::operator!=(const Point& rhs) const
  {
    return !(*this == rhs);
  }

  inline bool Point::operator<(const Point& rhs) const
  {
    return (x_ < rhs.x_ || (x_ == rhs.x_ && y_ < rhs.y_));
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

  inline const Point Point::operator-() const
  {
    return Point(-x_, -y_);
  }

  inline const Point Point::operator+(const Point& rhs) const
  {
    return Point(x_ + rhs.x_, y_ + rhs.y_);
  }

  inline const Point Point::operator+(Float d) const
  {
    return Point(x_ + d, y_ + d);
  }

  inline const Point Point::operator-(const Point& rhs) const
  {
    return Point(x_ - rhs.x_, y_ - rhs.y_);
  }

  inline const Point Point::operator-(Float d) const
  {
    return Point(x_ - d, y_ - d);
  }

  inline const Point Point::operator*(const Point& rhs) const
  {
    return Point(x_ * rhs.x_, y_ * rhs.y_);
  }

  inline const Point Point::operator*(const Float rhs) const
  {
    return Point(x_ * rhs, y_ * rhs);
  }

  inline const Point Point::operator/(const Point& rhs) const
  {
    assert(rhs.x_ != 0.0f && rhs.y_ != 0.0f);
    return Point(x_ / rhs.x_, y_ / rhs.y_);
  }

  inline const Point Point::operator/(Float f) const
  {
    assert(f != 0.0f);
    return Point(x_ / f, y_ / f);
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
    return (x_ * rhs.x_) + (y_ * rhs.y_);
  }

  inline Float Point::cross(const Point& rhs) const
  {
    return x_ * rhs.x_ - y_ * rhs.y_;
  }

  inline Float Point::length() const
  {
    return std::sqrt(lengthsq());
  }

  inline Float Point::lengthsq() const
  {
    return x_ * x_ + y_ * y_;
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
      && b.x_ >= std::min(a.x_, c.x_) && b.x_ <= std::max(a.x_, c.x_);
  }

  inline Float Point::signed_dist_from_line(const Point& a,
                                            const Point& b) const
  {
    Point t = Point(b.x_ - a.x_, b.y_ - a.y_);
    Float dd = std::sqrt(std::pow(t.x_, 2.0f) + std::pow(t.y_, 2.0f));
    t = Point(t.x_ / dd, t.y_ / dd);
    Point n(-t.y_, t.x_);
    Point ac(this->x_ - a.x_, this->y_ - a.y_);
    return ac.x_ * n.x_ + ac.y_ * n.y_;
  }

  inline Float Point::dist_from_line(const Point& a, const Point& c) const
  {
    return fabs(signed_dist_from_line(a, c));
  }

  /* Credit to Chipmunk for the following four */
  inline const Point Point::slerp(const Point& dst, Float t) const
  {
    if (Float omega = std::acos(this->dot(dst))) {
      Float denom = 1.0f / std::sin(omega);
      return (*this * (std::sin((1.0f - t) * omega) * denom))
                + (dst * (std::sin(t * omega) * denom));
    } else {
      return *this;
    }
  }

  inline const Point Point::slerpconst(const Point& dst, Float a) const
  {
    Float angle = std::acos(this->dot(dst));
    return slerp(dst, std::min(a, angle) / angle);
  }

  inline const Point Point::lerp(const Point& dst, Float t) const
  {
    return (*this * (1.0f - t)) + (dst * t);
  }

  inline const Point Point::lerpconst(const Point& dst, Float d) const
  {
    return *this +  (dst - *this).vclamp(d);
  }

  inline const Point Point::vclamp(Float len) const
  {
    return dot(*this) > (len*len)
              ? normalize() * len
              : *this;
  }

  inline const Point Point::normalize() const
  {
    return *this * (1.0f / length());
  }

  inline const Point Point::floor() const
  {
    return Point(std::floor(x_), std::floor(y_));
  }
  
  inline const Point Point::ceil() const
  {
    return Point(std::ceil(x_), std::ceil(y_));
  }

  inline const Point Point::round() const
  {
    return Point(std::round(x_), std::round(y_));
  }

  inline bool Point::either_axis_greater(const Point& rhs) const
  {
    return x_ > rhs.x_ || y_ > rhs.y_;
  }

  ::std::ostream& operator<<(::std::ostream& os, const Point& pt);
}


#endif
