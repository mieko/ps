#include "deferred-call.hh"

#include <string>
#include <cassert>

namespace Ps {

  DeferredCall::DeferredCall(const std::string& type,
                             const std::string& note)
   : type_(type), note_(note)
  {
    D.assert_heap(this);
    Clock::instance()->connect(this,
                               &DeferredCall::on_tick,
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

  void DeferredCall::on_tick(const Clock::TickEvent& ev)
  {
    this->operator()();
    delete this;
  }

}