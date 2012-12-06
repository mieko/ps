#include "debug.hh"

#include <cassert>
#include <iostream>

#ifdef __unix__
#  include <unistd.h>
#  include <sys/ptrace.h>
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <cstdlib>
#endif

namespace Ps {

  Debug::Debug()
   : log(std::cerr,   "  LOG  "),
     warn(std::cerr,  "WARNING"),
     error(std::cerr, " ERROR "),
     flag_map()
  {
    ;
  }

  bool Debug::test(const std::string& key, bool def) const
  {
    FlagMap::const_iterator it = flag_map.find(key);
    return (it == end(flag_map)) ? def : it->second;
  }

  void Debug::set(const std::string& key, bool v)
  {
    FlagMap::iterator it = flag_map.find(key);
    if (it != end(flag_map) && it->second == v)
      return;
    flag_map[key] = v;
    emit(FlagChangeEvent(key, v));
  }

  bool Debug::flip(const std::string& key)
  {
    bool nval = !test(key);
    set(key, nval);
    return nval;
  }


  size_t Debug::count(const std::string& key)
  {
    return count_map[key].second;
  }

  void Debug::incr(const std::string& key, size_t n)
  {
    count_map[key].first += n;
  }

  void Debug::ratchet(const std::string& key)
  {
    std::pair<size_t, size_t>& ex = count_map[key];
    ex = std::make_pair(0, ex.first);
  }

  void Debug::ratchet()
  {
    for (auto& kv: count_map) {
      kv.second = std::make_pair(0, kv.second.first);
    }
  }


  void Debug::assert_heap(const void* p) const
  {
    return;
    #ifndef NDEBUG
      assert(p != nullptr);
      #if defined(__GNUC__) && (defined(__i386__) || defined(__ia64__))
        volatile int j = 0xff;
        asm("");
        return assert(!(&j < p));
      #else
        return;
      #endif
    #endif
  }

}

/* Create our global debug object. */
Ps::Debug D;