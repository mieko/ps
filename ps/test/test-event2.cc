#include <iostream>
#include <algorithm>
#include <cassert>

#include "ps/sys/foreach.hh"

using namespace std;

namespace Ps {
  namespace Ev {

    class Event;
    class Source;
    class Sink;


  class Event
  {
  public:
    Event(EventSource* sender = 0)
     : impl(sender) {}

    EventSource* sender() const;
    void         set_sender(EventSource* sender);

    void         stop() const;
    bool         stopped() const;

  private:
    struct Impl {
      EventSource* sender;
      bool         stopped;

      Impl(EventSource* sender, bool stopped = false)
       : sender(sender), stopped(stopped) {}
    } impl;
  };

  class SignalBase
  {
  public:
    virtual ~SignalBase() {}
    virtual void sink_destroyed(EventSink* sink) = 0;
  };

  template<typename EventT = Event>
  class Signal: public SignalBase
  {
  public:
    typedef fastdelegate::FastDelegate1<const EventT&> Delegate;
    typedef EventT event_type;

    ~Signal();

    template<typename Recv>
    void connect(Recv* recv, void (Recv::*member)(const EventT&));

    template<typename Recv>
    void disconnect(Recv* recv, void (Recv::*member)(const EventT&));

    template<typename Recv>
    void disconnect(Recv* recv);

    void disconnect();

  private:
    friend class EventSource;
    bool emit(const EventSource* sender, const EventT& event) const;

  private:
    void sink_destroyed(EventSink* recv);

  private:
    std::vector<Delegate> subscribers;
  };


  class EventSink
  {
  public:
    virtual ~EventSink();

  private:
    template<typename>
    friend class Signal;

    virtual void add_watch(SignalBase* signal);
    virtual void remove_watch(SignalBase* signal);

    std::vector<SignalBase*> connected_signals;
  };

  struct DestroyEvent: public Event {};


  class EventSource
  {
  public:
    Signal<DestroyEvent> destroy;

  public:
    virtual ~EventSource()
    {
      emit(destroy, DestroyEvent());
    }

    template<typename SignalT, typename EventT>
    bool emit(const SignalT& signal,
              const EventT& event = SignalT::event_type()) const
    {
      return signal.emit(this, event);
    }
  };


  template<typename Delegate, typename Recv, typename EventT>
  struct DelegateCmp
  {
    DelegateCmp(Recv* recv, void (Recv::*member)(const EventT&))
     : compare_to(Delegate(recv, member).GetMemento()) {}

    bool operator()(const Delegate& delegate) const
    {
      return compare_to.IsEqual(delegate.GetMemento());
    }

  private:
    fastdelegate::DelegateMemento compare_to;
  };

  template<typename Delegate>
  struct DelegateCmpThis
  {
    DelegateCmpThis(void* recv)
     : compare_to(recv) {}

    bool operator()(const Delegate& delegate) const
    {
      return delegate.GetMemento().IsEqualThis(compare_to);
    }

  private:
    void* compare_to;
  };



  template<typename EventT>
  Signal<EventT>::~Signal()
  {
    disconnect();
  }

  template<typename EventT>
  template<typename Recv>
  void Signal<EventT>::connect(Recv* recv, void (Recv::*member)(const EventT&))
  {
    subscribers.push_back(Delegate(recv, member));
    recv->add_watch(this);
  }

  template<typename EventT>
  template<typename Recv>
  void Signal<EventT>::disconnect(Recv* recv,
                                  void (Recv::*member)(const EventT&))
  {
    /* Remove all subscribers that match rect::member... */
    subscribers.erase(
      std::remove_if(subscribers.begin(), subscribers.end(),
                      DelegateCmp<Delegate, Recv, EventT>(recv, member)),
      subscribers.end());

    /* If there are no more subscribers with the same recv, send
      * remove_watch */
    if (std::find_if(subscribers.begin(), subscribers.end(),
                      DelegateCmpThis<Delegate>(recv)) == subscribers.end()) {
      recv->remove_watch(this);
    }
  }

