#ifndef PS_SVG_SVG_PROP_HH
#define PS_SVG_SVG_PROP_HH

/*
 * The property system is where we really start breaking the object model of
 * C++ in the name of memory efficiency.  It gets a little messy.
 *
 * The goals are:
 *  1. Properly support the SVG inheritance model, e.g., properties that default
 *     to inheriting do, and declarations can specify "inherit" to force it.
 *  2. Avoid a "variant" type, as it makes many core rendering components slow.
 *     By the time we're rendering, we want floats and Color structs.
 *  3. Don't "bind" properties to elements, as in "cook-in" inherited or default
 *     properties.  This is so, if animation or DOM-like operations are ever
 *     supported, the entire model doesn't have to change (e.g., the 'fill' on
 *     the document can be changed, and the next render of a child will still
 *     properly inherit.
 *
 * Because we do NOT support the W3C SVG DOM, we're able to avoid having a
 *  map<string, Variant> in every element.  The properties we support are fixed,
 *  but because of this, we have to do some annoying  boiler-plate to allow
 *  inheritance to work.  An element is queried for properties it supports by
 *  property_ref() being invoked on it.  For each prop<K> it holds, it should
 *  return the address of the prop<K>, otherwise NULL.  REMEMBER TO LET THE
 *  SUPERCLASS HAVE A CHANCE TO RESPOND.
 *
 * We have prop<K>, where K is the SvgProperty constant below.  prop<K> holds a
 * pointer that can be one of:
 *        0:  The attribute was not specified.  If this property is inheritable,
 *            the tree is searched upward until it finds an element with it set.
 *            If the property is not inheritable, or no parent with the property
 *            exists, the "initial value" specified in the SVG spec is used.
 *  inherit:  The property explicitly marked "inherit".
 *
 * There are all sorts of dirty tricks to avoid holding superfluous per-element
 * or per-property data.  A property that an element supports, but is not in use
 * takes up one (null) pointer's worth of space.  A property that is being used
 * Takes that plus a heap allocated instance.
 */

#include "types/types.hh"
#include "types/fill-stroke.hh"

typedef struct _xmlTextReader xmlTextReader;

namespace Ps {
  namespace Svg {

    class Element;

    /* Interned names of every PRESENTATIONAL property we support. */
    enum SvgProperty {
      /* Graphic Elements */
      COLOR = 1,
      DISPLAY,
      FILL,
      FILL_OPACITY,
      FILL_RULE,
      OPACITY,
      #if PS_ENABLE_SVG_STROKE
      STROKE,
      STROKE_DASHARRAY,
      STROKE_DASHOFFSET,
      STROKE_LINECAP,
      STROKE_LINEJOIN,
      STROKE_MITERLIMIT,
      STROKE_OPACITY,
      STROKE_WIDTH,
      #endif
      VISIBILITY,
      /* Element Specific */
      STOP_COLOR,             /* GradientStop */
      STOP_OPACITY,           /* GradientStop */
    };

    template<SvgProperty K> class property_info;

    #define SP(K, NAME, IMP_BY, INHERIT)        \
    template<>                                  \
    class property_info< K >                    \
    {                                           \
    public:                                     \
      enum { property = K };                    \
      typedef IMP_BY implemented_by;            \
      static const bool inheritable = INHERIT;  \
      static inline const char* name() {        \
        return NAME ;                           \
      }                                         \
    }

/*  type-enum             property-name        class-handler     inherit */
    SP(COLOR,             "color",             Color,            1);
    SP(DISPLAY,           "display",           Display,          0);
    SP(FILL,              "fill",              FillPaint,        1);
    SP(FILL_OPACITY,      "fill-opacity",      FillOpacity,      1);
    SP(FILL_RULE,         "fill-rule",         FillRule,         1);
    SP(OPACITY,           "opacity",           Opacity,          0);
    #if PS_ENABLE_SVG_STROKE
    SP(STROKE,            "stroke",            StrokePaint,      1);
    SP(STROKE_DASHARRAY,  "stroke-dasharray",  StrokeDasharray,  1);
    SP(STROKE_DASHOFFSET, "stroke-dashoffset", Length,           1);
    SP(STROKE_LINECAP,    "stroke-linecap",    StrokeLinecap,    1);
    SP(STROKE_LINEJOIN,   "stroke-linejoin",   StrokeLinejoin,   1);
    SP(STROKE_MITERLIMIT, "stroke-miterlimit", StrokeMiterlimit, 1);
    SP(STROKE_OPACITY,    "stroke-opacity",    StrokeOpacity,    0);
    SP(STROKE_WIDTH,      "stroke-width",      StrokeWidth,      1);
    #endif
    SP(VISIBILITY,        "visibility",        Visibility,       1);

    /* GradientStop */
    SP(STOP_COLOR,        "stop-color",        StopColor,        0);
    SP(STOP_OPACITY,      "stop-opacity",      StopOpacity,      0);
    #undef SP

    /* Our up-tree property resolver, generic void version */
    class svg_prop_base
    {
    public:
      /* This is set to the string "inherit".  Just assures us a unique address
       * to compare against. */
      static const char* INHERIT;

      void* ptr;

      svg_prop_base()
        : ptr(0) {}

      bool is_object() const
      {
        return ptr != 0 && !is_inherited();
      }

      bool is_inherited() const
      {
        return ptr == svg_prop_base::INHERIT;
      }

      static const svg_prop_base* resolve_property(SvgProperty key,
                                                   bool inheritable,
                                                   const Element* leaf);
    };

    /* This is the type that can actually be used as a member. */
    template<enum SvgProperty K>
    class svg_prop: public svg_prop_base
    {
    public:
      typedef typename ::Ps::Svg::property_info<K> property_info;
      typedef typename property_info::implemented_by concrete_type;

      svg_prop()
        : svg_prop_base() {}

      virtual ~svg_prop()
      {
        if (is_object())
          delete local_value();
      }

      concrete_type* local_value()
      {
        return static_cast<concrete_type*>(ptr);
      }

      void assign(const concrete_type& v)
      {
        /* only alloc once, then rely on assignment operator */
        if (! is_object()) {
          this->ptr = new concrete_type;
        }

        *(local_value()) = v;
      }

      void set_inherited()
      {
        if (is_object())
          delete local_value();
        this->ptr = const_cast<char*>(INHERIT);
      }

      virtual const char* name() const
      {
        return property_info::name();
      }

      template<typename T>
      const concrete_type* resolve(const T* leaf) const
      {
        const svg_prop_base* pbase
          = resolve_property(K, property_info::inheritable, leaf);
        return pbase ? static_cast<const concrete_type*>(pbase->ptr) : 0;
      }
    };

  }
}

#endif
