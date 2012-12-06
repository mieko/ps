#ifndef PS_SVG_TYPES_DESC_HH
#define PS_SVG_TYPES_DESC_HH

#include "../parse-util.hh"

#include <string>

namespace Ps {
  namespace Svg {

    /* for /g[groupmode=level]/desc, its read differently
     * in container.cc  */
    class DescShape
    {
    public:
      enum Type {
        BOX,
        HULL,
        CIRCLE,
        OUTLINE
      } type;

      DescShape()
       : type(OUTLINE) {}

      DescShape(Type type)
       : type(type) {}
    };
    template<>
    DescShape from_string(const std::string&);

    class DescRender
    {
    public:
      enum Type {
        AUTO,
        RASTER,
        GL,
        NONE
      } type;

      DescRender()
       : type(AUTO) {}

      DescRender(Type type)
       : type(type) {}
    };
    template<>
    DescRender from_string(const std::string&);


    class Desc
    {
    public:
      bool           physical;
      Float          friction;
      bool           fixed;
      DescShape      shape;
      Float          simplify;
      Float          density;
      Float          restitution;

      unsigned short collide_flags;
      unsigned short collide_mask;
      std::string    joint;

      DescRender     render;
      Float          depth;
      Float          visual_tolerance;

      bool           eyes;
      bool           poi;

      Desc();
      ~Desc();
    };

    template<>
    Desc from_string(const std::string&);
  }
}

#endif

