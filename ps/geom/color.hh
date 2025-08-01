#ifndef PS_GEOM_COLOR_HH
#define PS_GEOM_COLOR_HH

#include <iosfwd>

/* You haven't heard Color is considered geometry now? */

namespace Ps {

  class Color
  {
  public:
    Color();    
    Color(Float r, Float g, Float b, Float a = 1.0f);

    Float               r() const { return r_; }
    Float               g() const { return g_; }
    Float               b() const { return b_; }
    Float               a() const { return a_; }

    const Color         alpha_multiply(Float f) const;
    const Color         clamped() const;

    bool                operator==(const Color& rhs) const;
    bool                operator!=(const Color& rhs) const;

    static const Color  from_bytes(unsigned char r,
                                   unsigned char g,
                                   unsigned char b,
                                   unsigned char a=0xff);

    void                to_bytes(unsigned char* r_out,
                                 unsigned char* g_out,
                                 unsigned char* b_out,
                                 unsigned char* a_out = 0) const;
    void                to_bytes(unsigned char* rgba) const;

    static const Color  black()   { return Color(0.0f, 0.0f, 0.0f); }
    static const Color  white()   { return Color(1.0f, 1.0f, 1.0f); }

    static const Color  red()     { return Color(1.0f, 0.0f, 0.0f); }
    static const Color  green()   { return Color(0.0f, 1.0f, 0.0f); }
    static const Color  blue()    { return Color(0.0f, 0.0f, 1.0f); }

    static const Color  cyan()    { return Color(0.0f, 1.0f, 1.0f); }
    static const Color  magenta() { return Color(1.0f, 0.0f, 1.0f); }
    static const Color  yellow()  { return Color(1.0f, 1.0f, 0.0f); }

  private:
    Float r_, g_, b_, a_;
  };

  
  inline Color::Color()
    : r_(1.0f), g_(1.0f), b_(1.0f), a_(1.0f)
  {
    ;
  }

  inline Color::Color(Float r, Float g, Float b, Float a)
    : r_(r), g_(g), b_(b), a_(a)
  {
    ;
  }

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

