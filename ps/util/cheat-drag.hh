#ifndef CUP_CHEAT_DRAG_HH
#define CUP_CHEAT_DRAG_HH

namespace Ps {
  class DragGesture;

  namespace Physics {
    class Rigid;
    class Space;
  }

  namespace Sg {
    class Actor;
  }
}

class CheatDrag: public Ps::EventSink
{
public:
  CheatDrag(Ps::DragGesture* gesture,
            Ps::Sg::Actor* parent,
            Ps::Physics::Space* space,
            Ps::Physics::Rigid* rigid,
            Ps::Sg::Actor* actor = 0);
  
  virtual ~CheatDrag();

private:
  CheatDrag(const CheatDrag&) = delete;
  CheatDrag& operator=(const CheatDrag&) = delete;

private:
  struct Impl;
  Impl*  impl;
};

#endif
