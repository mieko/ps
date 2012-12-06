#ifndef PS_DISAPPEARING_PTR_HH
#define PS_DISAPPEARING_PTR_HH

#include <cassert>

#include <ps/core/event.hh>

namespace Ps {

  /* disappearing_ptr is a weak pointer that can be used on EventSources.
   * It captures DestroyEvent on the pointee, and accordingly sets its value
   * to null.
   *
   * disappearing_ptr has no ownership semantics, it is merely an observer.
   * When it DOES lose its object, it emits LostObjectEvent.  It is designed
   * such that deleting the DisappearingPtr is always safe.
   */
  
  template<typename T>
  class DisappearingPtr: public ::Ps::EventSink,
                         public ::Ps::EventSource
  {
  public:
    ps_event(DisappearingPtrEvent);
    ps_event(LostObjectEvent, DisappearingPtrEvent,
             DisappearingPtr*, disappearing_ptr,
             T*,               lost_object);

  public:
    /** Creates a disappearing_ptr from ptr.
     *  ptr needs to be a EventSource descendant.
     */
    explicit DisappearingPtr(T* ptr = nullptr)
      : ptr(ptr)
    {
      if (ptr) {
        ptr->connect(this, &DisappearingPtr<T>::on_destroy);
      }
    }

    DisappearingPtr(const DisappearingPtr<T>& rhs)
     : ptr(rhs.ptr)
    {
      if (ptr) {
        ptr->connect(this, &DisappearingPtr<T>::on_destroy);
      }
    }

    DisappearingPtr& operator=(const DisappearingPtr<T>& rhs)
    {
      return operator=(rhs.ptr);
    }

    DisappearingPtr& operator=(const T* rhs)
    {
      if (ptr != rhs) {
        if (ptr) {
          ptr->disconnect(this, &DisappearingPtr<T>::on_destroy);
        }
        ptr = const_cast<T*>(rhs);
        if (ptr) {
          ptr->connect(this, &DisappearingPtr<T>::on_destroy);
        }
      }
      return *this;
    }

    ~DisappearingPtr()
    {
      if (ptr) {
        ptr->disconnect(this);
      }
    }

    bool operator==(const DisappearingPtr<T>& rhs) const
    {
      return ptr == rhs.ptr;
    }

    bool operator!=(const DisappearingPtr<T>& rhs) const
    {
      return !(*this == rhs);
    }

    bool operator<(const DisappearingPtr<T>& rhs) const
    {
      return ptr < rhs.ptr;
    }

    T& operator*() const
    {
      /* You tried to dereference a pointer after its object was destroyed. */
      assert(ptr != nullptr);
      return *ptr;
    }

    T* operator->() const
    {
      /* You tried to dereference a pointer after its object was destroyed. */
      assert(ptr != nullptr);
      return ptr;
    }

    T* get() const
    {
      return ptr;
    }

    operator T*() const
    {
      return ptr;
    }

  private:
    void on_destroy(const DestroyEvent&)
    {
      emit(LostObjectEvent(this, ptr));
      this->ptr = nullptr;
    }

    T* ptr = nullptr;
  };
}

#endif
