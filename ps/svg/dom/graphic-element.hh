#ifndef PS_SVG_DOM_GRAPHIC_ELEMENT_HH
#define PS_SVG_DOM_GRAPHIC_ELEMENT_HH

#include <string>

#include "../../geom/size.hh"
#include "element.hh"
#include "../types/types.hh"
#include "../types/fill-stroke.hh"
#include "../types/css-style.hh"
#include "../types/desc.hh"
#include "../svg-prop.hh"

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class PathData;
    class Document;

    class GraphicElement: public Element
    {
    public:
      IdReference                 clip_path;

      svg_prop<COLOR>             color;
      svg_prop<DISPLAY>           display;
      svg_prop<FILL>              fill_paint;
      svg_prop<FILL_OPACITY>      fill_opacity;
      svg_prop<FILL_RULE>         fill_rule;
      svg_prop<OPACITY>           opacity;
      #if PS_SVG_ENABLE_STROKE
      svg_prop<STROKE>            stroke_paint;
      svg_prop<STROKE_DASHARRAY>  stroke_dasharray;
      svg_prop<STROKE_DASHOFFSET> stroke_dashoffset;
      svg_prop<STROKE_LINECAP>    stroke_linecap;
      svg_prop<STROKE_LINEJOIN>   stroke_linejoin;
      svg_prop<STROKE_MITERLIMIT> stroke_miterlimit;
      svg_prop<STROKE_OPACITY>    stroke_opacity;
      svg_prop<STROKE_WIDTH>      stroke_width;
      #endif
      svg_prop<VISIBILITY>        visibility;

      /* these are both large, uninheritable, and rare. */
      Desc*      descp;
      Transform* transformp;

      explicit GraphicElement(Document* doc)
        : Element(doc), descp(0), transformp(0) {}
      virtual ~GraphicElement();

      const Desc&      desc() const;
      void             set_transform(const Transform&);
      const Transform& transform() const;

      virtual Size     declared_size() const;

    public:
      virtual bool unknown_child_node(Document*, xmlTextReader*);
      virtual void read(Document*, xmlTextReader* xr, const CssStyle* style);

      virtual const svg_prop_base* property_ref(SvgProperty k) const;
      static GraphicElement* from_xml(Document*, xmlTextReader* xr);
    };

    inline GraphicElement::~GraphicElement()
    {
      delete descp;
      delete transformp;
    }

    inline Size GraphicElement::declared_size() const
    {
      return Size(0, 0);
    }

  }
}

#endif
