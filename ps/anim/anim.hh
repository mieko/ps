#ifndef PS_ANIM_ANIM_HH
#define PS_ANIM_ANIM_HH

#include "updater.hh"
#include "action.hh"
#include "animation.hh"

#include <ps/sg/actor.hh>
#include <ps/sg/colorable.hh>

#include <ps/geom/color.hh>
#include <ps/geom/rect.hh>

namespace Ps {
  namespace Anim {

    using namespace Curve;

    /* All angles in Ps are specified in radians.  These helpers are convert to 
     * radians. */
    inline Float degrees(Float deg)
    {
      return deg * (M_PI / 180.0);
    }

    inline Float revolutions(Float rev)
    {
      return rev * (M_PI * 2.0);
    }

    inline Updater* move_to(Ps::Sg::Actor* actor, Point v)
    {
      return ps_property_updater(actor, position, v);
    }

    inline Updater* move_center_to(Ps::Sg::Actor* actor, Point v)
    {
      return ps_property_updater(actor, center, v);
    }

    inline Updater* fade_to(Ps::Sg::Actor* actor, Float v)
    {
      return ps_property_updater(actor, opacity, v);
    }

    inline Updater* scale_to(Ps::Sg::Actor* actor, Vec2 v)
    {
      return ps_property_updater(actor, scale, v);
    }

    inline Updater* scale_to(Ps::Sg::Actor* actor, Float v)
    {
      return ps_property_updater(actor, scale, Vec2::both(v));
    }

    inline Updater* resize_to(Ps::Sg::Actor* actor, const Size& v)
    {
      return ps_property_updater(actor, size, v);
    }

    inline Updater* color_to(Ps::Sg::Colorable* actor, const Color& v)
    {
      return ps_property_updater(actor, color, v);
    }

    inline Updater* rotate(Ps::Sg::Actor* actor, Float radians)
    {
      return ps_property_updater(actor, rotation, radians);
    }

    inline Updater* curve(const Ps::Curve::Curve& curve, Updater* existing)
    {
      return new CurveUpdater(curve, existing);
    }

    inline Updater* reverse(Updater* updater)
    {
      return new ReverseUpdater(updater);
    }

    /* The first argument here is for overloading to work. */
    template<typename... Rest>
    inline Updater* concurrent(Updater* first, Rest... args)
    {
      Updater* a[] = {first, args...};
      ConcurrentUpdater* r = new ConcurrentUpdater;

      for (auto& v: a) {
        r->add(v);
      }

      return r;
    }

    template<typename... Rest>
    inline ConcurrentAction* concurrent(Action* first, Rest... args)
    {
      Action* a[] = {first, args...};
      ConcurrentAction* r = new ConcurrentAction;

      for (auto& v: a) {
        r->add(v);
      }

      return r;
    }

    /* The basic way to turn an updater into an action is to give it a time. */
    inline UpdateAction* over(Float duration, Updater* updater)
    {
      return new UpdateAction(duration, updater);
    }

    
    template<typename ...Rest>
    inline SequenceAction* seq(Rest... args)
    {
      return new SequenceAction(args...);
    }


    inline DelayAction* delay(Float duration)
    {
      return new DelayAction(duration);
    }


    inline EmitAction* emit_action()
    {
      return new EmitAction();
    }

    
    template<typename ...Rest>
    inline EmitAction* emit_action(Rest... args)
    {
      return new EmitAction(args...);
    }


    inline ReverseAction* reverse(FiniteTimeAction* action)
    {
      return new ReverseAction(action);
    }

    
    inline RepeatNAction* repeat(Float times, FiniteTimeAction* action)
    {
      return new RepeatNAction(times, action);
    }

    inline RepeatForeverAction* repeat_forever(FiniteTimeAction* action)
    {
      return new RepeatForeverAction(action);
    }

    /* And to finally turn an action into an animation (with state), 
     * animate it. */
    inline Animation* animate(Action* action, bool paused = false)
    {
      if (action) {
        return new Animation(action, paused);
      }
      return nullptr;
    }


  }
}


#endif
