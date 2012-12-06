#ifndef PS_SVG_TYPES_CSS_STYLE_HH
#define PS_SVG_TYPES_CSS_STYLE_HH

#include <string>
#include <map>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class CssStyle: public std::map<std::string, std::string>
    {
    public:
      CssStyle()
       : std::map<std::string, std::string>() {}

      explicit CssStyle(const std::string& s)
        : std::map<std::string, std::string>()
      {
        parse_css_style(s);
      }

    protected:
      void parse_css_style(const std::string& s);
    };

    CssStyle get_style(xmlTextReader* xr);
  }
}

#endif
