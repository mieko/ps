#ifndef PS_SVG_XMLSTRING_HH
#define PS_SVG_XMLSTRING_HH

#include <libxml/xmlstring.h>
#include <libxml/globals.h>

namespace Ps {
  namespace Svg {

  /* You should wrap an xmlstring directly around libxml calls that return an
   * xmlChar*.  They can be copied and compared, and are free'd when
   * reassigned. */
    class xmlstring
    {
    public:
      explicit xmlstring(xmlChar* ptr)
        : own(true), ptr(ptr)
      {
        ;
      }

      explicit xmlstring(const xmlChar* ptr)
        : own(false), ptr(ptr)
      {
        ;
      }

      xmlstring(const xmlstring& rhs)
        : own(rhs.own), ptr(rhs.ptr)
      {
        if (own) {
          this->ptr = xmlStrdup(this->ptr);
        }
      }

      operator const char*() const
      {
        return reinterpret_cast<const char*>(this->ptr);
      }

      operator bool() const
      {
        return ptr != nullptr;
      }

      bool operator==(const char* rhs) const
      {
        return xmlStrcmp(ptr, reinterpret_cast<const xmlChar*>(rhs)) == 0;
      }

      bool operator==(const xmlChar* rhs) const
      {
        return xmlStrcmp(ptr, rhs) == 0;
      }

      bool operator==(const xmlstring& rhs) const
      {
        return this->operator==(rhs.ptr);
      }

      template<typename T>
      bool operator!=(const T& v) const
      {
        return !(*this == v);
      }

      const char* c_str() const
      {
         return reinterpret_cast<const char*>(this->ptr);
      }

      ~xmlstring()
      {
        if (this->own) {
          xmlFree(const_cast<xmlChar*>(ptr));
        }
      }

    private:
      bool  own;
      const xmlChar* ptr;
    };
  }
}

#endif
