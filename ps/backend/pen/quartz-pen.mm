#ifdef PS_PEN_QUARTZ

#ifndef __APPLE__
#  error "QuartzPen supported on iOS and OS X only"
#endif

#include "quartz-pen.hh"

#include <ps/canvas/canvas.hh>
#include <ps/geom/matrix4-stack.hh>

#include <TargetConditionals.h>

#if TARGET_OS_IPHONE
# include <CoreGraphics/CoreGraphics.h>
#else
# include <ApplicationServices/ApplicationServices.h>
#endif

namespace Ps {
  namespace Backend {
    struct QuartzPen::Impl
    {
      Impl(QuartzPen* inst);

      void initialize_context();
      void release_context();

      QuartzPen*          inst           = nullptr;
      Canvas*             canvas         = nullptr;
      Canvas*             owned_canvas   = nullptr; /* iff we created a canvas as a backing */
      Paint*              current_paint  = nullptr;
      CGContextRef        context        = nullptr;
      CGColorSpaceRef     colorspace     = nullptr;
      CGGradientRef       gradient       = nullptr;
    };

    QuartzPen::Impl::Impl(QuartzPen* inst)
      : inst(inst)
    {
      ;
    }
    
    void QuartzPen::Impl::initialize_context()
    {
      assert(canvas != 0 && context == 0);

      assert(colorspace == 0);
      this->colorspace = CGColorSpaceCreateDeviceRGB();

      this->context =
        CGBitmapContextCreate(canvas->pixels(),
                              canvas->size().width(),
                              canvas->size().height(),
                              8, sizeof(Canvas::Pixel) * canvas->size().width(),
                              colorspace,
                              kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Host);
      assert(context != 0);

      /* Put origin in top-left */
      CGContextTranslateCTM(context, 0.0, canvas->size().height());
      CGContextScaleCTM(context, 1.0, -1.0);

      this->current_paint = new SolidPaint(Color(1.0, 1.0, 1.0, 1.0));
      inst->new_path();
    }

    void QuartzPen::Impl::release_context()
    {
      assert(context != 0);
      CFRelease(colorspace);
      CFRelease(context);
      if (gradient) {
        CFRelease(gradient);
      }
    }

    QuartzPen::QuartzPen()
     : impl(new Impl(this))
    {
      impl->canvas = new Canvas(Size(10,10));
      impl->owned_canvas = impl->canvas;
      impl->initialize_context();
    }

    QuartzPen::QuartzPen(Canvas* canvas)
     : impl(new Impl(this))
    {
      impl->canvas = canvas;
      impl->initialize_context();
    }

    QuartzPen::~QuartzPen()
    {
      impl->release_context();

      delete impl->owned_canvas;
      delete impl->current_paint;
      delete impl;
    }

    Paint* QuartzPen::current_paint() const
    {
      return impl->current_paint;
    }

    void QuartzPen::paint()
    {
      // FIXME
    }

    void QuartzPen::set_source(const Ps::Paint &paint)
    {
      if (paint.paint_type == Paint::PAINT_TYPE_SOLID) {
        set_source_color(((SolidPaint*)&paint)->color);
      } else if (paint.paint_type == Paint::PAINT_TYPE_GRADIENT) {
        set_source_gradient(*(Gradient*)&paint);
      }
    }

    void QuartzPen::set_source_color(const Color& c)
    {
      delete impl->current_paint;
      impl->current_paint = new SolidPaint(c);

      Color o = c.clamped();
      
      CGContextSetRGBFillColor(impl->context, o.r(), o.g(), o.b(), o.a());
    }


    void QuartzPen::set_source_gradient(const Gradient& g)
    {
      delete impl->current_paint;
      impl->current_paint = g.clone();

      /* I have invented 2-column code.  Pretend they run in parallel. */
      std::vector<CGFloat> components;         std::vector<CGFloat> locations;
      components.reserve(g.stops.size() * 4);  locations.reserve(g.stops.size());


      for (auto& stop: g.stops) {
        Color c = stop.color;
        CGFloat rgba[] = {c.r(), c.g(), c.b(), c.a() };
        components.insert(end(components), rgba, rgba + sizeof(rgba)/sizeof(*rgba));
        locations.push_back(stop.offset);
      }

      CGGradientRef gc = CGGradientCreateWithColorComponents(impl->colorspace,
                                                             &components[0],
                                                             &locations[0],
                                                             g.stops.size());
      if (impl->gradient) {
        CFRelease(impl->gradient);
      }
      impl->gradient = gc;
    }

