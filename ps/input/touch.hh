#ifndef PS_INPUT_TOUCH_HH
#define PS_INPUT_TOUCH_HH

#include <ps/core/event.hh>
#include <ps/geom/point.hh>
#include <ps/geom/size.hh>
#include <ps/input/input.hh>
#include <vector>

/* This is the touch support.  TouchScreen spawns Touch::StartEvent with a new
 * Touch, which can then be connected to to follow its motion events.
 *
 * The actual Touch objects are recycled.  After EndEvent or CancelEvent, they
 * disconnect all listeners and add themselves back to the pool.
 */

namespace Ps {
  
  class TouchScreen;

  class Touch: public EventSource
  {
  public:
    ps_event(TouchEvent, InputEvent);

    /* This is actually emitted by TouchScreen, as before there'd be nothing 
     * to connect to. */
    ps_event(StartEvent, TouchEvent,
             Touch*, touch,
             Point, pos);

    ps_event(MotionEvent, TouchEvent,
             Touch*,      touch,
             Point,       pos);

    /* If you "cancel" EndEvent, this touch will be set as the "suspended touch" 
     * This means the next touch that begins will act as if it were a 
     * continuation of this touch.  The touch will leave all sinks connected, 
     * and merely generate MotionEvent when the next touch begins.
     *
     * This is useful for tracking drags that go off the screen, in conjunction 
     * with on_bounds.
     */
    ps_event(EndEvent, TouchEvent,
             Touch*, touch,
             Point,  pos,
             bool,   interrupted);
    
  public:
    Touch(TouchScreen* touch_screen);
    virtual ~Touch();

    /* when this touch started, it was the "index"nth touch active at the 
     *  time */
    size_t       index() const;

    /* This should always return true while the Touch is connected to anything */
    bool         down() const;

    /* The screen coordinates */
    Point        pos() const;

    TouchScreen* touch_screen() const;
    
    bool         on_edge() const;

  protected:
   friend class TouchScreen;

    void  set_pos(Point pos);
    void* identity() const;
    void  clear();
    void  reset(void* identity, size_t index, Point p);

  private:
    struct Impl;
    Impl*  impl;
  };

  
  class TouchScreen: public EventSource
  {
  public:
    typedef std::vector<Touch*> TouchList;
    enum {
      MAX_TOUCHES = 6
    };

  public:
                 TouchScreen();
                ~TouchScreen();
    static
    TouchScreen* instance();

  public:
    const TouchList&  touches() const;
    bool              touch_down(size_t index) const;
    size_t            touch_down() const;

    const Size&       size() const;
    void              set_size(const Size& size);

  public:
    void  post_touch_start(void* identity, Point p);
    void  post_touch_end(void* identity, Point p);
    void  post_touch_cancel(void* identity, Point p);
    void  post_touch_motion(void* identity, Point p);
    
  private:
    struct Impl;
    Impl* impl;
  };

}

#endif
