#if 0

/* We keep this around in case we ever need a cairo -> clipper path, which we 
   don't now.  Our abstractions tends to send us through Mesh2d.
 
   This has been tweaked from the original to round in float-space instead of 
   the original, which, for some reason, rounded back and forth in int-space, 
   which actually showed visible rounding errors.
 
 */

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

#ifndef CLIPPER_CAIRO_CLIPPER_HPP
#define CLIPPER_CAIRO_CLIPPER_HPP

#include "clipper.hpp"

typedef struct _cairo cairo_t;

namespace ClipperLib {
  namespace cairo {

    enum Transform {
      tNone,
      tUserToDevice,
      tDeviceToUser
    };

    //nb: Since Clipper only accepts integer coordinates, fractional values have to
    //be scaled up and down when being passed to and from Clipper. This is easily
    //accomplished by setting the scaling factor (10^x) in the following functions.
    //When scaling, remember that on most platforms, integer is only a 32bit value.
    void cairo_to_clipper(cairo_t* cr,
                          ClipperLib::Polygons &pg,
                          double multiplier = 0.0,
                          Transform transform = tNone,
                          double tolerance = 0.0);

    void clipper_to_cairo(const ClipperLib::Polygons &pg,
                          cairo_t* cr,
                          double multiplier = 0.0,
                          Transform transform = tNone);
  }
}

#endif

#endif