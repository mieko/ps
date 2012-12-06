#ifndef PS_SVG_PARSE_ERROR_HH
#define PS_SVG_PARSE_ERROR_HH

#include <stdexcept>
#include <string>

namespace Ps {
  namespace Svg {

    class ParseError: public ::std::runtime_error
    {
    public:
      ParseError()
       : ::std::runtime_error("parse error") {}

      explicit ParseError(const std::string& s)
       : ::std::runtime_error(s) {}
    };

  }
}

#endif
