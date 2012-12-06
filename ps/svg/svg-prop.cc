#include "svg-prop.hh"
#include "dom/element.hh"

#include <cassert>

namespace Ps {
  namespace Svg {

    const char* svg_prop_base::INHERIT("inherit");

    /* We walk up until we find an element with the property actully set. */
    const svg_prop_base*
    svg_prop_base::resolve_property(SvgProperty key,
                                    bool inheritable,
                                    const Element* leaf)
    {

      do {
        if (const svg_prop_base* ptr = leaf->property_ref(key)) {
          if (ptr->is_object()) {
            return ptr;
          } else if (!inheritable && !ptr->is_inherited()) {
            return 0;
          } else {
            assert(inheritable);
          }
        }
        leaf = leaf->parent;
      } while (leaf != 0);

      return 0;
    }

  }
}

