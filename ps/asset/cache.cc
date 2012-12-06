#include "cache.hh"

#include <map>
#include <stdexcept>
#include <cassert>

namespace Ps {
  namespace Asset {

    namespace {

      struct CacheEntry
      {
        CacheEntry(const std::type_info& typeinfo,
                   void* data,
                   void (*releaser)(void*))
         : typeinfo(&typeinfo), data(data), releaser(releaser),
           ref_ct(1)
        {
          assert(data != nullptr);
        }

        void take_ref();
        bool release_ref();

        const std::type_info* typeinfo           = nullptr;
        void*                 data               = nullptr;
        void                  (*releaser)(void*) = nullptr;
        size_t                ref_ct             = 1;
      };

      void CacheEntry::take_ref()
      {
        assert(ref_ct >= 1);
        ++ref_ct;
      }

      bool CacheEntry::release_ref()
      {
        assert(ref_ct >= 1);
        if (--ref_ct == 0) {
          releaser(data);
          return true;
        }
        return false;
      }
    }

    typedef std::map<std::string, CacheEntry> CacheMap;

    struct Cache::Impl
    {
      Impl(Cache* inst)
       : inst(inst) {}

      CacheMap::iterator checked_find(const std::string& id,
                                      const std::type_info& typeinfo);
      
      Cache*   inst = nullptr;
      CacheMap map;
    };

    CacheMap::iterator Cache::Impl::checked_find(const std::string& id,
                                                 const std::type_info& typeinfo)
    {
      CacheMap::iterator r = map.find(id);

      if (r != end(map)) {
        if (r->second.typeinfo != &typeinfo) {
          throw std::runtime_error("wrong type of access for key: " + id);
        }
      }

      return r;
    }

    Cache::Cache()
     : impl(new Impl(this))
    {
      ;
    }

    Cache::~Cache()
    {
      assert(impl->map.empty());
      delete impl;
    }

    bool Cache::test_generic(const std::string& id,
                             const std::type_info& typeinfo)
    {
      CacheMap::iterator it = impl->checked_find(id, typeinfo);
      return it != end(impl->map);
    }

    void* Cache::get_generic(const std::string& id, 
                             const std::type_info& typeinfo)
    {
      CacheMap::iterator it = impl->checked_find(id, typeinfo);
      if (it == end(impl->map)) {
        return 0;
      } else {
        it->second.take_ref();
        return it->second.data;
      }
    }

    void* Cache::peek_generic(const std::string& id,
                              const std::type_info& typeinfo)
    {
      CacheMap::iterator it = impl->checked_find(id, typeinfo);
      return it == end(impl->map) ? 0 : it->second.data;
    }


    void* Cache::put_generic(const std::string& id,
                             void* data, 
                             void (*releaser)(void*),
                             const std::type_info& typeinfo)
    {
      assert(! test_generic(id, typeinfo));
      impl->map.insert(
        CacheMap::value_type(id, CacheEntry(typeinfo, data, releaser)));
      return data;
    }

    void Cache::release_generic(const std::string& id, 
                                const std::type_info& typeinfo)
    {
      CacheMap::iterator it = impl->checked_find(id, typeinfo);
      if (it == end(impl->map)) {
        D.warn("Cache entry released, but wasn't in cache: `%'", id);
        return;
      }
      assert(it != end(impl->map));
      if (it->second.release_ref()) {
        impl->map.erase(it);
      }
    }

  }
}