    void QuartzPen::fill(bool preserve)
    {
      CGPathRef saved = preserve ? CGContextCopyPath(impl->context) : 0;

      if (impl->current_paint->paint_type == Paint::PAINT_TYPE_GRADIENT) {
        assert(impl->gradient != 0);
        Gradient* g = static_cast<Gradient*>(impl->current_paint);
        /* Change the current built path to a clip */
        
        emit(FillEvent(this));
        CGContextClip(impl->context);

        Matrix4& m = g->matrix;
        if (g->gradient_type == Gradient::GRADIENT_TYPE_LINEAR) {
          Point pa = m.transform_point(Point(g->linear.x1, g->linear.y1));
          Point pb = m.transform_point(Point(g->linear.x2, g->linear.y2));

          CGPoint cpa = CGPointMake(pa.x(), pa.y());
          CGPoint cpb = CGPointMake(pb.x(), pb.y());

          CGContextDrawLinearGradient(impl->context, impl->gradient, cpa, cpb,
                                      kCGGradientDrawsBeforeStartLocation
                                        | kCGGradientDrawsAfterEndLocation);
        } else {
          /* wrong-ish? radius calc by matrix multiplication?  
             because fuck you, that's why */
          Point startunsc = Point(g->radial.cx0, g->radial.cy0);
          Point startrunsc = startunsc + Point(0, g->radial.r0);
          Point endunsc = Point(g->radial.cx1, g->radial.cy1);
          Point endrunsc = endunsc + Point(0, g->radial.r1);

          Point startcenter = m.transform_point(startunsc);
          Float r1 = startcenter.dist(m.transform_point(startrunsc));
          Point endcenter = m.transform_point(endunsc);
          Float r2 = endcenter.dist(m.transform_point(endrunsc));

          CGContextDrawRadialGradient(impl->context, impl->gradient,
                                      CGPointMake(startcenter.x(), startcenter.y()), r1,
                                      CGPointMake(endcenter.x(), endcenter.y()), r2,
                                      kCGGradientDrawsBeforeStartLocation
                                       | kCGGradientDrawsAfterEndLocation);
        }
      } else {
        assert(impl->current_paint->paint_type == Paint::PAINT_TYPE_SOLID);
        emit(FillEvent(this));
        CGContextFillPath(impl->context);
      }

      if (saved) {
        CGContextAddPath(impl->context, saved);
        CGPathRelease(saved);
      }
    }

    void QuartzPen::stroke(bool preserve)
    {
      CGPathRef saved = preserve ? CGContextCopyPath(impl->context) : 0;
      emit(StrokeEvent(this));
      CGContextStrokePath(impl->context);

      if (saved) {
        CGContextAddPath(impl->context, saved);
        CGPathRelease(saved);
      }
    }

    bool QuartzPen::has_current_point() const
    {
      return !CGContextIsPathEmpty(impl->context);
    }

    Point QuartzPen::current_point() const
    {
      assert(has_current_point());
      CGPoint pt = CGContextGetPathCurrentPoint(impl->context);
      return Point(pt.x, pt.y);
    }

    void QuartzPen::move_to(Point point)
    {
      CGContextMoveToPoint(impl->context, point.x(), point.y());
    }

    void QuartzPen::line_to(Point point)
    {
      CGContextAddLineToPoint(impl->context, point.x(), point.y());
    }

    void QuartzPen::ellipse(Point p, Float rx, Float ry)
    {
      CGPoint cp = CGPointZero;
      if (has_current_point()) {
        cp = CGContextGetPathCurrentPoint(impl->context);
      }

      CGRect r = CGRectMake(p.x()-rx, p.y()-ry, 2 * rx, 2 * ry);
      CGContextAddEllipseInRect(impl->context, r);

      if (! CGPointEqualToPoint(cp, CGPointZero)) {
        CGContextMoveToPoint(impl->context, cp.x, cp.y);
      }
    }

    void QuartzPen::rectangle(const Rect& r)
    {
      CGContextAddRect(impl->context,
                       CGRectMake(r.x(), r.y(), r.width(), r.height()));
    }

    void QuartzPen::flush()
    {
      ;
    }

    Canvas* QuartzPen::canvas() const
    {
      return impl->canvas;
    }

    void QuartzPen::curve_to(Point c1, Point c2, Point p)
    {
      CGContextAddCurveToPoint(impl->context,  c1.x(), c1.y(),
                                               c2.x(), c2.y(),
                                               p.x(), p.y());
    }

    void QuartzPen::save()
    {
      CGContextSaveGState(impl->context);
    }

    void QuartzPen::restore()
    {
      CGContextRestoreGState(impl->context);
    }

    void QuartzPen::new_path()
    {
      CGContextBeginPath(impl->context);
    }

    void QuartzPen::close_path()
    {
      CGContextClosePath(impl->context);
    }

    void QuartzPen::transform(const Matrix4& m)
    {
      CGContextConcatCTM(impl->context,
                         CGAffineTransformMake(m.xx, m.yx, m.xy, m.yy, m.xw, m.yw));
    }

