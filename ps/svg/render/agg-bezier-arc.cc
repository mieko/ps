//----------------------------------------------------------------------------
// Anti-Grain Geometry - Version 2.4
// Copyright (C) 2002-2005 Maxim Shemanarev (http://www.antigrain.com)
//
// Permission to copy, use, modify, sell and distribute this software
// is granted provided this copyright notice appears in all copies.
// This software is provided "as is" without express or implied
// warranty, and with no claim as to its suitability for any purpose.
//
//----------------------------------------------------------------------------
// Contact: mcseem@antigrain.com
//          mcseemagg@yahoo.com
//          http://www.antigrain.com
//----------------------------------------------------------------------------
//
// Arc generator. Produces at most 4 consecutive cubic bezier curves, i.e.,
// 4, 7, 10, or 13 vertices.
//
//----------------------------------------------------------------------------

#include <ps/geom/matrix4.hh>
#include <math.h>
#include "agg-bezier-arc.hh"

#define pi ::Ps::PI
namespace agg
{

    // This epsilon is used to prevent us from adding degenerate curves
    // (converging to a single point).
    // The value isn't very critical. Function arc_to_bezier() has a limit
    // of the sweep_angle. If fabs(sweep_angle) exceeds pi/2 the curve
    // becomes inaccurate. But slight exceeding is quite appropriate.
    //-------------------------------------------------bezier_arc_angle_epsilon
    const Float bezier_arc_angle_epsilon = 0.01;

    //------------------------------------------------------------arc_to_bezier
    void arc_to_bezier(Float cx, Float cy, Float rx, Float ry,
                       Float start_angle, Float sweep_angle,
                       Float* curve)
    {
        Float x0 = cos(sweep_angle / 2.0);
        Float y0 = sin(sweep_angle / 2.0);
        Float tx = (1.0 - x0) * 4.0 / 3.0;
        Float ty = y0 - tx * x0 / y0;
        Float px[4];
        Float py[4];
        px[0] =  x0;
        py[0] = -y0;
        px[1] =  x0 + tx;
        py[1] = -ty;
        px[2] =  x0 + tx;
        py[2] =  ty;
        px[3] =  x0;
        py[3] =  y0;

        Float sn = sin(start_angle + sweep_angle / 2.0);
        Float cs = cos(start_angle + sweep_angle / 2.0);

        unsigned i;
        for (i = 0; i < 4; i++) {
            curve[i * 2]     = cx + rx * (px[i] * cs - py[i] * sn);
            curve[i * 2 + 1] = cy + ry * (px[i] * sn + py[i] * cs);
        }
    }



    //------------------------------------------------------------------------
    void bezier_arc::init(Float x,  Float y,
                          Float rx, Float ry,
                          Float start_angle,
                          Float sweep_angle)
    {
        start_angle = fmod(start_angle, 2.0 * pi);
        if (sweep_angle >=  2.0 * pi) 
          sweep_angle =  2.0 * pi;
        if (sweep_angle <= -2.0 * pi) 
          sweep_angle = -2.0 * pi;

        if (fabs(sweep_angle) < 1e-10) {
            m_num_vertices = 4;
            m_vertices[0] = x + rx * cos(start_angle);
            m_vertices[1] = y + ry * sin(start_angle);
            m_vertices[2] = x + rx * cos(start_angle + sweep_angle);
            m_vertices[3] = y + ry * sin(start_angle + sweep_angle);
            return;
        }

        Float total_sweep = 0.0;
        Float local_sweep = 0.0;
        Float prev_sweep;
        m_num_vertices = 2;
        bool done = false;
        do {
            if (sweep_angle < 0.0) {
                prev_sweep  = total_sweep;
                local_sweep = -pi * 0.5;
                total_sweep -= pi * 0.5;
                if (total_sweep <= sweep_angle + bezier_arc_angle_epsilon)  {
                    local_sweep = sweep_angle - prev_sweep;
                    done = true;
                }
            } else {
                prev_sweep  = total_sweep;
                local_sweep =  pi * 0.5;
                total_sweep += pi * 0.5;
                if (total_sweep >= sweep_angle - bezier_arc_angle_epsilon) {
                    local_sweep = sweep_angle - prev_sweep;
                    done = true;
                }
            }

            arc_to_bezier(x, y, rx, ry,
                          start_angle,
                          local_sweep,
                          m_vertices + m_num_vertices - 2);

            m_num_vertices += 6;
            start_angle += local_sweep;
        } while (!done && m_num_vertices < 26);
    }




