#include "event.hh"

#include <algorithm>
#include <map>
#include <vector>
#include <cassert>

#include "stack-alloc.hh"

namespace Ps {
  
  namespace {
    struct Connection
    {
      Connection(Event::Priority priority, EventDelegate* delegate)
        : priority(priority), delegate(delegate) {}
      
      Connection() = default;
      Connection(const Connection& rhs) = default;
      Connection& operator=(const Connection& rhs) = default;

      void set_zero()
      {
        priority = 0;
        delegate = 0;
      }

      bool operator<(const Connection& rhs) const
      {
        return priority < rhs.priority;
      }
      
      Event::Priority priority = 0;
      EventDelegate*  delegate = 0;
    };

    /* This can be surprisingly low. */
    StackAlloc<Connection>   sink_stack(128);
    StackAlloc<EventSource*> emitters(128);

    typedef std::vector<Connection>                      ConnectionList;
    typedef std::map<const std::string*, ConnectionList> SignalMap;

  }
  
  EventSink::~EventSink()
  {
    /* OK, an EventSource decides everything it is gonna emit to before it 
     * starts emitting.  This is so it can merge priorities for overloads.
     * 
     * It places everything on sink_stack.  We walk this and see if we were on 
     * the list, and if so, nullify it.  This allows us to be deleted even 
     * though we were the target of an emit.
     *
     * This is referred to elsewhere as "patching the sink table".
     */

    for (auto& con: sink_stack) {
      if (con.delegate && con.delegate->instance() == this) {
        con.set_zero();
      }
    }

    /* When we call disconnect on the source, it'll re-notify us with
       source_disconnected. */
    disconnect_all();
  }

  void EventSink::disconnect_all()
  {
    SourceList sources_copy(sources);
    sources.clear();

    for (auto& it: sources_copy) {
      it->disconnect(this);
    }
    
    assert(sources.empty());
  }

  void EventSink::source_connected(EventSource* source)
  {
    auto it = std::equal_range(begin(sources), end(sources), source);
    sources.insert(it.second, source);
  }

  void EventSink::source_disconnected(EventSource* source)
  {
    /* This just removes the first item. */
    auto it = std::equal_range(begin(sources), end(sources), source);
    if (it.first != it.second) {
      sources.erase(it.second - 1);
    }
  }

  bool EventSink::connected_from(const EventSource* source) const
  {
    return std::binary_search(cbegin(sources), cend(sources), source);
  }


  struct EventSource::Impl
  {
  public:
    EventSource* inst;
    SignalMap    signal_map;

  public:
    Impl(EventSource* inst);
    Impl(const Impl& rhs);
    ~Impl();

    void remove_defer_disconnects();
    bool connected_to(EventSink* sink);
  };

  inline EventSource::Impl::Impl(EventSource* inst)
    : inst(inst)
  {
    ;
  }

  EventSource::Impl::~Impl()
  {
    for (auto& src: emitters) {
      if (src == inst) {
        src = 0;
        assert(!"EventSource deleted during emit.");
      }
    }
    
    for (auto& it: signal_map) {
      for (auto& handfn: it.second) {
        delete handfn.delegate;
      }
    }

  }

  bool EventSource::Impl::connected_to(EventSink* sink)
  {
    /* Unfortunately this is linear */
    for (auto& sig_it: signal_map) {
      for (auto& con_it: sig_it.second) {
        if (con_it.delegate->instance() == sink) {
          return true;
        }
      }
    }
    return false;
  }

  EventSource::EventSource()
    : impl(new Impl(this))
  {
    ;
  }

  EventSource::~EventSource()
  {
    /* You absolutely should not delete an event source while its emitting,
     * Look into implementing a defer_delete<T>() or similar.
     */
    emit(DestroyEvent());
    disconnect();
    delete impl;
  }

