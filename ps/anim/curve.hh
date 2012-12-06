#ifndef PS_ANIM_CURVE_HH
#define PS_ANIM_CURVE_HH

#include <cmath>

namespace Ps {
  namespace Curve {
    
    class Curve
    {
    public:
      virtual ~Curve() {}
      virtual Curve* clone() const = 0;

      virtual Float operator()(Float) const = 0;
    };

    #define ps_curve(T, Expr)                                         \
      class T: public Curve                                           \
      {                                                               \
      public:                                                         \
        T* clone() const { return new T(*this); }                     \
                                                                      \
        static Float apply(Float t) { return (Expr); }                \
        Float operator()(Float t) const { return apply(t); }          \
      }

    #define ps_split5(Low, High)                             \
      (t < 0.5 ? Low::apply(t * 2.0) * 0.5                   \
                : 0.5 + (High::apply(2.0 * (t - 0.5)) * 0.5))

    ps_curve(Linear,             t);

    ps_curve(QuadraticEaseIn,    t * t);
    ps_curve(QuadraticEaseOut,   1.0 - QuadraticEaseIn::apply(1.0-t));
    ps_curve(QuadraticEaseInOut, ps_split5(QuadraticEaseIn, QuadraticEaseOut));

    ps_curve(CubicEaseIn,        t * t * t);
    ps_curve(CubicEaseOut,       (t-1.0) * (t-1.0) * (t-1.0) + 1.0);
    ps_curve(CubicEaseInOut,     ps_split5(CubicEaseIn, CubicEaseOut));

    ps_curve(QuarticEaseIn,      t * t * t * t);
    ps_curve(QuarticEaseOut,     1.0 - ((t-1.0) * (t-1.0) * (t-1.0) * (t-1.0)));
    ps_curve(QuarticEaseInOut,   ps_split5(QuarticEaseIn, QuarticEaseOut));

    ps_curve(QuinticEaseIn,      t * t * t * t * t);
    ps_curve(QuinticEaseOut,     1.0 + ((t-1) * (t-1) * (t-1) * (t-1) * (t-1)));
    ps_curve(QuinticEaseInOut,   ps_split5(QuinticEaseIn, QuinticEaseOut));

    ps_curve(SineEaseIn,         1.0 - std::cos(t * (M_PI * 0.5)));
    ps_curve(SineEaseOut,        std::sin(t * (M_PI * 0.5)));
    ps_curve(SineEaseInOut,      -0.5 * (std::cos(M_PI * t) - 1.0));

    ps_curve(ExpoEaseIn,         std::pow(2.0, 10.0 * (t - 1.0)));
    ps_curve(ExpoEaseOut,        1.0 - std::pow(2.0, -10.0 * t));
    ps_curve(ExpoEaseInOut,      ps_split5(ExpoEaseIn, ExpoEaseOut));

    ps_curve(CircularEaseIn,     1.0 - std::sqrt(1.0 - t * t));
    ps_curve(CircularEaseOut,    std::sqrt(1.0 - (t - 1.0) * (t - 1.0)));
    ps_curve(CircularEaseInOut,  ps_split5(CircularEaseIn, CircularEaseOut));

    ps_curve(SmoothStep,         t * t * (3.0 - 2.0 * t));
    ps_curve(SmootherStep,       t * t * t * (t * (t * 6.0 - 15.0) + 10.0));

    #undef ps_curve
    #undef ps_split5

  }
}

#endif