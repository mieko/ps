#include "css-style.hh"
#include "xmlstring.hh"

#include <cctype>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {
    namespace {

      void eat_until(const char*& p, char c)
      {
        while (*p && *p != c)
          ++p;
      }

      void eat_if(const char*& p, char c)
      {
        if (*p && *p == c)
          ++p;
      }
    }

    void CssStyle::parse_css_style(const std::string& s)
    {
      /* sscanf won't give us the number of characters it ate, so we let it
       * eat what it can, then walk our way through it. */
      const char* off = s.c_str();
      char key[64];
      char value[128];
      while (*off) {
        if (sscanf(off, " %63[a-zA-Z0-9-] : %127[^;] ; ", key, value) == 2) {
          /* awesome! */
          insert(value_type(key, value));

          eat_until(off, ':');
          eat_until(off, ';');
          eat_if(off, ';');
        } else {
          /* invalid: reset on next ; */
          eat_until(off, ';');
          eat_if(off, ';');
        }
      }
    }

    CssStyle get_style(xmlTextReader* xr)
    {
      xmlstring attr(xmlTextReaderGetAttribute(xr, (const xmlChar*)"style"));
      if (! attr)
        return CssStyle();
      return CssStyle(std::string(attr.c_str()));
    }

  }
}
