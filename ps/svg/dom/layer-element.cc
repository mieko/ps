#include "layer-element.hh"
#include "document.hh"

namespace Ps {
  namespace Svg {

    Size LayerElement::declared_size() const
    {
      assert(doc);
      return doc->declared_size();
    }

    void LayerElement::read(Document* d,
                            xmlTextReader* xr,
                            const CssStyle* css_style)
    {
      read_attr(xr, "inkscape:label", &label);
      ContainerElement::read(d, xr, css_style);
    }

    bool LayerElement::unknown_child_node(Document* d, xmlTextReader* xr)
    {
      if (node_name(xr) == "desc") {
        xmlstring data(xmlTextReaderReadString(xr));
        if (data) {
          CssStyle css(std::string(data.c_str()));
          read_attr(0, css, "depth", &depth);
          GraphicElement::unknown_child_node(d, xr);
          return true;
        }
      }
      return Element::unknown_child_node(d, xr);
    }
  }
}