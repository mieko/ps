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
   * Tracking down bugs related to DeferredCall can be a pain, because any 
   * errors generated do not occur near the call-site.  The "type" and "note"
   * attributes are there to let you trace where a DeferredCall came from.
   * An object name or __PRETTY_FUNCTION__ in note is useful.
   *
   * `type' should be reserved for subclasses.
   *
   */
  class DeferredCall: public EventSink
  {
  public:
    DeferredCall(const std::string& type,
                 const std::string& note);
    virtual ~DeferredCall();

    virtual void operator()() = 0;

  public:
    std::string type() const;
    std::string note() const;

  private:
    std::string type_;
    std::string note_;
    
  private:
    void on_tick(const Clock::TickEvent&);
  };


}

#endif
