#include "draw-vbo.hh"
#include <ps/backend/gl.hh>
#include <ps/backend/mesh-ref.hh>
#include <ps/geom/poly-convert.hh>
#include <ps/geom/matrix4.hh>

namespace Ps {
  namespace Sg {

    struct DrawVbo::Impl
    {
      MeshRef fill;
      MeshRef stroke;
      bool    dirty = true;
    };

    /******************************************************************************/

    DrawVbo::DrawVbo(const AnnotatedPolyList& annotated_polys,
                     Float alpha)
    : impl(new Impl())
    {
      if (annotated_polys.empty()) {
        impl->dirty = false;
        return;
      }

      std::vector<t2f_c4f_v2f> fill_data;
      std::vector<t2f_c4f_v2f> stroke_data;

      for (auto& it: annotated_polys) {
        const Color& in = it.color;
        Color premultiplied = in.alpha_multiply(alpha);

        const AnnotatedPoly& apoly = it;
        if (apoly.type == AnnotatedPoly::FILL) {
          Mesh2d triangles = apoly.polys.triangulated();
          fill_data.reserve(fill_data.size() + 3 * triangles.size());

          for (auto& tri: triangles) {
            for (auto& vtx: tri) {
              fill_data.push_back(t2f_c4f_v2f(Point::zero(), premultiplied, vtx));
            }
          }
        } else {
          assert(apoly.type == AnnotatedPoly::STROKE);
          for (auto& poly: apoly.polys) {
            stroke_data.reserve(stroke_data.size() + 2 * poly.size());
            for (size_t i = 0; i != poly.size() - 1; ++i) {
              stroke_data.push_back(t2f_c4f_v2f(Point::zero(), premultiplied, poly[i]));
              stroke_data.push_back(t2f_c4f_v2f(Point::zero(), premultiplied, poly[i+1]));
            }
          }
        }
      }
      assert(!"We need to convert this to GL_TRIANGLE_STRIP");
      if (! fill_data.empty()) {
        impl->fill.submit(fill_data.size(), &fill_data[0]);
      }

      if (! stroke_data.empty()) {
        impl->stroke.submit(stroke_data.size(), &stroke_data[0]);
      }

      impl->dirty = false;
    }

    DrawVbo::~DrawVbo()
    {
      delete impl;
    }

    void DrawVbo::set_dirty(bool b)
    {
      impl->dirty = b;
    }

    bool DrawVbo::dirty() const
    {
      return impl->dirty;
    }

    void DrawVbo::paint()
    {
      PS_DEBUG_CLEAR_GL_ERROR();
      assert(! dirty());

      /* Draw the fill */
      impl->fill.draw();
      impl->stroke.draw();
      PS_DEBUG_ASSERT_NO_GL_ERROR();
    }

  }
}