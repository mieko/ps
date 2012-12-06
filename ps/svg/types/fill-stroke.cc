#include "fill-stroke.hh"
#include "../parse-error.hh"
#include "../parse-util.hh"
#include "../dom/graphic-element.hh"

#include <cstring>
#include <cstdio>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {

    template<>
    FillRule from_string(const std::string& s)
    {
      if (s == "nonzero")
        return FillRule(FillRule::NON_ZERO);
      else if (s == "evenodd")
        return FillRule(FillRule::EVEN_ODD);
      throw ParseError();
    }

    template<>
    Paint from_string(const std::string& s)
    {
      if (s == "none") {
        return Paint(Paint::NONE);
      } else if (s == "currentColor") {
        return Paint(Paint::CURRENT_COLOR);
      } else {
        /* Try to read as color */
        try {
          return Paint(from_string<Color>(s));
        } catch(const ParseError&) {
          /* pass */
        }

        /* Now a gradient/paintserver reference */
        try {
          char buf[255];
          if (sscanf(s.c_str(), " url( %254[^) ] ) ", buf) == 1) {
            return Paint(from_string<IdReference>(buf));
          }
        } catch(const ParseError&) {
          /* pass */
        }
      }

      throw ParseError();
    }

    #if PS_ENABLE_SVG_STROKE
    template<>
    StrokeLinecap from_string(const std::string& s)
    {
      if (s == "butt")
        return StrokeLinecap(StrokeLinecap::BUTT);
      else if (s == "round")
        return StrokeLinecap(StrokeLinecap::ROUND);
      else if (s == "square")
        return StrokeLinecap(StrokeLinecap::ROUND);

      throw ParseError();
    }

    template<>
    StrokeLinejoin from_string(const std::string& s)
    {
      if (s == "miter")
        return StrokeLinejoin(StrokeLinejoin::MITER);
      else if (s == "round")
        return StrokeLinejoin(StrokeLinejoin::ROUND);
      else if (s == "bevel")
        return StrokeLinejoin(StrokeLinejoin::BEVEL);

      throw ParseError();
    }

    template<>
    StrokeDasharray from_string(const std::string& s)
    {
      if (s.empty() || s == "none")
        return StrokeDasharray(StrokeDasharray::NONE);

      /* Build the StrokeDasharray */
      std::vector<Length> values;
      std::vector<char> storage(begin(s), end(s));

      char* str = &storage[0];
      char* saveptr;

      while (char* tok = strtok_r(str, " ,", &saveptr)) {
        str = 0;
        /* from_string<Length> will take care of throwing
         * on invalid values for us. */
        values.push_back( from_string<Length>(tok) );
      }

      return StrokeDasharray(values);
    }
    #endif

  }
}
