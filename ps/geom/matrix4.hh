#ifndef PS_SG_MATRIX4_HH
#define PS_SG_MATRIX4_HH

#include "point.hh"
#include "size.hh"

#include <cassert>
#include <cstring>
#include <iosfwd>

namespace Ps {
  class Matrix4
  {
  public:
                          Matrix4();
                          Matrix4(const Matrix4&);
    explicit              Matrix4(Float* float16);

    /* 3x2 2D, common, SVG, etc. */
    explicit              Matrix4(Float xx, Float yx,
                                  Float xy, Float yy,
                                  Float x0, Float y0);

    static const Matrix4  uninitialized();
    static const Matrix4  zero();

    bool                  is_identity() const;
    void                  set_identity();

    Float*                array();
    const Float*          array() const;

    Matrix4&              operator=(const Matrix4&);
    bool                  operator==(const Matrix4&) const;
    bool                  operator!=(const Matrix4&) const;
    const Matrix4         operator*(const Matrix4&) const;
    Matrix4&              operator*=(const Matrix4&);

    /* col/row access */
    Float&                operator()(size_t r, size_t c);
    const Float&          operator()(size_t r, size_t c) const;

    /* array-like access */
    Float&                operator[](size_t i);
    const Float&          operator[](size_t i) const;

    void                  transform_point(Float* x, Float* y, Float* z,
                                          Float* w) const;
    const Point           transform_point(Point in) const;

    Matrix4&              rotate(Float angler, Float x, Float y, Float z);
    const Matrix4         rotated(Float angler, Float x, Float y, Float z) const;

    /* 2D z-axis */
    Matrix4&              rotate(Float angler);
    const Matrix4         rotated(Float angler) const;

    Matrix4&              translate(Float x, Float y, Float z);
    const Matrix4         translated(Float x, Float y, Float z) const;
    Matrix4&              translate(Point p);
    const Matrix4         translated(Point p) const;

    Matrix4&              scale(Float dx, Float dy, Float dz);
    const Matrix4         scaled(Float dx, Float dy, Float dz) const;

    Matrix4&              invert();
    const Matrix4         inverted() const;

    static const Matrix4  frustum(Float clipl,  Float clipr,
                                  Float clipb,  Float clipt,
                                  Float z_near, Float z_far);

    static const Matrix4  perspective(Float fovy, Float aspect,
                                      Float z_near, Float z_far);

    static const Matrix4  ortho(Float left, Float right,
                                Float bottom, Float top,
                                Float nearval, Float farval);

    static void           project(Float objx, Float objy, Float objz,
                                  const Matrix4& modelview,
                                  const Matrix4& projection,
                                  const Rect&   viewport,
                                  Float* outx, Float* outy, Float* outz,
                                  bool invert_y = true);

    static void           unproject(Float winx, Float winy, Float winz,
                                    const Matrix4& modelview,
                                    const Matrix4& projection,
                                    const Rect&   viewport,
                                    Float* outx, Float* outy, Float* outz);
  private:
    Matrix4(int);

  public:
    // column ->
    Float xx, yx, zx, wx;
    Float xy, yy, zy, wy;
    Float xz, yz, zz, wz;
    Float xw, yw, zw, ww;
  };

  inline Matrix4::Matrix4()
   : xx(1.0f), yx(0.0f), zx(0.0f), wx(0.0f),
     xy(0.0f), yy(1.0f), zy(0.0f), wy(0.0f),
     xz(0.0f), yz(0.0f), zz(1.0f), wz(0.0f),
     xw(0.0f), yw(0.0f), zw(0.0f), ww(1.0f)
  {
    ;
  }

  inline Matrix4::Matrix4(const Matrix4& rhs)
  {
    std::memcpy(this, &rhs, sizeof(*this));
  }

  inline Matrix4::Matrix4(float* f)
   : xx(f[ 0]), yx(f[ 1]), zx(f[ 2]), wx(f[ 3]),
     xy(f[ 4]), yy(f[ 5]), zy(f[ 6]), wy(f[ 7]),
     xz(f[ 8]), yz(f[ 9]), zz(f[10]), wz(f[11]),
     xw(f[12]), yw(f[13]), zw(f[14]), ww(f[15])
  {
    ;
  }

  inline Matrix4::Matrix4(Float xx, Float yx,
                          Float xy, Float yy,
                          Float x0, Float y0)
  {
    set_identity();
    this->xx = xx; this->yx = yx;
    this->xy = xy; this->yy = yy;
    this->xw = x0; this->yw = y0;
  }


  inline Matrix4::Matrix4(int)
  {
    ;
  }

  inline const Matrix4 Matrix4::uninitialized()
  {
    return Matrix4((int) 1);
  }

  inline const Matrix4 Matrix4::zero()
  {
    Matrix4 r = Matrix4::uninitialized();
    std::memset(&r, '\0', sizeof(Matrix4));

    return r;
  }


  inline Float* Matrix4::array()
  {
    return &xx;
  }

  inline const Float* Matrix4::array() const
  {
    return &xx;
  }

  inline bool Matrix4::is_identity() const
  {
    return (*this == Matrix4());
  }
  
