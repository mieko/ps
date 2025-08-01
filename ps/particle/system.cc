#include "system.hh"
#include "action.hh"
#include "initializer.hh"

#include <ps/core/clock.hh>
#include <ps/backend/gl.hh>
#include <ps/backend/mesh-ref.hh>
#include <ps/backend/texture/texture-ref.hh>
#include <ps/backend/texture-loader/texture-loader.hh>

#include <ps/sg/texture.hh>
#include <ps/sg/screen.hh>

#include <ps/geom/matrix4.hh>

#include <cstring>

namespace Ps {

  /** The Ps Particle system 
   *
   * This system was inspired by the Flint particle engine from Flash, and
   * The Spark C++ engine.
   */
  namespace Particle {

    /**
     * The System is both a manager and renderer (thus, a Ps::Sg::Actor)
     */
    class System;

    class PEQuad
    {
    public:
      enum { NUM_VERTS = 6 };

      t2f_c4f_v2f verts[NUM_VERTS];
      static void assign_from_particle(PEQuad* dst,
                                       System* emitter,
                                       const Size& size,
                                       const Particle* p,
                                       Matrix4& m);
    };

    void PEQuad::assign_from_particle(PEQuad* dst,
                                      System* emitter,
                                      const Size& size,
                                      const Particle* p,
                                      Matrix4& m)
    {
      assert(m.is_identity());

      m.translate(p->position());
      m.rotate(p->rotation(), 0.0f, 0.0f, 1.0f);
      m.scale(p->scale(), p->scale(), 1.0f);

      Rect plain(size);
      Rect r(plain.top_left() - plain.center(),
            plain.bottom_right() - plain.center());

      Point tl = m * r.top_left(),
            tr = m * r.top_right(),
            br = m * r.bottom_right(),
            bl = m * r.bottom_left();

      Float total_alpha =  emitter->opacity() * p->color().a();
      Color c(p->color().r(), p->color().g(), p->color().b(), total_alpha);
      const TextureRef& t = emitter->texture();

      t2f_c4f_v2f verts[] = {
        t2f_c4f_v2f(t.c(Vec2(0.0f, 0.0f)), c, tl),
        t2f_c4f_v2f(t.c(Vec2(0.0f, 0.0f)), c, tl),
        t2f_c4f_v2f(t.c(Vec2(0.0f, 1.0f)), c, bl),
        t2f_c4f_v2f(t.c(Vec2(1.0f, 0.0f)), c, tr),
        t2f_c4f_v2f(t.c(Vec2(1.0f, 1.0f)), c, br),
        t2f_c4f_v2f(t.c(Vec2(1.0f, 1.0f)), c, br),
      };

      assert(sizeof(verts) / sizeof(*verts) == PEQuad::NUM_VERTS);
      std::memcpy(dst->verts, verts, sizeof(verts));
    }

    struct System::Impl: ::Ps::EventSink
    {
      System*                    inst          = nullptr;
      size_t                     max_particles = 500;
      Float                      tank_size     = 10;
      bool                       infinite_tank = false;

      bool                       paused        = true;
      TextureRef*                texref        = nullptr;
      Float                      flow_rate     = 1.0f / 15.0f;
      Float                      debt          = 0.0f;
      Float                      time          = 0.0f;

      std::vector<Particle>      particles;
      std::vector<PEQuad>        quads;
      std::vector<Initializer*>  initializers;
      std::vector<Action*>       actions;

      MeshRef                    mesh;

      System::BlendMode          blend_mode    = System::STANDARD;
      bool                       depth_test    = true;
      bool                       depth_write   = true;
      Matrix4                    work;

      Impl(System* inst)
        : inst(inst) { ; }

      void init();

      void on_texture_load(const TextureLoader::TextureLoadEvent&);
      void on_game_tick(const ::Ps::Clock::TickEvent&);

      void apply_blend();
      void reset_blend();

    };

    void System::Impl::init()
    {
      inst->set_shader(ShaderRef::t4f_c4f_v2f());
      inst->set_cull_to_screen(false);
      inst->set_reactive(false);
      inst->set_paused(true);
    }

    void System::Impl::on_texture_load(const TextureLoader::TextureLoadEvent& ev)
    {
      if (ev.user_data != inst) {
        return;
      }

      ev.sender()->disconnect(this);
      if (this->texref) {
        delete this->texref;
      }

      this->texref = new TextureRef(ev.texture_info.surface);
    }

    void System::Impl::apply_blend()
    {
      struct blendpair
      {
        GLenum src;
        GLenum dst;
      };
      static blendpair modes[] = {
        /* STANDARD        */ { GL_ONE, GL_ONE_MINUS_SRC_ALPHA },
        /* ADD             */ { GL_ONE, GL_ONE },
        /* UNPREMULTIPLIED */ {  GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA },
        /* FILTER,         */ {  GL_DST_COLOR, GL_ZERO },
        /* MODULATE,       */ {  GL_DST_COLOR, GL_ZERO },
        /* NONE,           */ {  GL_ZERO, GL_ONE },
        /* SCREEN,         */ {  GL_ONE, GL_ONE_MINUS_SRC_COLOR },
        /* MULTIPLY,       */ {  GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA },
        /* BLACK,          */ {  GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_DST_COLOR },
        /* NOT             */ {  GL_ONE_MINUS_DST_COLOR, GL_ZERO  }
      };

      if (blend_mode != System::STANDARD) {
        assert(size_t(blend_mode) < sizeof(modes)/ sizeof(*modes));
        blendpair pair = modes[blend_mode];
        glBlendFunc(pair.src, pair.dst);
      }

      if (depth_test)
        glEnable(GL_DEPTH_TEST);
      if (! depth_write)
        glDepthMask(GL_FALSE);
      glDisable(GL_DEPTH_TEST);      
    }

