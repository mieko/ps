#ifndef PS_SVG_TYPES_TYPES_HH
#define PS_SVG_TYPES_TYPES_HH

#include <string>
#include <vector>
#include <utility>
#include <cassert>
#include <ps/geom/matrix4.hh>

namespace Ps {
  namespace Svg {

    class Document;
    class Element;

    /* This is safe, there's just no way to express it in clean C++.
     *
     * We handle SVG "initial" values by relying on the default constructor
     * to set the value.  The same "Logical" type may have different initial
     * values depending on the context.  For example, Both "stroke" and
     * "fill" map to Paint, but stroke defaults to "none" and "fill" defaults
     * to "black".
     *
     * This is handled by creating subclasses of Paint: Fill and Stroke,
     * whose default constructors apply the "initial" value accordingly, and do
     * nothing else.  However, then the compiler looks for from_string<Fill>,
     * but we'd really like it to use from_string<Paint>.
     *
     * This is dealt with in this default implementation.  Inside "Core" types
     * which may be inherited from in this manner, (e.g., Paint) we:
     *
     *    typedef Paint core_type;
     *
     * All descendants (Stroke and Fill) pick up this same core_type unless they
     * hide it.  The default implementation will read as a core_type and cast it
     * back to its derived type.
     */

    template<typename T>
    T from_string(const std::string& s)
    {
      typedef typename T::core_type core_type;

      assert(sizeof(T) == sizeof(core_type));

      core_type tmp = from_string<core_type>(s);
      return *(reinterpret_cast<T*>(&tmp));
    }

    template<typename T>
    std::string to_string(const T& v);

    /* Simple type implementations */
    template<> std::string    from_string(const ::std::string&);
    template<> Float          from_string(const ::std::string& s);
    template<> bool           from_string(const ::std::string& s);
    template<> unsigned       from_string(const ::std::string& s);
    template<> signed         from_string(const ::std::string& s);
    template<> unsigned short from_string(const ::std::string& s);
    template<> short          from_string(const ::std::string& s);

    class Display
    {
    public:
      enum Type {
        NONE = 0,
        INLINE,
        BLOCK
      } type;

      Display()
       : type(INLINE) {}
      explicit Display(Type type)
       : type(type) {}
    };
    template<>
    Display from_string(const std::string& s);


    class Visibility
    {
    public:
      enum Type {
        VISIBLE,
        HIDDEN,
        COLLAPSE
      } type;

      Visibility()
       : type(VISIBLE) {}
      explicit Visibility(Type type)
       : type(type) {}
    };
    template<>
    Visibility from_string(const std::string& s);

    class OpacityValue
    {
    public:
      typedef OpacityValue core_type;
      unsigned char value;

      explicit OpacityValue(Float value)
       : value(value * 255.0) {}

      operator Float() const {
        return value / 255.0;
      }
    };
    template<>
    OpacityValue from_string<>(const std::string&);


    class Length
    {
    public:
      typedef Length core_type;
      enum Type {
        UNDEFINED = 0,
        NUMBER,
        PERCENT
      } type;

      Float value;

      Length()
       : type(UNDEFINED), value(0) {}
      Length(Float value, Type type = NUMBER)
       : type(type), value(value) {}

      operator Float() const { return value; }
      bool operator==(float d) const { return value == d; }
      bool operator==(double d) const { return value == d; }

      template<typename T>
      bool operator!=(T d) const { return !(value == d); }
    };
    template<>
    Length from_string(const std::string& s);


    class Transform
    {
    public:
      typedef Transform core_type;
      Matrix4 mat4;

      Transform()
      {
        ;
      }

      Transform(const Matrix4& mat4)
       : mat4(mat4)
      {
        ;
      }

      operator const Matrix4&() const
      {
        return mat4;
      }
      bool operator==(const Transform& rhs) const;
    };

    template<>
    Transform from_string(const std::string& s);
    template<>
    std::string to_string(const Transform&);


    class ListOfPoints: public std::vector<std::pair<Float, Float> >
    {
      ;
    };
    template<>
    ListOfPoints from_string(const std::string& s);

    class IdReference
    {
    public:
      std::string id;

      IdReference()
       : id() {}

      explicit IdReference(const std::string& s)
       : id(s) {}

      Element* resolve(const Element* leaf);
    };

    template<>
    IdReference from_string(const std::string& s);

    class Color
    {
    public:
      typedef Color core_type;
      unsigned rgba;

      explicit Color(unsigned rgba = 0)
       : rgba(rgba) {}

      Color(Float r, Float g, Float b, Float a=1.0)
       : rgba(0)
      {
         rgba =  ((static_cast<unsigned>(r * 255.0)) << 24)
               | ((static_cast<unsigned>(g * 255.0)) << 16)
               | ((static_cast<unsigned>(b * 255.0)) << 8)
               | ((static_cast<unsigned>(a * 255.0)) << 0);
      }

      Float r() const { return ((rgba & 0xff000000) >> 24) / 255.0; }
      Float g() const { return ((rgba & 0x00ff0000) >> 16) / 255.0; }
      Float b() const { return ((rgba & 0x0000ff00) >>  8) / 255.0; }
      Float a() const { return ((rgba & 0x000000ff) >>  0) / 255.0; }
    };

    template<> Color from_string(const std::string& s);
    template<> std::string to_string(const Color& c);


    class StopColor: public Color
    {
    public:
      StopColor()
       : Color() {}
    };

    class StopOpacity: public OpacityValue
    {
    public:
      StopOpacity()
       : OpacityValue(1.0) {}
    };

  }
}

#endif
