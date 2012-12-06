#ifndef PS_SG_SCREEN_HH
#define PS_SG_SCREEN_HH

#include "actor.hh"
#include "colorable.hh"
#include "../geom/color.hh"

namespace Ps {
  class MainLoop;
  namespace Backend {
    class Backend;
  }
}

namespace Ps {
  namespace Sg {

    class Screen: public Actor,
                  public Colorable
    {
    public:
      ps_sg_actor(Screen, Actor, "Ps::Sg::Screen");

      Screen();
      virtual ~Screen();

      static Screen*         instance();

      virtual void           set_parent(Actor* parent) override;
      virtual void           set_geometry(const Rect& r) override;

      virtual Screen*        screen() const override;
      virtual void           set_screen(Screen* screen) override;

      virtual void           apply_local_transform(Matrix4& m) const override;
      virtual void           visit(Matrix4Stack& mat4) override;
      virtual void           paint() override;

      virtual void           set_caption(const std::string& caption);

      virtual void           notify_add(const Actor* actor);
      virtual void           notify_remove(const Actor* actor);

      virtual void           set_valid_state();
      virtual void           assert_valid_state() const;

      virtual void           set_color(const Color& c) override;
      virtual Color          color() const override;

      virtual bool           is_mouse_down(int b) const;
      virtual bool           is_mouse_down() const;

      virtual void           set_keyboard_focus_actor(Actor* target);
      virtual Actor*         keyboard_focus_actor() const;

      virtual Actor*         actor_at_pos(Point p,
                                          bool (*pred)(const Actor*) = 0);

      virtual void           set_projection_matrix(const Matrix4& m);
      virtual const Matrix4& projection_matrix() const;

      virtual void           set_blending(bool b);
      virtual bool           blending() const;

      virtual Float          fps() const;
    private:
      struct Impl;
      Impl*  impl;
    };

  }
}

#endif
