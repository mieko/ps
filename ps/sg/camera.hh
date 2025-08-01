#ifndef PS_SG_CAMERA_HH
#define PS_SG_CAMERA_HH

#include "../geom/point.hh"

namespace Ps {
  namespace Sg {

    class Actor;

    class Camera
    {
    public:
      Camera(Actor* level, Actor* viewport, Float basis = 1.0f);
      ~Camera();

      void   set_zoom(Float v);
      Float  zoom() const;

      void   set_position(Point p);
      Point  position() const;

      void   set_basis(Float basis);
      Float  basis() const;

      void   set_restrained(bool b);
      bool   restrained() const;

      Float  scale() const;
      Point  screen_center() const;

      void   touch();
      void   sync_point(Point world, Point screen);

    private:
      Camera(const Camera&) = delete;
      Camera& operator=(const Camera&) = delete;

    private:
      struct Impl;
      Impl*  impl;
    };
  }
}

#endif
