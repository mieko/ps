#ifndef PS_GEOM_INTERPOLATE_HH
#define PS_GEOM_INTERPOLATE_HH

#include <ps/geom/color.hh>
#include <ps/geom/point.hh>

#include <cstdlib>

namespace Ps {
  namespace Particle {

    class FloatZone
    {
    public:
      Float min;
      Float max;

      FloatZone(Float v)
        : min(v), max(v) {}

      FloatZone(Float min, Float max)
        : min(min), max(max) { }

      Float random() const
      {
        return min == max ? min : min + ((max - min) * drand48());
      }

      Float lerp(Float progress) const
      {
        return min + ((max - min) * progress);
      }
    };

    class ColorZone
    {
    public:
      enum Channels {
        NONE = 0,
        R    = 1 << 0,
        G    = 1 << 1,
        B    = 1 << 2,
        A    = 1 << 3,
        RGB  = R | G | B,
        RGBA = R | G | B | A
      };

      FloatZone r, g, b, a;

      ColorZone(const Color& v)
        : r(v.r()), g(v.g()), b(v.b()), a(v.a()), channels(RGBA),
          fixed(true),
          fixed_color(v) {}

      ColorZone(const Color& min, const Color& max, unsigned channels = RGBA)
        : r(min.r(), max.r()), g(min.g(), max.g()), b(min.b(), max.b()),
          a(min.a(), max.a()),
          channels(channels), fixed(false) {}

      Color random() const
      {
        if (fixed)
          return fixed_color;
        return Color(((channels & R) ? r.random() : r.min),
                    ((channels & G) ? g.random() : g.min),
                    ((channels & B) ? b.random() : b.min),
                    ((channels & A) ? a.random() : a.min));
      }

      Color lerp(Float progress) const
      {
        if (fixed)
          return fixed_color;

        return Color(((channels & R) ? r.lerp(progress) : r.min),
                    ((channels & G) ? g.lerp(progress) : g.min),
                    ((channels & B) ? b.lerp(progress) : b.min),
                    ((channels & A) ? a.lerp(progress) : a.min));
      }

    private:
      unsigned channels;
      bool     fixed;
      Color    fixed_color;
    };

    class AngleZone
    {
    public:
      Float direction;
      Float spread;

      AngleZone(Float direction, Float spread = 0.0f)
        : direction(direction), spread(spread) { }

      Float random() const
      {
        Float d = spread * drand48();
        return direction - (spread * 0.5f) + d;
      }

      Float lerp(Float progress) const
      {
        return (direction - (spread * 0.5f)) + (spread * progress);
      }

    };

    class LineZone
    {
    public:
      Point      p1;
      Point      p2;
      FloatZone  point_along;

      LineZone(Point p1, Point p2,
                FloatZone point_along = FloatZone(0.0f, 1.0f))
        : p1(p1), p2(p2), point_along(point_along) {}

      Point random() const
      {
        Float d = point_along.random();
        return Point((p2.x() - p1.x()) * d, (p2.y() - p1.y()) * d);
      }

      Point lerp(Float progress) const
      {
        return Point((p2.x() - p1.x()) * progress,
                     (p2.y() - p1.y()) * progress);
      }

    };
  }
}

#endif