  template<typename EventT>
  template<typename Recv>
  void Signal<EventT>::disconnect(Recv* recv)
  {
    assert(recv != 0);
    DelegateCmpThis<Delegate> pred(recv);

    subscribers.erase(std::remove_if(subscribers.begin(),
                                      subscribers.end(), pred),
                      subscribers.end());
    /* We no there are no more, send remove_watch */
    recv->remove_watch(this);
  }

  template<typename EventT>
  void Signal<EventT>::disconnect()
  {
    /* Spurious remove_watches on the source have no effect */
    foreach (it, subscribers) {
      EventSink* recv = (EventSink*) it->GetMemento().GetThis();
      recv->remove_watch(this);
    }

    subscribers.clear();
  }

  template<typename EventT>
  bool Signal<EventT>::emit(const EventSource* sender, const EventT& event) const
  {
    const_cast<EventT&>(event).set_sender(const_cast<EventSource*>(sender));

    foreach (it, subscribers) {
      (*it)(event);
      if (event.stopped())
        return true;
    }
    return false;
  }

  template<typename EventT>
  void Signal<EventT>::sink_destroyed(EventSink* recv)
  {
    DelegateCmpThis<Delegate> pred(recv);
    subscribers.erase(std::remove_if(subscribers.begin(),
                                      subscribers.end(), pred),
                      subscribers.end());
  }


  inline EventSource* Event::sender() const
  {
    return impl.sender;
  }

  inline void Event::set_sender(EventSource* sender)
  {
    impl.sender = sender;
  }

  inline void Event::stop() const
  {
    const_cast<Event*>(this)->impl.stopped = true;
  }

  inline bool Event::stopped() const
  {
    return impl.stopped;
  }


  void EventSink::add_watch(SignalBase* signal)
  {
    std::vector<SignalBase*>::iterator it
      = std::find(connected_signals.begin(), connected_signals.end(),
                  signal);
    if (it == connected_signals.end())
      connected_signals.push_back(signal);
  }

  void EventSink::remove_watch(SignalBase* signal)
  {
    std::vector<SignalBase*>::iterator it
      = std::find(connected_signals.begin(), connected_signals.end(),
                  signal);
    if (it != connected_signals.end())
      connected_signals.erase(it);
  }

  EventSink::~EventSink()
  {
    foreach (it, connected_signals) {
      D.log("reporting destroy to %", *it);
      (*it)->sink_destroyed(this);
    }
  }
}

struct ClickEvent: public Ps::Event
{
  ClickEvent(size_t button)
    : button(button) {}

  size_t button;
};

struct KeyEvent: public Ps::Event
{
  KeyEvent(char key)
    : key(key) {}

  char key;
};


class Widget: public Ps::EventSource
{
public:
  Ps::Signal<ClickEvent> clicked;
  Ps::Signal<KeyEvent>   key_pressed;

  void synthesize_key()
  {
    emit(key_pressed, KeyEvent('a'));
  }

  void synthesize_click()
  {
    emit(clicked, ClickEvent(1));
  }

  void synthesize_all()
  {
    synthesize_click();
    synthesize_key();
  }
};

class Application: public Ps::EventSink
{
public:
  void on_key_pressed(const KeyEvent& ev)
  {
    std::cout << "Application::on_key: key=" << ev.key << std::endl;
  }

  void on_clicked(const ClickEvent& ev)
  {
    std::cout << "Application::on_click: button=" << ev.button << std::endl;
  }
};

int main()
{
  Application* application = new Application;
  Widget* widget           = new Widget;

  std::cout << "0 ----" << std::endl;
  widget->key_pressed.connect(application, &Application::on_key_pressed);
  widget->clicked.connect(application, &Application::on_clicked);
  widget->synthesize_all();

  std::cout << "1 ----" << std::endl;
  widget->key_pressed.disconnect(application, &Application::on_key_pressed);
  widget->synthesize_all();

  std::cout << "2 ----" << std::endl;
  widget->key_pressed.disconnect(application);
  widget->clicked.disconnect(application);
  widget->synthesize_all();

  std::cout << "3 ----" << std::endl;
  widget->clicked.connect(application, &Application::on_clicked);
  widget->synthesize_all();

  std::cout << "3 ----" << std::endl;
  delete application;
  widget->synthesize_all();
  
}