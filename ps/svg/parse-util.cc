#include "parse-util.hh"

namespace Ps {
  namespace Svg {
    /* Returns the next useful node.  */
    int read_node(xmlTextReader* xr, bool req)
    {
      for (;;) {
        int result = xmlTextReaderRead(xr);
        int node_type = result == 1  ? xmlTextReaderNodeType(xr) : 0;
        if (result == 1 &&
              (node_type == XML_READER_TYPE_COMMENT ||
               node_type == XML_READER_TYPE_WHITESPACE)) {
          /* again */
        } else {
          if (result != 1 && req == true)
            throw ParseError("unexpected end of document");
          return result;
        }
      }
    }

    /* The function implements something similar to xmlTextReaderNext, except
     * it stops SHORT of the next useful node, so the next read_node will
     * return something useful. */
    int skip_tree(xmlTextReader* xr)
    {
      if (empty_element(xr))
        return 1;

      int node_type = xmlTextReaderNodeType(xr);
      if (node_type == XML_READER_TYPE_ELEMENT) {
        int depth = xmlTextReaderDepth(xr);
        xmlstring name(xmlTextReaderConstName(xr));

        for (;;) {
          if (xmlTextReaderRead(xr) != 1)
            return -1;

          if (xmlTextReaderNodeType(xr) == XML_READER_TYPE_END_ELEMENT &&
              name == xmlstring(xmlTextReaderConstName(xr)) &&
              depth == xmlTextReaderDepth(xr))
            break;
        }
      }
      return 1;
    }

    struct CleanLibXml 
    {
      ~CleanLibXml() {
        xmlCleanupParser();
      }
    } cleanlibxml;
  }
}
