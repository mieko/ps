#ifndef PS_SVG_PARSE_UTIL_HH
#define PS_SVG_PARSE_UTIL_HH

#include <string>
#include <stdexcept>
#include <cassert>

#include <libxml/xmlreader.h>

#include "xmlstring.hh"
#include "types/types.hh"
#include "types/css-style.hh"
#include "parse-error.hh"
#include "svg-prop.hh"

namespace Ps {
  namespace Svg {

    /* Reads moves the cursor, skipping comments and useless
     * whitespace.  if @req is true, throws on error. */
    int read_node(xmlTextReader* xr, bool req=true);
    int skip_tree(xmlTextReader* xr);

    /* Get rid of some really long names an conversions */
    inline xmlstring node_name(xmlTextReader* r)
    {
      return xmlstring(xmlTextReaderConstName(r));
    }

    inline int node_type(xmlTextReader* r)
    {
      return xmlTextReaderNodeType(r);
    }

    inline bool empty_element(xmlTextReader* xr)
    {
      assert(node_type(xr) == XML_READER_TYPE_ELEMENT);
      return xmlTextReaderIsEmptyElement(xr);
    }

    inline xmlstring node_attr(xmlTextReader* xr, const char* attr)
    {
      return xmlstring(
        xmlTextReaderGetAttribute(xr,
                                  reinterpret_cast<const xmlChar*>(attr)));
    }

    template<typename T>
    T clamp(T v, T low, T high)
    {
      return std::max(low, std::min(v, high));
    }

    /* Tries to read a value from the node into out.  Returns true on success.
     * No exceptions will be raised, and *out will be unmodified on failure. */
    template<typename T>
    class ReadAttr
    {
    public:
      static bool read_attr(xmlTextReader* xr, const char* attr_name, T* out)
      {
        xmlstring attr(xmlTextReaderGetAttribute(xr,
                                 reinterpret_cast<const xmlChar*>(attr_name)));
        if (! attr)
          return false;

        try {
          *out = from_string<T>(attr.c_str());
        } catch (const ParseError&) {
          return false;
        }

        return true;
      }

      static bool read_attr(xmlTextReader* xr, const CssStyle& css,
                            const char* attr_name, T* out)
      {
        CssStyle::const_iterator it = css.find(attr_name);
        if (it != end(css)) {
          try {
            *out = from_string<T>(it->second);
            return true;
          } catch(const ParseError&) {
            /* Fall through and try the XML attribute */
          }
        }
        return xr ? read_attr(xr, attr_name, out) : false;
      }
    };

    /* Specialization on prop<K>, which knows its name */
    template<SvgProperty K>
    class ReadAttr< svg_prop<K> >
    {
    public:
      typedef typename svg_prop<K>::property_info property_info;
      typedef typename svg_prop<K>::concrete_type concrete_type;
      typedef svg_prop<K> prop_k;

      static bool read_attr(xmlTextReader* xr, prop_k* out)
      {
        concrete_type tmp;
        if (ReadAttr<concrete_type>::read_attr(xr, property_info::name(),
                                               &tmp)) {
          out->assign(tmp);
          return true;
        } else {
          /* second chance... */
          std::string tmp;
          if (ReadAttr<std::string>::read_attr(xr, property_info::name(),
                                               &tmp)) {
            if (tmp == "inherited") {
              out->set_inherited();
              return true;
            }
          }

          return false;
        }
      }

      /* we have to dispatch on type */
      static bool read_attr(xmlTextReader* xr,
                            const CssStyle& st, prop_k* out)
      {
        concrete_type tmp;
        if (ReadAttr<concrete_type>::read_attr(xr, st,
                                               property_info::name(), &tmp)) {
          out->assign(tmp);
          return true;
        } else {
          /* second chance... */
          std::string tmp;
          if (ReadAttr<std::string>::read_attr(xr, property_info::name(),
                                               &tmp)) {
            if (tmp == "inherited") {
              out->set_inherited();
              return true;
            }
          }

          return false;
        }
      }
    };

    /* For already-concrete types */
    template<typename T>
    bool read_attr(xmlTextReader* xr, const char* attr_name, T* out)
    {
      return ReadAttr<T>::read_attr(xr, attr_name, out);
    }

    template<typename T>
    bool read_attr(xmlTextReader* xr, const CssStyle& css,
                   const char* attr_name, T* out)
    {
      return ReadAttr<T>::read_attr(xr, css, attr_name, out);
    }

    /* Only for prop<K>, which knows its own name. */
    template<typename T>
    bool read_attr(xmlTextReader* xr, T* out)
    {
      return ReadAttr<T>::read_attr(xr, out);
    }

    template<typename T>
    bool read_attr(xmlTextReader* xr, const CssStyle& css, T* out)
    {
      return ReadAttr<T>::read_attr(xr, css, out);
    }

  }
}

#endif