    void System::Impl::reset_blend()
    {

      if (blend_mode != System::STANDARD) {
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      }

      if (depth_test)
        glDisable(GL_DEPTH_TEST);

      if (! depth_write)
        glDepthMask(GL_TRUE);
    }

    void System::Impl::on_game_tick(const Ps::Clock::TickEvent& ev)
    {
      assert(! paused);

      time = ev.time;

      if (tank_size) {
        debt += ev.delta;
        if (debt > ev.delta * 3)
          debt = ev.delta;
        while (particles.size() < max_particles
                && tank_size > 0
                && debt > flow_rate) {
          inst->add_particle();
          debt -= flow_rate;
          if (! infinite_tank)
            tank_size--;
        }

        if (tank_size == 0) {
          inst->emit(TankEmptyEvent());
        }
      }

      for (size_t i = 0; i != particles.size(); ++i) {
        Particle& part = particles[i];

        for (auto& action: actions) {
          (*action)(ev.delta, inst, &part);
        }

        if (particles.size() > max_particles) {
          part.kill();
        }

        if (! part.alive()) {
          particles.erase(begin(particles) + i);
          --i;
          continue;
        }

        part.set_position(part.position() + (part.velocity() * ev.delta));
        part.set_rotation(part.rotation()
                          + (part.angular_velocity() * ev.delta));
      }
    }

    System::System(Actor* parent, const Rect& rect)
      : Actor(parent, rect), impl(new Impl(this))
    {
      impl->init();
    }

    System::System(Actor* parent, Point p)
     : Actor(parent, Rect(p, Size(1,1))), impl(new Impl(this))
    {
      impl->init();
    }

    System::~System()
    {
      for (auto& it: impl->actions) {
        delete it;
      }

      for (auto& it: impl->initializers) {
        delete it;
      }

      delete impl->texref;
      delete impl;
    }

    void System::add_initializer(Initializer* initializer)
    {
      impl->initializers.push_back(initializer);
    }

    void System::add_action(Action* action)
    {
      impl->actions.push_back(action);
    }

    void System::set_tank_size(size_t sz)
    {
      impl->tank_size = sz;
    }

    size_t System::tank_size() const
    {
      return impl->tank_size;
    }

    void System::set_infinite_tank(bool b)
    {
      impl->infinite_tank = b;
    }

    bool System::infinite_tank() const
    {
      return impl->infinite_tank;
    }

    void System::load_texture(const std::string& file)
    {
      Ps::app->texture_loader()->connect(impl, &Impl::on_texture_load);
      Ps::app->texture_loader()->load(file, this);
    }

    const TextureRef& System::texture() const
    {
      return *impl->texref;
    }

    void System::play()
    {
      set_paused(false);
    }

    void System::set_paused(bool paused)
    {
      ::Ps::Clock* loop = Clock::instance();
      assert(loop);
      loop->disconnect(impl, &Impl::on_game_tick);

      impl->paused = paused;
      if (! impl->paused) {
        loop->connect(impl, &Impl::on_game_tick);
      }
    }

    bool System::paused() const
    {
      return impl->paused;
    }

    void System::add_particle()
    {
      Particle part(time(), 1.0, Point(0.0, 0.0));

      for (auto& it: impl->initializers) {
        (*it)(this, &part);
      }

      impl->particles.push_back(part);
    }


    void System::set_flow_rate(Float f)
    {
      impl->flow_rate = f;
    }

    Float System::flow_rate() const
    {
      return impl->flow_rate;
    }

    void System::set_max_particles(size_t max)
    {
      impl->max_particles = max;
    }

    size_t System::max_particles() const
    {
      return impl->max_particles;
    }

    std::vector<Particle>& System::particles()
    {
      return impl->particles;
    }

    void System::fast_forward(Float dt)
    {
      impl->on_game_tick(Clock::TickEvent(Clock::instance()->time(), dt));
    }

    Float System::time() const
    {
      return impl->time;
    }

    void System::bind_shader(const Ps::Matrix4 &mvp) const
    {
      Actor::bind_shader(mvp);
      shader().bind_texture(*impl->texref);
    }

    void System::paint()
    {
      if (D.test("disable-particles"))
        return;

      if (impl->particles.empty()) {
        return;
      }

      Matrix4& work = impl->work;
      impl->quads.resize(impl->particles.size());

      for (size_t i = 0; i != impl->particles.size(); ++i) {
        work.set_identity();
        PEQuad::assign_from_particle(&impl->quads[i],
                                     this,
                                     impl->texref->size(),
                                     &(impl->particles[i]),
                                     work);
      }

      impl->mesh.submit(impl->quads.size() * PEQuad::NUM_VERTS,
                        &impl->quads[0].verts[0]);
      impl->apply_blend();
      impl->mesh.draw();

      impl->reset_blend();
      assert(glGetError() == GL_NO_ERROR);
    }

    void System::set_blend_mode(BlendMode b)
    {
      impl->blend_mode = b;
    }

    void System::enable_depth_test(bool b)
    {
      impl->depth_test = b;
    }

    void System::enable_depth_write(bool b)
    {
      impl->depth_write = b;
    }

  }
}
