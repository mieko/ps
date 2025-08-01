#include "drag-gesture.hh"

namespace Ps {

  struct DragGesture::Impl: public Ps::EventSink
  {
    Impl(DragGesture* inst)
     : inst(inst) {}


    void on_motion(Point p);

    void on_mouse_motion(const Mouse::MotionEvent& ev);
    void on_mouse_release(const Mouse::ReleaseEvent& ev);

    void on_touch_motion(const Touch::MotionEvent& ev);
    void on_touch_end(const Touch::EndEvent& ev);

    DragGesture*  inst              = 0;

    bool          smart_edge_drag   = false;
    bool          broke_threshold   = false;
    Point         initial           = Vec2::zero();
    Mouse::Button initial_button    = Mouse::BUTTON_NONE;
    Point         threshold         = Vec2::zero();
  };

  void DragGesture::Impl::on_motion(Ps::Point pos)
  {
    if (broke_threshold) {
      inst->emit(MotionEvent(pos));
    } else {
      if (fabs(pos.x() - initial.x()) >= threshold.x()
          && fabs(pos.y() - initial.y()) >= threshold.y()) {
        broke_threshold = true;

        StartEvent start_event(pos);
        inst->emit(start_event);
        if (start_event.cancelled()) {
          delete this;
          return;
        }
        inst->emit(MotionEvent(pos));
      }
    }

  }

  void DragGesture::Impl::on_mouse_motion(const Mouse::MotionEvent& ev)
  {
    on_motion(ev.pos);
  }

  void DragGesture::Impl::on_mouse_release(const Mouse::ReleaseEvent& ev)
  {
    if (ev.button != initial_button)
      return;

    if (broke_threshold) {
      inst->emit(EndEvent(ev.pos, false));
    }
    
    delete this;
  }

  void DragGesture::Impl::on_touch_motion(const Touch::MotionEvent& ev)
  {
    on_motion(ev.pos);
  }

  void DragGesture::Impl::on_touch_end(const Touch::EndEvent& ev)
  {
    /* This doesn't let the touch die if it ended because it was on the edge. */
    if (broke_threshold && smart_edge_drag && ev.touch->on_edge()) {
      ev.cancel();
      return;
    }

    if (broke_threshold) {
      inst->emit(EndEvent(ev.pos, ev.interrupted));
    }

    delete this;
  }

  DragGesture::DragGesture(const Mouse::PressEvent& ev,
                           Point threshold)
   : impl(new Impl(this))
  {
    impl->threshold       = threshold;
    impl->initial         = ev.pos;
    impl->initial_button  = ev.button;

    Mouse::instance()->connect(impl, &Impl::on_mouse_motion);
    Mouse::instance()->connect(impl, &Impl::on_mouse_release);
  }

  DragGesture::DragGesture(const Touch::StartEvent& ev,
                           Point threshold)
   : impl(new Impl(this))
  {
    impl->threshold       = threshold;
    impl->initial         = ev.pos;
    impl->initial_button  = ev.touch->index();

    Touch* touch = ev.touch;
    touch->connect(impl, &Impl::on_touch_motion);
    touch->connect(impl, &Impl::on_touch_end);
  }

  DragGesture::~DragGesture()
  {
    delete impl;
  }

  void DragGesture::set_threshold(Vec2 p)
  {
    impl->threshold = p;
  }

  Vec2 DragGesture::threshold() const
  {
    return impl->threshold;
  }

  Point DragGesture::start_position() const
  {
    return impl->initial;
  }

  void DragGesture::set_smart_edge_drag(bool b)
  {
    impl->smart_edge_drag = b;
  }
  
  bool DragGesture::smart_edge_drag() const
  {
    return impl->smart_edge_drag;
  }

}