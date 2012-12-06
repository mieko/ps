#ifndef PS_SVG_TYPES_FILL_STROKE_HH
#define PS_SVG_TYPES_FILL_STROKE_HH

#include "types.hh"
#include "css-style.hh"

#include <string>
#include <vector>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class GraphicElement;

    class Opacity: public OpacityValue
    {
    public:
      Opacity()
       : OpacityValue(1.0) {}
    };

    class Paint
    {
    public:
      typedef Paint core_type;
      enum Type {
        NONE = 0,
        CURRENT_COLOR,
        COLOR,
        URI
      } type;

      Color       color;
      IdReference uri;

      Paint()
       : type(NONE) {}

      explicit Paint(const Color& color_)
       : type(COLOR), color(color_) {}

      explicit Paint(const IdReference& id_ref)
       : type(URI), uri(id_ref) {}

      explicit Paint(Type type)
       : type(type) {}
    };

    template<>
    Paint from_string(const std::string&);

    class FillPaint: public Paint
    {
    public:
      FillPaint()
       : Paint(Color(0,0,0)) {}
    };

    class FillOpacity: public OpacityValue
    {
    public:
      FillOpacity()
       : OpacityValue(1.0) {}
    };

    class FillRule
    {
    public:
      enum Type {
        NON_ZERO,
        EVEN_ODD
      } type;

      explicit FillRule(Type type = NON_ZERO)
       : type(type) {}
    };

    template<>
    FillRule from_string(const std::string&);


    #if PS_ENABLE_SVG_STROKE
    class StrokePaint: public Paint
    {
    public:
      StrokePaint()
       : Paint(Paint::NONE) {}
    };

    class StrokeMiterlimit: public Length
    {
    public:
      StrokeMiterlimit()
       : Length(4) {}
    };

    class StrokeOpacity: public OpacityValue
    {
    public:
      StrokeOpacity()
       : OpacityValue(1.0) {}
    };

    class StrokeWidth: public Length
    {
    public:
      StrokeWidth()
       : Length(1.0) {}
    };

    class StrokeLinecap
    {
    public:
      enum Type {
        BUTT,
        ROUND,
        SQUARE
      } type;

      explicit StrokeLinecap(Type type=BUTT)
        : type(type) {}
    };
    template<>
    StrokeLinecap from_string(const std::string&);

    class StrokeLinejoin
    {
    public:
      enum  Type {
        MITER,
        ROUND,
        BEVEL
      } type;

      explicit StrokeLinejoin(Type type = MITER)
       : type(type) {}
    };
    template<>
    StrokeLinejoin from_string(const std::string&);

    class StrokeDasharray
    {
    public:
      enum Type {
        NONE,
        VALUES
      } type;

      std::vector<Length> values;

      StrokeDasharray()
       : type(NONE) {}

      explicit StrokeDasharray(const std::vector<Length>& values)
       : type(VALUES), values(values) {}

      explicit StrokeDasharray(Type type)
       : type(type) {}
    };
    template<>
    StrokeDasharray from_string(const std::string&);
    #endif
  }
}

#endif
