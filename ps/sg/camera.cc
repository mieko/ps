#include "camera.hh"
#include "actor.hh"

#include "../geom/point.hh"

#include <algorithm>

namespace Ps {
  namespace Sg {

    namespace {
      inline Float clamp(Float v, Float min, Float max)
      {
        return std::max(min, std::min(v, max));
      }
    }

    struct Camera::Impl
    {
      Impl(Camera* inst, Actor* level,
           Actor* viewport, Float basis);

      void look_at(Point);
      void scroll_to(Actor* layer, Point);

    public:
      Camera* inst       = nullptr;
      Actor*  level      = nullptr;
      Actor*  viewport   = nullptr;
      Float   basis      = 1.0f;
      Point   position   = Point::zero();
      Float   zoom       = 1.0;
      bool    restrained = true;
    };

    Camera::Impl::Impl(Camera* inst, Actor* level,
                       Actor* viewport, Float basis)
      : inst(inst), level(level), viewport(viewport), basis(basis)
    {
      ;
    }

    void Camera::Impl::look_at(Point p)
    {
      position = p;
      Float mult = inst->scale();

      Float adjx = p.x * mult,
            adjy = p.y * mult;

      Size viewsize  = viewport->size();
      Size levelsize = level->size();
      if (restrained) {
        adjx = clamp(adjx, viewsize.width() * 0.5,
                           levelsize.width() * (mult - viewsize.width() * 0.5));
        adjy = clamp(adjy, viewsize.height() * 0.5,
                           levelsize.height() * (mult - viewsize.height() * 0.5));
      }

      scroll_to(level, Point(adjx, adjy));
    }

    void Camera::Impl::scroll_to(Actor* layer, Point p)
    {
      layer->set_position(inst->screen_center() - p);
    }


    Camera::Camera(Actor* level, Actor* viewport, Float basis)
      : impl(new Impl(this, level, viewport, basis))
    {
      /* Get our side-effects */
      set_zoom(impl->zoom);
      set_position(impl->position);
    }

    Camera::~Camera()
    {
      delete impl;
    }

    void Camera::set_zoom(Float v)
    {
      impl->zoom = v;
      impl->level->set_scale(Vec2::both(impl->zoom * impl->basis));
      impl->look_at(impl->position);
    }

    Float Camera::zoom() const
    {
      return impl->zoom;
    }

    void Camera::set_position(Point p)
    {
      impl->look_at(p);
    }

    Point Camera::position() const
    {
      return impl->position;
    }

    void Camera::set_basis(Float f)
    {
      impl->basis = f;
      touch();
    }

    Float Camera::basis() const
    {
      return impl->basis;
    }

    void Camera::set_restrained(bool b)
    {
      impl->restrained = b;
    }

    bool Camera::restrained() const
    {
      return impl->restrained;
    }

    Float Camera::scale() const
    {
      return impl->zoom * impl->basis;
    }

    Point Camera::screen_center() const
    {
      return Point(impl->viewport->size().width() * 0.5,
                   impl->viewport->size().height() * 0.5);
    }

    void Camera::touch()
    {
      impl->look_at(impl->position);
    }

    void Camera::sync_point(Point world, Point screen)
    {
      impl->level->set_position(screen - (world * scale()));
    }

  }
}
