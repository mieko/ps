#include "touch.hh"

#include "mouse.hh"

namespace Ps {
  struct Touch::Impl
  {
    Impl(Touch* inst)
      : inst(inst)
    {
      ;
    }

    Touch*       inst         = nullptr;
    size_t       index        = 0;
    void*        identity     = nullptr;
    Point        pos          = Vec2::zero();
    TouchScreen* touch_screen = nullptr;
  };


  Touch::Touch(TouchScreen* touch_screen)
    : impl(new Impl(this))
  {
    impl->touch_screen = touch_screen;
  }

  Touch::~Touch()
  {
    delete impl;
  }


  void* Touch::identity() const
  {
    return impl->identity;
  }

  size_t Touch::index() const
  {
    return impl->index;
  }

  bool Touch::down() const
  {
    return impl->identity != nullptr;
  }

  Point Touch::pos() const
  {
    return impl->pos;
  }

  TouchScreen* Touch::touch_screen() const
  {
    return impl->touch_screen;
  }

  bool Touch::on_edge() const
  {
    Point p = pos();
    Size s = impl->touch_screen->size();
    return p.x() < 1.0f || p.y() < 1.0f
           || p.x() > s.w() - 1.0f || p.y() > s.h() - 1.0f;
  }

  /* private */
  void Touch::set_pos(Point pos)
  {
    impl->pos = pos;
  }

  void Touch::clear()
  {
    assert(impl->identity != nullptr && impl->index != 0);
    impl->identity = nullptr;
    impl->index   = 0;
    
    disconnect();
  }

  void Touch::reset(void* identity, size_t index, Point pos)
  {
    assert(identity != nullptr && index != 0);
    
    impl->identity = identity;
    impl->index = index;
    impl->pos = pos;
  }

  /*************************************************************************/

  struct TouchScreen::Impl
  {
    Impl(TouchScreen* inst)
      : inst(inst)
    {
      ;
    }

    TouchScreen* inst            = nullptr;
    TouchList    touches;
    Touch*       suspended_touch = nullptr;
    Size         size            = Size::zero();
  };

  TouchScreen::TouchScreen()
    : impl(new Impl(this))
  {      
    impl->touches.reserve(MAX_TOUCHES);
    for (size_t i = 0; i != MAX_TOUCHES; ++i) {
      impl->touches.push_back(new Touch(this));
    }
  }

  TouchScreen::~TouchScreen()
  {
    for (auto& it: impl->touches) {
      delete it;
    }
    delete impl;
  }

  TouchScreen* TouchScreen::instance()
  {
    static TouchScreen* r = new TouchScreen;
    return r;
  }

  const TouchScreen::TouchList& TouchScreen::touches() const
  {
    return impl->touches;
  }


  bool TouchScreen::touch_down(size_t index) const
  {
    assert(index != 0);
    assert(index+1 < impl->touches.size());
    return impl->touches[index+1]->down();
  }

  
  size_t TouchScreen::touch_down() const
  {
    size_t r = 0;
    for (auto& it: impl->touches) {
      if (it->down()) {
        ++r;
      }
    }
    return r;
  }
  
  void TouchScreen::post_touch_start(void* identity, Point pos)
  {
    if (Touch* t = impl->suspended_touch) {
      impl->suspended_touch = 0;
      t->reset(identity, t->index(), pos);
      t->emit(Touch::MotionEvent(t, pos));
      return;
    }

    Touch* open     = 0;
    /* find the first touch with no identity */
    size_t n_active = 0;

    for (auto& it: impl->touches) {
      Touch* t = it;
      if (t->down()) {
        n_active++;
      } else if (! open) {
        open = t;
      }
    }

    ++n_active;
    if (open) {
      assert(! open->down());
      open->reset(identity, n_active, pos);
      emit(Touch::StartEvent(open, open->pos()));
    } else {
      D.warn("not enough space to alloc another Touch");
    }

  }

  void TouchScreen::post_touch_end(void* identity, Point p)
  {
    for (auto& it: impl->touches) {
      Touch* t = it;
      if (t->identity() == identity) {
        t->set_pos(p);
        Touch::EndEvent end_event(t, t->pos(), false);
        t->emit(end_event);
        if (end_event.cancelled()) {
          impl->suspended_touch = t;
        } else {
          t->clear();
        }
        return;
      }
    }
  }

  void TouchScreen::post_touch_cancel(void* identity, Point p)
  {
    for (auto& it: impl->touches) {
      Touch* t = it;
      if (t->identity() == identity) {
        t->set_pos(p);
        Touch::EndEvent end_event(t, t->pos(), true);
        t->emit(end_event);
        if (end_event.cancelled()) {
          impl->suspended_touch = t;
        } else {
          t->clear();
        }
        return;
      }
    }
  }

  void TouchScreen::post_touch_motion(void* identity, Point p)
  {
    for (auto& it: impl->touches) {
      Touch* t = it;
      if (t->identity() == identity) {
        t->set_pos(p);
        t->emit(Touch::MotionEvent(t, t->pos()));
      }
    }
  }

  void TouchScreen::set_size(const Ps::Size& size)
  {
    impl->size = size;
  }

  const Size& TouchScreen::size() const
  {
    return impl->size;
  }

}