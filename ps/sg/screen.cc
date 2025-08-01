#include "screen.hh"
#include "fps-sampler.hh"

#include <ps/core/clock.hh>
#include <ps/core/application.hh>

#include <ps/backend/clip-manager.hh>
#include <ps/backend/display/display.hh>
#include <ps/backend/gl.hh>

#include <ps/input/keyboard.hh>
#include <ps/input/mouse.hh>
#include <ps/input/touch.hh>

#include <ps/geom/matrix4-stack.hh>
#include <ps/geom/polygon.hh>

#include <cmath>
#include <set>
#include <stdexcept>
#include <vector>
#include <unistd.h>

namespace Ps {
  namespace Sg {

    struct Screen::Impl: public ::Ps::EventSink
    {
      Impl(Screen* inst);

      static void resize_callback(int w, int h);

      void        on_mouse_event(const Mouse::MouseEvent&);
      void        on_keyboard_event(const Keyboard::KeyboardEvent&);
      void        on_touch_event(const Touch::StartEvent& ev);

      void        set_projection_from_size(Size sz);

      Actor*      actor_at_pos(Actor* base,
                               Point pt,
                               bool(*pred)(const Actor*));
      static bool is_reactive_predicate(const Actor* a);

      void        on_main_loop_iteration(const Clock::IterationEvent&);
      
    public:
      static Screen*     ginst;
      Screen*            inst                 = nullptr;

      FpsSampler         fps_sampler;
      Color              color                = Color::white();

      Actor*             keyboard_focus_actor = nullptr;

      Matrix4            projection;

      Matrix4Stack       working_stack;

      bool               blending_enabled     = true;
    };

    Screen* Screen::Impl::ginst = nullptr;

    Screen::Impl::Impl(Screen* inst)
      : inst(inst), keyboard_focus_actor(inst)
    {
      assert(ginst == nullptr);
      ginst = inst;
    }


    void Screen::Impl::resize_callback(int w, int h)
    {
      ginst->set_size(Size(w, h));
    }

    void Screen::Impl::on_mouse_event(const Mouse::MouseEvent& ev)
    {
      Actor* a = inst->actor_at_pos(ev.pos, is_reactive_predicate);
      a->dispatch(ev);
    }

    void Screen::Impl::on_keyboard_event(const Keyboard::KeyboardEvent& ev)
    {
      Actor* a = keyboard_focus_actor;
      assert(a != nullptr);
      a->dispatch(ev);

      if (const Keyboard::KeyPressEvent* kp
          = dynamic_cast<const Keyboard::KeyPressEvent*>(&ev)) {
        if (kp->modifiers & (Keyboard::CTRL | Keyboard::COMMAND)) {
          switch (kp->key) {
            case 'a': D.flip("actor");             break;
            case 'p': D.flip("physics");           break;
            case 'f': D.flip("fps");               break;
            case ' ': D.flip("console");           break;
            case 'o': D.flip("disable-particles"); break;
            case 'd': D.flip("deferred-deletes");  break;
          }
        }
      }
    }

    void Screen::Impl::on_touch_event(const Touch::StartEvent& ev)
    {
      Actor* a = inst->actor_at_pos(ev.pos, is_reactive_predicate);
      a->dispatch(ev);
    }

    void Screen::Impl::set_projection_from_size(Size sz)
    {
      Matrix4 proj;
      proj.scale(1.0f, -1.0f, 1.0f);
      proj *= Matrix4::perspective(60.0f, 1.0f, 0.1f, 100.0f);
      proj.translate(-0.5f, -0.5f, -(0.5f * proj.xx));
      assert(sz.w() >= 0 && sz.h() >= 0);
      proj.scale(1.0f / sz.w(), 1.0f / sz.h(), 1.0f / sz.w());
      inst->set_projection_matrix(proj);
    }


    Screen::Screen()
      : Actor(0, Rect::zero()), impl(new Screen::Impl(this))
    {
      set_actor_name("!screen");

      int sx = 0, sy = 0;
      Application::instance()->display()->set_resize_callback(&Impl::resize_callback);
      Application::instance()->display()->window_size(&sx, &sy);

      Actor::set_size(Size(sx, sy));

      ::Ps::Keyboard::instance()->connect(impl, &Impl::on_keyboard_event);
      ::Ps::Mouse::instance()->connect(impl, &Impl::on_mouse_event);

      ::Ps::TouchScreen::instance()->connect(impl, &Impl::on_touch_event);
      ::Ps::TouchScreen::instance()->set_size(size());

      ::Ps::Clock::instance()->connect(impl, &Impl::on_main_loop_iteration);

      /* set_projection_matrix gets called in
       * set_geometry() with real coordinates*/
      set_projection_matrix(Matrix4());

      set_valid_state();

      /* reset these for side-effects */

      set_geometry(geometry());
      set_color(color());
    }

    Screen::~Screen()
    {
      delete impl;
    }

    Screen* Screen::instance()
    {
      return Impl::ginst;
    }

    Screen* Screen::screen() const
    {
      return const_cast<Screen*>(this);
    }

    void Screen::set_screen(Screen* screen)
    {
      D.error("Screen::set_screen: called on screen");
      assert(false);
    }

    void Screen::set_parent(Actor* parent)
    {
      D.error("called set_parent on screen. dont do that");
      assert(false);
    }

    void Screen::notify_add(const Actor* actor)
    {
      ;
    }

