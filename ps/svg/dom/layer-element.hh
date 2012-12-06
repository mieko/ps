#ifndef PS_SVG_DOM_LAYER_ELEMENT_HH
#define PS_SVG_DOM_LAYER_ELEMENT_HH

#include "container.hh"

namespace Ps {
  namespace Svg {

    class LayerElement: public GroupElement
    {
    public:
      std::string label;
      Float depth;
      bool camera_relative_depth;

      explicit LayerElement(Document* doc)
       : GroupElement(doc), depth(0.0),
         camera_relative_depth(false) {}

      virtual Size declared_size() const;

      virtual void read(Document*, xmlTextReader*, const CssStyle*);

      /* Layer collects its own <desc> without using Desc*/
      virtual bool unknown_child_node(Document*, xmlTextReader*);
    };

  }
}


#endif
