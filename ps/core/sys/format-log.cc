#include "format-log.hh"

namespace Ps {

  FormatLog::FormatLog(std::ostream& target, const std::string& prefix)
   : target(target), prefix(prefix)
  {
    ;
  }


  std::string FormatLog::format(const std::string& fmt,
                                const StringList& args)
  {
    size_t off = 0;
    std::string out;

    for (size_t i = 0; i != fmt.size(); ++i)  {
      char c = fmt[i];
      if (c == '%') {
        if (i + 1 != fmt.size() && fmt[i+1] == '%') {
          out += '%';
          ++i;
        } else {
          out += (off >= args.size() ? "%" : args.at(off++));
        }
      } else {
        out += c;
      }
    }

    /* Just print any remaining args.  */
    for (size_t rest = off; rest != args.size(); ++rest)
      out += " " + args.at(rest);
    return out;
  }


  void FormatLog::pformat(const std::string& fmt,
                          const StringList& args) const
  {
    if (! prefix.empty()) {
      target << "[" << prefix << "]: ";
    }
    
    target << format(fmt, args) << "\n";
    target.flush();
  }

}