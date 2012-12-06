#ifndef PS_SG_PARTICLE_CLASSIC_HH
#define PS_SG_PARTICLE_CLASSIC_HH

#include "initializer.hh"
#include "zone.hh"

namespace Ps {
  namespace Particle {

    class ClassicInitializer: public Initializer
    {
    public:
      ClassicInitializer();
      virtual ClassicInitializer* clone() const;
      virtual ~ClassicInitializer();

      void               set_emission_center(const LineZone&);
      const LineZone&    emission_center() const;

      void               set_direction(const AngleZone& angle);
      const AngleZone&   direction() const;

      void               set_color(const ColorZone& v);
      const ColorZone&   color() const;

      void               set_velocity(const FloatZone& v);
      const FloatZone&   velocity() const;

      void               set_particle_scale(const FloatZone& rng);
      const FloatZone&   particle_scale() const;

      void operator()(System* system, Particle* particle);

    private:
      FloatZone m_scale;
      AngleZone m_direction;
      ColorZone m_color;
      FloatZone m_velocity;
      LineZone  m_emission_center;
    };

  }
}

#endif
