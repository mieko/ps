/*
 * Ps::Event Copyright 2010-2012 Filespanker Labs
 * Mike Owens <mike@filespanker>
 *
 *   > When you or someone else says "This is really tricky code," that's a
 *   > warning sign, usually of poor code.  "Tricky code" is a code phrase for
 *   > "bad code."  If you think code is tricky, think about rewriting it so 
 *   > that it's not.
 *       -- Steve McConnell, Code Complete, 2nd Edition
 *
 * I hope to show that this is "tricky" in the sense that a properly useful 
 * memory allocator, or threading implementation is "tricky".  That is, there
 * are a lot of nuances which must be accounted for to enable this feature.
 *
 *
 * SYNOPSIS:
 * =============================================================================
 *
 * Objects which emit events must inherit from EventSource.  Objects that
 * receive events must inherit from EventSink.  A class can safely inherit
 * publicly from both, and this turns out to be a common case.
 *
 * An EventSource can emit an Event-subclass which is created with `ps_event'.
 *
 *
 * DECLARING EVENTS:
 * =============================================================================
 *
 * Declare an event with the `ps_event' macro.
 *
 *   ps_event(NameEvent [,ParentEvent] [,Type1, ArgName1] [,TypeN, ArgNameN]...)
 *
 * This will create a new event class called NameEvent.  If ParentEvent is 
 * specified, it will be a subclass of ParentEvent.  Specify attribute pairs 
 * with the Type1, ArgName1 tuples.  Note, that the Type and ArgName arguments 
 * are seperate.  If you start seeing weird errors inside the macro invocation, 
 * note that the implementation decides if you're inheriting an event based on 
 * if the argument list count is even or odd.
 *
 * If ParentEvent is not specified, ::Ps::Event is used.  There are 
 * ps_event_pass[n] variants, which pass the first n attributes passed to to 
 * constuctor to the parent event constructor.  Any remaining attributes are 
 * specific to the new Event subclass as normal.  In this case, a ParentEvent is 
 * assumed and required.
 *
 * Here are some examples:
 *
 *  // No attributes, implicitly inherits from ::Ps::Event
 *  ps_event(UiEvent);
 *
 *  // Inherits from UiEvent, adds `pos' attribute.
 *  ps_event(MouseEvent, UiEvent,
 *           Point, pos);
 *
 *  // Inherits from MouseEvent, passes `pos' along to MouseEvent
 *  ps_event_pass1(MotionEvent, MouseEvent,
 *                 Point, pos);
 *
 *  // Inherits from MouseEvents, passes `pos` to MouseEvent, and has a new
 *  //  attribute, `b'
 *  ps_event_pass1(ClickEvent, MouseEvent, 
 *                 Point, pos, 
 *                 Button, b);
 *
 * Note that the emission machinery can detect if a sink has connected to a 
 * superclass of an event being emitted, and it will be triggered.  For example, 
 * you can connect to "Ps::Event" and get every event the object emits.
 *
 * Use present-tense names for events, and end it with `Event', e.g.,
 * `DragStartEvent' (vs. `DragStartedEvent' or `DragStart').  If an event is
 * specific to a particular emitter, the convention is to declare it (publicly),
 * in the class definition, as in the example below.
 *
 *
 * EMITTING EVENTS:
 * =============================================================================
 * Use the `emit' method of EventSource with an Event by value.
 *
 *   emit(ClickEvent(Point(x,y), mouse_button_down);
 *
 * Events can be `stopped' via `stop', which will stop the emission process.
 * `emit' returns true in this case, and the Event object will respond to 
 * `stopped()' affirmatively.
 *
 * An event can also be `cancelled' via `cancel'.  This does NOT stop the 
 * emission process, but informs the emitter that the event was rejected, for
 * whatever that means for the semantics of the event.
 *
 *
 * HANDLING EVENTS:
 * =============================================================================
 * Simple Usage Example:
 *
 * class Button: public ::Ps::EventSource
 * {
 * public:
 *   ps_event(ClickEvent, Vec2, coords);
 *
 * protected:
 *   // This is somehow called by "the system" to kick off our event.
 *   void clicked_message(int x, int y)
 *   {
 *     emit(ClickEvent(Vec2(x, y)));
 *   }
 * };
 *
 * class Window: public ::Ps::EventSink
 * {
 * public:
 *   Window()
 *   {
 *     Button* b = new Button;
 *     b->connect(this, &Window::on_button_click);
 *   }
 *
 * protected:
 *   void on_button_click(const Button::ClickEvent& ev)
 *   {
 *     printf("Sender: (%p) Event: (%s) clicked at %d, %d", 
 *            ev.sender(), ev.name(), ev.coords.x, ev.coords.y);
 *
 *     // We can make sure no further handlers are invoked for this event:
 *     ev.stop();
 *
 *     // Lets not get this event again:
 *     ev.sender()->disconnect(this, &Window::on_click);
 *
 *     // Actually, lets not get any more events at all from this button:
 *     ev.sender()->disconnect(this);
 *   }
 * };
 *
 * As you can see, the event you are observing is determined by the first (and
 * only) argument of the handler's method signature.
 *
 * Ps::Event now requires C++11.  This allows the following syntax:
 *
 *  Button* b = new Button();
 *  b->connect(sink, [](const Button::ClickEvent&) {
 *    D.log("I was clicked!");
 *  });
 *
 * With this syntax, the block is assigned the lifetime of the "sink" pointer,
 * which must still be an EventSink.  The block will be no longer called once
 * sink has been destroyed.  You can basically think of the block as being
 * treated as a member function of sink.
 *
 * Events are emitted in order of priority.  When you connect, you can decide 
 * where in this list you'd like to be placed.  PRIORITY_FIRST will put you in 
 * front, PRIORITY_LAST will put you at the end.  Emission order for connections 
 * made with the same priority is arbitrary.
 *
 * 
 * IMPLEMENTATION NOTES:
 * =============================================================================
 * Ps::Event is quite a bit more complicated than I'd like.  A lot of the macro
 * declarations that make everything work under the hood is pretty nasty, but
 * all contained here (instead of spread all over the clients).
 */

