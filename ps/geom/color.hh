#ifndef PS_GEOM_COLOR_HH
#define PS_GEOM_COLOR_HH

#include <iosfwd>

/* You haven't heard Color is considered geometry now? */

namespace Ps {

  class Color
  {
  public:
    Color(Float r, Float g, Float b, Float a = 1.0)
     : r_(r), g_(g), b_(b), a_(a) {}

    Color()
      : r_(0), g_(0), b_(0), a_(1) {}

    Float         r() const { return r_; }
    Float         g() const { return g_; }
    Float         b() const { return b_; }
    Float         a() const { return a_; }

    Color         alpha_multiply(Float f) const;
    Color         clamped() const;

    bool          operator==(const Color& rhs) const;
    bool          operator!=(const Color& rhs) const;

    static Color  from_bytes(unsigned char r,
                             unsigned char g,
                             unsigned char b,
                             unsigned char a=0xff);

    void          to_bytes(unsigned char* r_out,
                           unsigned char* g_out,
                           unsigned char* b_out,
                           unsigned char* a_out = 0) const;
    void          to_bytes(unsigned char* rgba) const;

    static Color  black()   { return Color(0.0, 0.0, 0.0); }
    static Color  white()   { return Color(1.0, 1.0, 1.0); }

    static Color  red()     { return Color(1.0, 0.0, 0.0); }
    static Color  green()   { return Color(0.0, 1.0, 0.0); }
    static Color  blue()    { return Color(0.0, 0.0, 1.0); }

    static Color  cyan()    { return Color(0.0, 1.0, 1.0); }
    static Color  magenta() { return Color(1.0, 0.0, 1.0); }
    static Color  yellow()  { return Color(1.0, 1.0, 0.0); }

  public:
    Float r_, g_, b_, a_;
  };


  inline bool Color::operator==(const Color& rhs) const
  {
    return r_ == rhs.r_ && g_ == rhs.g_ &&
            b_ == rhs.b_ && a_ == rhs.a_;
  }

  inline bool Color::operator!=(const Color& rhs) const
  {
    return !(*this == rhs);
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Color& rgb);
}

#endif

