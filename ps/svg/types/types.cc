#include "types.hh"
#include "../parse-error.hh"
#include "../parse-util.hh"
#include "../dom/document.hh"

/* nan/inf defines */
#ifndef _ISOC99_SOURCE
#  define _ISOC99_SOURCE
#endif

#include <utility>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <limits>

namespace Ps {
  namespace Svg {

    template<>
    std::string from_string(const std::string& s)
    {
      return s;
    }

    template<>
    Float from_string(const std::string& s)
    {
      if (s.empty())
        throw ParseError();
      /* note: strtod will handle [+-]inf and +nan  */
      char* endptr = 0;
      double r = std::strtod(s.c_str(), &endptr);
      assert(endptr >= s.c_str());

      if (static_cast<size_t>(endptr - s.c_str()) != s.size())
        throw ParseError();
      return r;
    }

    template<>
    bool from_string(const std::string& s)
    {
      if (s == "1" || s == "true" || s == "yes" || s == "on")
        return true;
      else if (s == "0" || s == "false" || s == "no" || s == "off")
        return false;
      throw ParseError();
    }

    template<>
    unsigned from_string(const std::string& s)
    {
      char* end;
      unsigned result = std::strtoul(s.c_str(), &end, 0);
      if (end != s.c_str() + s.size())
        throw ParseError();
      return result;
    }

    template<>
    int from_string(const ::std::string& s)
    {
      char* end;
      unsigned result = std::strtol(s.c_str(), &end, 0);
      if (end != s.c_str() + s.size())
        throw ParseError();
      return result;
    }

    /* proxy to the actuals */
    template<>
    unsigned short from_string(const std::string& s)
    {
      typedef std::numeric_limits<unsigned short> limit;
      unsigned tmp = from_string<unsigned>(s);
      if (tmp > limit::max())
        throw ParseError();
      return tmp;
    }

    /* proxy to the actuals */
    template<>
    short from_string(const std::string& s)
    {
      typedef std::numeric_limits<short> limit;

      int tmp = from_string<int>(s);
      if (tmp > limit::max() || tmp < limit::min())
        throw ParseError();
      return tmp;
    }

    template<>
    OpacityValue from_string<>(const std::string& s)
    {
      return OpacityValue(from_string<Float>(s));
    }

    /* Display */
    template<>
    Display from_string(const std::string& s)
    {
      if (s == "none") {
        return Display(Display::NONE);
      } else if (s == "inline") {
        return Display(Display::INLINE);
      } else if (s == "block") {
        return Display(Display::BLOCK);
      }
      throw ParseError();
    }

    /* Visibility */
    template<>
    Visibility from_string(const std::string& s)
    {
      if (s == "visible") {
        return Visibility(Visibility::VISIBLE);
      } else if (s == "hidden") {
        return Visibility(Visibility::HIDDEN);
      } else if (s == "collapse") {
        return Visibility(Visibility::COLLAPSE);
      }
      throw ParseError();
    }

    /* Length */
    template<>
    Length from_string(const std::string& s)
    {
      size_t off = s.find("%");
      if (off == std::string::npos) {
        return Length(from_string<Float>(s));
      } else {
        return Length(from_string<Float>(s),
                      Length::PERCENT);
      }
    }

    /* Transform */
    template<>
    Transform from_string(const std::string& s)
    {
      /* Currently only supports ONE transform directive */
      double p[6];

      Matrix4 mat4;
      if (sscanf(s.c_str(),
                " matrix ( %le , %le , %le , %le , %le , %le ) ",
                &p[0], &p[1], &p[2], &p[3], &p[4], &p[5]) == 6) {
        mat4 = Matrix4(p[0], p[1], p[2], p[3], p[4], p[5]);
        return Transform(mat4);
      } else if (sscanf(s.c_str(), " translate ( %le , %le ) ",
                                  &p[0], &p[1]) == 2) {
        mat4.translate(Point(p[0], p[1]));
        return Transform(mat4);
      } else if (sscanf(s.c_str(), " scale ( %le , %le ) ",
                                  &p[0], &p[1]) == 2) {
        mat4.scale(p[0], p[1], 1.0);
        return Transform(mat4);
      } else if (sscanf(s.c_str(), " rotate ( %le , %le , %le ) ",
                        &p[0], &p[1], &p[2]) == 3) {
        mat4.translate(p[1], p[2], 0);
        mat4.rotate(p[0]);
        mat4.translate(-p[1], -p[2], 0);
        return Transform(mat4);
      }

      throw ParseError();
    }

