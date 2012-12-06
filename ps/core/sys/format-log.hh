#ifndef PS_CORE_SYS_FORMAT_LOG_HH
#define PS_CORE_SYS_FORMAT_LOG_HH

#include <sstream>
#include <ostream>
#include <string>
#include <deque>

/*
 * FormatLog is meant entirely to be used by Ps::Debug.  Its API is not 
 * guaranteed, and is only documented in terms of D.log, etc.
 *
 */

namespace Ps {

  class FormatLog
  {
  private:
    std::ostream& target;
    std::string   prefix;

  public:
    typedef std::deque<std::string> StringList;

    FormatLog(std::ostream& target, const std::string& prefix = "");

    /* formats and returns.  does not apply prefix */
    static std::string format(const std::string& fmt,
                              const StringList& args);

    /* formats and prints with the prefix */
    void               pformat(const std::string& fmt,
                               const StringList& args) const;

    /* regular ostream-like, no prefix */
    template<typename T>
    FormatLog& operator<<(const T& v);

    /* The main interface. */
    template<typename First, typename... Rest>
    void operator()(const First& first, Rest... rest);

  private:
    /* for strings and const char*, we consider the first arg the format string */
    void auto_pformat(const std::string& first, const StringList& rest) const;
    void auto_pformat(const char* first, const StringList& rest) const;

    /* for others, we treat it like a plain object */
    template<typename T>
    void auto_pformat(const T& first,
                      const StringList& rest) const;


    /* Turn things into strings */
    template<typename T>
    std::string stringize(const T& v) const;

    template<typename First>
    void collect_args(const First& first,
                      StringList& collector);

    template<typename First, typename Head>
    void collect_args(const First& first,
                      StringList& collector,
                      const Head& head);

    template<typename First, typename Head, typename... Rest>
    void collect_args(const First& first,
                      StringList& collector,
                      const Head& head,
                      Rest... rest);
  };

  
  template<typename T>
  FormatLog& FormatLog::operator<<(const T& v)
  {
    target << v;
    return *this;
  }

  /* non-format string case, use a zero-length string. */
  template<typename T>
  inline void FormatLog::auto_pformat(const T& first,
                                      const StringList& rest) const
  {
    StringList tmp(rest);
    tmp.push_front(stringize(first));
    pformat("", tmp);
  }


  inline void FormatLog::auto_pformat(const std::string& first,
                                      const StringList& rest) const
  {
    pformat(first, rest);
  }


  inline void FormatLog::auto_pformat(const char* first,
                                      const StringList& rest) const
  {
    pformat(std::string(first), rest);
  }


  template<typename T>
  inline std::string FormatLog::stringize(const T& v) const
  {
    return (std::stringstream() << v).str();
  }

  /* terminal case, we've collected everything */
  template<typename First>
  inline void FormatLog::collect_args(const First& first,
                                      StringList& collector)
  {
    auto_pformat(first, collector);
  }

  /* last case with an argument */
  template<typename First, typename Head>
  inline void FormatLog::collect_args(const First& first,
                                      StringList& collector,
                                      const Head& head)
  {
    collector.push_back(stringize(head));
    collect_args<First>(first, collector);
  }

  /* general > 2 collector */
  template<typename First, typename Head, typename... Rest>
  inline void FormatLog::collect_args(const First& first,
                                      StringList& collector,
                                      const Head& head,
                                      Rest... rest)
  {
    collector.push_back(stringize(head));
    collect_args<First, Rest...>(first, collector, rest...);
  }

  template<typename First, typename... Rest>
  inline void FormatLog::operator()(const First& first,
                                    Rest... rest)
  {
    StringList collector;
    collect_args<First, Rest...>(first, collector, rest...);
  }

  template<typename... Rest>
  std::string format(Rest... rest)
  {
    std::ostringstream ss;
    (FormatLog(ss, ""))(rest...);
    return ss.str();
  }

}
#endif
