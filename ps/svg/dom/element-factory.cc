#include "element-factory.hh"
#include "../xmlstring.hh"

#include "container.hh"
#include "shape-element.hh"

#include <utility>
#include <cassert>
#include <libxml/xmlreader.h>
#include <cstdio>

namespace Ps {
  namespace Svg {

    /* This was moved here after various re-linkings fucked up static object
     * construction order.  It's not worth it. */
    ElementFactory::ctor_map_type& ctor_map()
    {
      static ElementFactory::ctor_map_type r;
      static bool constructed = false;

      if (! constructed) {
        constructed = true;
        ElementFactory::register_ctor("g", GroupElement::spawn_for_node);
        ElementFactory::register_ctor<RectElement>("rect");
        ElementFactory::register_ctor<CircleElement>("circle");
        ElementFactory::register_ctor<EllipseElement>("ellipse");
        ElementFactory::register_ctor<LineElement>("line");
        ElementFactory::register_ctor<PolylineElement>("polyline");
        ElementFactory::register_ctor<PolygonElement>("polygon");
        ElementFactory::register_ctor<PathElement>("path");
      }

      return r;
    }

    void ElementFactory::register_ctor(const std::string& s,
                                        ctor_function* fn)
    {
      assert(! has_ctor(s));
      ctor_map().insert(make_pair(s, fn));
    }

    ElementFactory::ctor_function*
    ElementFactory::get_ctor(const std::string& s)
    {
      ctor_map_type::const_iterator it = ctor_map().find(s);
      if (it == end(ctor_map()))
        return 0;
      else
        return it->second;
    }

    bool ElementFactory::has_ctor(const std::string& s)
    {
      return get_ctor(s) != nullptr;
    }

    bool ElementFactory::element_has_ctor(xmlTextReader* xr)
    {
      assert(xmlTextReaderNodeType(xr) == XML_READER_TYPE_ELEMENT);
      return get_ctor(std::string(xmlstring(xmlTextReaderConstName(xr))));
    }

    GraphicElement* ElementFactory::spawn(const std::string& s,
                                          Document* doc,
                                          xmlTextReader* xr)
    {
      ctor_function* fn = get_ctor(s);
      assert(fn != nullptr);
      return (*fn)(doc, xr);
    }

    GraphicElement* ElementFactory::spawn_from_node(Document* d,
                                                    xmlTextReader* xr)
    {
      assert(xmlTextReaderNodeType(xr) == XML_READER_TYPE_ELEMENT);
      std::string name = std::string(xmlstring(xmlTextReaderConstName(xr)));

      if (ctor_function* fn = get_ctor(name)) {
        return (*fn)(d, xr);
      }

      return 0;
    }

  }
}