  inline void Matrix4::set_identity()
  {
    *this = Matrix4();
  }

  inline Matrix4& Matrix4::operator=(const Matrix4& rhs)
  {
    std::memcpy(this, &rhs, sizeof(*this));
    return *this;
  }

  inline bool Matrix4::operator==(const Matrix4& m) const
  {
    const Float* l = this->array();
    const Float* r = m.array();
    for (size_t i = 0; i != 16; ++i) {
      if (l[i] != r[i]) {
        return false;
      }
    }
    return true;
  }

  inline bool Matrix4::operator!=(const Matrix4& m) const
  {
    return !(*this == m);
  }


  inline Matrix4& Matrix4::operator*=(const Matrix4& rhs)
  {
    *this = (*this * rhs);
    return *this;
  }

  inline const Matrix4 Matrix4::operator*(const Matrix4& o) const
  {
    Matrix4 m = Matrix4::uninitialized();
    m.xx = xx * o.xx + xy * o.yx + xz * o.zx + xw * o.wx,
    m.xy = xx * o.xy + xy * o.yy + xz * o.zy + xw * o.wy,
    m.xz = xx * o.xz + xy * o.yz + xz * o.zz + xw * o.wz,
    m.xw = xx * o.xw + xy * o.yw + xz * o.zw + xw * o.ww,

    m.yx = yx * o.xx + yy * o.yx + yz * o.zx + yw * o.wx,
    m.yy = yx * o.xy + yy * o.yy + yz * o.zy + yw * o.wy,
    m.yz = yx * o.xz + yy * o.yz + yz * o.zz + yw * o.wz,
    m.yw = yx * o.xw + yy * o.yw + yz * o.zw + yw * o.ww,

    m.zx = zx * o.xx + zy * o.yx + zz * o.zx + zw * o.wx,
    m.zy = zx * o.xy + zy * o.yy + zz * o.zy + zw * o.wy,
    m.zz = zx * o.xz + zy * o.yz + zz * o.zz + zw * o.wz,
    m.zw = zx * o.xw + zy * o.yw + zz * o.zw + zw * o.ww,

    m.wx = wx * o.xx + wy * o.yx + wz * o.zx + ww * o.wx,
    m.wy = wx * o.xy + wy * o.yy + wz * o.zy + ww * o.wy,
    m.wz = wx * o.xz + wy * o.yz + wz * o.zz + ww * o.wz,
    m.ww = wx * o.xw + wy * o.yw + wz * o.zw + ww * o.ww;
    return m;
  }


  inline Point operator*(Point p, const Matrix4& m)
  {
    return m.transform_point(p);
  }

  inline Point operator*(const Matrix4& m, Point p)
  {
    return p * m;
  }

  inline Float& Matrix4::operator()(size_t r, size_t c)
  {
    assert(&ww == &xx + 15);
    return (static_cast<Float*>(&xx))[c * 4 + r];
  }

  inline const Float& Matrix4::operator()(size_t r, size_t c) const
  {
    assert(&ww == &xx + 15);
    return (const_cast<const Float*>(&xx))[c * 4 + r];
  }

  inline Float& Matrix4::operator[](size_t i)
  {
    return array()[i];
  }

  inline const Float& Matrix4::operator[](size_t i) const
  {
    return array()[i];
  }

  inline void Matrix4::transform_point(Float* x, 
                                       Float* y, 
                                       Float* z, 
                                       Float* w) const
  {
    assert(x && y && z && w);

    Float px = *x, py = *y, pz = *z, pw = *w;
    *x = xx * px + xy * py + xz * pz + xw * pw;
    *y = yx * px + yy * py + yz * pz + yw * pw;
    *z = zx * px + zy * py + zz * pz + zw * pw;
    *w = wx * px + wy * py + wz * pz + ww * pw;
  }

  inline const Point Matrix4::transform_point(Point p) const
  {
    return Point(xx * p.x() + xy * p.y() + xw,
                 yx * p.x() + yy * p.y() + yw);
  }

  inline Matrix4& Matrix4::rotate(Float angle)
  {
    return rotate(angle, 0.0f, 0.0f, 1.0f);
  }

  inline const Matrix4 Matrix4::rotated(Float angle) const
  {
    return rotated(angle, 0.0f, 0.0f, 1.0f);
  }

  inline Matrix4& Matrix4::rotate(Float angled, Float x, Float y, Float z)
  {
    *this = rotated(angled, x, y, z);
    return *this;
  }

  inline Matrix4& Matrix4::translate(Point p)
  {
    return translate(p.x(), p.y(), 0.0f);
  }

  inline const Matrix4 Matrix4::translated(Point p) const
  {
    return translated(p.x(), p.y(), 0.0f);
  }

  inline Matrix4& Matrix4::translate(Float x, Float y, Float z)
  {
    *this = translated(x, y, z);
    return *this;
  }

  inline const Matrix4 Matrix4::scaled(Float dx, Float dy, Float dz) const
  {
    Matrix4 r(*this);
    r.scale(dx, dy, dz);
    return r;
  }

  inline Matrix4& Matrix4::invert()
  {
    *this = inverted();
    return *this;
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Matrix4& m);
}


#endif
