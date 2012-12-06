#include "../xmlstring.hh"
#include "graphic-element.hh"
#include "document.hh"
#include "shape-element.hh"
#include "container.hh"
#include "element-factory.hh"
#include "../types/css-style.hh"
#include "../parse-util.hh"

#include <cassert>
#include <map>
#include <string>
#include <utility>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {
    const svg_prop_base* GraphicElement::property_ref(SvgProperty k) const
    {
      switch (k) {
        case COLOR:             return &color;
        case DISPLAY:           return &display;
        case FILL:              return &fill_paint;
        case FILL_RULE:         return &fill_rule;
        case FILL_OPACITY:      return &fill_opacity;
        case OPACITY:           return &opacity;
        #if PS_ENABLE_SVG_STROKE
        case STROKE:            return &stroke_paint;
        case STROKE_DASHARRAY:  return &stroke_dasharray;
        case STROKE_DASHOFFSET: return &stroke_dashoffset;
        case STROKE_LINECAP:    return &stroke_linecap;
        case STROKE_LINEJOIN:   return &stroke_linejoin;
        case STROKE_MITERLIMIT: return &stroke_miterlimit;
        case STROKE_OPACITY:    return &stroke_opacity;
        case STROKE_WIDTH:      return &stroke_width;
        #endif
        case VISIBILITY:        return &visibility;
        case STOP_COLOR:
        case STOP_OPACITY:
        default:
          return Element::property_ref(k);
      }
    }

    const Desc& GraphicElement::desc() const
    {
      if (descp) {
        return *descp;
      } else {
        static Desc default_desc;
        return default_desc;
      }
    }

    void GraphicElement::set_transform(const Transform& in)
    {
      if (! transformp)
        this->transformp = new Transform(in);
      else
        *transformp = in;
    }

    const Transform& GraphicElement::transform() const
    {
      if (transformp) {
        return *transformp;
      } else {
        static Transform default_transform;
        return default_transform;
      }
    }

    bool GraphicElement::unknown_child_node(Document* d, xmlTextReader* xr)
    {
      if (node_name(xr) == "desc") {
        xmlstring data(xmlTextReaderReadString(xr));
        if (data) {
          try {
            this->descp = new Desc(from_string<Desc>(
                                    std::string(data.c_str())));
          } catch (const ParseError&) {
            /* pass */
          }

          skip_tree(xr);
          return true;
        }
      }

      return Element::unknown_child_node(d, xr);
    }

    void GraphicElement::read(Document* d,
                              xmlTextReader* xr,
                              const CssStyle* css_style)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);

      const CssStyle& style = css_style ? *css_style : get_style(xr);
      Element::read(d, xr, css_style);

      read_attr(xr, style, &this->display);
      read_attr(xr, style, &this->visibility);
      read_attr(xr, style, &this->color);
      read_attr(xr, style, &this->fill_paint);
      read_attr(xr, style, &this->fill_opacity);
      read_attr(xr, style, &this->fill_rule);
      read_attr(xr, style, &this->opacity);

      #if PS_ENABLE_SVG_STROKE
      read_attr(xr, style, &this->stroke_paint);
      read_attr(xr, style, &this->stroke_opacity);
      read_attr(xr, style, &this->stroke_width);
      read_attr(xr, style, &this->stroke_linecap);
      read_attr(xr, style, &this->stroke_linejoin);
      read_attr(xr, style, &this->stroke_miterlimit);
      read_attr(xr, style, &this->stroke_dasharray);
      read_attr(xr, style, &this->stroke_dashoffset);
      #endif

      Transform tmp_transform;
      if (read_attr(xr, style, "transform", &tmp_transform)) {
        this->transformp = new Transform(tmp_transform);
      }

    }

    GraphicElement* GraphicElement::from_xml(Document* d, xmlTextReader* xr)
    {
      if (GraphicElement* result = ElementFactory::spawn_from_node(d, xr)) {
        result->read(d, xr, 0);
        return result;
      } else {
        return 0;
      }
    }

  }
}