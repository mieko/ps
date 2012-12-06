#ifndef PS_SG_PARTICLE_PARTICLE_HH
#define PS_SG_PARTICLE_PARTICLE_HH

#include <ps/geom/point.hh>
#include <ps/geom/color.hh>

namespace Ps {
  namespace Particle {

    class Particle
    {
    public:
      Particle(Float current_time, Float lifetime, Point position);

      void         kill();
      bool         alive() const;

      void         set_energy(Float f);
      Float        energy() const;

      void         set_lifetime(Float f);
      Float        lifetime() const;

      void         set_born_on(Float f);
      Float        born_on() const;

      void         set_position(Point);
      Point        position() const;

      void         set_rotation(Float r);
      Float        rotation() const;

      void         set_velocity(Vec2);
      Point        velocity();

      void         set_angular_velocity(Float f);
      Float        angular_velocity() const;

      void         set_color(const Color& c);
      const Color& color() const;

      void         set_scale(Float f);
      Float        scale() const;

      void         set_born_pos(Point p);
      Point        born_pos() const;

      Float        progress(Float t) const;

    public:
      Float    m_energy;
      Float    m_lifetime;
      Float    m_born_on;
      Point    m_position;
      Float    m_rotation;
      Point    m_velocity;
      Float    m_angular_velocity;
      Color    m_color;
      Float    m_scale;
      Point    m_born_pos;
      bool     m_alive;
    };

    /* Implementation */


    inline Particle::Particle(Float current_time,
                              Float lifetime,
                              Point position)
     : m_energy(1.0),
       m_lifetime(lifetime),
       m_born_on(current_time),
       m_position(position),
       m_rotation(0.0),
       m_velocity(0.0, 0.0),
       m_angular_velocity(0.0),
       m_color(Color::white()),
       m_scale(1.0),
       m_born_pos(position),
       m_alive(true)
    {
      ;
    }

    inline void Particle::kill()
    {
      m_alive = false;
    }

    inline bool Particle::alive() const
    {
      return m_alive;
    }

    inline void Particle::set_energy(Float f)
    {
      m_energy = f;
    }

    inline Float Particle::energy() const
    {
      return m_energy;
    }

    inline void Particle::set_lifetime(Float f)
    {
      m_lifetime = f;
    }

    inline Float Particle::lifetime() const
    {
      return m_lifetime;
    }

    inline void Particle::set_born_on(Float f)
    {
      m_born_on = f;
    }

    inline Float Particle::born_on() const
    {
      return m_born_on;
    }

    inline void Particle::set_position(Point p)
    {
      m_position = p;
    }

    inline Point Particle::position() const
    {
      return m_position;
    }

    inline void Particle::set_rotation(Float r)
    {
      m_rotation = r;
    }

    inline Float Particle::rotation() const
    {
      return m_rotation;
    }

    inline void Particle::set_velocity(Point v)
    {
      m_velocity = v;
    }

    inline Point Particle::velocity()
    {
      return m_velocity;
    }

    inline void Particle::set_angular_velocity(Float f)
    {
      m_angular_velocity = f;
    }

    inline Float Particle::angular_velocity() const
    {
      return m_angular_velocity;
    }

    inline void Particle::set_color(const Color& c)
    {
      m_color = c;
    }

    inline const Color& Particle::color() const
    {
      return m_color;
    }

    inline void Particle::set_scale(Float f)
    {
      m_scale = f;
    }

    inline Float Particle::scale() const
    {
      return m_scale;
    }

    inline void  Particle::set_born_pos(Point p)
    {
      m_born_pos = p;
    }

    inline Point Particle::born_pos() const
    {
      return m_born_pos;
    }

    inline Float Particle::progress(Float t) const
    {
      Float time_alive = t - m_born_on;
      return time_alive / m_lifetime;
    }

  }
}

#endif
