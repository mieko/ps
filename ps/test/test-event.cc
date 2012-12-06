#include <UnitTest++.h>
#include <cstdio>
#include "ps/event.hh"
#include "ps/disappearing-ptr.hh"

using namespace Ps;

enum LightColor {
  RED, YELLOW, GREEN
};

struct LightChangedEvent: public Event
{
  LightColor color;

  LightChangedEvent(LightColor color)
   : color(color) {}
};

class TrafficLight : public EventSource
{
public:
  TrafficLight()
   : EventSource(), color(GREEN) {}

  void change(LightColor c = RED)
  {
    this->color = c;
    emit(LightChangedEvent(c));
  }

  bool operator==(const TrafficLight& rhs)
  {
    return color == rhs.color;
  }

  LightColor color;
};

std::string record;

class Observer: public Ps::EventSink
{
public:
  static size_t sequence_number;
  static void reset_seq()
  {
    sequence_number = 0;
  };

public:
  Observer(const std::string& id)
   : id(id), changes(0), seq(0) {}

  void reset() {
    changes = 0;
  }

  void on_light_changed(const LightChangedEvent& e)
  {
    seq = ++sequence_number;
    ++changes;
    char buf[255];
    std::snprintf(buf, sizeof(buf)-1, "%s:%d;", id.c_str(), changes);
    record += buf;
  }

  std::string id;
  size_t      changes;
  size_t      seq;
};

size_t Observer::sequence_number = 0;

TEST(BasicSend)
{
  TrafficLight light;
  Observer a("a");
  Observer b("b");

  light.connect(&a, &Observer::on_light_changed);
  light.connect(&b, &Observer::on_light_changed);
  light.connect(&a, &Observer::on_light_changed);

  light.change();
  CHECK_EQUAL("a:1;b:1;a:2;", record);
  record.clear();

  light.disconnect(&a, &Observer::on_light_changed);
  a.reset();
  b.reset();
  light.change();
  CHECK_EQUAL("b:1;", record);

  light.disconnect(&b);
  record.clear();
  b.reset();
  light.change();

  CHECK_EQUAL("", record);
}

TEST(Priority)
{
  D.log("-----------------");
  Observer::reset_seq();

  TrafficLight light;
  Observer a("a");
  Observer b("b");
  Observer c("c");

  light.connect(&a, &Observer::on_light_changed);
  light.connect(&b, &Observer::on_light_changed);
  light.connect(&c, &Observer::on_light_changed, Event::CONNECT_FIRST);
  light.change();

  CHECK_EQUAL(1u, c.seq);
  CHECK_EQUAL(2u, a.seq);
  CHECK_EQUAL(3u, b.seq);
}

TEST(DisappearingPtr)
{
  TrafficLight* l = new TrafficLight;
  TrafficLight* l2 = new TrafficLight;
  disappearing_ptr<TrafficLight> ptr(l);

  CHECK(ptr == l);
  CHECK(ptr != l2);
  CHECK(ptr);
  CHECK(ptr->color == l->color);
  CHECK(*ptr == *l);
  CHECK(ptr.get() == l);

  delete l;

  CHECK(! ptr);
  CHECK(ptr == 0);
  CHECK(ptr.get() == 0);

  delete l2;
}

struct GuiEvent: public Event
{
  virtual std::string name() const
  {
    return "GuiEvent";
  }
};

struct MouseEvent: public GuiEvent
{
  virtual std::string name() const
  {
    return "MouseEvent";
  }
};

struct KeyboardEvent: public GuiEvent
{
  virtual std::string name() const
  {
    return "KeyboardEvent";
  }
};

struct Driver: public EventSource
{
  Driver()
   : EventSource() {}

  void emit_mouse_event()
  {
    emit(MouseEvent());
  }

  void emit_keyboard_event()
  {
    emit(KeyboardEvent());
  }
};

struct Application: public Ps::EventSink
{
  Application() {};

  void on_mouse_event(const MouseEvent& e)       { throw e; }
  void on_keyboard_event(const KeyboardEvent& e) { throw e; }
  void on_event(const Event& e)                  { throw e; };
};

TEST(Resolution1)
{
  Driver      driver;
  Application app;
  driver.connect(&app, &Application::on_event);

  driver.emit_keyboard_event();
}

int main(int argc, char* argv[])
{
  return UnitTest::RunAllTests();
}