#ifndef PS_CORE_EVENT_HH
#define PS_CORE_EVENT_HH

#include <climits>
#include <vector>
#include <functional>
#include <string>
#include <cassert>

namespace Ps {
  
  class EventSource;
  class EventSink;
  class Event;
  class EventDelegate;

  /* Is is the core event class which what EventSources emit, and what 
   * EventSinks listen on.
   */

  class Event
  {
  public:
    typedef int Priority;
    enum {
      PRIORITY_SYSTEM_FIRST = 1,
      PRIORITY_FIRST        = 1024,
      PRIORITY_DEFAULT      = INT_MAX / 2,
      PRIORITY_LAST         = INT_MAX - 1024,
      PRIORITY_SYSTEM_LAST  = INT_MAX - 1
    };

  public:
    explicit                    Event(EventSource* sender = nullptr);
                                Event(const Event& rhs);
    virtual                     ~Event();

    virtual const std::string&  event_name() const = 0;
    static const std::string&   static_event_name();

    void                        stop() const;
    bool                        stopped() const;

    void                        cancel() const;
    bool                        cancelled() const;

    EventSource*                sender() const;
    void                        set_sender(EventSource*);

  private:
    /* Events move around a lot, so you get to see the Impl this time. */
    struct Impl
    {
      Impl(EventSource* sender, bool stopped, bool cancelled)
        : sender(sender), stopped(stopped), cancelled(cancelled) {}

      EventSource* sender;
      bool         stopped;
      bool         cancelled;
    } impl;
  };

  /* The only thing special about EventSink is that it receives notifications 
   * when an object is connected-to or disconnected-from it.  It keeps a list 
   * of all sources that are currently connected to it.  When it is destroyed, 
   * it notifies each source.
   */
  class EventSink
  {
  public:
              EventSink();
    virtual  ~EventSink();

  public:
    bool      connected_from(const EventSource*) const;
    void      disconnect_all();

  private:
    void      source_connected(EventSource*);
    void      source_disconnected(EventSource*);

  private:
    typedef std::vector<EventSource*> SourceList;
    SourceList sources;

  private:
    friend EventSource;
    EventSink(const EventSink&);
  };

  
  /* Anything that emits events is an EventSource. */
  class EventSource
  {
  public:
                             EventSource();
    virtual                 ~EventSource();

    /* Connects to a member function */
    template<typename T, typename EventT>
    void                     connect(T* t,
                                     void (T::*member)(const EventT&),
                                     Event::Priority priority = Event::PRIORITY_DEFAULT);

    /* Connects to a void (*callable)(const EventT&).  This is typically a  
     * lambda.  The block is given the lifetime of t */
    template<typename T, typename Callable>
    void                     connect(T* t,
                                     Callable callable,
                                     Event::Priority priority = Event::PRIORITY_DEFAULT);

