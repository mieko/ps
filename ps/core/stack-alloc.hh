#ifndef PS_CORE_STACK_ALLOC_HH
#define PS_CORE_STACK_ALLOC_HH

/* The stack allocator is a VERY special purpose container.  It has a fixed
 * size, and objects must be deallocated in the order they are allocated.
 *
 * As a matter of fact, there is no way to really "deallocate" an object, but
 * merely reset the stack to an earlier position.
 *
 * T must be default-constructable, and assignable to be of any use.  Typically
 * a POD type.
 *
 * The upside is that allocation and deallocation are both just increment 
 * operations, and the memory is contiguous.
 *
 */

#include <cstddef>
#include <cassert>

namespace Ps {
  
  template<typename T>
  struct StackAlloc
  {
  public:
    StackAlloc(size_t capacity)
     : m_begin((T*) malloc(capacity * sizeof(T))),
       m_end(m_begin + capacity),
       m_pos(m_begin)
    {
      ;
    }

    ~StackAlloc()
    {
      free(m_begin);
    }

    T* begin() const
    {
      return m_begin;
    }

    T* end() const
    {
      return   m_pos;
    }

    void push_back(const T& v)
    {
      alloc_n(1);
      *m_pos = v;
    }

    T& back() const
    {
      return *m_pos;
    }

    void alloc_n(size_t n)
    {
      assert(m_pos + n < m_end);
      m_pos += n;
    }

    void revert(T* dest)
    {
      assert(dest >= m_begin && dest <= m_pos);
      m_pos = dest;
    }

  private:
    T* const m_begin;
    T* const m_end;
    T* m_pos;

  private:
    StackAlloc(const StackAlloc&);
    StackAlloc& operator=(const StackAlloc&);
  };

}

#endif
