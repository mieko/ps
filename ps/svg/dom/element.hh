#ifndef PS_SVG_DOM_ELEMENT_HH
#define PS_SVG_DOM_ELEMENT_HH

#include "../types/css-style.hh"
#include "../svg-prop.hh"

#include <string>
#include <vector>

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Document;
    class Element;

    typedef std::vector<Element*> ChildList;

    class Element
    {
    public:
      Document*   doc;
      Element*    parent;
      std::string id;

      explicit Element(Document* doc)
      : doc(doc), parent(0), id() {}

      virtual ~Element();

      /* There's no one super->derived order that can be used during read:
       * If an Element has to look into its children, it must move the
       * parser forward, and may come up with something like <desc> or <title>
       * intermingled amongst its children.
       *
       * While looping over children, descendants should call
       * unknown_child_node if they get something that is either unknown, or
       * not applicable to their node type.
       *
       * For Graphics elements, etc, which expect to have an empty element,
       * collect_child_nodes after reading attributes will apply <desc> if it
       * exists, and move to the cursor to where it should be as if the node
       * were in fact empty.
       */
      virtual bool unknown_child_node(Document*, xmlTextReader*);
      virtual void collect_child_nodes(Document*, xmlTextReader*);

      virtual bool is_container() const;
      virtual const ChildList& children() const;

      virtual void read(Document*, xmlTextReader*, const CssStyle*);

      template<typename T>
      typename T::concrete_type resolve(T& prop_k) const
      {
        const typename T::concrete_type* tmp = prop_k.resolve(this);
        return tmp ? *tmp : typename T::concrete_type();
      }

      virtual const svg_prop_base* property_ref(SvgProperty key) const;

    private:
      Element(const Element&);
      Element& operator=(const Element&);
    };
  }

}

#endif
