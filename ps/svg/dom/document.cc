#include "document.hh"
#include "layer-element.hh"
#include "gradient.hh"
#include "graphic-element.hh"
#include "element-factory.hh"

#include "../xmlstring.hh"
#include "../parse-util.hh"
#include "../types/types.hh"

#include <cassert>
#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {

    template<typename T, typename Dealloc=void (*)(T)>
    struct ScopeDealloc
    {
      ScopeDealloc(T ptr, Dealloc dealloc)
        : ptr(ptr), dealloc(dealloc) {}

      ~ScopeDealloc()
      {
        (*dealloc)(ptr);
      }

    private:
      T ptr;
      Dealloc dealloc;
    };

    Document::Document(const std::string& filename)
      : ContainerElement(this)
    {
      /* This will handle zlib-compressed files automatically. */

      xmlTextReader* xr = xmlReaderForFile(filename.c_str(), "utf8",
                                          XML_PARSE_NOENT |
                                          XML_PARSE_NOBLANKS |
                                          XML_PARSE_NOCDATA);
      ScopeDealloc<xmlTextReader*> kill_xr(xr, xmlFreeTextReader);

      if (xr == 0)
        throw ParseError("couldnt open file");

      /* move to the root element, make sure we're in an svg doc */
      read_node(xr);
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);

      if (node_name(xr) != "svg") {
        throw ParseError("root wasnt svg element ");
      }

      /* for now, make sure there's an xmlns:inkscape */
      if (! node_attr(xr, "xmlns:inkscape")) {
        throw ParseError("document missing xmlns:inkscape");
      }

      if (! (read_attr(xr, "width", &width) &&
            read_attr(xr, "height", &height))) {
        throw ParseError("document does not contain width and height");
      }

      while (read_node(xr) == 1) {
        xmlstring n(node_name(xr));
        if (node_type(xr) == XML_READER_TYPE_END_ELEMENT) {
          /* This is our terminating </svg>, it should be the only
            * END_ELEMENT we see top level if all the node consumers are
            * doing their job. */
          assert(n == "svg");
          break;
        } else if (node_type(xr) == XML_READER_TYPE_ELEMENT) {
          if (n == "defs") {
            parse_defs(xr);
          } else if (ElementFactory::element_has_ctor(xr)) {
            GraphicElement* e = GraphicElement::from_xml(this, xr);
            add_child(e);
            register_id(e);
          } else {
            unknown_child_node(this, xr);
          }
        } else {
          assert(false);
        }
      }
    }

    template<>
    Element* Document::register_id(Element* e)
    {
      id_map[e->id] = e;

      if (LayerElement* layer = dynamic_cast<LayerElement*>(e)) {
        layers.push_back(layer);
      }

      return e;
    }

    Element* Document::get_element_by_id(const std::string& s) const
    {
      std::map<std::string, Element*>::const_iterator it  = id_map.find(s);
      return it == end(id_map) ? 0 : it->second;
    }

    LayerElement* Document::get_layer(const std::string& s) const
    {
      for (auto it: layers) {
        if (it->label == s) {
          return it;
        }
      }
      return 0;
    }

    void Document::add_gradient(Svg::Element* e)
    {
      gradients.push_back(e);
    }

    Document::~Document()
    {
      for (auto it: gradients) {
        delete it;
      }
    }

    void Document::parse_defs(xmlTextReader* xr)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
      assert(xmlstring(node_name(xr)) == "defs");

      if (empty_element(xr))
        return;

      while (read_node(xr) == 1) {
        if (node_type(xr) == XML_READER_TYPE_END_ELEMENT) {
          assert(xmlstring(node_name(xr)) == "defs");
          break;
        }

        assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
        xmlstring name(node_name(xr));

        if (name == "linearGradient" || name == "radialGradient") {
          assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
          Gradient* g = Gradient::from_xml(this, xr);
          register_id(g);
          add_gradient(g);
        } else {
          unknown_child_node(this, xr);
        }
      }
    }

  }
}

