#include "gradient.hh"
#include "document.hh"
#include "../xmlstring.hh"
#include "../parse-util.hh"

#include <cassert>
#include <memory>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {
    GradientStop GradientStop::from_xml(Document*, xmlTextReader* xr)
    {
      assert(xmlTextReaderNodeType(xr) == XML_READER_TYPE_ELEMENT);
      assert(node_name(xr) == "stop");
      assert(empty_element(xr));

      GradientStop result;
      CssStyle st = get_style(xr);

      read_attr(xr, st, "offset", &result.offset);
      read_attr(xr, st, "stop-color", &result.stop_color);
      read_attr(xr, st, "stop-opacity", &result.stop_opacity);
      return result;
    }

    void Gradient::read(Document* d,
                        xmlTextReader* xr,
                        const CssStyle* st)
    {
      Element::read(d, xr, st);

      read_attr(xr, "xlink:href", &xlink_href);
      read_attr(xr, "gradientTransform", &gradient_transform);
      read_attr(xr, "gradientUnits",     &gradient_units);

      xmlstring name = node_name(xr);
      if (! empty_element(xr)) {
        while (read_node(xr) == 1) {
          xmlstring cname(node_name(xr));
          if (node_type(xr) == XML_READER_TYPE_END_ELEMENT) {
            /* </whateverGradient> is the only end tag we should see. */
            assert(cname == name);
            break;
          }

          assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
          if (cname == "stop") {
            /* We don't register gradient stops with the document */
            stops.push_back(GradientStop::from_xml(d, xr));
          } else {
            unknown_child_node(d, xr);
          }
        }
      }
    }

    void LinearGradient::read(Document* d, xmlTextReader* xr,
                              const CssStyle* st)
    {
      read_attr(xr, "x1", &x1); read_attr(xr, "y1", &y1);
      read_attr(xr, "x2", &x2); read_attr(xr, "y2", &y2);
      Gradient::read(d, xr, st);
    }

    void RadialGradient::read(Document* d, xmlTextReader* xr,
                              const CssStyle* st)
    {
      read_attr(xr, "cx", &cx); read_attr(xr, "cy", &cy);
      read_attr(xr, "fx", &fx); read_attr(xr, "fy", &fy);
      read_attr(xr, "r",  &r);
      Gradient::read(d, xr, st);
    }

    Gradient* Gradient::from_xml(Document* d, xmlTextReader* xr)
    {
      assert(node_name(xr) == XML_READER_TYPE_ELEMENT);

      xmlstring name(node_name(xr));
      assert(name == "linearGradient" || name == "radialGradient");

      Gradient* g = 0;

      if (name == "linearGradient") {
        g = new LinearGradient(d);
      } else if (name == "radialGradient") {
        g = new RadialGradient(d);
      }

      g->read(d, xr, 0);
      return g;
    }


    template<>
    GradientUnits from_string(const std::string& s)
    {
      if (s == "userSpaceOnUse") {
        return GradientUnits(GradientUnits::USER_SPACE_ON_USE);
      } else if (s == "objectBoundingBox") {
        return GradientUnits(GradientUnits::OBJECT_BOUNDING_BOX);
      }
      throw ParseError();
    }

  }
}