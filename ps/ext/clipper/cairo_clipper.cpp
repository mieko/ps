#if 0
/*******************************************************************************
 *                                                                              *
 * Author    :  Angus Johnson                                                   *
 * Version   :  1.1                                                             *
 * Date      :  4 April 2011                                                    *
 * Copyright :  Angus Johnson 2010-2011                                         *
 *                                                                              *
 * License:                                                                     *
 * Use, modification & distribution is subject to Boost Software License Ver 1. *
 * http://www.boost.org/LICENSE_1_0.txt                                         *
 *                                                                              *
 * Modified by Mike Owens to support coordinate transformation                  *
 *******************************************************************************/

#include <stdexcept>
#include <cmath>
#include <cairo.h>
#include "clipper.hpp"
#include "cairo_clipper.hpp"

namespace ClipperLib {
  namespace cairo {

    namespace {
      inline long64 Round(double val)
      {
        if (val < 0)
          return (long64)(val - 0.5);
        else
          return (long64)(val + 0.5);
      }

      inline void transform_point(cairo_t* pen, Transform transform,
                                  double* x, double* y)
      {
        switch (transform)
        {
          case tDeviceToUser:
            cairo_device_to_user(pen, x, y);
            break;
          case tUserToDevice:
            cairo_user_to_device(pen, x, y);
            break;
          default:
            ;
        }
      }
    }

    void cairo_to_clipper(cairo_t* cr,
                          Polygons &pg,
                          double multiplier,
                          Transform transform,
                          double tolerance)
    {
      double scaling = multiplier;

      pg.clear();
      cairo_path_t *path = 0;
      if (tolerance != 0.0) {
        cairo_save(cr);
        cairo_set_tolerance(cr, tolerance);
        path = cairo_copy_path_flat(cr);
        cairo_restore(cr);
      } else {
        path = cairo_copy_path_flat(cr);
      }

      int poly_count = 0;
      for (int i = 0; i < path->num_data; i += path->data[i].header.length) {
        if ( path->data[i].header.type == CAIRO_PATH_CLOSE_PATH) poly_count++;
      }

      pg.resize(poly_count);
      int i = 0, pc = 0;
      while (pc < poly_count)
      {
        int vert_count = 1;
        int j = i;
        while(j < path->num_data &&
              path->data[j].header.type != CAIRO_PATH_CLOSE_PATH)
        {
          if (path->data[j].header.type == CAIRO_PATH_LINE_TO)
            vert_count++;
          j += path->data[j].header.length;
        }
        pg[pc].resize(vert_count);
        if (path->data[i].header.type != CAIRO_PATH_MOVE_TO) {
          pg.resize(pc);
          break;
        }

        double x = path->data[i+1].point.x;
        double y = path->data[i+1].point.y;
        transform_point(cr, transform, &x, &y);

        pg[pc][0].X = Round(x * scaling);
        pg[pc][0].Y = Round(y * scaling);

        i += path->data[i].header.length;

        j = 1;
        while (j < vert_count && i < path->num_data &&
               path->data[i].header.type == CAIRO_PATH_LINE_TO)
        {
          double x = path->data[i+1].point.x;
          double y = path->data[i+1].point.y;
          transform_point(cr, transform, &x, &y);

          pg[pc][j].X = Round(x * scaling);
          pg[pc][j].Y = Round(y * scaling);
          j++;
          i += path->data[i].header.length;
        }
        pc++;
        i += path->data[i].header.length;
      }
      cairo_path_destroy(path);
    }
    //--------------------------------------------------------------------------

    void clipper_to_cairo(const Polygons &pg,
                          cairo_t* cr,
                          double multiplier,
                          Transform transform)
    {
      double scaling = multiplier;

      for (size_t i = 0; i < pg.size(); ++i)
      {
        size_t sz = pg[i].size();
        if (sz < 3)
          continue;
        cairo_new_sub_path(cr);
        for (size_t j = 0; j < sz; ++j) {
          double x = pg[i][j].X / scaling,
                 y = pg[i][j].Y / scaling;
          transform_point(cr, transform, &x, &y);
          cairo_line_to(cr, x, y);
        }
        cairo_close_path(cr);
      }
    }
    //--------------------------------------------------------------------------
    
  }
}
#endif