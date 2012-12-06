#ifndef PS_FOREACH_HH
#define PS_FOREACH_HH

/* This used to be a foreach() macro.  We've moved on to C++11 range-based for
 * loops, but nearly half of the calls were to reverse_foreach, so instead, 
 * we've added reversed() here, so 
 *  for (auto& v: reversed(collection)) 
 * works.
 */

#include <iterator>

namespace std {

}

namespace Ps {
  namespace Impl {

    /* http://stackoverflow.com/questions/8542591/c11-reverse-range-based-for-loop */
    template<class Fwd>
    struct Reverser_generic {
      Fwd &fwd;
      Reverser_generic(Fwd& fwd_): fwd(fwd_) {}
      typedef std::reverse_iterator<typename Fwd::iterator> reverse_iterator;
      reverse_iterator begin() { return reverse_iterator(std::end(fwd)); }
      reverse_iterator end() { return reverse_iterator(std::begin(fwd)); }
    };

    template<class Fwd >
    struct Reverser_special{
      Fwd &fwd;
      Reverser_special(Fwd& fwd_): fwd(fwd_) {}
      auto begin() -> decltype(fwd.rbegin()){ return fwd.rbegin(); }
      auto end() ->decltype(fwd.rbegin())   { return fwd.rend(); }
    };

    template<class Fwd>
    auto reverse_impl(Fwd& fwd, long) -> decltype( Reverser_generic<Fwd>(fwd)){
      return Reverser_generic<Fwd>(fwd);
    }

    template<class Fwd>
    auto reverse_impl(Fwd& fwd, int)
    -> decltype(fwd.rbegin(), Reverser_special<Fwd>(fwd))
    {
      return Reverser_special<Fwd>(fwd);
    }
  }

  template<class Fwd>
  auto reversed(Fwd&& fwd) -> decltype(Impl::reverse_impl(fwd,int(0))) {
    static_assert(!(std::is_rvalue_reference<Fwd&&>::value),
                  "Cannot pass rvalue_reference to reversed()");
    return Impl::reverse_impl(fwd, int(0));
  }

  /* 36:00 
   *  http://channel9.msdn.com/Events/GoingNative/GoingNative-2012/\
   *  C-11-VC-11-and-Beyond
   */
  template<typename T>
  inline auto cbegin(const T& t) -> decltype(t.cbegin())
  {
    return t.cbegin();
  }

  template<typename T>
  inline auto cend(const T& t) -> decltype(t.cend())
  {
    return t.cend();
  }

}

#endif