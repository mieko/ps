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

#ifndef AGG_BEZIER_ARC_INCLUDED_HH
#define AGG_BEZIER_ARC_INCLUDED_HH

namespace agg
{
  using Ps::Float;

    //-----------------------------------------------------------------------
    void arc_to_bezier(Float cx, Float cy, Float rx, Float ry,
                       Float start_angle, Float sweep_angle,
                       Float* curve);


    //==============================================================bezier_arc
    //
    // See implemantaion agg_bezier_arc.cpp
    //
    class bezier_arc
    {
    public:
        //--------------------------------------------------------------------
        bezier_arc() : m_vertex(26), m_num_vertices(0) {}
        bezier_arc(Float x,  Float y,
                   Float rx, Float ry,
                   Float start_angle,
                   Float sweep_angle)
        {
            init(x, y, rx, ry, start_angle, sweep_angle);
        }

        //--------------------------------------------------------------------
        void init(Float x,  Float y,
                  Float rx, Float ry,
                  Float start_angle,
                  Float sweep_angle);


        // Supplemantary functions. num_vertices() actually returns Floatd
        // number of vertices. That is, for 1 vertex it returns 2.
        //--------------------------------------------------------------------
        unsigned  num_vertices() const { return m_num_vertices; }
        const Float* vertices() const { return m_vertices;     }
        Float*       vertices()       { return m_vertices;     }

    private:
        unsigned m_vertex;
        unsigned m_num_vertices;
        Float   m_vertices[26];
    };



    //==========================================================bezier_arc_svg
    // Compute an SVG-style bezier arc.
    //
    // Computes an elliptical arc from (x1, y1) to (x2, y2). The size and
    // orientation of the ellipse are defined by two radii (rx, ry)
    // and an x-axis-rotation, which indicates how the ellipse as a whole
    // is rotated relative to the current coordinate system. The center
    // (cx, cy) of the ellipse is calculated automatically to satisfy the
    // constraints imposed by the other parameters.
    // large-arc-flag and sweep-flag contribute to the automatic calculations
    // and help determine how the arc is drawn.
    class bezier_arc_svg
    {
    public:
        //--------------------------------------------------------------------
        bezier_arc_svg() : m_arc(), m_radii_ok(false) {}

        bezier_arc_svg(Float x1, Float y1,
                       Float rx, Float ry,
                       Float angle,
                       bool large_arc_flag,
                       bool sweep_flag,
                       Float x2, Float y2) :
            m_arc(), m_radii_ok(false)
        {
            init(x1, y1, rx, ry, angle, large_arc_flag, sweep_flag, x2, y2);
        }

        //--------------------------------------------------------------------
        void init(Float x1, Float y1,
                  Float rx, Float ry,
                  Float angle,
                  bool large_arc_flag,
                  bool sweep_flag,
                  Float x2, Float y2);

        //--------------------------------------------------------------------
        bool radii_ok() const { return m_radii_ok; }


        //--------------------------------------------------------------------
        // Supplemantary functions. num_vertices() actually returns Floats
        // number of vertices. That is, for 1 vertex it returns 2.
        //--------------------------------------------------------------------
        unsigned  num_vertices() const { return m_arc.num_vertices(); }
        const Float* vertices() const { return m_arc.vertices();     }
        Float*       vertices()       { return m_arc.vertices();     }

    private:
        bezier_arc m_arc;
        bool       m_radii_ok;
    };


}


#endif