  /* We support inhertiance in the handler chain.  A sink can connect to 
   * ::Ps::Event and get everything.  This used to go through all sorts of 
   * contortions to not have to create a temporary list, but it wasn't worth it,
   * and supporting inherited events made it damn-near impossible.
   */
  bool EventSource::emit(const Event& event) const
  {
    if (impl->signal_map.empty())
      return false;

    EventSource** source_pos = std::end(emitters);
    emitters.push_back(const_cast<EventSource*>(this));

    /* Figure it's better to have a hack here than all over the place. */
    const_cast<Event&>(event).set_sender(const_cast<EventSource*>(this));

    const std::string& event_name = event.event_name();

    /* We build handlers by finding connections that are the event name, or 
     * superclasses OF the event name.
     */
    Connection* handlers = std::end(sink_stack);

    for (auto& it: impl->signal_map) {
      bool copy = false;
      const std::string& name = *it.first;

      /* This address comparison is the reason static_event_name returns a 
       * static const object. */
      if (&name == &event_name) {
        copy = true;
      } else if (name.size() < event_name.size()) {
        if (event_name.compare(0, name.size(), name) == 0 && event_name[name.size()] == ' ') {
          copy = true;
        }
      } 

      if (copy) {
        Connection* last = std::end(sink_stack);
        sink_stack.alloc_n(it.second.size());
        std::copy(begin(it.second), end(it.second), last);
      }
    }

    if (handlers == std::end(sink_stack)) {
      emitters.revert(source_pos);
      return false;
    }

    /* We must respect the (combined) priorities. */
    std::sort(handlers, std::end(sink_stack));

    for (Connection* c = handlers; c != std::end(sink_stack); ++c) {
      const EventDelegate* delegate = c->delegate;

      /* This occurs if we decided that the Sink was to be notified, but as the
       * result of an earlier event, it has been deleted.  ~EventSink patches
       * the sink table to set the delegate to 0.
       */
      if (delegate == 0) {
        continue;
      }

      (*delegate)(event);

      if (event.stopped())
        break;
    }

    sink_stack.revert(handlers);
    emitters.revert(source_pos);

    return event.stopped();
  }

  void EventSource::connect_generic(const std::string& key,
                                    EventDelegate*     hand,
                                    Event::Priority    priority)
  {
    SignalMap::iterator it = impl->signal_map.find(&key);

    Connection value(priority, hand);

    if (it == end(impl->signal_map)) {
      impl->signal_map.insert(
        SignalMap::value_type(&key, ConnectionList(1, value)));
    } else {
      ConnectionList::iterator pos = std::upper_bound(begin(it->second),
                                                      end(it->second), value);
      it->second.insert(pos, value);
    }

    hand->instance()->source_connected(this);
  }

  void EventSource::disconnect_member(const std::string& key,
                                      EventDelegate*     delegate)
  {
    SignalMap::iterator it = impl->signal_map.find(&key);

    if (it != end(impl->signal_map)) {
      ConnectionList& list = it->second;

      /* This predicate deletes the delegate to avoid a second pass. */
      list.erase(std::remove_if(begin(list), end(list),
                                [&](const Connection& c) -> bool {
                                  if (c.delegate->instance() == delegate->instance()
                                      && c.delegate->method() == delegate->method()) {
                                    delete c.delegate;
                                    return true;
                                  }
                                  return false;
                                }), end(list));
    }

    if (! impl->connected_to(delegate->instance())) {
      delegate->instance()->source_disconnected(this);
    }
  }

  /* this removes all events keyed by instance, even if instance is 0.
  * we take advantage of this for deferred events: they're marked 0, then
  * re-swept after emit. */
  void EventSource::disconnect_all_generic(EventSink* instance,
                                           bool notify)
  {
    for (auto& it: impl->signal_map) {
      ConnectionList& list = it.second;
      list.erase(std::remove_if(begin(list), end(list),
                                [&](const Connection& c) -> bool {
                                  if (c.delegate->instance() == instance) {
                                    delete c.delegate;
                                    return true;
                                  }
                                  return false;
                                }), end(list));
    }

    if (instance && notify) {
      instance->source_disconnected(this);
    }
  }

  void EventSource::disconnect()
  {
    for (auto& it: impl->signal_map) {
      ConnectionList& list = it.second;

      for (auto& target: list) {
        target.delegate->instance()->source_disconnected(this);
        delete target.delegate;
      }
      list.clear();
    }
  }

  bool EventSource::connected_to(EventSink* sink) const
  {
    return sink->connected_from(this);
  }


  void EventSource::copy_connections_from(const EventSource* src)
  {
    impl->signal_map = src->impl->signal_map;
    for (auto& kv: impl->signal_map) {
      for (auto& con: kv.second) {
        con.delegate = con.delegate->clone();
        con.delegate->instance()->source_connected(this);
      }
    }
  }

}