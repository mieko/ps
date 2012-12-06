#ifndef PS_SVG_DOM_GRADIENT_HH
#define PS_SVG_DOM_GRADIENT_HH

#include <string>
#include <vector>

#include "../types/types.hh"
#include "element.hh"

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Document;

    class GradientStop
    {
    public:
      Length      offset;
      StopColor   stop_color;
      StopOpacity stop_opacity;

      GradientStop()
       : offset(), stop_color(), stop_opacity() {}

      static GradientStop from_xml(Document*, xmlTextReader*);
    };

    class SpreadMethod
    {
    public:
      enum Type {
        PAD,
        REFLECT,
        REPEAT
      } type;

      SpreadMethod()
       : type(PAD) {}

      explicit SpreadMethod(Type type)
       : type(type) {}
    };

    class GradientUnits
    {
    public:
      enum Type {
        USER_SPACE_ON_USE,
        OBJECT_BOUNDING_BOX
      } type;

      GradientUnits()
      : type(OBJECT_BOUNDING_BOX) {}

      explicit GradientUnits(Type type)
      : type(type) {}
    };

    class Gradient: public Element
    {
    public:
      SpreadMethod  spread_method;
      GradientUnits gradient_units;
      Transform     gradient_transform;
      IdReference   xlink_href;

      std::vector<GradientStop> stops;

      explicit Gradient(Document* doc)
       : Element(doc), spread_method(), gradient_units(),
        gradient_transform() {}

      virtual const char* tag() const { return "Gradient"; }

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      static Gradient* from_xml(Document*, xmlTextReader* xr);

      void add_stop(const GradientStop& stop) {
        stops.push_back(stop);
      }
    };

    class LinearGradient: public Gradient
    {
    public:
      Length x1, y1, x2, y2;

      explicit LinearGradient(Document* doc)
       : Gradient(doc), x1(0, Length::PERCENT),
                        y1(0, Length::PERCENT),
                        x2(100, Length::PERCENT),
                        y2(100, Length::PERCENT) {}

      virtual void read(Document*, xmlTextReader*,  const CssStyle*);
    };

    class RadialGradient: public Gradient
    {
    public:
      Length cx, cy, r, fx, fy;

      explicit RadialGradient(Document* doc)
       : Gradient(doc), cx(50, Length::PERCENT),
                        cy(50, Length::PERCENT),
                        r(50, Length::PERCENT),
                        fx(0),
                        fy(0) {}

      virtual void read(Document*, xmlTextReader*,  const CssStyle*);
    };

    template<>
    GradientUnits from_string(const std::string& s);

  }
}

#endif
