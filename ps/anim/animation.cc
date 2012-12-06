#include "animation.hh"
#include <ps/core/defer-delete.hh>

namespace Ps {

  Animation::Animation(Action* action, bool is_paused)
    : action(action),
      is_paused(is_paused),
      started_at(Clock::instance()->time()),
      last_time(started_at)
  {
    Clock::instance()->connect(this, &Animation::on_tick);

    if (IndeterminteTimeAction* a = dynamic_cast<IndeterminteTimeAction*>(action)) {
      a->connect(this, &Animation::on_complete);
    }
  }

  Animation::~Animation()
  {
    delete action;
  }

  Animation* Animation::clone() const
  {
    Animation* r = new Animation(action->clone(), is_paused);
    r->started_at    = started_at;
    r->last_time     = last_time;
    r->pause_deficit = pause_deficit;
    return r;
  }

  void Animation::on_tick(const Ps::Clock::TickEvent& ev)
  {
    if (is_paused) {
      pause_deficit += ev.delta;
      last_time += ev.delta;
      return;
    }

    Float t = last_time - started_at - pause_deficit;

    if (t >= action->duration()) {
      action->set(action->duration());
      delete this;
    } else {
      action->set(t);
      last_time += ev.delta;
    }
  }

  void Animation::on_complete(const Ps::IndeterminteTimeAction::CompleteEvent& ev)
  {
    ev.stop();
    defer_delete(this, "Animation::on_complete deleting IndeterminiteTimeAction");
  }

  bool Animation::paused() const
  {
    return is_paused;
  }

  void Animation::set_paused(bool b)
  {
    is_paused = b;
  }

  Float Animation::duration() const
  {
    return action->duration();
  }

}