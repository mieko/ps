#ifndef PS_SVG_DOM_DOCUMENT_HH
#define PS_SVG_DOM_DOCUMENT_HH

#include "container.hh"

#include <string>
#include <map>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Element;
    class LayerElement;

    class Document: public ContainerElement
    {
    public:
      explicit Document(const std::string& filename);
      virtual ~Document();
      virtual Size declared_size() const;

      /* Actual implementation is in Element specialization. This is for
       * convenience: return doc->register_id(some_obj);  */
      template<typename T>
      T* register_id(T* e) { return static_cast<T*>(register_id<Element>(e)); }

      Element* get_element_by_id(const std::string& s) const;
      LayerElement* get_layer(const std::string& s) const;

      void add_gradient(Element* g);

      std::vector<LayerElement*> layers;

      Float width;
      Float height;

    private:
      void parse_defs(xmlTextReader*);

      std::map<std::string, Element*> id_map;
      std::vector<Element*>           gradients;
    };

    inline Size Document::declared_size() const
    {
      return Size(width, height);
    }

    template<>
    Element* Document::register_id(Element* e);

  }
}

#endif