    /* Disconnects a member function */
    template<typename T, typename EventT>
    void                     disconnect(T* t,
                                        void(T::*member)(const EventT&));

    /* disconnects all connections between the source and a sink, t. */
    template<typename T>
    void                     disconnect(T* t);

    /* completely clears all connections */
    void                     disconnect();

    bool                     connected_to(EventSink* sink) const;

  protected:
    /* Emits an event.  returns whether the event was stop()'d. */
    bool                     emit(const Event& e) const;

  private:
    void                     connect_generic(const std::string&  key,
                                             EventDelegate*      handler,
                                             Event::Priority     priority);

    void                     disconnect_member(const std::string&,
                                               EventDelegate* handler);

    void                     disconnect_all_generic(EventSink* key,
                                                    bool notify = true);
  public:
    void                     copy_connections_from(const EventSource* src);

  private:
    struct Impl;
    Impl*  impl;
  };

  
  /* EventDelegate represents a callable.  It's instance() represents the 
   * owner.  This is typically the receiver of the event in the case of
   * it being a member function invocation.
   */
  class EventDelegate
  {
  public:
    typedef void (EventSink::*GenericMethod)(const Event&);

  public:
    virtual                   ~EventDelegate() {};
    virtual EventDelegate*     clone() const = 0;

    virtual void               operator()(const Event& event) const = 0;

    virtual EventSink*         instance() const = 0;
    virtual GenericMethod      method() const = 0;
  };

  
  /* EventDelegate which targets methods */
  template <typename T, typename EventT>
  class MethodDelegate: public EventDelegate
  {
  public:
    typedef void (T::*Method)(const EventT&);

    MethodDelegate(T* inst, Method meth)
      : inst(inst), meth(meth) { ; }

    MethodDelegate(const MethodDelegate& rhs)
      : inst(rhs.inst), meth(rhs.meth) { ; }

    MethodDelegate* clone() const override
    {
      return new MethodDelegate(*this);
    }

    void operator()(const Event& event) const override
    {
      (inst->*meth)(static_cast<const EventT&>(event));
    }

    EventSink* instance() const override
    {
      return inst;
    }

    GenericMethod method() const override
    {
      return reinterpret_cast<GenericMethod>(meth);
    }

  private:
    T*     inst;
    Method meth;
  };

  /* EventDelegate which triggers a call on a std::function.  Instance must be
   * a non-null EventSink, and determines the lifetime of the connection.
   */
  template <typename T, typename EventT>
  class StdFunctionDelegate: public EventDelegate
  {
  public:
    typedef std::function<void (const EventT&)> TypedMethod;

  public:
    StdFunctionDelegate(T* inst, TypedMethod meth)
      : inst(inst), meth(meth) { ; }

    StdFunctionDelegate(const StdFunctionDelegate& rhs)
     : inst(rhs.inst), meth(rhs.meth) { ; }

    StdFunctionDelegate* clone() const override
    {
      return new StdFunctionDelegate(*this);
    }

    void operator()(const Event& event) const override
    {
      meth(static_cast<const EventT&>(event));
    }

    GenericMethod method() const override
    {
      return 0;
    }

    EventSink* instance() const override
    {
      return inst;
    }

  private:
    T*          inst;
    TypedMethod meth;
  };

  /* Event */
  inline Event::Event(EventSource* sender)
    : impl(sender, false, false)
  {
    ;
  }

  inline Event::Event(const Event& rhs)
    : impl(rhs.impl)
  {
    ;
  }

  inline Event::~Event()
  {
    ;
  }

  inline const std::string& Event::event_name() const
  {
    return Event::static_event_name();
  }

  inline const std::string& Event::static_event_name()
  {
    static const std::string name_s("Event");
    return name_s;
  }

  inline void Event::stop() const
  {
    const_cast<Event&>(*this).impl.stopped = true;
  }

  inline bool Event::stopped() const
  {
    return impl.stopped;
  }

  inline void Event::cancel() const
  {
    const_cast<Event&>(*this).impl.cancelled = true;
  }

  inline bool Event::cancelled() const
  {
    return impl.cancelled;
  }

  inline EventSource* Event::sender() const
  {
    return impl.sender;
  }

  inline void Event::set_sender(Ps::EventSource* sender)
  {
    impl.sender = sender;
  }

  /* EventSink */
  inline EventSink::EventSink()
  {
    ;
  }


