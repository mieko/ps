#ifndef PS_AI_EYE_HH
#define PS_AI_EYE_HH


#include <ps/geom/point.hh>

namespace Ps {
  namespace Ai {

    class Eye: public EventSource
    {
      Eye(const Point& pos, const Vec2& direction, Float fov);
      Eye(const Eye&);
      virtual Eye* clone() const;
      virtual ~Eye();

      void   set_position(const Point&);
      Point  position() const;

      void   set_direction(const Vec2& direction);
      Vec2   direction() const;

      void   set_fov(Float fov);
      Float  fov() const;

      bool   in_range(const Point& p, Float p_radius) const;

    private:
      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