    template<>
    std::string to_string(const Transform& transform)
    {
      char buf[1024];
      const Matrix4& m = transform.mat4;
      snprintf(buf, sizeof(buf)-1, "matrix(%f,%f,%f,%f,%f,%f)",
                    m.xx, m.yx, m.xy, m.yy, m.xw, m.yw);
      return std::string(buf);
    }

    bool Transform::operator==(const Transform& rhs) const
    {
      return memcmp(&this->mat4, &rhs.mat4, sizeof(Matrix4)) == 0;
    }


    template<>
    ListOfPoints from_string(const std::string& s)
    {
      /* SVG requires we render polygon and polylines to be rendered up to the
       * first segment containing an error.  This means if we get a parse error
       * somewhere in the string we must still return what we've captured this
       * far.
       *
       * http://www.w3.org/TR/SVG/implnote.html#ErrorProcessing
       */
      ListOfPoints results;
      std::vector<char> storage(begin(s), end(s));
      const char* delim = " ,()";

      char* str = &storage[0];
      char* saveptr;

      while (char* tokx = strtok_r(str, delim, &saveptr)) {
        str = 0;
        if (char* toky = strtok_r(str, delim, &saveptr)) {
          try {
            Float cx = from_string<Float>(tokx);
            Float cy = from_string<Float>(toky);
            /* only push every time we've read two coordinates */
            results.push_back(std::make_pair(cx, cy));
          } catch (const ParseError&) {
            break;
          }
        } else {
          break;
        }
      }

      return results;
    }


    /* IdReference */
    template<>
    IdReference from_string(const std::string& s)
    {
      /* supports only #local-id */
      if (s.empty() || s == "none")
        return IdReference();
      else if (s[0] == '#')
        return IdReference(s.substr(1));

      throw ParseError();
    }

    Element* IdReference::resolve(const Element* leaf)
    {
      return leaf->doc->get_element_by_id(this->id);
    }

    /* Color */
    template<>
    Color from_string(const std::string& s)
    {
      /*  */
      if (s == "black")
        return Color(0.0, 0.0, 0.0);
      else if (s == "white")
        return Color(1.0, 1.0, 1.0);

      /* Supports #rgb, #rrggbb, and rgb(r,g,b)-floats */
      double r,  g,  b;
      unsigned ri, gi, bi;
      if (sscanf(s.c_str(), "#%2x%2x%2x", &ri, &gi, &bi) == 3) {
        r = ri / 255.0;
        g = gi / 255.0;
        b = bi / 255.0;
      } else if (sscanf(s.c_str(), "#%1x%1x%1x", &ri, &gi, &bi) == 3) {
        r = ri / 15.0;  g = gi / 15.0;  b = bi / 15.0;
      } else if (sscanf(s.c_str(), "rgb ( %le , %le , %le )",
                        &r, &g, &b) == 3) {
         r = clamp(r, 0.0, 1.0);
         g = clamp(g, 0.0, 1.0);
         b = clamp(b, 0.0, 1.0);
      } else {
        throw ParseError();
      }
      return Color(r, g, b);
    }

    template<>
    std::string to_string(const Color& c)
    {
      char buf[9];
      /* The floor() lets us round-trip */
      snprintf(buf, sizeof(buf), "#%.02x%.02x%.02x",
               static_cast<unsigned>(floor(255.0 * c.r())),
               static_cast<unsigned>(floor(255.0 * c.g())),
               static_cast<unsigned>(floor(255.0 * c.b())));
      return std::string(buf);
    }


  }
}
