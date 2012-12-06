#include <UnitTest++.h>
#include <iostream>

#include "ps/anim/animation.hh"
#include "ps/anim/curve.hh"
#include "ps/anim/updater.hh"
#include "ps/anim/event.hh"

using Ps::Float;
using namespace Ps::Anim;

TEST(Movement)
{
  Animation a =
    Animation(1.0, 5.0)
      .set_initial_delay(1.0)
      .set_reverse();
  a.play();

  CHECK_EQUAL(0.0, a.time());
  CHECK_EQUAL(Animation::PLAYING, a.state());
  CHECK_EQUAL(Animation::FORWARD, a.direction());

  a.step(0.999);
  CHECK_EQUAL(Animation::PLAYING, a.state());
  CHECK_EQUAL(0.0, a.position());

  a.step(0.001);
  CHECK_EQUAL(Animation::PLAYING, a.state());
  CHECK_CLOSE(1.0, a.wall_time(), 0.01);
  CHECK_CLOSE(0.001, a.position(), 0.01);

  a.step(3.001);
  CHECK_EQUAL(Animation::PLAYING, a.state());
  CHECK_CLOSE(4.0, a.wall_time(), 0.01);
  CHECK_EQUAL(Animation::FORWARD, a.direction());

  a.step(2.001);
  CHECK_EQUAL(Animation::PLAYING, a.state());
  CHECK_EQUAL(Animation::REVERSE, a.direction());
  CHECK_CLOSE(5.0, a.time(), 0.01);
  CHECK_CLOSE(4.0, a.position(), 0.01);

  a.step(5.00);
  CHECK_CLOSE(11.0, a.wall_time(), 0.01);
  CHECK_EQUAL(0.0, a.position());
  CHECK_EQUAL(Animation::STOPPED, a.state());
}

struct Widget
{
  Float scale;

  Widget()
   : scale(1.0) {}

  void set_scale(Float f)
  {
    scale = f;
  }
};

TEST(Updaters)
{
  Float alpha = 100.0;
  Widget widget;

  Animation a =
    Animation(10.0)
      .set_reverse()
      .set_loop()
      .add_updater(&alpha, 100.0, 200.0)
      .add_updater(property_updater(&widget, &Widget::set_scale));
  a.play();

  a.step(0.0);
  CHECK_CLOSE(100.0, alpha, 0.01);
  CHECK_CLOSE(0.0, widget.scale, 0.01);

  a.step(5.0);
  a.step(0);
  CHECK_CLOSE(150.0, alpha, 0.01);
  CHECK_CLOSE(0.5, widget.scale, 0.01);

  a.step(5.0);
  CHECK_CLOSE(200.0, alpha, 0.01);
  CHECK_CLOSE(1.0, widget.scale, 0.01);

  a.step(5.0);
  CHECK(a.direction() == Animation::REVERSE);
  CHECK_CLOSE(150.0, alpha, 0.1);
  CHECK_CLOSE(0.5, widget.scale, 0.01);

  a.step(5.0);
  CHECK_CLOSE(100.0, alpha, 0.01);
  CHECK_CLOSE(0.0, widget.scale, 0.01);

  a.step(5.0);
  CHECK_CLOSE(150.0, alpha, 0.01);
  CHECK_CLOSE(0.5, widget.scale, 0.01);
  CHECK(a.direction() == Animation::FORWARD);
}

struct Listen: Ps::EventSink
{
  StateChangedEvent*     state_changed;
  LoopEvent*             loop;
  DirectionChangedEvent* direction_changed;

  Listen()
   : state_changed(0), loop(0), direction_changed(0) {}

  ~Listen()
  {
    reset();
  }

  void reset()
  {
    delete state_changed;
    delete loop;
    delete direction_changed;
    state_changed = 0;
    loop = 0;
    direction_changed = 0;
  }

  void on_state_changed(const StateChangedEvent& e)
    { delete state_changed; state_changed = new StateChangedEvent(e); }

  void on_loop(const LoopEvent& e)
    { delete loop; loop = new LoopEvent(e); }

  void on_direction_changed(const DirectionChangedEvent& e)
    { delete direction_changed;
      direction_changed = new DirectionChangedEvent(e); }
};

TEST(Events)
{
  Listen l;

  Animation a =
    Animation(1.0)
      .set_reverse()
      .set_loop()
      .play();

  a.connect(&l, &Listen::on_loop);
  a.connect(&l, &Listen::on_state_changed);
  a.connect(&l, &Listen::on_direction_changed);

  a.step(0.5);
  CHECK(!(l.state_changed || l.loop || l.direction_changed));
  a.step(0.501);
  CHECK(l.direction_changed != 0);
  CHECK(l.direction_changed->direction == Animation::REVERSE);
  l.reset();

  a.pause();
  a.play();
  CHECK(l.state_changed != 0);
  CHECK(l.state_changed->previous == Animation::PAUSED);
  CHECK(l.state_changed->current == Animation::PLAYING);
  l.reset();

  a.step(1.0);
  CHECK(l.loop != 0 && l.loop->loop_count == 1);
  CHECK(l.loop->loop_count == a.loop_count());
  l.reset();

  /* should hit our terminating condition now */
  a.set_reverse(false);
  a.set_loop(false);

  a.step(1.01);
  CHECK_EQUAL(Animation::STOPPED, a.state());
  CHECK(l.state_changed != 0);
  CHECK(l.state_changed->current == Animation::STOPPED);
}

int main()
{
  return UnitTest::RunAllTests();
}

