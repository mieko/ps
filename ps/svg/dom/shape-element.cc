#include "shape-element.hh"
#include "element-factory.hh"
#include "../parse-util.hh"
#include "../types/path-data.hh"


#include <libxml/xmlreader.h>

namespace Ps {
  namespace Svg {

    void RectElement::read(Document* d, xmlTextReader* xr,
                           const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);
      read_attr(xr, style, "x", &this->x);
      read_attr(xr, style, "y", &this->y);

      bool read_width  = read_attr(xr, style, "width",  &this->width);
      bool read_height = read_attr(xr, style, "height", &this->height);
      if (read_width && !read_height) {
        this->height = this->width;
      } else if (read_height && !read_width) {
        this->width = this->height;
      }

      /* Proper default values for rx and ry */
      bool read_rx = read_attr(xr, style, "rx", &this->rx);
      bool read_ry = read_attr(xr, style, "ry", &this->ry);
      if (read_rx && !read_ry) {
        this->ry = this->rx;
      } else if (read_ry && !read_rx) {
        this->rx = this->ry;
      }

      collect_child_nodes(d, xr);
    }

    PathData RectElement::to_path() const
    {
      PathData pd;

      if (rx == 0.0 && ry == 0.0) {
        pd.reserve(5);
        pd.push_back(PathOp::make('M', x, y));
        pd.push_back(PathOp::make('L', x+width, y));
        pd.push_back(PathOp::make('L', x+width, y+height));
        pd.push_back(PathOp::make('L', x, y+height));
        pd.push_back(PathOp::make('Z'));
      } else {
        pd.reserve(10);
        pd.push_back(PathOp::make('M', x + rx, y));
        pd.push_back(PathOp::make('L', x + width - rx, y));
        pd.push_back(PathOp::make('A', rx, ry, 0, 0, 1, x+width, y+ry));
        pd.push_back(PathOp::make('L', x+width, y+height-ry));
        pd.push_back(PathOp::make('A', rx, ry, 0, 0, 1, x+width-rx, y+height));
        pd.push_back(PathOp::make('L', x+rx, y+height));
        pd.push_back(PathOp::make('A', rx, ry, 0, 0, 1, x, y+height-ry));
        pd.push_back(PathOp::make('L', x, y+ry));
        pd.push_back(PathOp::make('A', rx, ry, 0, 0, 1, x+rx, y));
        pd.push_back(PathOp::make('Z'));
      }
      return pd;
    }

    void CircleElement::read(Document* d, xmlTextReader* xr,
                            const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);

      read_attr(xr, style, "cx", &this->cx);
      read_attr(xr, style, "cy", &this->cy);
      read_attr(xr, style, "r",  &this->r);
      collect_child_nodes(d, xr);
    }

    PathData CircleElement::to_path() const
    {
      PathData pd;
      pd.push_back(PathOp::make('M', cx-r, cy));
      pd.push_back(PathOp::make('A', r, r, 0.0, 1, 1, cx+r, cy));
      pd.push_back(PathOp::make('A', r, r, 0.0, 1, 1, cx-r, cy));
      pd.push_back(PathOp::make('Z'));
      return pd;
    }

    void EllipseElement::read(Document* d,
                              xmlTextReader* xr,
                              const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);

      read_attr(xr, style, "cx", &this->cx);
      read_attr(xr, style, "cy", &this->cy);
      read_attr(xr, style, "rx", &this->rx);
      read_attr(xr, style, "ry", &this->ry);
      collect_child_nodes(d, xr);
    }

    PathData EllipseElement::to_path() const
    {
      PathData pd;
      /* FIXME, derived from CircleElement::to_path, untested */
      pd.push_back(PathOp::make('M', cx, cy - ry));
      pd.push_back(PathOp::make('A', rx, ry, 0, 1, 1, cx-rx-0.0001, cy-ry));
      pd.push_back(PathOp::make('Z'));
      return pd;
    }

    void LineElement::read(Document* d,
                          xmlTextReader* xr,
                          const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);

      read_attr(xr, style, "x1", &this->x1);
      read_attr(xr, style, "y1", &this->y1);
      read_attr(xr, style, "x2", &this->x2);
      read_attr(xr, style, "y2", &this->y2);
      collect_child_nodes(d, xr);
    }

    PathData LineElement::to_path() const
    {
      ::Ps::Svg::PathData pd;
      pd.push_back(PathOp::make('M', x1, y1));
      pd.push_back(PathOp::make('L', x2, y2));
      return pd;
    }

    void PolylineTypeElement::read(Document* d,
                                  xmlTextReader* xr,
                                  const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);

      read_attr(xr, style, "points", &this->points);
      collect_child_nodes(d, xr);
    }

    PathData PolylineTypeElement::to_path() const
    {
      ::Ps::Svg::PathData pd;
      if (! points.empty()) {
        pd.reserve(3 + points.size());
        pd.push_back(PathOp::make('M', points[0].first,
                                       points[0].second));
        for (auto it = cbegin(points) + 1; it != cend(points); ++it) {
          pd.push_back(PathOp::make('L', it->first, it->second));
        }

        if (is_closed())
          pd.push_back(PathOp::make('Z'));
      }
      return pd;
    }

    void PathElement::read(Document* d,
                          xmlTextReader* xr,
                          const CssStyle* css_style)
    {
      const CssStyle& style = css_style ? *css_style : get_style(xr);
      ShapeElement::read(d, xr, &style);
      read_attr(xr, "d", &this->d);
      collect_child_nodes(d, xr);
    }

    PathData PathElement::to_path() const
    {
      return this->d;
    }

  }
}
