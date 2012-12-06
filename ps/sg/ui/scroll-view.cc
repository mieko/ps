#include "scroll-view.hh"

#include <ps/core/disappearing-ptr.hh>
#include <ps/sg/screen.hh>

#include <ps/input/touch.hh>
#include <ps/input/drag-gesture.hh>

#include <ps/anim/anim.hh>
#include <ps/anim/curve.hh>

#include <algorithm>


namespace Ps {
  namespace Sg {

    struct ScrollView::Impl: public Ps::EventSink
    {
      Impl(ScrollView* inst)
        : inst(inst)
      {
        ;
      }

      void connect_world_events();

      void on_touch_start(const Touch::StartEvent&);
      void on_mouse_press(const Mouse::PressEvent&);

      void initialize_drag(DragGesture*);
      void on_drag_start(const DragGesture::StartEvent&);
      void on_drag_motion(const DragGesture::MotionEvent&);
      void on_drag_end(const DragGesture::EndEvent&);

      Point min_point() const;
      Point clamp_to_overdrag(Point min_point, Point p) const;
      Vec2  clamp_velocity(Vec2 vel) const;
      Point resist(Point p) const;

      Action* calculate_scroll_action(Vec2 velocity, Point mp);
      Action* calculate_btb_action(Point pos, Point mp);

      
    public:
      ScrollView*                inst             = 0;
      Actor*                     world            = 0;

      Vec2                       rubber           = Vec2(0.5, 0.5);
      Vec2                       overdrag         = Vec2::inf();

      Float                      accel            = 0.95;
      Float                      ref_fps          = 60.0;

      Float                      max_velocity     = 1000.0;

      Vec2                       axis_lock        = Vec2::one();
      ScrollDirection            dir              = ScrollDirectionBoth;

      Float                      elastic_duration = 0.20;

    public:
      DisappearingPtr<Animation> back_to_bounds;
      DisappearingPtr<Animation> pan;
      
      Point                      world_start_drag_pos;
      Point                      last_pos;
      Float                      last_time = 0.0;
      Vec2                       velocity = Vec2::zero();
    };

    void ScrollView::Impl::connect_world_events()
    {
      assert(world != 0);
      world->connect(this, &Impl::on_touch_start);
      world->connect(this, &Impl::on_mouse_press);
    }

    void ScrollView::Impl::on_mouse_press(const Mouse::PressEvent& ev)
    {
      initialize_drag(new DragGesture(ev));
    }

    void ScrollView::Impl::on_touch_start(const Touch::StartEvent& ev)
    {
      initialize_drag(new DragGesture(ev));
    }

    void ScrollView::Impl::initialize_drag(Ps::DragGesture* drag)
    {
      drag->set_threshold(Vec2::zero());
      drag->set_smart_edge_drag(false);
      drag->connect(this, &Impl::on_drag_start);
      drag->connect(this, &Impl::on_drag_motion);
      drag->connect(this, &Impl::on_drag_end);
    }

    Point ScrollView::Impl::resist(Point proposed) const
    {
      /* p is where the top-left corner would be if there were no resistance. 
       * We return an adjusted p' that applies the rubber resistance as it drug
       * out of bounds.
       */
      Point mp = min_point();

      Point p(proposed);
      if (p.x > 0) {
        p.x = p.x * rubber.x;
      } else if (p.x < mp.x) {
        p.x = mp.x - ((mp.x - p.x) * rubber.x);
      }

      if (p.y > 0) {
        p.y = p.y * rubber.y;
      } else if (p.y < mp.y) {
        p.y = mp.y - ((mp.y - p.y) * rubber.y);
      }
      p = axis_lock * clamp_to_overdrag(mp, p);

      return p;
    }


    Ps::Point ScrollView::Impl::clamp_to_overdrag(Ps::Point min_point,
                                                  Ps::Point p) const
    {
      Point q(std::min(p.x, overdrag.x),
              std::min(p.y, overdrag.y));
      return Point(std::max(q.x, min_point.x - overdrag.x),
                   std::max(q.y, min_point.y - overdrag.y));
    }

    Ps::Vec2 ScrollView::Impl::clamp_velocity(Ps::Vec2 v) const
    {
      return Ps::Vec2(v.x >= 0 ? std::min(v.x, max_velocity)
                               : std::max(v.x, -max_velocity),
                      v.y >= 0 ? std::min(v.y, max_velocity)
                               : std::max(v.y, -max_velocity));
    }

    void ScrollView::Impl::on_drag_start(const DragGesture::StartEvent& ev)
    {
      delete back_to_bounds;
      delete pan;

      world_start_drag_pos = world->position();
    }

    void ScrollView::Impl::on_drag_motion(const DragGesture::MotionEvent& ev)
    {
      Point initial = ((DragGesture*)ev.sender())->start_position();
      Point now     = ev.pos;
      Vec2  delta   = now - initial;
      Point dest    = world_start_drag_pos + delta;

      world->set_position(resist(dest));

      Float t = Clock::instance()->time();
      Float dt = t - last_time;

      assert(dt != 0.0);

      this->velocity  = (ev.pos - last_pos) / dt;
      this->last_pos  = ev.pos;
      this->last_time = t;
    }

