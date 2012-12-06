#ifndef PS_CORE_DEFER_DELETE_HH
#define PS_CORE_DEFER_DELETE_HH

#include "deferred-call.hh"

namespace Ps {

  namespace Impl {
    /* DeferredDelete is a DeferredCall that deletes an object when it is invoked.
     * For example, this can ensure that an object is deleted when it is not being
     * rendered/simulated.  It also lets you pass the "delete this" burdon on to
     * me, so you can sleep well at night
     *
     * The defer_delete() helper is the easiest way to use this, as it can infer
     * the object type.
     */
    template<typename T>
    class DeferredDelete: public DeferredCall
    {
    public:
      DeferredDelete(T* v, const std::string& note)
      : DeferredCall("Ps::DeferredDelete", note), v(v)
      {
        ;
      }

      void operator()() override
      {
        D.log("deferred_delete: `%' [%]", note(), v);
        delete v;
      }

    private:
      T* v;
    };
  }


  template<typename T>
  DeferredCall* defer_delete(const T* v,
                             const std::string& note)
  {
    return new ::Ps::Impl::DeferredDelete<T>(const_cast<T*>(v), note);
  }
}

#endif
