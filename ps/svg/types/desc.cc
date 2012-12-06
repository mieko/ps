#include "desc.hh"
#include "css-style.hh"

#ifndef _ISOC99_SOURCE
  #define _ISOC99_SOURCE
#endif
#include <cmath>

#if !defined(NAN) || !defined(INFINITY)
  #error "NAN and INFINITY required in <cmath>"
#endif

namespace Ps {
  namespace Svg {

    template<>
    DescShape from_string(const std::string& s)
    {
      if (s == "box") {
        return DescShape(DescShape::BOX);
      } else if (s == "circle") {
        return DescShape(DescShape::CIRCLE);
      } else if (s == "hull") {
        return DescShape(DescShape::HULL);
      } else if (s == "outline") {
        return DescShape(DescShape::OUTLINE);
      } else {
        throw ParseError();
      }
    }

    template<>
    DescRender from_string(const std::string& s)
    {
      if (s == "auto") {
        return DescRender(DescRender::AUTO);
      } else if (s == "raster" || s == "cairo") {
        return DescRender(DescRender::RASTER);
      } else if (s == "gl" || s == "cogl") {
        return DescRender(DescRender::GL);
      } else if (s == "none") {
        return DescRender(DescRender::NONE);
      } else {
        throw ParseError();
      }
    }


    Desc::Desc()
      : physical(true),
        friction(1.5),
        fixed(true),
        shape(),
        simplify(10),
        density(1.0),
        restitution(INFINITY),
        collide_flags(0x0001),
        collide_mask(0xffff),
        joint(),

        render(),
        depth(0.0),
        visual_tolerance(0.0),

        eyes(false),
        poi(false)
    {
      ;
    }

    Desc::~Desc()
    {
      ;
    }

    template<>
    Desc from_string(const std::string& s)
    {
      CssStyle css(s);
      Desc r;

      read_attr(0, css, "physical",         &r.physical);
      read_attr(0, css, "friction",         &r.friction);
      read_attr(0, css, "fixed",            &r.fixed);
      read_attr(0, css, "shape",            &r.shape);
      read_attr(0, css, "simplify",         &r.simplify);
      read_attr(0, css, "density",          &r.density);
      read_attr(0, css, "restitution",      &r.restitution);
      read_attr(0, css, "collide-flags",    &r.collide_flags);
      read_attr(0, css, "collide-mask",     &r.collide_mask);
      read_attr(0, css, "joint",            &r.joint);

      read_attr(0, css, "render",           &r.render);
      read_attr(0, css, "depth",            &r.depth);
      read_attr(0, css, "visual-tolerance", &r.visual_tolerance);

      read_attr(0, css, "eyes",             &r.eyes);
      read_attr(0, css, "poi",              &r.poi);

      return r;
    }

  }
}
