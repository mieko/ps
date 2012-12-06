#ifndef PS_SVG_TYPES_PATH_DATA_HH
#define PS_SVG_TYPES_PATH_DATA_HH

#include <vector>
#include <cstddef>
#include <cassert>
#include <string>
#include <cstring>

#include "../types/types.hh"

namespace Ps {
  namespace Svg {

    /* We go through a lot of effort to make sure path operations
     * are fixed-sized stack object. */
    class PathOp
    {
    public:
      char   op;
      size_t argc;
      Float  argv[7];

      PathOp()
       : op('\0'), argc(0) {}

      PathOp(char op, size_t argc, Float* argva)
        : op(op), argc(argc)
      {
        std::memset(this->argv, 0, sizeof(argv));
        std::memcpy(this->argv, argva, argc * sizeof(Float));
      }

      /* Go with me here. */
      static PathOp make(char op, Float a0 = 0, Float a1 = 0,
                                  Float a2 = 0, Float a3 = 0,
                                  Float a4 = 0, Float a5 = 0,
                                  Float a6 = 0, Float a7 = 0);
      std::string to_string() const;

      bool operator==(const PathOp& rhs) const
      {
        return (op == rhs.op)
                 && (argc == rhs.argc)
                   && (memcmp(argv, rhs.argv, argc * sizeof(*argv))==0);
      }
    };

    class PathData: public ::std::vector<PathOp>
    {
    public:
      PathData()
        : ::std::vector<PathOp>() { }
      std::string to_string() const;
    };

    template<>
    PathData from_string(const std::string&);
  }

}
#endif