    /* Returns an action that'll put the world back inside the bounds */
    Action* ScrollView::Impl::calculate_btb_action(Point pos, Point mp)
    {
      using namespace Ps::Anim;
      Point dest = Point(pos.x > 0 ? 0 : pos.x,
                         pos.y > 0 ? 0 : pos.y);
      dest = Point(dest.x < mp.x ? mp.x : dest.x,
                   dest.y < mp.y ? mp.y : dest.y);
      if (dest != pos) {
        return over(elastic_duration, move_to(world, dest));
      }

      return 0;
    }

    /* Returns an action that'll apply deccel to world, possibly also */
    Action* ScrollView::Impl::calculate_scroll_action(Vec2 velocity, Point mp)
    {
      using namespace Ps::Anim;
      Point pos = world->position();

      Float vv = std::max(std::fabs(velocity.x),
                          std::fabs(velocity.y));
      Float min_velocity = 100.0;
      Float tau = 1.0 / (60.0 * -logf(accel));
      Float duration = - tau * logf(min_velocity / fabs(vv));
      Vec2 target((velocity.x) * tau * (1 - std::exp((Float) -duration / tau)),
                  (velocity.y) * tau * (1 - std::exp((Float) -duration / tau)));

      if (fabs(vv) > min_velocity && duration > PS_PIXEL_EPSILON) {
        Point dest = Rect(mp, Point::zero()).clamp_point(pos + target);

        Action* btb = dest == pos ? 0 : calculate_btb_action(dest, mp);
        Action* scroll = over(duration, curve(ExpoEaseOut(),
                                              move_to(world, dest)));
        return btb ? concurrent(btb, scroll) : scroll;
      }
      
      return 0;
    }

    void ScrollView::Impl::on_drag_end(const DragGesture::EndEvent& ev)
    {
      using namespace Ps::Anim;

      delete pan;
      delete back_to_bounds;

      Point mp = min_point();

      if (Clock::instance()->time() - last_time < 0.20) {
        pan = animate(calculate_scroll_action(velocity, mp));
        if (pan) {
          return;
        }
      }

      back_to_bounds = animate(calculate_btb_action(world->position(), mp));
    }

    Point ScrollView::Impl::min_point() const
    {
      Size ws(world->size());
      Size vs(inst->size());
      return Point(vs.w - ws.w, vs.h - ws.h);
    }

    ScrollView::ScrollView(Actor* parent, const Rect& rect, const Size& content_size)
     : Actor(parent, rect), impl(new Impl(this))
    {
      Actor* q = new Actor(this);

      impl->world = q;
      set_content_size(content_size == Size::zero() ? Size(rect) : content_size);
      impl->world->set_position(Point::zero());

      impl->connect_world_events();

      set_clip(true);
    }
    
    ScrollView::~ScrollView()
    {
      delete impl;
    }


    Vec2 ScrollView::rubberband() const
    {
      return impl->rubber;
    }

    void ScrollView::set_rubberband(Vec2 v)
    {
      assert(v.is_normalized());
      impl->rubber = v;
    }

    Vec2 ScrollView::overdrag() const
    {
      return impl->overdrag;
    }

    void ScrollView::set_overdrag(Vec2 v)
    {
      assert(v >= Vec2::zero());
      impl->overdrag = v;
    }

    Float ScrollView::accel_rate() const
    {
      return impl->accel;
    }

    void ScrollView::set_accel_rate(Float d)
    {
      assert(d >= 0.0 && d <= 1.0);
      impl->accel = d;
    }

    Float ScrollView::max_velocity() const
    {
      return impl->max_velocity;
    }

    void ScrollView::set_max_velocity(Float f)
    {
      assert(f >= 0.0);
      impl->max_velocity = f;
    }


    ScrollView::ScrollDirection ScrollView::direction() const
    {
      return impl->dir;
    }

    void ScrollView::set_direction(ScrollView::ScrollDirection dir)
    {
      impl->dir = dir;
      impl->axis_lock = Vec2(dir & ScrollDirectionHorizontal ? 1.0 : 0.0,
                             dir & ScrollDirectionVertical ? 1.0 : 0.0);
    }


    Size ScrollView::content_size() const
    {
      return impl->world->size();
    }

    void ScrollView::set_content_size(Ps::Size sz)
    {
      impl->world->set_size(std::max(size(), sz));
    }


    Float ScrollView::elastic_duration() const
    {
      return impl->elastic_duration;
    }

    void ScrollView::set_elastic_duration(Float f)
    {
      assert(f >= 0.0);
      impl->elastic_duration = f;
    }

    Actor* ScrollView::content_actor() const
    {
      return impl->world;
    }

  }
}