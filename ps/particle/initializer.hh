#ifndef PS_SG_PARTICLE_INITIALIZER_HH
#define PS_SG_PARTICLE_INITIALIZER_HH

#include <ps/geom/color.hh>

#include "particle.hh"
#include "zone.hh"

namespace Ps {
  namespace Particle {

    class System;
    class Particle;

    class Initializer
    {
    public:
      virtual ~Initializer() {}

      virtual Initializer* clone() const = 0;
      virtual void operator()(System* system, Particle* particle) = 0;
    };

    class AngularVelocityInitializer: public Initializer
    {
    public:
      FloatZone rads_per_second;

      AngularVelocityInitializer(const FloatZone& rads_per_second)
        : rads_per_second(rads_per_second) {}

       AngularVelocityInitializer* clone() const
       {
         return new AngularVelocityInitializer(*this);
       }

      void operator()(System*, Particle* p)
      {
        p->set_angular_velocity(rads_per_second.random());
      }
    };

    class AgeInitializer: public Initializer
    {
    public:
      FloatZone rng;

      AgeInitializer(const FloatZone& rng = FloatZone(1.0f))
        : rng(rng) {}

      AgeInitializer* clone() const
      {
        return new AgeInitializer(*this);
      }

      void operator()(System*, Particle* p)
      {
        p->set_energy(1.0f);
        p->set_lifetime(rng.random());
      }
    };

    class AlphaInitializer: public Initializer
    {
    public:
      Float min, max;

      AlphaInitializer(Float min, Float max)
        : min(min), max(max) {}

      AlphaInitializer* clone() const
      {
        return new AlphaInitializer(*this);
      }

      void operator()(System*, Particle* p)
      {
        Color in = p->color();
        Float alpha = min + ((max - min) * drand48());
        p->set_color(Color(in.r(), in.g(), in.b(), alpha));
      }
    };

  }
}

#endif
