#include "clip-manager.hh"

#include <ps/geom/rect.hh>
#include <ps/geom/matrix4.hh>

#include <ps/backend/gl.hh>
#include <ps/backend/mesh-ref.hh>
#include <ps/backend/shader-ref.hh>

#include <cassert>
#include <stack>

namespace Ps {

  namespace {

    /* Contains the mesh uploaded, along with the matrix which was supplied. */
    struct StackEntry
    {
      StackEntry(const MeshRef& mesh, const Matrix4& mat4)
        : mesh(mesh), mat4(mat4) {}
      
    public:
      MeshRef  mesh;
      Matrix4  mat4;
    };
    
  }


  struct ClipManager::Impl
  {
    void target_stencil_buffer(size_t depth_level,
                               const Matrix4& projected,
                               GLenum opeation);
    
    void target_color_buffer(size_t depth_level);
    
  public:
    std::stack<StackEntry> meshes;
    unsigned               stencil_mask = 0xff;
  };

  ClipManager::Impl* ClipManager::impl(new ClipManager::Impl);

  
  /* Sets up for us to draw to the stencil buffer */
  void ClipManager::Impl::target_stencil_buffer(size_t         depth_level,
                                                const Matrix4& projected,
                                                GLenum         operation)
  {
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);

    /* We assume the stencil buffer starts at zero.  When we draw, we increment
     * everything there by one.  pop draws the same geometry and decrements. */
    glStencilFunc(GL_EQUAL, depth_level, stencil_mask);
    glStencilOp(GL_KEEP, operation, operation);

    const ShaderRef& shader = ShaderRef::t4f_c4f_v2f();
    shader.bind();
    shader.bind_mvp(projected);
  }


  /* Puts us back into normal drawing mode.  But note that the bound shader 
   * and matrix may have changed.  This is normal mode of operation in Ps. */
  void ClipManager::Impl::target_color_buffer(size_t depth_level)
  {
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);

    /* Further drawing will only be allowed where the stencil value is the
     * highest value we've written.  This allows nested clips. */
    glStencilFunc(GL_EQUAL, depth_level, impl->stencil_mask);

    /* Can't have regular draws modifying the stencil buffer... */
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
  }

  /* Sets up a clip region given a MeshRef.  We assume the mesh is white */
  void ClipManager::push(const MeshRef& mesh, const Matrix4& mat4)
  {
    if (impl->meshes.empty()) {
      glEnable(GL_STENCIL_TEST);
    }

    impl->target_stencil_buffer(impl->meshes.size(), mat4, GL_INCR);

    mesh.draw();
    
    impl->meshes.push(StackEntry(mesh, mat4));
    impl->target_color_buffer(impl->meshes.size());
  }

  
  void ClipManager::push(const Rect& rect, const Matrix4& mat4)
  {
    Color c = Color::white();
    Vec2  z = Point::zero();

    t2f_c4f_v2f verts[] = {
      t2f_c4f_v2f(z, c, rect.top_left()),
      t2f_c4f_v2f(z, c, rect.top_left()),
      t2f_c4f_v2f(z, c, rect.bottom_left()),
      t2f_c4f_v2f(z, c, rect.top_right()),
      t2f_c4f_v2f(z, c, rect.bottom_right()),
      t2f_c4f_v2f(z, c, rect.bottom_right()),
    };
    push(MeshRef(sizeof(verts) / sizeof(*verts), verts), mat4);
  }

  
  void ClipManager::pop()
  {
    assert(! impl->meshes.empty());

    const StackEntry& entry = impl->meshes.top();
    
    impl->target_stencil_buffer(impl->meshes.size(), entry.mat4, GL_DECR);

    entry.mesh.draw();

    impl->meshes.pop();
    impl->target_color_buffer(impl->meshes.size());

    if (impl->meshes.empty()) {
      glDisable(GL_STENCIL_TEST);
    }
  }

  size_t ClipManager::depth()
  {
    return impl->meshes.size();
  }

  unsigned ClipManager::stencil_mask()
  {
    return impl->stencil_mask;
  }

  void ClipManager::set_stencil_mask(unsigned v)
  {
    impl->stencil_mask = v;
  }

}