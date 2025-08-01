#ifndef PS_ANIM_ANIMATION_HH
#define PS_ANIM_ANIMATION_HH

#include <ps/core/clock.hh>
#include "action.hh"

namespace Ps {

  class Action;
  class Clock;
  class Clock::TickEvent;

  class Animation: public Ps::EventSource,
                   public Ps::EventSink
  {
  public:
    ps_event(AnimationEvent);
    ps_event(CompleteEvent, AnimationEvent);

  public:
    Animation(Action* action, bool paused = false);
    ~Animation();
    
    Animation* clone() const;

    bool  paused() const;
    void  set_paused(bool b);
    Float duration() const;

  private:
    Animation(const Animation&);
    Animation& operator=(const Animation&);

  private:
    void on_tick(const Ps::Clock::TickEvent&);
    void on_complete(const Ps::IndeterminteTimeAction::CompleteEvent&);

  private:
    Action*  action        = nullptr;
    Float    started_at    = 0.0f;
    Float    last_time     = 0.0f;
    Float    pause_deficit = 0.0f;
    bool     is_paused     = false;

    bool     saw_death     = false;
  };

}

#endif