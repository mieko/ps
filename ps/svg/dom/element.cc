#include "element.hh"
#include "../parse-util.hh"

#include <cassert>

namespace Ps {
  namespace Svg {

    Element::~Element()
    {
      for (auto& it: children()) {
        delete it;
      }
    }

    bool Element::is_container() const
    {
      return false;
    }

    const ChildList& Element::children() const
    {
      static ChildList no_children;
      return no_children;
    }

    bool Element::unknown_child_node(Document*, xmlTextReader* xr)
    {
      skip_tree(xr);
      return false;
    }

    void Element::collect_child_nodes(Document* d, xmlTextReader* xr)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);

      if (! empty_element(xr)) {
        while (read_node(xr) == 1) {
          if (node_type(xr) == XML_READER_TYPE_ELEMENT) {
            unknown_child_node(d, xr);
          } else if (node_type(xr) == XML_READER_TYPE_END_ELEMENT) {
            return;
          }
        }
      }
    }

    void Element::read(Document*, xmlTextReader* xr, const CssStyle*)
    {
      assert(xmlTextReaderNodeType(xr) == XML_READER_TYPE_ELEMENT);
      read_attr(xr, "id", &id);
    }

    const svg_prop_base* Element::property_ref(SvgProperty) const
    {
      return 0;
    }
  }
}
