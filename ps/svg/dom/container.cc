#include "container.hh"
#include "layer-element.hh"
#include "element-factory.hh"
#include "document.hh"
#include "../xmlstring.hh"
#include "../parse-util.hh"

#include <cassert>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {

    ContainerElement::~ContainerElement()
    {
      for (auto& it: children_)
        delete it;
    }

    void ContainerElement::read(Document* d, xmlTextReader* xr,
                                const CssStyle* css_style)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
      assert(node_name(xr) == "g");

      const CssStyle& style = css_style ? *css_style : get_style(xr);
      GraphicElement::read(d, xr, &style);

      xmlstring cname(node_name(xr));
      xmlstring eid(node_attr(xr, "id"));

      if (! empty_element(xr)) {
        while (read_node(xr) == 1) {
          if (node_type(xr) == XML_READER_TYPE_END_ELEMENT) {
            assert(node_name(xr) == cname);
            return;
          } else if (node_type(xr) == XML_READER_TYPE_ELEMENT) {
            if (ElementFactory::element_has_ctor(xr)) {
              GraphicElement* e = GraphicElement::from_xml(d, xr);
              add_child(e);
              d->register_id(e);
            } else {
              unknown_child_node(d, xr);
            }
          }
        }
      }
    }

    bool ContainerElement::is_container() const
    {
      return true;
    }

    const ChildList& ContainerElement::children() const
    {
      return children_;
    }

    void ContainerElement::add_child(Element* e)
    {
      children_.push_back(e);
      e->parent = this;
    }

    GraphicElement* GroupElement::spawn_for_node(Document* d,
                                                 xmlTextReader* xr)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
      assert(node_name(xr) == "g");

      if (node_attr(xr, "inkscape:groupmode") == "layer")
        return new LayerElement(d);
      else
        return new GroupElement(d);
    }

  }
}
