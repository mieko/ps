#ifndef PS_ASSET_CACHE_HH
#define PS_ASSET_CACHE_HH

#include <string>
#include <typeinfo>

namespace Ps {
  namespace Asset {

    class Cache
    {
    public:
      Cache();
      virtual ~Cache();

      template<typename T>
      T*    load(const std::string& id, const std::string& filename);

      /* uses filename for id */
      template<typename T>
      T*    load(const std::string& filename);

      template<typename T>
      bool  test(const std::string& id);

      template<typename T>
      T*    get(const std::string& id);

      template<typename T>
      T*    peek(const std::string& id);

      template<typename T>
      T*    put(const std::string& id, T* value);

      template<typename T>
      void  release(const std::string& id);

    private:
      template<typename T>
      static void  std_releaser(void*);

      bool         test_generic(const std::string&, const std::type_info&);
      void*        get_generic(const std::string&, const std::type_info&);
      void*        peek_generic(const std::string&, const std::type_info&);
      void*        put_generic(const std::string&, void*, void (*)(void*),
                               const std::type_info&);
      void         release_generic(const std::string&, const std::type_info&);

    private:
      Cache(const Cache&) = delete;
      Cache& operator=(const Cache&) = delete;
      
    private:
      struct Impl;
      Impl*  impl;
    };


    template<typename T>
    inline bool Cache::test(const std::string& id)
    {
      return Cache::test_generic(id, typeid(T));
    }

    template<typename T>
    inline T* Cache::load(const std::string& id, const std::string& filename)
    {
      T* val = get<T>(id);
      if (! val)
        val = put<T>(id, new T(filename));
      return val;
    }

    template<typename T>
    inline T* Cache::load(const std::string& filename)
    {
       return load<T>(filename, filename);
    }

    template<typename T>
    inline T* Cache::get(const std::string& id)
    {
      return static_cast<T*>(get_generic(id, typeid(T)));
    }

    template<typename T>
    inline T* Cache::peek(const std::string& id)
    {
      return static_cast<T*>(peek_generic(id, typeid(T)));
    }

    template<typename T>
    inline T* Cache::put(const std::string& id, T* data)
    {
      return static_cast<T*>(put_generic(id, data, &std_releaser<T>,
                                         typeid(T)));
    }

    template<typename T>
    inline void Cache::release(const std::string& id)
    {
      release_generic(id, typeid(T));
    }

    template<typename T>
    inline void Cache::std_releaser(void* v)
    {
      delete static_cast<T*>(v);
    }

  }
}

#endif
