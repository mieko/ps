#ifndef PS_SG_UI_SCROLL_VIEW_HH
#define PS_SG_UI_SCROLL_VIEW_HH

#include <ps/sg/actor.hh>
#include <ps/geom/point.hh>

namespace Ps {
  namespace Sg {

    class ScrollView: public Actor
    {
    public:
      ps_sg_actor(ScrollView, Actor, "Ps::Sg::ScrollView");

    public:
      ps_event(ScrollViewEvent, ActorEvent);

    public:
      enum ScrollDirection {
        ScrollDirectionVertical   = 1 << 0,
        ScrollDirectionHorizontal = 1 << 1,
        ScrollDirectionBoth       = ScrollDirectionVertical | ScrollDirectionHorizontal
      };

    public:
      ScrollView(Actor* parent, const Rect& rect,
                 const Size& content_size = Size::zero());
      ~ScrollView();

    public:
      /* The direction of the control: Either horizontal, vertical, or both. */
      ScrollDirection direction() const;
      void            set_direction(ScrollDirection direction);

      /* rubberband controls how hard the view resists drags past bounds */
      Vec2            rubberband() const;
      void            set_rubberband(Vec2 v);

      /* overdrag is how far the content can be drug past its bounds */
      Vec2            overdrag() const;
      void            set_overdrag(Vec2 v);

      /* How fast to deaccalerate the scroll after flicking, in pixels, per 60 
       fps.  Default is 0.95*/
      Float           accel_rate() const;
      void            set_accel_rate(Float d);

      /* Maximum velocity in pixels/s */
      Float           max_velocity() const;
      void            set_max_velocity(Float f);

      /* elastic_duration is the constant time the content is scrolled back
       * into bounds when animating back to bounds. */
      Float           elastic_duration() const;
      void            set_elastic_duration(Float f);

      Ps::Sg::Actor*  content_actor() const;

      Size            content_size() const;
      void            set_content_size(Size sz);

    private:
      struct Impl;
      Impl*  impl;

    };


  }
}

#endif
