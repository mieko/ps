#include <UnitTest++.h>
#include "ps/geom/rect.hh"
#include "ps/svg/dom/shape-element.hh"
#include "ps/svg/dom/container.hh"
#include "ps/svg/render/cairo-render.hh"

using namespace Ps;
using namespace Ps::Svg;

void make_rect(RectElement* r)
{
  r->x        = 584.05267;
  r->y        = 1371.8729;
  r->width    = 216.55142;
  r->height   = 112.69513;
  r->rx       = 0;
  r->ry       = 0;
}

TEST(DefaultIsIdentity)
{
  GroupElement g1(0);
  GroupElement g2(0);

  cairo_matrix_t tmp;
  cairo_matrix_init_identity(&tmp);

  CHECK(memcmp(&g1.transform().ctm, &tmp, sizeof(cairo_matrix_t)) == 0);

  CHECK(g1.transform() == Transform());
  CHECK(g1.transform() == g2.transform());
}

TEST(RectWithTransforms)
{
  using namespace Ps::Svg;
  CairoRender render;

  const Float eps = 0.00001;

  RectElement r(0);
  make_rect(&r);
  /* Without parent, abs == attribute */
  CHECK_EQUAL(to_string(r.transform()),
              to_string(CairoRender::parent_transform(r)));

  /* Now we add it to a tree (with the default identity transforms),
     and make sure it stays the same */
  GroupElement g1(0);
  GroupElement g2(0);
  g2.parent = &g1;
  r.parent = &g2;


  CHECK_EQUAL(to_string(r.transform()),
              to_string(render.parent_transform(r)));
  Rect before_box = render.calculate_render_info(r, true).rect;

  cairo_matrix_t tmp = g1.transform().ctm;
  cairo_matrix_translate(&tmp, -50.0, -25.0);
  g1.set_transform(Transform(tmp));
  Rect after_box = render.calculate_render_info(r, true).rect;

  CHECK_CLOSE(before_box.left(), after_box.left()+50.0, eps);
  CHECK_CLOSE(before_box.top(),  after_box.top()+25.0, eps);

}


int main() {
  return UnitTest::RunAllTests();
}