  /* EventSource */
  template<typename T, typename EventT>
  void EventSource::connect(T* obj, void (T::*memFn)(const EventT&),
                            Event::Priority priority)
  {
    connect_generic(EventT::static_event_name(),
                    new MethodDelegate<T, EventT>(obj, memFn),
                    priority);
  }


  /* I feel like I'm writing a mathematical proof every time I do something like 
   * this.
   *
   * Naturally, we can't do argument lookups the way that'd be natural.  If 
   * connect() accepted a std::function<void(const EventT&)>, it'd never be
   * resolved properly in the case of a literal lambda (as they aren't 
   * std::functions, but an anonymous class that can be represented by one.
   */
  namespace Impl {
    template<typename Callable, typename ArgT>
    ArgT extract_arg1(Callable&, void (Callable::*)(const ArgT&) const);
  }

  template<typename T, typename Callable>
  void EventSource::connect(T* obj,
                            Callable callback,
                            Event::Priority priority)
  {
    typedef decltype(::Ps::Impl::extract_arg1(callback,
                                              &Callable::operator())) EventT;

    connect_generic(EventT::static_event_name(),
                    new StdFunctionDelegate<T, EventT>(obj, callback),
                    priority);
  }

  /* Removes the (t,member) pair from the emission list.  If it does not
   * exist, this method does nothing. */
  template<typename T, typename EventT>
  void EventSource::disconnect(T* obj, void (T::*memFn)(const EventT&))
  {
    MethodDelegate<T, EventT> tmp(obj, memFn);
    disconnect_member(EventT::static_event_name(), &tmp);
  }

  /* Unsubscribes any handlers which were connected with an instance of t. */
  template<typename T>
  void EventSource::disconnect(T* obj)
  {
    disconnect_all_generic(obj);
  }

}

/* Macros: This gets ugly, but until C++ has a way to pass names around, it's 
 * the best we can do.
 */

/* If, for some reason, you implement an Event subclass directly, you must 
 * call this with the Event subclass name and parent event class name.
 */
