#ifndef PS_SG_SHADER_HH
#define PS_SG_SHADER_HH

namespace Ps {

  class Matrix4;
  class Point;
  class Color;


  namespace Sg {

    class Texture;
    class Shader
    {
    public:
      enum Attribute {
        ATTRIB_VERTEX = 0,
        ATTRIB_COLOR,
        ATTRIB_TEXCOORD,
      };

    public:
      /* our common shaders */
      static const Shader& c4f_v2f();
      static const Shader& t4f_c4f_v2f();

    public:
      Shader(const std::string& vertex, const std::string& fragment);
      Shader(const Shader& shader);
      Shader& operator=(const Shader& rhs);
      
      virtual       ~Shader();

      static void   unbind_all();

      void          bind() const;
      void          bind_mvp(const Matrix4& m) const;
      void          bind_texture(const Texture& t) const;
      void          bind_texture(unsigned handle) const;

      void          bind_uniform(const char* key, Float f) const;
      void          bind_uniform(const char* key, const Matrix4& m) const;
      void          bind_uniform(const char* key, Point p) const;
      void          bind_uniform(const char* key, const Color& c) const;

      unsigned      handle() const;

      /* binds_white will set the texture to a white small texture when this is 
       * bound.  This allows textured and non-textured actors to share the same
       * shader without changing programs as often.
       */
      bool          binds_white() const;      
      void          set_binds_white(bool b);

    private:
      struct Impl;
      Impl* impl;
    };

  }
}

#endif
