#ifndef PS_DEBUG_HH
#define PS_DEBUG_HH

#include <ps/core/sys/format-log.hh>
#include <ps/core/event.hh>

#include <string>
#include <map>


namespace Ps {

  /* Debug is normally accessed via one of the few global variables
   * Ps puts in your namespace: `D'.  It allows placeholder format strings,
   * similar to printf, except, because its typesafe, only requires the '%' 
   * character.  It'll take a bit to get used to not automatically including
   * a format character.
   *
   * Typical usage is:
   *  D.log("My name is %", "the goblin");
   *
   * The FormatLogs, of which D.log, D.info, D.warn and D.error are instances of
   * Are pretty clever with their parameters.
   *
   *  Simple, non-formatted:
   *
   *   D.log(Point(x,y));
   * 
   * First argument is interpolated into format string, following arguments are 
   * appedended, seperated by a space:
   *
   *   D.log("Object % in following locations: ", obj->name(), 
   *         loc1, loc2, loc3)
   * 
   * Objects are converted to strings by their result of being pushed into an
   * ostream (e.g., how youd customize your type for std::cout).
   *
   * D also has "flags", that can be tested, set, or flipped.  This can be 
   * useful for toggling things like FPS displays, etc.  FlagChangeEvent is
   * emitted when another portion of the code flips a flag.
   */

  class Debug: public EventSource
  {
  public:
    ps_event(DebugEvent);
    /* emitted when a flag changes value. */
    ps_event(FlagChangeEvent, DebugEvent,
             std::string, flag_name,
             bool,        new_value);

  public:
                 Debug();

    /* tests a flag, with default value */
    bool         test(const std::string& key, bool def=false) const;
    void         set(const std::string& key, bool value);
    bool         flip(const std::string& key);

    /* This is a ratcheting counter.  Think of it working in frames.  It 
     * accumulates increments until "ratchet" is called, at which point count
     * reflects the sum of the increments that were collected, and increment
     * starts accumulating the next frame.  This allows you to call "count" 
     * and get a complete number even though you may be in the middle of a 
     * frame.
     */
    size_t       count(const std::string& key);
    void         incr(const std::string& key, size_t n = 1);
    void         ratchet(const std::string& key);
    void         ratchet();


    /* Tries to determine if ptr is heap-allocated, and asserts it is so 
     * this is useful for classes which should only ever be heap-allocated
     * (e.g., they "delete this", etc) without creating weird ::create 
     * functions. */
    void         assert_heap(const void* ptr) const;

  public:
    /* formatted log streams. */
    FormatLog log;
    FormatLog warn;
    FormatLog error;

  private:
    Debug(const Debug&) = delete;
    Debug& operator=(const Debug&) = delete;

  private:
    typedef std::map<std::string, bool> FlagMap;
    FlagMap flag_map;

    typedef std::map<std::string, std::pair<size_t, size_t> > CountMap;
    CountMap count_map;
  };
}

/* You get this in your namespace for free! */
extern Ps::Debug D;

#endif
