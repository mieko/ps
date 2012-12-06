#ifndef PS_DEFERRED_CALL_HH
#define PS_DEFERRED_CALL_HH

#include <ps/core/clock.hh>

#include <string>
#include <cstddef>

namespace Ps {

  /* A deferred call is a function that you can call out-of-line.  They are 
   * triggered by connecting to the MainLoop and catching its next iteration.
   * 
   * DeferredCalls are only executed once, and then they DELETE THEMSELVES.
   * A DeferredCall is OWNED BY ITSELF, and MUST BE CREATED VIA `new'.  On 
   * platforms where it can, it'll assert that it is heap-created, so don't
   * let it worry your little head.
   * 
   * A DeferredCall emits CallEvent just before it executes its action (defined
   * in operator()) and emits AfterCallEvent afterwards.  A DeferredCall is 
   * invalidated immediately after AfterCallEvent has been processed.
   *
   * Tracking down bugs related to DeferredCall can be a pain, because any 
   * errors generated do not occur near the call-site.  The "type" and "note"
   * attributes are there to let you trace where a DeferredCall came from.
   * An object name or __PRETTY_FUNCTION__ in note is useful.
   *
   * `type' should be reserved for subclasses.
   *
   * A deferred call will be called `n' times.  Default is 1.
   */
  class DeferredCall: public EventSink,
                      public EventSource
  {
  public:
    ps_event(CallEvent,
             DeferredCall*, deferred_call);

    ps_event(AfterCallEvent,
             DeferredCall*, deferred_call);

  public:
    DeferredCall(const std::string& type,
                 const std::string& note,
                 std::size_t n = 1);
    virtual ~DeferredCall();

    virtual void operator()() = 0;

  public:
    std::string type() const;
    std::string note() const;
    std::size_t call_index() const;

  private:
    std::string type_;
    std::string note_;
    std::size_t n;
    
  private:
    void on_tick_event(const Clock::TickEvent&);
  };


}

#endif
