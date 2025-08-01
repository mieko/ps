#include "path-data.hh"
#include "../parse-error.hh"

#include <cassert>
#include <cctype>
#include <cstdlib>
#include <cstdio>

namespace Ps {
  namespace Svg {

    namespace {
      bool is_path(char c)
      {
        switch (tolower(c)) {
          case 'm': case 'z': case 'l': case 'h': case 'v':
          case 'c': case 's': case 'q': case 't': case 'a':
            return true;
          default:
            return false;
        }
      }

      bool is_absolute(char c)
      {
        assert(is_path(c));
        return c != tolower(c);
      }

      void eat_spaces(const char*& s)
      {
        if (*s == 0) {
          return;
        }

        while (*s != '\0' && (isspace((int)*s) || *s == ',')) {
          ++s;
        }
      }

      bool read_float(const char*& s, Float* d)
      {
        eat_spaces(s);

        if (*s == 0 || is_path(*s)) {
          return false;
        }

        char* end;

        *d = strtod(s, &end);

        if (*d == 0.0 && s == end) {
          return false;
        }

        s = end;
        return true;
      }

      size_t read_floats(size_t n, const char*& sp, Float* d)
      {
        for (size_t i = 0; i != n; ++i) {
          if (! read_float(sp, d)) {
            return i;
          } else {
            ++d;
          }
        }
        return n;
      }

      /* Reads one pathop command and pushes it into dest.  Note that
      * one command can push more than one PathOp due to repeated characters,
      * conversions, etc */
      bool read_pathop(const char*& s, bool first, PathData* dest)
      {
        if (*s == 0) {
          return false;
        }

        assert(is_path(*s));
        /* we use this as a buffer throughout. */
        PathOp buf;
        buf.op = *s++;

        bool absolute = is_absolute(buf.op);
        bool ok = false;
        eat_spaces(s);

        switch (tolower(buf.op)) {
          case 'm': {
            /* If first element in a path is 'm', it is forced to 'M'. */
            if (first)
              buf.op = 'M';
            if (read_floats(2, s, buf.argv) == 2) {
              ok = true;
              buf.argc = 2;
              dest->push_back(buf);
            }

            /* read extra coordinates, two at a time, for implicit lineto */
            for (; ok; ) {
              size_t got = read_floats(2, s, buf.argv);
              if (got == 2) {
                ok = true;
                buf.op = absolute ? 'L' : 'l';
                buf.argc = 2;
                dest->push_back(buf);
              } else {
                ok = (got == 0);
                break;
              }
            }
            break;
          }

          case 'z': {
            ok = true;
            buf.argc = 0;
            dest->push_back(buf);
            break;
          }

          case 'l': {
            while (read_floats(2, s, buf.argv) == 2) {
              ok = true;
              buf.argc = 2;
              dest->push_back(buf);
            }
            break;
          }

          case 'h':
          case 'v': {
            while (read_float(s, buf.argv)) {
              ok = true;
              buf.argc = 1;
              dest->push_back(buf);
            }
            break;
          }

          case 'c': {
            while (read_floats(6, s, buf.argv) == 6) {
              ok = true;
              buf.argc = 6;
              dest->push_back(buf);
            }
            break;
          }

          case 's': {
            while (read_floats(4, s, buf.argv) == 4) {
              ok = true;
              buf.argc = 4;
              dest->push_back(buf);
            }
            break;
          }

          case 'q': {
            while (read_floats(4, s, buf.argv) == 4) {
              ok = true;
              buf.argc = 4;
              dest->push_back(buf);
            }
            break;
          }

          case 't': {
            while (read_floats(2, s, buf.argv) == 2) {
              ok = true;
              buf.argc = 2;
              dest->push_back(buf);
            }
            break;
          }

          case 'a': {
            while (read_floats(7, s, buf.argv) == 7) {
              /* The read is only valid if the two flags are 0 or 1. */
              if ((buf.argv[3] == 0.0 || buf.argv[3] == 1.0) &&
                  (buf.argv[4] == 0.0 || buf.argv[4] == 1.0)) {
                ok = true;
                buf.argc = 7;
                dest->push_back(buf);
              }
            }
            break;
          }
          default:
            assert(false);
        }
        return ok;
      }
    }


    PathOp PathOp::make(char op, Float a0, Float a1, Float a2, Float a3,
                                 Float a4, Float a5, Float a6, Float a7)
    {
      Float tmp[] = {a0, a1, a2, a3, a4, a5, a6, a7};
      assert(is_path(op));

      size_t argc = 0;
      switch (std::tolower(op)) {
        case 'm': argc = 2; break;
        case 'z': argc = 0; break;
        case 'l': argc = 2; break;
        case 'h': argc = 1; break;
        case 'v': argc = 1; break;
        case 'c': argc = 6; break;
        case 's': argc = 4; break;
        case 'q': argc = 4; break;
        case 't': argc = 2; break;
        case 'a': argc = 7; break;
        default:
          assert(false);
      }

      return PathOp(op, argc, tmp);
    }

    std::string PathOp::to_string() const
    {
      char buf[256];
      char* p = buf;
      p += snprintf(p, sizeof(buf)-(p-buf), "%c", this->op);

      for (size_t i = 0; i != argc; i++)
        p += snprintf(p, sizeof(buf)-(p-buf), " %.4lg", this->argv[i]);

      return std::string(buf);
    }

    std::string PathData::to_string() const
    {
      std::string s;
      for (const_iterator it = begin(); it != end(); ++it) {
        s += it->to_string();
        if (it + 1 != end())
          s += ", ";
      }

      return s;
    }

    /* We're required to return up until the first error, so this won't raise.
     * so partial paths can be returned */
    template<>
    PathData from_string(const std::string& str)
    {
      PathData result;
      bool first = true;
      const char* s = str.c_str();
      while (*s) {
        eat_spaces(s);
        if (! is_path(*s)) {
          break;
        }
        if (! read_pathop(s, first, &result)) {
          break;
        }
        first = false;
      }
      return result;
    }


  }
}
