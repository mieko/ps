#ifndef PS_SG_PARTICLE_ACTION_HH
#define PS_SG_PARTICLE_ACTION_HH

#include <ps/anim/curve.hh>
#include <ps/particle/system.hh>

namespace Ps {
  namespace Particle {

    class System;
    class Particle;

    class Action
    {
    public:
      virtual Action* clone() const = 0;
      virtual ~Action() {}

      virtual void operator()(Float dt, System*, Particle*) = 0;
    };

    class AgeAction: public Action
    {
    public:
      AgeAction(const Curve::Curve& curve = Curve::Linear())
        : curve(curve.clone()) {}

      AgeAction(const AgeAction& rhs)
       : curve(rhs.curve->clone()) {}

      virtual AgeAction* clone() const
      {
        return new AgeAction(*this);
      }

      ~AgeAction()
      {
        delete curve;
      }

      void operator()(Float dt, System* sys, Particle* p)
      {
        Float time_alive = sys->time() - p->born_on();
        p->set_energy(1.0 - (*curve)(time_alive / p->lifetime()));

        if (p->energy() <= 0.0) {
          p->kill();
        }
      }

    private:
      Curve::Curve* curve;
    };

    
    class RandomDriftAction: public Action
    {
    public:
      RandomDriftAction(Point delta_pos,
                        const Curve::Curve& curvex = Curve::Linear(),
                        const Curve::Curve& curvey = Curve::Linear())
        : delta_pos(delta_pos),
          curvex(curvex.clone()),
          curvey(curvey.clone()) {}

      RandomDriftAction(const RandomDriftAction& rhs)
       : delta_pos(rhs.delta_pos),
         curvex(rhs.curvex->clone()),
         curvey(rhs.curvey->clone()) {}

      virtual RandomDriftAction* clone() const
      {
        return new RandomDriftAction(*this);
      }

      ~RandomDriftAction()
      {
        delete curvex;
        delete curvey;
      }

      void operator()(Float dt, System*, Particle* p)
      {
        Float rrand = drand48();
        Point mult((*curvex)(1.0), (*curvey)(1.0));
        Point nvel = Point(rrand - 0.5, rrand - 0.5)
                     * (mult * delta_pos);
        p->set_velocity(p->velocity() + nvel);
      }

    private:
      Point delta_pos;
      Curve::Curve* curvex;
      Curve::Curve* curvey;
    };

    class FadeOutAction: public Action
    {
    public:
      FadeOutAction(const Curve::Curve& curve = Curve::Linear())
       : curve(curve.clone()) {}

      FadeOutAction(const FadeOutAction& rhs)
       : curve(rhs.curve->clone()) { }

      virtual FadeOutAction* clone() const
      {
        return new FadeOutAction(*this);
      }

      ~FadeOutAction()
      {
        delete curve;
      }

      void operator()(Float dt, System* s, Particle* p)
      {
        Float v = (*curve)(p->energy() * (1.0-dt));
        Color c = p->color(); 
        p->set_color(Color(c.r() * v, c.g() * v, c.b() * v, c.a() * v));
      }

    private:
      Curve::Curve* curve;
    };

  }
}

#endif
