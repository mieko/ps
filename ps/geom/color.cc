#include "color.hh"

#include <cassert>
#include <ostream>

namespace Ps {

  namespace {
    inline Float clamp(Float f)
    {
      return f < 0.0 ? 0.0 : f > 1.0 ? 1.0 : f;
    }
  }

  Color Color::alpha_multiply(Float f) const
  {
    return Color(r() * f, g() * f, b() * f, a() * f);
  }

  Color Color::clamped() const
  {
    return Color(clamp(r()), clamp(g()), clamp(b()), clamp(a()));
  }

  void Color::to_bytes(unsigned char* r_out,
                       unsigned char* g_out,
                       unsigned char* b_out,
                       unsigned char* a_out) const
  {
    if (r_out) *r_out = 255.0 * r_;
    if (g_out) *g_out = 255.0 * g_;
    if (b_out) *b_out = 255.0 * b_;
    if (a_out) *a_out = 255.0 * a_;
  }

  void Color::to_bytes(unsigned char* rgba) const
  {
    to_bytes(rgba+0, rgba+1, rgba+2, rgba+3);
  }

  Color Color::from_bytes(unsigned char r,
                          unsigned char g,
                          unsigned char b,
                          unsigned char a)
  {
    Float inv = 1.0 / 255.0;
    return Color(r * inv, g * inv, b * inv, a * inv);
  }


  std::ostream& operator<<(std::ostream& os, const Ps::Color& rgb)
  {
    os << "Color(" << rgb.r() << "," << rgb.g() << ","
                   << rgb.b() << "," << rgb.a() << ")";
    return os;
  }

}
