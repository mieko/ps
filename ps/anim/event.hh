#ifndef PS_ANIM_EVENT_HH
#define PS_ANIM_EVENT_HH

namespace Ps {
  namespace Anim {

    class AnimationEvent: public ::Ps::Event
    {
    public:
      ps_event_methods(AnimationEvent, ::Ps::Event);
    };


    class StateChangedEvent: public AnimationEvent
    {
    public:
      ps_event_methods(StateChangedEvent, ::Ps::Event);

      StateChangedEvent(Animation::State previous,
                        Animation::State current)
       : previous(previous), current(current) {}

    public:
      Animation::State previous, current;
    };


    class LoopEvent: public AnimationEvent
    {
    public:
      ps_event_methods(LoopEvent, ::Ps::Event);

      LoopEvent(size_t loop_count)
       : loop_count(loop_count) {}

    public:
      size_t loop_count;
    };


    class DirectionChangedEvent: public AnimationEvent
    {
    public:
      ps_event_methods(DirectionChangedEvent, ::Ps::Event);

      DirectionChangedEvent(Animation::Direction direction)
       : direction(direction) {}

    public:
      Animation::Direction direction;
    };
  }
}

#endif
