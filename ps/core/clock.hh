#ifndef PS_CORE_CLOCK_HH
#define PS_CORE_CLOCK_HH

#include <ps/core/event.hh>

/* To make Clock::time() inline */

#include <ps/core/application.hh>
#include <ps/backend/display/display.hh>

namespace Ps {

  class DeferredCall;

  class Clock: public EventSource
  {
  public:
    ps_event(ClockEvent);
    
    /* IterationEvent is raw.  Clock emits it every iteration with no 
     * smoothing or delta fixes. */
    ps_event(IterationEvent, ClockEvent,
             Float, time,
             Float, delta);

    /* TickEvent is what you want. */
    ps_event(TickEvent, ClockEvent,
             Float, time,
             Float, delta);

  public:
    explicit          Clock(Float timestep = 1.0 / 30.0);
    virtual           ~Clock();

    static Clock*     instance();

    void              set_timestep(Float timestep);
    Float             timestep() const;

    Float             time() const;
    Float             frame_time() const;

  public:
    bool              post_iteration(Float time);

  private:
    Clock(const Clock&) = delete;
    Clock& operator=(const Clock&) = delete;

  private:
    struct Impl;
    Impl*  impl;
  };

  inline Float Clock::time() const
  {
    return Application::instance()->display()->time();
  }

}

#endif