#define ps_event_methods(T, P)                                              \
  static const std::string& static_event_name() {                           \
    static const std::string name_s(P::static_event_name() + " < " #T);     \
    assert(name_s.size() >= 5                                               \
            && name_s.compare(name_s.size() - 5, 5, "Event") == 0);         \
    return name_s;                                                          \
  }                                                                         \
  const std::string& event_name() const  {                                  \
    return static_event_name();                                             \
  }


/* These are the dispatch targets of ps_event() and ps_event_pass[n] below. */
#define _ps_event0_derived(T, P)                                \
  class T: public P {                                           \
  public:                                                       \
    T(): P() {}                                                 \
    ps_event_methods(T, P);                                     \
  }

#define _ps_event0(T) _ps_event0_derived(T, ::Ps::Event)

#define _ps_event1_derived(T, P, Ta, Na)                       \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a)                                             \
      : P(), Na(Na ## _a) {}                                   \
    Ta Na;                                                     \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event1(T, Ta, Na) _ps_event1_derived(T, ::Ps::Event, Ta, Na)

#define _ps_event1_derived_pass1(T, P, Ta, Na)                 \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a)                                             \
     : P(Na ## _a) {}                                          \
    ps_event_methods(T, P)                                     \
  }

#define _ps_event2_derived(T, P, Ta, Na, Tb, Nb)               \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a)                                \
      : P(), Na(Na ## _a), Nb(Nb ## _a) {}                     \
    Ta Na;                                                     \
    Tb Nb;                                                     \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event2(T, Ta, Na, Tb, Nb)                          \
  _ps_event2_derived(T, ::Ps::Event, Ta, Na, Tb, Nb)

#define _ps_event2_derived_pass2(T, P, Ta, Na, Tb, Nb)         \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a)                                \
      : P(Na ## _a, Nb ## _a) {}                               \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event2_derived_pass1(T, P, Ta, Na, Tb, Nb)         \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a)                                \
      : P(Na ## _a), Nb(Nb ## _a) {}                           \
    Tb Nb;                                                     \
    ps_event_methods(T, P);                                    \
  }


#define _ps_event3_derived(T, P, Ta, Na, Tb, Nb, Tc, Nc)       \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a, Tc Nc ## _a)                   \
      : P(), Na(Na ## _a), Nb(Nb ## _a), Nc(Nc ## _a) {}       \
    Ta Na;                                                     \
    Tb Nb;                                                     \
    Tc Nc;                                                     \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event3(T, Ta, Na, Tb, Nb, Tc, Nc)                  \
  _ps_event3_derived(T, ::Ps::Event, Ta, Na, Tb, Nb, Tc, Nc)

#define _ps_event3_derived_pass3(T, P, Ta, Na, Tb, Nb, Tc, Nc) \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a, Tc Nc ## _a)                   \
      : P(Na ## _a, Nb ## _a, Nc ## _a) {}                     \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event3_derived_pass2(T, P, Ta, Na, Tb, Nb, Tc, Nc) \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a, Tc Nc ## _a)                   \
      : P(Na ## _a, Nb ## _a), Nc(Nc ## _a) {}                 \
    Tc Nc;                                                     \
    ps_event_methods(T, P);                                    \
  }

#define _ps_event3_derived_pass1(T, P, Ta, Na, Tb, Nb, Tc, Nc) \
  class T: public P {                                          \
  public:                                                      \
    T(Ta Na ## _a, Tb Nb ## _a, Tc Nc ## _a)                   \
      : P(Na ## _a), Nb(Nb ## _a), Nc(Nc ## _a) {}             \
    Tb Nb;                                                     \
    Tc Nc;                                                     \
    ps_event_methods(T, P);                                    \
  }


/* I don't know man, you sure this can't get uglier? */
#define _ps_va_num_args(...) \
  _ps_va_num_args_impl(0, ## __VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, \
                                           9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#define _ps_va_num_args_impl(a0, a1, a2, a3, a4, a5, a6, a7, a8, \
                             a9, a10, a11, a12, a13, a14, a15, a16, \
                             N, ...) N

/* Ends up just pasting the number of arguments to a function name */
#define _ps_n_disp(f, ...) _ps_n_disp1(f, _ps_va_num_args(__VA_ARGS__))
#define _ps_n_disp1(f,  n) _ps_n_disp2(f, n)
#define _ps_n_disp2(f, n)  f ## n

/* Multiplex on argument count.  Notice odd-numbers means we're deriving 
 * explictly from a parent event.
 */
#define _ps_eventA0(...)  _ps_event0(__VA_ARGS__)
#define _ps_eventA1(...)  _ps_event0_derived(__VA_ARGS__)
#define _ps_eventA2(...)  _ps_event1(__VA_ARGS__)
#define _ps_eventA3(...)  _ps_event1_derived(__VA_ARGS__)
#define _ps_eventA4(...)  _ps_event2(__VA_ARGS__)
#define _ps_eventA5(...)  _ps_event2_derived(__VA_ARGS__)
#define _ps_eventA6(...)  _ps_event3(__VA_ARGS__)
#define _ps_eventA7(...)  _ps_event3_derived(__VA_ARGS__)
#define ps_event(T, ...)  _ps_n_disp(_ps_eventA, ## __VA_ARGS__)(T, ## __VA_ARGS__)

/* Multiplexes the parent-passing variants */
#define _ps_event1p2(...)         _ps_event1_derived_pass1(__VA_ARGS__)
#define _ps_event1p4(...)         _ps_event2_derived_pass1(__VA_ARGS__)
#define _ps_event1p6(...)         _ps_event3_derived_pass1(__VA_ARGS__)
#define ps_event_pass1(T, P, ...) _ps_n_disp(_ps_event1p, ## __VA_ARGS__)(T, P, ## __VA_ARGS__)


#define _ps_event2p2(...)         _ps_event1_derived_pass2(__VA_ARGS__)
#define _ps_event2p4(...)         _ps_event2_derived_pass2(__VA_ARGS__)
#define _ps_event2p6(...)         _ps_event3_derived_pass2(__VA_ARGS__)
#define ps_event_pass2(T, P, ...) _ps_n_disp(_ps_event2p, ## __VA_ARGS__)(T, P, ## __VA_ARGS__)


#define _ps_event3p2(...)         _ps_event1_derived_pass3(__VA_ARGS__)
#define _ps_event3p4(...)         _ps_event2_derived_pass3(__VA_ARGS__)
#define _ps_event3p6(...)         _ps_event3_derived_pass3(__VA_ARGS__)
#define ps_event_pass3(T, P, ...) _ps_n_disp(_ps_event3p, ## __VA_ARGS__)(T, P, ## __VA_ARGS__)

namespace Ps {
  /* All EventSources emit this in the destructor. */
  ps_event(DestroyEvent);
}

#endif
 