#ifndef PS_SVG_DOM_ELEMENT_FACTORY_HH
#define PS_SVG_DOM_ELEMENT_FACTORY_HH

#include <string>
#include <map>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Document;
    class GraphicElement;

    /* This acts as a default spawn argument where there is a one-to-one
      * mapping of a node_name and a class.   For Group/Layer situation, which
      * are both <g> elements, a alternate spawn must be passed. */
    namespace {
      template<typename T>
      class PlainNew
      {
      public:
        static GraphicElement* spawn(Document* d, xmlTextReader*)
        {
          return new T(d);
        }
      };
    }

    class ElementFactory
    {
    public:
      typedef GraphicElement* (ctor_function) (Document*, xmlTextReader*);

      typedef std::map<std::string, ctor_function*> ctor_map_type;

      static bool has_ctor(const std::string& s);
      static bool element_has_ctor(xmlTextReader*);
      static void register_ctor(const std::string& s, ctor_function* fn);

      template<typename T>
      static void register_ctor(const std::string& s)
      {
        register_ctor(s, PlainNew<T>::spawn);
      }

      static ctor_function* get_ctor(const std::string& s);

      static GraphicElement* spawn(const std::string& s, Document*,
                                    xmlTextReader*);

      static GraphicElement* spawn_from_node(Document*, xmlTextReader*);

    private:
      ElementFactory();
    };

  }
}

#endif
