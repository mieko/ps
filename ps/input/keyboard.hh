#ifndef PS_INPUT_KEYBOARD_HH
#define PS_INPUT_KEYBOARD_HH


/* The keyboard is fed events from another source (typically the backend),
 * and Keyboard emits KeyPress/KeyRelease events. */

#include <climits>
#include <cstdint>

#include <ps/input/input.hh>

namespace Ps {

  class Keyboard: public ::Ps::EventSource
  {
  public:
    typedef uint32_t KeyCode;

  public:
    ps_event(KeyboardEvent, InputEvent,
             KeyCode, modifiers,
             KeyCode, key);

    ps_event_pass2(KeyPressEvent, KeyboardEvent,
                   KeyCode, modifiers,
                   KeyCode, key);

    ps_event_pass2(KeyReleaseEvent, KeyboardEvent,
                   KeyCode, modifiers,
                   KeyCode, key);
  
  public:
               Keyboard();
              ~Keyboard();
    static
    Keyboard*  instance();

    /* You can & the result of this with the modifier you are testing */
    KeyCode    modifiers() const;
    bool       is_modifier(KeyCode c) const;

    /* This tests for a SINGLE key.  Don't combine modifiers. */
    bool       is_key_down(KeyCode c) const;

    /* The backend interface.  Or post your own events for hilarity/testing! */
    void       post_key_release(KeyCode c);
    void       post_key_press(KeyCode c);
    
  public:
    /* The first 8 bits of a KeyCode serve as the key, the other 24 are
     * modifiers.  These codes here also serve as a unique KeyCode when
     * they are the key pressed.
     */
    enum  {
      LCTRL         = 1 << 10,
      RCTRL         = 1 << 11,
      CTRL          = LCTRL | RCTRL,

      LSHIFT        = 1 << 12,
      RSHIFT        = 1 << 13,
      SHIFT         = LSHIFT | RSHIFT,

      LCOMMAND      = 1 << 14,
      RCOMMAND      = 1 << 15,
      COMMAND       = LCOMMAND | RCOMMAND,

      LALT          = 1 << 16,
      RALT          = 1 << 17,
      ALT           = LALT | RALT,

      ALL_MODIFIERS = SHIFT | CTRL | ALT | COMMAND,

      /* Not technically modifiers.  Drivers should produce them specially
       nonetheless */
      SPACE         = ' ',
      RETURN        = '\n',
      TAB           = '\t',

      ESC           = 1 << 9,
      ENTER,
      LEFT,
      RIGHT,
      UP,
      DOWN,
      DELETE,
      BACKSPACE
    };

  private:
    struct Impl;
    Impl*  impl;
  };

}
#endif
