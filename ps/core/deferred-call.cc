#include "deferred-call.hh"

#include <string>
#include <cassert>

namespace Ps {

  DeferredCall::DeferredCall(const std::string& type,
                             const std::string& note,
                             std::size_t n)
   : type_(type), note_(note), n(n)
  {
    assert(n > 0);
    D.assert_heap(this);

    Clock::instance()->connect(this,
                               &DeferredCall::on_tick_event,
                               Event::PRIORITY_FIRST);
  }

  DeferredCall::~DeferredCall()
  {
    ;
  }

  std::string DeferredCall::type() const
  {
    return type_;
  }

  std::string DeferredCall::note() const
  {
    return note_;
  }

  std::size_t DeferredCall::call_index() const
  {
    return n;
  }

  void DeferredCall::on_tick_event(const Clock::TickEvent& ev)
  {
    operator()();
    if (--n == 0) {
      delete this;
    }
  }

}