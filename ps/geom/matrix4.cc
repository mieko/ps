#include "matrix4.hh"

#include "point.hh"
#include "rect.hh"

#include <cstring>
#include <cmath>
#include <cassert>

/* Based on Mesa 3-D, which carries this notice: 
 *
 * Mesa 3-D graphics library
 * Version:  6.3
 *
 * Copyright (C) 1999-2005  Brian Paul   All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * BRIAN PAUL BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
 * AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

namespace Ps {

  const Matrix4 Matrix4::rotated(Float angle, Float x, Float y, Float z) const
  {
    bool optimized = false;
    Float xx, yy, zz, xy, yz, zx, xs, ys, zs, one_c;
    Matrix4 m;

    Float a_rad = angle;
    Float s = sin(a_rad);
    Float c = cos(a_rad);

    if (x == 0.0f) {
      if (y == 0.0f) {
        if (z != 0.0f) {
          optimized = true;
          /* rotate only around z-axis */
          m(0,0) = c;
          m(1,1) = c;
          if (z < 0.0) {
            m(0,1) = s;
            m(1,0) = -s;
          } else {
            m(0,1) = -s;
            m(1,0) = s;
          }
        }
      } else if (z == 0.0) {
        optimized = true;
        /* rotate only around y-axis */
        m(0,0) = c;
        m(2,2) = c;
        if (y < 0.0f) {
          m(0,2) = -s;
          m(2,0) = s;
        } else {
          m(0,2) = s;
          m(2,0) = -s;
        }
      }
    } else if (y == 0.0f) {
      if (z == 0.0f) {
        optimized = true;
        /* rotate only around x-axis */
        m(1,1) = c;
        m(2,2) = c;
        if (x < 0.0f) {
          m(1,2) = s;
          m(2,1) = -s;
        } else {
          m(1,2) = -s;
          m(2,1) = s;
        }
      }
    }

    if (!optimized) {
      const Float mag = sqrt(x * x + y * y + z * z);

      if (mag <= 1.0e-4f) {
        /* no rotation, leave mat as-is */
        return *this;
      }

      x /= mag;
      y /= mag;
      z /= mag;

      xx = x * x;
      yy = y * y;
      zz = z * z;
      xy = x * y;
      yz = y * z;
      zx = z * x;
      xs = x * s;
      ys = y * s;
      zs = z * s;
      one_c = 1.0f - c;

      /* We already hold the identity-matrix so we can skip some statements */
      m(0,0) = (one_c * xx) + c;
      m(0,1) = (one_c * xy) - zs;
      m(0,2) = (one_c * zx) + ys;

      m(1,0) = (one_c * xy) + zs;
      m(1,1) = (one_c * yy) + c;
      m(1,2) = (one_c * yz) - xs;

      m(2,0) = (one_c * zx) - ys;
      m(2,1) = (one_c * yz) + xs;
      m(2,2) = (one_c * zz) + c;
    }

    return (*this * m);
  }

  const Matrix4 Matrix4::translated(Float x, Float y, Float z) const
  {
    Matrix4 r(*this);
    Float* m = &r(0,0);
    m[12] = m[0] * x + m[4] * y + m[8]  * z + m[12];
    m[13] = m[1] * x + m[5] * y + m[9]  * z + m[13];
    m[14] = m[2] * x + m[6] * y + m[10] * z + m[14];
    m[15] = m[3] * x + m[7] * y + m[11] * z + m[15];
    return r;
  }

  Matrix4& Matrix4::scale(Float dx, Float dy, Float dz)
  {
    xx *= dx; xy *= dy; xz *= dz;
    yx *= dx; yy *= dy; yz *= dz;
    zx *= dx; zy *= dy; zz *= dz;
    wx *= dx; wy *= dy; wz *= dz;
    return *this;
  }


  const Matrix4 Matrix4::frustum(Float clipl,  Float clipr,
                           Float clipb,  Float clipt,
                           Float z_near, Float z_far)
  {
    Float x = (2.0f * z_near) / (clipr - clipl);
    Float y = (2.0f * z_near) / (clipt - clipb);
    Float a = (clipr + clipl) / (clipr - clipl);
    Float b = (clipt + clipb) / (clipt - clipb);
    Float c = -(z_far + z_near) / ( z_far - z_near);
    Float d = -(2.0f * z_far * z_near) / (z_far - z_near);

    Matrix4 r;
    r(0,0) = x;  r(0,1) = 0;  r(0,2) =  a; r(0,3) = 0;
    r(1,0) = 0;  r(1,1) = y;  r(1,2) =  b; r(1,3) = 0;
    r(2,0) = 0;  r(2,1) = 0;  r(2,2) =  c; r(2,3) = d;
    r(3,0) = 0;  r(3,1) = 0;  r(3,2) = -1; r(3,3) = 0;
    return r;
  }

  const Matrix4 Matrix4::ortho(Float left, Float right,
                               Float bottom, Float top,
                               Float nearval, Float farval)
  {
    Matrix4 r;
    r(0,0) = 2.0f / (right-left);
    r(0,1) = 0.0f;
    r(0,2) = 0.0f;
    r(0,3) = -(right + left) / (right - left);

    r(1,0) = 0.0f;
    r(1,1) = 2.0f / (top-bottom);
    r(1,2) = 0.0f;
    r(1,3) = -(top + bottom) / (top - bottom);

    r(2,0) = 0.0f;
    r(2,1) = 0.0f;
    r(2,2) = -2.0f / (farval - nearval);
    r(2,3) = -(farval + nearval) / (farval - nearval);

    r(3,0) = 0.0f;
    r(3,1) = 0.0f;
    r(3,2) = 0.0f;
    r(3,3) = 1.0f;
    return r;
  }

  const Matrix4 Matrix4::perspective(Float fovy, Float a, Float z_near, Float z_far)
  {
    Float ymax = z_near * tan(fovy * (PI / 360.0f));
    return frustum(-ymax * a, ymax * a, -ymax, ymax, z_near, z_far);
  }

  namespace {
    inline void mult_matrix_vec4(const Matrix4&  matrix, 
                                 Float*  in, 
                                 Float*  out)
    {
      for (size_t i = 0; i != 4; ++i)
        out[i] = in[0] * matrix[0*4+i]
                  + in[1] * matrix[1*4+i]
                  + in[2] * matrix[2*4+i]
                  + in[3] * matrix[3*4+i];
    }
  }

  void Matrix4::project(Float objx, 
                        Float objy, 
                        Float objz,
                        const Matrix4&  modelview,
                        const Matrix4&  projection,
                        const Rect&  viewport,
                        Float*  outx, 
                        Float*  outy, 
                        Float*  outz,
                        bool invert_y)
  {
    assert(&modelview != &projection);
    assert(outx && outy && outz);


#ifndef NDEBUG
    for (size_t i = 0; i != 16; ++i) {
      assert(! isnan(modelview[i]));
      assert(! isnan(projection[i]));
    }
#endif

    assert(viewport.x() == 0 && viewport.y() == 0);
    Float in[4] = {objx, objy, objz, 1.0f };
    Float out[4];

    mult_matrix_vec4(modelview, in, out);
    mult_matrix_vec4(projection, out, in);

    assert(in[3] != 0.0f);

    in[0] /= in[3]; assert(! isnan(in[0]));
    in[1] /= in[3]; assert(! isnan(in[1]));
    in[2] /= in[3]; assert(! isnan(in[2]));

    /* Map x, y and z to range 0-1 */
    in[0] = in[0] * 0.5f + 0.5f;
    in[1] = in[1] * 0.5f + 0.5f;
    in[2] = in[2] * 0.5f + 0.5f;

    Float vx = viewport.x(), vy = viewport.y(),
          vw = viewport.width(), vh = viewport.height();
    /* Map x,y to viewport */
    in[0] = in[0] * vw + vx;
    in[1] = in[1] * vh + vy;

    *outx = in[0];
    *outy = invert_y ? vh - in[1] : in[1];
    *outz = in[2];
  }

  void Matrix4::unproject(Float winx, 
                          Float winy, 
                          Float winz,
                          const Matrix4&  modelview,
                          const Matrix4&  projection,
                          const Rect&     viewport,
                          Float* outx, Float* outy, Float* outz)
  {
    assert(outx && outy && outz);

    Matrix4 final_matrix = (modelview * projection).inverted();
    Float in[] = {winx, winy, winz, 1.0f};

    in[0] = (in[0] - viewport.x()) / viewport.width();
    in[1] = (in[1] - viewport.y()) / viewport.height();

    /* Map to range -1 to 1 */
    in[0] = in[0] * 2 - 1;
    in[1] = in[1] * 2 - 1;
    in[2] = in[2] * 2 - 1;

    Float out[4];
    mult_matrix_vec4(final_matrix, in, out);
    assert(out[3] != 0.0f);

    out[0] /= out[3];
    out[1] /= out[3];
    out[2] /= out[3];
    *outx = out[0];
    *outy = out[1];
    *outz = out[2];
  }

  const Matrix4 Matrix4::inverted() const
  {
    const Matrix4&  m = *this;
    Matrix4 inv;

    inv[0] =   m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15]
             + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    inv[4] =  -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15]
             - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    inv[8] =   m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15]
             + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    inv[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14]
             - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
    inv[1] =  -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15]
             - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    inv[5] =   m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15]
             + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    inv[9] =  -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15]
             - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    inv[13] =  m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14]
             + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
    inv[2] =   m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15]
             + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
    inv[6] =  -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15]
             - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
    inv[10] =  m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15]
             + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
    inv[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14]
             - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
    inv[3] =  -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11]
             - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
    inv[7] =   m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11]
             + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
    inv[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11]
             - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
    inv[15] =  m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10]
             + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];

    Float det =  m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];

    assert(det != 0.0f);

    for (size_t i = 0; i != 16; ++i)
      inv[i] *= det;

    return inv;
  }

  std::ostream& operator<<(std::ostream& os, const Ps::Matrix4& m)
  {
    if (m.is_identity()) {
      os << "M(identity)";
      return os;
    }

    const Ps::Float* f = m.array();
    os << "M(";

    for (size_t i = 0; i != 16; ++i) {
      if (i > 0 && (i % 4) == 0) {
        os << "; ";
      }

      os << f[i];
      if (i != 15) {
        os << ", ";
      }
    }
    
    os << ")";
    return os;
  }


}
