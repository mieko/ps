#ifndef PS_GEOM_CURVE_HH
#define PS_GEOM_CURVE_HH

#include <cmath>

/* Each defined curve has a static 'apply' function, which should be fast and 
 * inlined.  Additionally, each class is a Ps::Curve::Curve, and can be 
 * instantiated. Its operator() calls its apply function.
 */

namespace Ps {
  namespace Curve {
    
    class Curve
    {
    public:
      virtual ~Curve() {}
      virtual Curve* clone() const = 0;

      virtual Float operator()(Float) const = 0;

    protected:
      /* Calls Low::apply below 0.5, High::apply otherwise */
      template<typename Low, typename High>
      inline static Float split5(Float t)
      {
        return (t < 0.5f ? Low::apply(t * 2.0f) * 0.5f
                        : 0.5f + (High::apply(2.0f * (t - 0.5f)) * 0.5f));
      }
    };

    /* Defines a new curve class given just a name and equation */
    #define ps_define_curve(T, Expr)                                  \
      class T: public ::Ps::Curve::Curve                              \
      {                                                               \
      public:                                                         \
        T* clone() const override                                     \
        {                                                             \
          return new T(*this);                                        \
        }                                                             \
                                                                      \
        static inline Float apply(Float t)                            \
        {                                                             \
          return (Expr);                                              \
        }                                                             \
                                                                      \
        Float operator()(Float t) const override                      \
        {                                                             \
          return apply(t);                                            \
        }                                                             \
      }

    /* Some of these are based on Robert Penner's easing equations.
     *   http://www.robertpenner.com/easing/
     */

    ps_define_curve(Linear,             t);
    ps_define_curve(QuadraticEaseIn,    t * t);
    ps_define_curve(QuadraticEaseOut,   1.0f - QuadraticEaseIn::apply(1.0f-t));
    ps_define_curve(QuadraticEaseInOut, (split5<QuadraticEaseIn, QuadraticEaseOut>(t)));

    ps_define_curve(CubicEaseIn,        t * t * t);
    ps_define_curve(CubicEaseOut,       (t - 1.0f) * (t - 1.0f) * (t - 1.0f) + 1.0f);
    ps_define_curve(CubicEaseInOut,     (split5<CubicEaseIn, CubicEaseOut>(t)));

    ps_define_curve(QuarticEaseIn,      t * t * t * t);
    ps_define_curve(QuarticEaseOut,     1.0f - ((t - 1.0f) * (t - 1.0f) * (t - 1.0f) * (t - 1.0f)));
    ps_define_curve(QuarticEaseInOut,   (split5<QuarticEaseIn, QuarticEaseOut>(t)));

    ps_define_curve(QuinticEaseIn,      t * t * t * t * t);
    ps_define_curve(QuinticEaseOut,     1.0f + ((t-1.0f) * (t - 1.0f) * (t - 1.0f) * (t - 1.0f) * (t - 1.0f)));
    ps_define_curve(QuinticEaseInOut,   (split5<QuinticEaseIn, QuinticEaseOut>(t)));

    ps_define_curve(SineEaseIn,         1.0f - std::cos(t * (PI * 0.5f)));
    ps_define_curve(SineEaseOut,        std::sin(t * (PI * 0.5f)));
    ps_define_curve(SineEaseInOut,      -0.5f * (std::cos(PI * t) - 1.0f));

    ps_define_curve(ExpoEaseIn,         std::pow(2.0f, 10.0f * (t - 1.0f)));
    ps_define_curve(ExpoEaseOut,        1.0f - std::pow(2.0f, -10.0f * t));
    ps_define_curve(ExpoEaseInOut,      (split5<ExpoEaseIn, ExpoEaseOut>(t)));

    ps_define_curve(CircularEaseIn,     1.0f - std::sqrt(1.0f - t * t));
    ps_define_curve(CircularEaseOut,    std::sqrt(1.0f - (t - 1.0f) * (t - 1.0f)));
    ps_define_curve(CircularEaseInOut,  (split5<CircularEaseIn, CircularEaseOut>(t)));

    ps_define_curve(SmoothStep,         t * t * (3.0f - 2.0f * t));
    ps_define_curve(SmootherStep,       t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f));
  }
}

#endif