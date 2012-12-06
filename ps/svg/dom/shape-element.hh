#ifndef PS_SVG_DOM_SHAPE_ELEMENT_HH
#define PS_SVG_DOM_SHAPE_ELEMENT_HH

#include "graphic-element.hh"
#include "../types/types.hh"
#include "../types/css-style.hh"
#include "../types/path-data.hh"

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class PathData;
    class Document;

    class ShapeElement: public GraphicElement
    {
    public:
      explicit ShapeElement(Document* doc)
       : GraphicElement(doc) {}

      virtual ::Ps::Svg::PathData to_path() const = 0;
    };

    class RectElement: public ShapeElement
    {
    public:
      Length x, y, width, height, rx, ry;

      explicit RectElement(Document* doc)
        : ShapeElement(doc), x(0), y(0),
          width(0, Length::UNDEFINED),
          height(0, Length::UNDEFINED),
          rx(0, Length::UNDEFINED),
          ry(0, Length::UNDEFINED) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;
    };

    class CircleElement: public ShapeElement
    {
    public:
      Length cx, cy, r;

      explicit CircleElement(Document* doc)
        : ShapeElement(doc), cx(0), cy(0),
          r(0, Length::UNDEFINED) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;
    };

    class EllipseElement: public ShapeElement
    {
    public:
      Length cx, cy, rx, ry;

      explicit EllipseElement(Document* doc)
        : ShapeElement(doc), cx(0), cy(0),
          rx(0, Length::UNDEFINED),
          ry(0, Length::UNDEFINED) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;
    };

    class LineElement: public ShapeElement
    {
    public:
      Length x1, y1, x2, y2;

      explicit LineElement(Document* doc)
       : ShapeElement(doc), x1(0), y1(0), x2(0), y2(0) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;
    };

    class PolylineTypeElement: public ShapeElement
    {
    public:
      ListOfPoints points;

      explicit PolylineTypeElement(Document* doc)
       : ShapeElement(doc) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;

      virtual bool is_closed() const = 0;
    };

    class PolylineElement: public PolylineTypeElement
    {
    public:
      explicit PolylineElement(Document* doc)
       : PolylineTypeElement(doc) {}

      virtual bool is_closed() const {
        return false;
      }
    };

    class PolygonElement: public PolylineTypeElement
    {
    public:
      explicit PolygonElement(Document* doc)
       : PolylineTypeElement(doc) {}

      virtual bool is_closed() const {
        return true;
      }
    };

    class PathElement: public ShapeElement
    {
    public:
      PathData d;

      explicit PathElement(Document* doc)
       : ShapeElement(doc) {}

      virtual void read(Document*, xmlTextReader*, const CssStyle*);
      virtual ::Ps::Svg::PathData to_path() const;
    };

  }
}

#endif