    Matrix4 QuartzPen::get_transform() const
    {
      CGAffineTransform t = CGAffineTransformIdentity;
      t = CGAffineTransformScale(t, 1.0, -1.0);
      t = CGAffineTransformTranslate(t, 0.0, -impl->canvas->size().height());
      t = CGAffineTransformConcat(t, CGContextGetCTM(impl->context));

      return Matrix4(t.a, t.b, t.c, t.d, t.tx, -t.ty);
    }

    void QuartzPen::rotate(float a)
    {
      CGContextRotateCTM(impl->context, a);
    }

    void QuartzPen::push_group()
    {
      CGContextBeginTransparencyLayer(impl->context, 0);
    }

    void QuartzPen::pop_group_and_paint(Float alpha)
    {
      CGContextSetAlpha(impl->context, alpha);
      CGContextEndTransparencyLayer(impl->context);
    }


    namespace {
      struct Closure {
        Closure(QuartzPen* pen,
                Mesh2d* dst,
                CGContextRef context,
                Float height,
                QuartzPen::MeshTranslation tr,
                bool include_close)
         : pen(pen),
           dst(dst),
           context(context),
           height(height),
           tr(tr),
           include_close(include_close) {}

        QuartzPen*                 pen;
        Mesh2d*                    dst;
        CGContextRef               context;
        Float                      height;
        QuartzPen::MeshTranslation tr;
        bool                       include_close;
      };

      Point translated(CGContextRef context, CGPoint p, Float h, QuartzPen::MeshTranslation tr)
      {
        CGPoint cpt = CGPointMake(p.x, p.y);
        switch (tr) {
          case AbstractPen::MESH_TRANSLATION_NONE: {
            return Point(cpt.x, cpt.y);
            break;
          }
          case AbstractPen::MESH_TRANSLATION_DEVICE_TO_USER: {
            cpt = CGContextConvertPointToUserSpace(context, cpt);
            return Point(cpt.x, cpt.y);
            break;
          }
          case AbstractPen::MESH_TRANSLATION_USER_TO_DEVICE: {
            cpt = CGContextConvertPointToDeviceSpace(context, cpt);
            return Point(cpt.x, cpt.y);
            break;
          }
        }
        assert(false);
      }

      void getter(void *info, const CGPathElement* e)
      {
        Closure* cb = (Closure*) info;
        
        switch (e->type) {
          case kCGPathElementMoveToPoint: {
            Polygon tmp;
            tmp.push_back(translated(cb->context, e->points[0], cb->height, cb->tr));

            /* Quartz does not filter useless intermediate "move-tos". Here, we're 
             * about to start a new path, and, as far as I can tell the only way 
             * the LAST path can contain a single element (which is useless) is if 
             * we just created one via this same path in preparation for more 
             * vertices.  Detect this case and replace the last Polygon with this 
             * one instead of appending a new polygon.
             */
            if ((! cb->dst->empty()) && cb->dst->back().size() == 1) {
              cb->dst->back() = tmp;
            } else {
              cb->dst->push_back(tmp);
            }
            break;
          }

          case kCGPathElementAddLineToPoint: {
            assert(!cb->dst->empty());
            cb->dst->back().push_back(translated(cb->context, e->points[0], cb->height, cb->tr));
            break;
          }

          case kCGPathElementCloseSubpath: {
            assert(! cb->dst->empty());
            
            if (cb->include_close) {
              Polygon& running = cb->dst->back();
              assert(! running.empty());
              running.push_back(running.front());
            }
            break;
          }

          /* we're boxing these for now. */
          case kCGPathElementAddCurveToPoint: {
            /* FIXME: we're actually gonna have to evaluate this curve. */
            assert(! cb->dst->empty());
            Polygon& running = cb->dst->back();
            running.push_back(translated(cb->context, e->points[0], cb->height, cb->tr));
            running.push_back(translated(cb->context, e->points[1], cb->height, cb->tr));
            running.push_back(translated(cb->context, e->points[2], cb->height, cb->tr));
            break;
          }

          case kCGPathElementAddQuadCurveToPoint: {
            /* FIXME: and this one too. */
            assert(! cb->dst->empty());
            Polygon& running = cb->dst->back();
            running.push_back(translated(cb->context, e->points[0], cb->height, cb->tr));
            running.push_back(translated(cb->context, e->points[1], cb->height, cb->tr));
            break;
          }
        }

      }
    }

    Mesh2d QuartzPen::path_to_mesh2d(Float tolerance,
                                     MeshTranslation trans,
                                     bool include_closed) const
    {
      Mesh2d  r;
      CGPathRef path = CGContextCopyPath(impl->context);

      Closure closure(const_cast<QuartzPen*>(this),
                      &r, impl->context,
                      impl->canvas->size().height(),
                      trans, include_closed);

      CGPathApply(path, &closure, getter);
      if (r.size() >= 1 && r.back().size() == 1)
        r.pop_back();

      CGPathRelease(path);
      return r;
    }
  }
}

#endif
