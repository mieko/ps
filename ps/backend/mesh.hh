#ifndef PS_BACKEND_MESH_HH
#define PS_BACKEND_MESH_HH

#include "gl.hh"

namespace Ps {
  namespace Gl {

    class Mesh
    {
    public:
      Mesh();

      template<typename T>
      Mesh(size_t n_verts, T* data);
      
      ~Mesh();
      
      void draw() const;

      template<typename T>
      void submit(size_t n_verts, T* data,
                  GLenum primitive = GL_TRIANGLE_STRIP);

      FormatCode format_code() const;

    public:
      Mesh(const Mesh&);
      Mesh& operator=(const Mesh&);
      
    private:
      void dealloc();
      
      struct Impl
      {
        FormatCode  format_code = FORMAT_CODE_INVALID;
        GLenum      primitive   = GL_TRIANGLE_STRIP;
        GLuint      vbo         = 0;
        GLuint      vao         = 0;
        size_t      n_verts     = 0;
        size_t      refct       = 0;
      };

      Impl* impl = 0;
    };

    /* Implementation */
    inline Mesh::Mesh()
     : impl(new Impl)
    {
      ++impl->refct;
    }

    template<typename T>
    inline Mesh::Mesh(size_t n_verts, T* data)
     : impl(new Impl)
    {
      submit<T>(n_verts, data);
      ++impl->refct;
    }

    inline Mesh::Mesh(const Mesh& rhs)
     : impl(rhs.impl)
    {
      ++impl->refct;
    }

    inline Mesh& Mesh::operator=(const Mesh& rhs)
    {
      ++(rhs.impl->refct);
      if (--(impl->refct) == 0) {
        dealloc();
      }
      this->impl = rhs.impl;
      return *this;
    }


    inline Mesh::~Mesh()
    {
      if (--impl->refct == 0) {
        dealloc();
      }
    }

    inline void Mesh::draw() const
    {
      if (impl->vao) {
        glBindVertexArray(impl->vao);
        D.incr("draw");
        D.incr("verts", impl->n_verts);
        glDrawArrays(impl->primitive, 0, impl->n_verts);
      }
    }

    inline void Mesh::dealloc()
    {
      glDeleteVertexArrays(1, &impl->vao);
      glDeleteBuffers(1, &impl->vbo);
      delete impl;
      impl = 0;
    }

    inline FormatCode Mesh::format_code() const
    {
      return impl->format_code;
    }

    template<typename T>    
    inline void Mesh::submit(size_t n_verts, T* data, GLenum primitive)
    {
      impl->format_code = T::format_code;
      impl->primitive = primitive;

      if (! impl->vao) {
        glGenVertexArrays(1, &impl->vao);
      }
      glBindVertexArray(impl->vao);

      if (! impl->vbo) {
        glGenBuffers(1, &impl->vbo);
      }
      glBindBuffer(GL_ARRAY_BUFFER, impl->vbo);

      T::bind();
      glBufferData(GL_ARRAY_BUFFER, sizeof(T) * n_verts, data, GL_STATIC_DRAW);
      impl->n_verts = n_verts;
    }

  }
}

#endif
