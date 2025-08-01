#include "clock.hh"

#include <ps/core/deferred-call.hh>
#include <ps/sg/screen.hh>

#include <ps/core/application.hh>
#include <ps/backend/display/display.hh>
#include <deque>

namespace Ps {

  struct Clock::Impl: public EventSink
  {
    Impl(Clock* inst,Float timestep);
    void smooth_tick(Float time, Float delta);

    Clock*  inst           =  nullptr;
    Float   logic_hz       =  0.0f;
    Float   debt           =  0.0f;
    Float   last_iteration = -1.0f;
  };


  Clock::Impl::Impl(Clock* inst, Float timestep)
    : inst(inst),  logic_hz(timestep)
  {
    ;
  }

  void Clock::Impl::smooth_tick(Float time, Float delta)
  {
    /* we try to keep a constant timestep, but if we get too far behind,
     * we just unload all our debt and bust out a large delta. */
    debt += delta;

    if (debt > logic_hz * 8.0f) {
      D.warn("Clock: unloading debt: ", debt);
      inst->emit(TickEvent(time, debt));
      debt = 0;
      return;
    }

    while (debt >= logic_hz) {
      inst->emit(TickEvent(time, logic_hz));
      debt -= logic_hz;
    }
  }

/******************************************************************************/

  Clock::Clock(Float timestep)
    : impl(new Impl(this, timestep))
  {
    ;
  }

  Clock::~Clock()
  {
    delete impl;
  }

  Clock* Clock::instance()
  {
    static Clock* r = new Clock;
    return r;
  }

  void Clock::set_timestep(Float f)
  {
    impl->logic_hz = f;
  }

  Float Clock::timestep() const
  {
    return impl->logic_hz;
  }

  Float Clock::frame_time() const
  {
    return impl->last_iteration;
  }

  bool Clock::post_iteration(Float time)
  {
    if (impl->last_iteration < 0) {
      impl->last_iteration = time;
      return true;
    }
    
    float delta = time - impl->last_iteration;
    emit(IterationEvent(time, delta));
    impl->smooth_tick(time, delta);
    impl->last_iteration = time;
    
    return true;
  }

}
