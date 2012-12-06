#ifndef PS_INPUT_DRAG_HH
#define PS_INPUT_DRAG_HH

#include "input.hh"
#include "mouse.hh"
#include "touch.hh"

namespace Ps {

  /* You create a DragEvent based on a mouse press or a touch start.  
   * The gesture tracks the touch/mouse.  Once the "threshold" is passed 
   * (distance from start position), StartEvent is emitted. The Drag is 
   * considered active at this point.
   *
   * MotionEvents will be generated as needed, followed by EndEvent.
   *
   * If the threshold is never exceeded, no further drag events will be emitted.
   * Because of this, you cannot rely on EndEvent occurring unless StartEvent
   * has been emitted.
   *
   * DragGesture manages its own lifetime.  You can connect to DestroyEvent to 
   * determine if the possible drag never occurred.
   */

  class DragGesture: public ::Ps::EventSource
  {
  public:
    ps_event(DragEvent, ::Ps::InputEvent,
             Point, pos);
    
    ps_event_pass1(StartEvent,  DragEvent,
                   Point, pos);

    ps_event_pass1(EndEvent, DragEvent,
                   Point,    pos,
                   bool,     interrupted);

    ps_event_pass1(MotionEvent, DragEvent,
                   Point, pos);

  public:

  public:
    DragGesture(const Ps::Touch::StartEvent& touch_event,
                Vec2 threshold = Vec2::zero());

    DragGesture(const Ps::Mouse::PressEvent& press_event,
                Vec2 threshold = Vec2::zero());
    
    ~DragGesture();

    void  set_threshold(Vec2 p);
    Vec2  threshold() const;

    Point start_position() const;


    /* smart_edge_drag uses the suspended-touch feature of Touch to allow
     * the user to drag "off" the touch screen, but continue the Touch event
     * when its dragged back on. */
    void  set_smart_edge_drag(bool b);
    bool      smart_edge_drag() const;

  private:
    DragGesture(const DragGesture&);
    DragGesture& operator=(const DragGesture&);

  private:
    struct Impl;
    Impl*  impl;
  };

}

#endif