    //--------------------------------------------------------------------
    void bezier_arc_svg::init(Float x0, Float y0,
                              Float rx, Float ry,
                              Float angle,
                              bool large_arc_flag,
                              bool sweep_flag,
                              Float x2, Float y2)
    {
        m_radii_ok = true;

        if (rx < 0.0) 
          rx = -rx;
        if (ry < 0.0) 
          ry = -rx;

        // Calculate the middle point between
        // the current and the final points
        //------------------------
        Float dx2 = (x0 - x2) / 2.0;
        Float dy2 = (y0 - y2) / 2.0;

        Float cos_a = cos(angle);
        Float sin_a = sin(angle);

        // Calculate (x1, y1)
        //------------------------
        Float x1 =  cos_a * dx2 + sin_a * dy2;
        Float y1 = -sin_a * dx2 + cos_a * dy2;

        // Ensure radii are large enough
        //------------------------
        Float prx = rx * rx;
        Float pry = ry * ry;
        Float px1 = x1 * x1;
        Float py1 = y1 * y1;

        // Check that radii are large enough
        //------------------------
        Float radii_check = px1/prx + py1/pry;
        if (radii_check > 1.0) {
            rx = sqrt(radii_check) * rx;
            ry = sqrt(radii_check) * ry;
            prx = rx * rx;
            pry = ry * ry;
            if (radii_check > 10.0) 
              m_radii_ok = false;
        }

        // Calculate (cx1, cy1)
        //------------------------
        Float sign = (large_arc_flag == sweep_flag) ? -1.0 : 1.0;
        Float sq   = (prx*pry - prx*py1 - pry*px1) / (prx*py1 + pry*px1);
        Float coef = sign * sqrt((sq < 0) ? 0 : sq);
        Float cx1  = coef *  ((rx * y1) / ry);
        Float cy1  = coef * -((ry * x1) / rx);

        //
        // Calculate (cx, cy) from (cx1, cy1)
        //------------------------
        Float sx2 = (x0 + x2) / 2.0;
        Float sy2 = (y0 + y2) / 2.0;
        Float cx = sx2 + (cos_a * cx1 - sin_a * cy1);
        Float cy = sy2 + (sin_a * cx1 + cos_a * cy1);

        // Calculate the start_angle (angle1) and the sweep_angle (dangle)
        //------------------------
        Float ux =  (x1 - cx1) / rx;
        Float uy =  (y1 - cy1) / ry;
        Float vx = (-x1 - cx1) / rx;
        Float vy = (-y1 - cy1) / ry;
        Float p, n;

        // Calculate the angle start
        //------------------------
        n = sqrt(ux*ux + uy*uy);
        p = ux; // (1 * ux) + (0 * uy)
        sign = (uy < 0) ? -1.0 : 1.0;
        Float v = p / n;
        if (v < -1.0) 
          v = -1.0;
        if (v >  1.0) 
          v =  1.0;
        Float start_angle = sign * acos(v);

        // Calculate the sweep angle
        //------------------------
        n = sqrt((ux*ux + uy*uy) * (vx*vx + vy*vy));
        p = ux * vx + uy * vy;
        sign = (ux * vy - uy * vx < 0) ? -1.0 : 1.0;
        v = p / n;
        if (v < -1.0) 
          v = -1.0;
        if (v >  1.0) 
          v =  1.0;
        Float sweep_angle = sign * acos(v);
        if (!sweep_flag && sweep_angle > 0) {
            sweep_angle -= pi * 2.0;
        } else if (sweep_flag && sweep_angle < 0) {
            sweep_angle += pi * 2.0;
        }

        // We can now build and transform the resulting arc
        //------------------------
        m_arc.init(0.0, 0.0, rx, ry, start_angle, sweep_angle);



        Ps::Matrix4 mtx;
        mtx.rotate(angle);
        mtx.translate(Ps::Point(cx, cy));
        for (size_t i = 2; i < m_arc.num_vertices()-2; i += 2) {
          Ps::Point p(*(m_arc.vertices() + i), *(m_arc.vertices() + i + 1));
          p = mtx.transform_point(p);
          *(m_arc.vertices() + i) = p.x();
          *(m_arc.vertices() + i + 1) = p.y();
        }



        // We must make sure that the starting and ending points
        // exactly coincide with the initial (x0,y0) and (x2,y2)
        m_arc.vertices()[0] = x0;
        m_arc.vertices()[1] = y0;
        if (m_arc.num_vertices() > 2) {
            m_arc.vertices()[m_arc.num_vertices() - 2] = x2;
            m_arc.vertices()[m_arc.num_vertices() - 1] = y2;
        }
      }

  }