    void Screen::notify_remove(const Actor* actor)
    {
      if (impl->keyboard_focus_actor == actor) {
        impl->keyboard_focus_actor = this;
      }
    }

    void Screen::set_caption(const std::string& caption)
    {
      Application::instance()->display()->set_caption(caption);
    }

    void Screen::set_valid_state()
    {
      impl->blending_enabled = true;
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDisable(GL_DEPTH_TEST);
      glDepthMask(GL_TRUE);
      glActiveTexture(GL_TEXTURE0 + 0);
      glClearStencil(0);
      glClearDepthf(0.0);
      glHint(GL_FRAGMENT_SHADER_DERIVATIVE_HINT_OES, GL_FASTEST);
      glDisable(GL_STENCIL_TEST);
    }

    void Screen::assert_valid_state() const
    {
      return;
      #ifndef NDEBUG
      assert(impl->working_stack.size() == 1);

      GLint mm;

      /* now make sure nothing screwed with it manually */
      assert(impl->blending_enabled);
      assert(glIsEnabled(GL_BLEND));

      #if !PS_GLES2
      glGetIntegerv(GL_BLEND_SRC, &mm);
      assert(mm == GL_ONE);
      glGetIntegerv(GL_BLEND_DST, &mm);
      assert(mm == GL_ONE_MINUS_SRC_ALPHA);
      #endif

      assert(glIsEnabled(GL_STENCIL_TEST) == GL_FALSE);
      assert(glIsEnabled(GL_DEPTH_TEST) == GL_FALSE);

//      GLboolean bb;
//      glGetBooleanv(GL_DEPTH_WRITEMASK, &bb);
//      assert(bb == GL_FALSE);

      GLint stencil_mask;
      glGetIntegerv(GL_STENCIL_WRITEMASK, &stencil_mask);
      assert(stencil_mask == -1);


      glGetIntegerv(GL_DEPTH_FUNC, &mm);
      assert(mm == GL_LESS);
      #endif

      assert(ClipManager::depth() == 0);
    }

    void Screen::set_color(const Color& c)
    {
      impl->color = c;
      glClearColor(c.r(), c.g(), c.b(), c.a());
    }

    Color Screen::color() const
    {
      return impl->color;
    }

    bool Screen::is_mouse_down(int b) const
    {
      return Mouse::instance()->button_down(b) != 0;
    }

    bool Screen::is_mouse_down() const
    {
      return Mouse::instance()->buttons_down() != 0;
    }

    void Screen::set_keyboard_focus_actor(Actor* target)
    {
      if (! target) {
        target = this;
      }

      assert(target->screen() == this);
      impl->keyboard_focus_actor = target;
    }

    Actor* Screen::keyboard_focus_actor() const
    {
      return impl->keyboard_focus_actor;
    }

    void Screen::set_geometry(const Rect& r)
    {
      /* Even though we use this to set the window position,
       * internally we should maintain x = y = 0 for screens.  */
      Actor::set_geometry(r.translated_to(Point::zero()));
      Application::instance()->display()->set_window_size(size().w(), size().h());
      glViewport(0, 0, r.width(), r.height());
      impl->set_projection_from_size(Size(r));
    }

    void Screen::paint()
    {
      ;
    }

    void Screen::apply_local_transform(Matrix4& m) const
    {
      ;
    }

    void Screen::visit(Ps::Matrix4Stack& mat4)
    {
      if (! Application::instance()->display()->visible()) {
        return;
      }

      assert_valid_state();

      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
      Actor::visit(mat4);

      assert_valid_state();
    }

    void Screen::Impl::on_main_loop_iteration(const Clock::IterationEvent& ev)
    {
      D.ratchet();
      fps_sampler.add_sample(ev.delta);

      inst->visit(working_stack);

      Application::instance()->display()->swap_buffers();
      return;
    }

    Actor* Screen::Impl::actor_at_pos(Actor* base,
                                      Point pt,
                                      bool (*pred)(const Actor*))
    {
      Actor* most_recent = nullptr;
      if (base->visible() &&
          base->screen_aabb().includes(pt)
          && base->screen_polygon().includes(pt)
          && (pred == nullptr || pred(base))) {
        most_recent = base;
        /* reverse catches the top in "painters order", so we can break
         * after finding the first overlap */
        for (auto& it: reversed(base->children())) {
          Actor* better_child = actor_at_pos(it, pt, pred);
          if (better_child) {
            most_recent = better_child;
            break;
          }
        }
      }
      return most_recent;
    }

    bool Screen::Impl::is_reactive_predicate(const Actor* a)
    {
      return a->reactive();
    }

    Actor* Screen::actor_at_pos(Point pt, bool(*pred)(const Actor*))
    {
      if (Actor* ret = impl->actor_at_pos(this, pt, pred))
        return ret;
      return this;
    }

    void Screen::set_projection_matrix(const Matrix4& m)
    {
      impl->projection = m;
    }

    const Matrix4& Screen::projection_matrix() const
    {
      return impl->projection;
    }

    void Screen::set_blending(bool b)
    {
      if (b != impl->blending_enabled) {
        (b ? glEnable : glDisable)(GL_BLEND);
        impl->blending_enabled = b;
      }
    }

    bool Screen::blending() const
    {
      return impl->blending_enabled;
    }

    Float Screen::fps() const
    {
      return impl->fps_sampler.fps();
    }

  }
}
