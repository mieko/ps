#include "classic.hh"

namespace Ps {
  namespace Particle {

    ClassicInitializer::ClassicInitializer()
      : m_scale(0.5, 2.0),
        m_direction(0.0, 2.0 * M_PI),
        m_color(Color(0.0, 0.0, 0.0, 0.0),
              Color(1.0, 1.0, 1.0, 1.0)),
        m_velocity(20.0, 500.0),
        m_emission_center(Point(0,0), Point(0,0))
    {
      ;
    }

    ClassicInitializer* ClassicInitializer::clone() const
    {
      return new ClassicInitializer(*this);
    }

    ClassicInitializer::~ClassicInitializer()
    {
      ;
    }

    void ClassicInitializer::set_emission_center(const LineZone& r)
    {
      m_emission_center = r;
    }

    const LineZone& ClassicInitializer::emission_center() const
    {
      return m_emission_center;
    }

    void ClassicInitializer::set_direction(const AngleZone& a)
    {
      m_direction = a;
    }

    const AngleZone& ClassicInitializer::direction() const
    {
      return m_direction;
    }

    void ClassicInitializer::set_color(const ColorZone& v)
    {
      m_color = v;
    }

    const ColorZone& ClassicInitializer::color() const
    {
      return m_color;
    }

    void ClassicInitializer::set_velocity(const FloatZone& v)
    {
      m_velocity = v;
    }

    const FloatZone& ClassicInitializer::velocity() const
    {
      return m_velocity;
    }

    void ClassicInitializer::set_particle_scale(const FloatZone& f)
    {
      m_scale = f;
    }

    const FloatZone& ClassicInitializer::particle_scale() const
    {
      return m_scale;
    }

    void ClassicInitializer::operator()(System* system, Particle* particle)
    {
      particle->set_position(m_emission_center.random());
      particle->set_born_pos(particle->position());

      Float velocity = m_velocity.random();
      Float direction = m_direction.random();
      Float vx = velocity * cos(direction);
      Float vy = velocity * sin(direction);

      /* velocity is a vector internally, a angle+speed in the API */
      particle->set_velocity(Point(vx, vy));
      particle->set_color(m_color.random());
      particle->set_scale(m_scale.random());
    }

  }
}
