/**
 * Sizes and icons which follow the display scaling.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "DpiUtils.h"

#include <cmath>
#include <vector>

#include <wx/artprov.h>
#include <wx/display.h>
#include <wx/dcclient.h>
#include <wx/gdicmn.h>
#include <wx/grid.h>
#include <wx/image.h>

#include "ocpn_plugin.h"

double GetUiScale() {
#ifdef __ANDROID__
  // Doesn't change, so that saved sizes are restored correctly.
  static double scale = 0;
  if (scale > 0) return scale;
  wxWindow* canvas = GetOCPNCanvasWindow();
  if (!canvas) return 1;
  // The height of the default font is 15 pixels on a display using 100%. The
  // measured height is sometimes too small, so also use the size of the tools.
  scale = wxMax(canvas->GetCharHeight() / 15.0,
                0.75 * GetOCPNGUIToolScaleFactor_PlugIn());
  scale = wxMax(1.0, wxMin(scale, 5.0));
  return scale;
#else
  return 1;
#endif
}

wxSize DialogSize(const wxWindow* parent, const wxSize& size) {
  wxSize s = DIP(parent, size);
#ifdef LOGBOOK_HAS_DIP
  const int n = parent ? wxDisplay::GetFromWindow(parent) : wxNOT_FOUND;
  const wxRect r = wxDisplay(n == wxNOT_FOUND ? 0 : n).GetClientArea();
  if (r.width > 0 && r.height > 0) s.DecTo(r.GetSize());
#else
  s.DecTo(wxGetDisplaySize());
#endif
  return s;
}

#if defined(LOGBOOK_HAS_DIP) && defined(wxHAS_SVG)

#define SVG(content)                                        \
  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" " \
  "height=\"16\" viewBox=\"0 0 16 16\">" content "</svg>"
#define ARROW(points)             \
  SVG("<polygon points=\"" points \
      "\" fill=\"#ffffff\" "      \
      "stroke=\"#000000\" stroke-width=\"1\" stroke-linejoin=\"round\"/>")
#define BULLET(fill, border)                           \
  SVG("<circle cx=\"8\" cy=\"8\" r=\"7\" fill=\"" fill \
      "\" "                                            \
      "stroke=\"" border "\" stroke-width=\"1.5\"/>")

static const char* getSvg(LogbookIcon icon) {
  switch (icon) {
    case ICON_BACK:
      return ARROW(
          "1.5,8 6.5,2.5 6.5,5.5 14.5,5.5 14.5,10.5 6.5,10.5 6.5,13.5");
    case ICON_FORWARD:
      return ARROW("14.5,8 9.5,2.5 9.5,5.5 1.5,5.5 1.5,10.5 9.5,10.5 9.5,13.5");
    case ICON_UP:
      return ARROW(
          "8,1.5 13.5,6.5 10.5,6.5 10.5,14.5 5.5,14.5 5.5,6.5 2.5,6.5");
    case ICON_DOWN:
      return ARROW("8,14.5 13.5,9.5 10.5,9.5 10.5,1.5 5.5,1.5 5.5,9.5 2.5,9.5");
    case ICON_FOLDER:
      return SVG(
          "<path d=\"M1 14.5V2.5L2 1.5H7L8.5 3.5H15V14.5Z\" "
          "fill=\"#a9d6f7\" stroke=\"#1f55b5\" stroke-width=\"1\"/>"
          "<path d=\"M3 14.5V8H7L8.5 6.5H15V14.5Z\" "
          "fill=\"#3f8df5\" stroke=\"#1f55b5\" stroke-width=\"1\"/>");
    case ICON_TEXTBLOCK:
      return SVG(
          "<path d=\"M5 6L11 11M11 6L5 11\" fill=\"none\" "
          "stroke=\"#0000ff\" stroke-width=\"2\"/>");
    case ICON_BULLET_RED:
      return BULLET("#ff0000", "#7a0000");
    case ICON_BULLET_YELLOW:
      return BULLET("#ffff40", "#7a7830");
    case ICON_BULLET_GREEN:
      return BULLET("#40e040", "#2d7a2d");
  }
  return "";
}

#endif

namespace {
struct Shape {
  std::vector<wxRealPoint> points;
  bool closed;
  wxColour fill, stroke;
  double width;
};
}  // namespace

static std::vector<Shape> getShapes(LogbookIcon icon) {
  typedef std::vector<wxRealPoint> Points;
  const wxColour black(0, 0, 0), white(255, 255, 255), blue(0x1f, 0x55, 0xb5);
  const auto arrow = [&](const Points& p) {
    return std::vector<Shape>{{p, true, white, black, 1}};
  };
  const auto bullet = [&](const wxColour& fill, const wxColour& border) {
    Points p;
    for (int i = 0; i < 40; i++)
      p.push_back(wxRealPoint(8 + 7 * cos(i * M_PI / 20),
                              8 + 7 * sin(i * M_PI / 20)));
    return std::vector<Shape>{{p, true, fill, border, 1.5}};
  };
  switch (icon) {
    case ICON_BACK:
      return arrow({{1.5, 8}, {6.5, 2.5}, {6.5, 5.5}, {14.5, 5.5},
                    {14.5, 10.5}, {6.5, 10.5}, {6.5, 13.5}});
    case ICON_FORWARD:
      return arrow({{14.5, 8}, {9.5, 2.5}, {9.5, 5.5}, {1.5, 5.5},
                    {1.5, 10.5}, {9.5, 10.5}, {9.5, 13.5}});
    case ICON_UP:
      return arrow({{8, 1.5}, {13.5, 6.5}, {10.5, 6.5}, {10.5, 14.5},
                    {5.5, 14.5}, {5.5, 6.5}, {2.5, 6.5}});
    case ICON_DOWN:
      return arrow({{8, 14.5}, {13.5, 9.5}, {10.5, 9.5}, {10.5, 1.5},
                    {5.5, 1.5}, {5.5, 9.5}, {2.5, 9.5}});
    case ICON_FOLDER:
      return {{{{1, 14.5}, {1, 2.5}, {2, 1.5}, {7, 1.5}, {8.5, 3.5}, {15, 3.5},
                {15, 14.5}},
               true, wxColour(0xa9, 0xd6, 0xf7), blue, 1},
              {{{3, 14.5}, {3, 8}, {7, 8}, {8.5, 6.5}, {15, 6.5}, {15, 14.5}},
               true, wxColour(0x3f, 0x8d, 0xf5), blue, 1}};
    case ICON_TEXTBLOCK:
      return {{{{5, 6}, {11, 11}}, false, white, wxColour(0, 0, 255), 2},
              {{{11, 6}, {5, 11}}, false, white, wxColour(0, 0, 255), 2}};
    case ICON_BULLET_RED:
      return bullet(wxColour(0xff, 0, 0), wxColour(0x7a, 0, 0));
    case ICON_BULLET_YELLOW:
      return bullet(wxColour(0xff, 0xff, 0x40), wxColour(0x7a, 0x78, 0x30));
    case ICON_BULLET_GREEN:
      return bullet(wxColour(0x40, 0xe0, 0x40), wxColour(0x2d, 0x7a, 0x2d));
  }
  return {};
}

// Return the colour of the shape at this point, or NULL if it is outside.
static const wxColour* colourAt(const Shape& shape, double x, double y) {
  const size_t n = shape.points.size();
  bool inside = false;
  for (size_t i = 0; i < (shape.closed ? n : n - 1); i++) {
    const wxRealPoint& a = shape.points[i];
    const wxRealPoint& b = shape.points[(i + 1) % n];
    const double dx = b.x - a.x, dy = b.y - a.y;
    double t = ((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy);
    t = wxMax(0.0, wxMin(1.0, t));
    const double ex = x - a.x - t * dx, ey = y - a.y - t * dy;
    if (4 * (ex * ex + ey * ey) <= shape.width * shape.width)
      return &shape.stroke;
    if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) * dx / dy)
      inside = !inside;
  }
  return shape.closed && inside ? &shape.fill : NULL;
}

wxImage DrawLogbookIcon(LogbookIcon icon, int size) {
  const int samples = 4;  // per pixel and direction, for smooth edges
  const std::vector<Shape> shapes = getShapes(icon);
  wxImage image(size, size);
  image.InitAlpha();
  for (int py = 0; py < size; py++) {
    for (int px = 0; px < size; px++) {
      int r = 0, g = 0, b = 0, count = 0;
      for (int s = 0; s < samples * samples; s++) {
        const double x = (px + (s % samples + 0.5) / samples) * 16 / size;
        const double y = (py + (s / samples + 0.5) / samples) * 16 / size;
        const wxColour* c = NULL;
        for (size_t i = shapes.size(); i > 0 && !c; i--)
          c = colourAt(shapes[i - 1], x, y);
        if (!c) continue;
        r += c->Red();
        g += c->Green();
        b += c->Blue();
        count++;
      }
      if (count) image.SetRGB(px, py, r / count, g / count, b / count);
      image.SetAlpha(px, py, count * 255 / (samples * samples));
    }
  }
  return image;
}

LogbookBitmap GetLogbookIcon(LogbookIcon icon) {
  const int size = icon >= ICON_BULLET_RED ? 10 : 16;
#if defined(LOGBOOK_HAS_DIP) && defined(wxHAS_SVG)
  const wxBitmapBundle bundle =
      wxBitmapBundle::FromSVG(getSvg(icon), wxSize(size, size));
  if (bundle.IsOk()) return bundle;
#endif
  return LogbookBitmap(
      wxBitmap(DrawLogbookIcon(icon, wxRound(size * GetUiScale()))));
}

LogbookBitmap GetHelpIcon() {
#ifdef LOGBOOK_HAS_DIP
  return wxArtProvider::GetBitmapBundle(wxART_HELP_BOOK, wxART_BUTTON);
#else
  const wxBitmap bitmap =
      wxArtProvider::GetBitmap(wxART_HELP_BOOK, wxART_BUTTON);
  const int size = wxRound(16 * GetUiScale());
  if (!bitmap.IsOk() || bitmap.GetWidth() >= size) return bitmap;
  return wxBitmap(
      bitmap.ConvertToImage().Scale(size, size, wxIMAGE_QUALITY_HIGH));
#endif
}

void FitColsToLabels(wxGrid* grid) {
  wxClientDC dc(grid);
  dc.SetFont(grid->GetLabelFont());
  const int margin = 2 * dc.GetCharWidth();
  for (int col = 0; col < grid->GetNumberCols(); col++) {
    if (grid->GetColSize(col) <= 0) continue;  // hidden
    int width, height;
    dc.GetMultiLineTextExtent(grid->GetColLabelValue(col), &width, &height);
#ifdef __ANDROID__
    width = width * 115 / 100;  // the text is drawn larger than measured
#endif
    if (grid->GetColSize(col) < width + margin)
      grid->SetColSize(col, width + margin);
  }
}

void SetBoldFont(wxWindow* window) {
  wxFont font = window->GetFont();
  font.SetWeight(wxFONTWEIGHT_BOLD);
  window->SetFont(font);
}
