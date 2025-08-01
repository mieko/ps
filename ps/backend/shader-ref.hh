#ifndef PS_BACKEND_SHADER_HH
#define PS_BACKEND_SHADER_HH

namespace Ps {

  class Matrix4;
  class TextureRef;

  class ShaderRef
  {
  public:
    enum Attribute {
      ATTRIB_VERTEX = 0,
      ATTRIB_COLOR,
      ATTRIB_TEXCOORD,
    };

  public:
    /* our common shaders */
    static const ShaderRef& t4f_c4f_v2f();

  public:
    ShaderRef(const std::string& vertex, const std::string& fragment);
    ShaderRef(const ShaderRef& shader);
    ShaderRef& operator=(const ShaderRef& rhs);
    
    virtual       ~ShaderRef();

    static void   unbind_all();

    void          bind() const;
    void          bind_mvp(const Matrix4& m) const;
    void          bind_texture(const TextureRef& ref) const;

    unsigned      handle() const;

  private:
    struct Impl;
    Impl* impl;
  };

}

#endif
