#ifndef PS_SVG_DOM_CONTAINER_HH
#define PS_SVG_DOM_CONTAINER_HH

#include "graphic-element.hh"
#include "../types/css-style.hh"

#include <vector>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Document;
    class GraphicElement;

    class ContainerElement: public GraphicElement
    {
    public:
      explicit ContainerElement(Document* doc)
      : GraphicElement(doc) {}

      virtual ~ContainerElement();

      void add_child(Element* e);

      virtual bool is_container() const;
      virtual const ChildList& children() const;

      virtual void read(Document*, xmlTextReader*, const CssStyle*);

    private:
      ChildList children_;
    };

    class GroupElement: public ContainerElement
    {
    public:
      GroupElement(Document* doc)
      : ContainerElement(doc) {}

      static GraphicElement* spawn_for_node(Document*, xmlTextReader*);
    };

  }
}

#endif

