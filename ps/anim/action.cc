#include "action.hh"

namespace Ps {
  void SequenceAction::set_with_activate(Ps::FiniteTimeAction* ac, Float t)
  {
    ac->set(t);
  }

  void SequenceAction::set(Float time)
  {
    if (actions.empty()) {
      return;
    }

    if (time >= last_time) {
      /* running forward */
      do {
        /* This is where we were at */
        std::pair<Float, FiniteTimeAction*>& current_action = actions[current];
        FiniteTimeAction* ac = current_action.second;
        Float begin = current_action.first;
        Float end = begin + ac->duration();

        if (time >= end) {
          set_with_activate(ac, ac->duration());

          ++current;
          if (current == actions.size()) {
            break;
          }

        } else {
          set_with_activate(ac, time - begin);
          break;
        }
      } while (true);
      
    } else {
      /* running backward */
      do {
        std::pair<Float, FiniteTimeAction*>& current_action = actions[current];
        FiniteTimeAction* ac = current_action.second;
        Float begin = current_action.first;

        if (time < begin) {
          set_with_activate(ac, 0.0f);

          if (current == 0) {
            break;
          } else {
            current--;
          }
        } else {
          set_with_activate(ac, time - begin);
          break;
        }

      } while (true);
    }

    last_time = time;
  }

}