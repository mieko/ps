#include "eye.hh"

#include <cmath>

namespace Ps {
  namespace Ai {

    struct Eye::Impl
    {
      Eye*  inst;
      Point position;
      Vec2  direction;
      Float fov;

      Impl(Eye* inst)
       : inst(inst), position(0,0), direction(0,-0.1), fov(2.0*M_PI) {}
    };

    Eye::Eye(const Point& position, const Vec2& direction, Float fov)
     : impl(new Impl(this))
    {
      impl->position  = position;
      impl->direction = direction;
    }

    Eye::Eye(const Eye& rhs)
     : EventSource(rhs), impl(new Impl(*rhs.impl))
    {
      impl->inst = this;
    }

    Eye* Eye::clone() const
    {
      return new Eye(*this);
    }

    Eye::~Eye()
    {
      delete impl;
    }

    void Eye::set_position(const Point& p)
    {
      impl->position = p;
    }

    Point Eye::position() const
    {
      return impl->position;
    }

    void Eye::set_direction(const Vec2& direction)
    {
      impl->direction = direction;
    }

    Vec2 Eye::direction() const
    {
      return impl->direction;
    }

    void Eye::set_fov(Float fov)
    {
      impl->fov = fov;
    }

    Float Eye::fov() const
    {
      return impl->fov;
    }

    bool Eye::in_range(const Point& p, Float p_radius) const
    {
      Float distsq   = impl->position.distsq(p);
      Float lensq    = impl->direction.lengthsq();
      Float radiussq = p_radius * p_radius;

      if (distsq - radiussq > lensq)
        return false;

      Vec2 here_to_there = (p - impl->position).normalize();
      Float angle = std::acos(impl->direction.dot(here_to_there));
      Float half_fov = impl->fov * 0.5;
      return -half_fov >= angle && angle <= half_fov;
    }

  }
}
