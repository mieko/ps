#ifndef PS_INPUT_MOUSE_HH
#define PS_INPUT_MOUSE_HH

#include <cstdint>
#include <ps/geom/point.hh>
#include <ps/sg/actor.hh>
#include <ps/input/input.hh>

namespace Ps {
  
  class Mouse: public EventSource
  {
  public:
    typedef uint32_t Button;
    
    enum ButtonMask {
      BUTTON_NONE   = 0,
      BUTTON_MASK_1 = 1 << 0,
      BUTTON_MASK_2 = 1 << 1,
      BUTTON_MASK_3 = 1 << 2,
      BUTTON_MASK_4 = 1 << 3,
      BUTTON_MASK_5 = 1 << 4,
      BUTTON_MASK_6 = 1 << 5,
      BUTTON_MASK_7 = 1 << 6,
      BUTTON_MASK_8 = 1 << 7,
    };

    ps_event(MouseEvent, InputEvent,
             Point,  pos,
             Button, button);

    ps_event_pass2(PressEvent, MouseEvent,
                   Point, pos,
                   Button, button);

    ps_event_pass2(ReleaseEvent, MouseEvent,
                   Point, pos,
                   Button, button);

    ps_event_pass2(MotionEvent, MouseEvent,
                   Point, pos,
                   Button, button);
    
    ps_event_pass2(ScrollEvent, MouseEvent,
                   Point, pos,
                   Button, button,
                   Float, delta);

    ps_event_pass2(ScrollHorizontalEvent, MouseEvent,
                   Point, pos,
                   Button, button,
                   Float, delta);
  public:
                  Mouse();
    virtual       ~Mouse();
    static Mouse* instance();

  public:
    Point      position() const;

    /* Convert a button e.g., 1 to a mask, e.g. BUTTON_MASK_1 */
    ButtonMask button_to_mask(Button b) const;

    /* Return the button mask of all buttons that are down */
    ButtonMask buttons_down() const;

    /* test if a single button is down */
    bool       button_down(Button b) const;

  public:
    /* The backend interface */
    void post_press(Button button);
    void post_release(Button button);
    void post_motion(Float x, Float y);
    void post_scroll(Float delta);
    void post_scroll_horizontal(Float delta);

  private:
    struct Impl;
    Impl* impl;
  };
}

#endif
