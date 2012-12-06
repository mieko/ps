#ifndef PS_SG_QUAD_HH
#define PS_SG_QUAD_HH

#include "actor.hh"
#include "colorable.hh"

#include "../geom/color.hh"

namespace Ps {
  namespace Sg {


    class Quad: public Actor,
                public Colorable
    {
    public:
      ps_sg_actor(Quad, Actor, "Ps::Sg::Quad");

      explicit Quad(Actor* parent, const Rect& rect = Rect());
      virtual ~Quad();

      virtual void  set_color(const Color& c) override;
      virtual Color color() const override;

      virtual void  paint() override;

      virtual void  set_opacity(Float f) override;
      virtual void  set_geometry(const Rect& r) override;

    private:
      struct Impl;
      Impl* impl;
    };

  }
}

#endif
