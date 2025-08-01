#ifndef PS_SG_PARTICLE_SYSTEM_HH
#define PS_SG_PARTICLE_SYSTEM_HH

#include <ps/sg/actor.hh>
#include "particle.hh"

namespace Ps {
  class TextureRef;

  namespace Sg {
    class Texture;
  }

  namespace Particle {

    class Action;
    class Initializer;

    class TankEmptyEvent;

    class System: public Sg::Actor
    {
    public:
      ps_sg_actor(System, Actor, "Ps::Sg::Particle::System");

      explicit System(Sg::Actor* parent, Point p = Point::zero());
      System(Sg::Actor* parent, const Rect& r);
      virtual ~System();

      virtual void            add_initializer(Initializer*);
      virtual void            add_action(Action*);

      virtual void            load_texture(const std::string&);

      virtual const TextureRef& texture() const;

      virtual void            play();
      virtual void            set_paused(bool b);
      virtual bool            paused() const;

      virtual void            add_particle();

      virtual void            set_flow_rate(Float);
      virtual Float           flow_rate() const;

      virtual void            set_max_particles(size_t max);
      virtual size_t          max_particles() const;

      virtual void            set_tank_size(size_t);
      virtual size_t          tank_size() const;

      virtual void            set_infinite_tank(bool);
      virtual bool            infinite_tank() const;

      std::vector<Particle>&  particles();
      virtual void            fast_forward(Float dt);

      virtual Float           time() const;
      virtual void            paint();

      virtual void            bind_shader(const Ps::Matrix4& mvp) const;
      
      enum BlendMode {
        STANDARD = 0,    /**< GL_ONE, GL_ONE_MINUS_SRC_ALPHA */
        ADD,             /**< GL_SRC_ALPHA, GL_ONE */
        UNPREMULTIPLIED, /**< GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA */
        FILTER,          /**< GL_DST_COLOR, GL_ZERO */
        MODULATE,        /**< GL_DST_COLOR, GL_ZERO */
        NONE,            /**< GL_ZERO, GL_ONE*/
        SCREEN,          /**< GL_ONE, GL_ONE_MINUS_SRC_COLOR */
        MULTIPLY,        /**< GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA */
        BLACK,           /**< GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_DST_COLOR */
        NOT              /**< GL_ONE_MINUS_DST_COLOR, GL_ZERO */
      };

      virtual void            set_blend_mode(BlendMode m);
      virtual void            enable_depth_test(bool b);
      virtual void            enable_depth_write(bool b);

    private:
      struct Impl;
      Impl*  impl;
    };

    ps_event(TankEmptyEvent);

  }
}

#endif
