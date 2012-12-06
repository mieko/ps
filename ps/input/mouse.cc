#include "mouse.hh"

namespace Ps {
  struct Mouse::Impl
  {
    Impl(Mouse* inst)
      : inst(inst) {}

    static bool single_button(ButtonMask m);

    Mouse*     inst         = nullptr;
    ButtonMask buttons_down = BUTTON_NONE;
    Point      position     = Point::zero();
  };


  bool Mouse::Impl::single_button(ButtonMask m)
  {
    return (m & (m - 1)) == 0;
  }

  Mouse::Mouse()
    : impl(new Impl(this))
  {
    ;
  }

  Mouse::~Mouse()
  {
    delete impl;
  }

  Mouse* Mouse::instance()
  {
    static Mouse* r = new Mouse;
    return r;
  }

  Point Mouse::position() const
  {
    return impl->position;
  }

  Mouse::ButtonMask Mouse::button_to_mask(Button b) const
  {
    assert(b <= 8);
    return (ButtonMask)(1 << b);
  }

  Mouse::ButtonMask Mouse::buttons_down() const
  {
    return impl->buttons_down;
  }

  bool Mouse::button_down(Button b) const
  {
    return impl->buttons_down & button_to_mask(b);
  }


  void Mouse::post_press(Button b)
  {
    if (impl->buttons_down & button_to_mask(b)) {
      D.warn("Mouse::post_press: got press on button already down");
    }
    impl->buttons_down = (ButtonMask)(impl->buttons_down | button_to_mask(b));

    emit(PressEvent(impl->position, b));
  }

  void Mouse::post_release(Button b)
  {
    if (! (impl->buttons_down & button_to_mask(b))) {
      D.warn("Mouse::post_release: got release on button we hadn't marked down");
    }
    
    impl->buttons_down = (ButtonMask)(impl->buttons_down & ~button_to_mask(b));
    emit(ReleaseEvent(impl->position, b));
  }

  void Mouse::post_motion(Float x, Float y)
  {
    impl->position = Point(x, y);
    emit(MotionEvent(impl->position, 0));
  }

  void Mouse::post_scroll(Float delta)
  {
    assert(delta != 0);
    if (delta != 0) {
      emit(ScrollEvent(impl->position, 0, delta));
    }
  }

  void Mouse::post_scroll_horizontal(Float delta)
  {
    assert(delta != 0);
    emit(ScrollHorizontalEvent(impl->position, 0, delta));
  }

}
