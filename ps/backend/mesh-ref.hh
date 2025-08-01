#ifndef PS_BACKEND_MESH_HH
#define PS_BACKEND_MESH_HH

#include "vertex-format.hh"

namespace Ps {

  /* Represents a mesh object that exists on the GPU.  
   * Reference counted: Assignment will point to the same object. */
  
  class MeshRef
  {
  public:
    MeshRef();

    template<typename T>
    MeshRef(size_t n_verts, const T* data);

    MeshRef(const MeshRef&);
    MeshRef& operator=(const MeshRef&);

    ~MeshRef();

  public:
    template<typename T>
    void           submit(size_t n_verts, const T* data);

    void           draw() const;
    FormatCode     format_code() const;


  private:
    struct Impl;
    Impl* impl = nullptr;

  private:
    void initialize_impl();
    void submit_generic(size_t       n_verts,
                        const void*  data,
                        FormatCode   format_code,
                        size_t       component_size,
                        void         (*binder)());
  };


  template<typename T>
  inline MeshRef::MeshRef(size_t n_verts, const T* data)
  {
    initialize_impl();
    submit<T>(n_verts, data);
  }

  template<typename T>    
  inline void MeshRef::submit(size_t n_verts, const T* data)
  {
    submit_generic(n_verts,
                   data,
                   T::format_code,
                   sizeof(T),
                   &T::bind);
  }
}

#endif
