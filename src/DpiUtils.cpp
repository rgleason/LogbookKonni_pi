/**
 * Sizes and icons which follow the display scaling.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "DpiUtils.h"

#include <wx/display.h>
#include <wx/gdicmn.h>

#include "icons.h"

#include "back.xpm"
#include "down.xpm"
#include "folder.xpm"
#include "forward.xpm"
#include "up.xpm"
#include "xmblue.xpm"

wxSize DialogSize(const wxWindow* parent, const wxSize& size) {
  wxSize s = DIP(parent, size);
#ifdef LOGBOOK_HAS_DIP
  const int n = parent ? wxDisplay::GetFromWindow(parent) : wxNOT_FOUND;
  const wxRect r = wxDisplay(n == wxNOT_FOUND ? 0 : n).GetClientArea();
  if (r.width > 0 && r.height > 0) s.DecTo(r.GetSize());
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

// Fixed size icons, used if there is no SVG support.
static wxBitmap getBitmap(LogbookIcon icon) {
  switch (icon) {
    case ICON_BACK:
      return wxBitmap(back_xpm);
    case ICON_FORWARD:
      return wxBitmap(forward_xpm);
    case ICON_UP:
      return wxBitmap(up_xpm);
    case ICON_DOWN:
      return wxBitmap(down_xpm);
    case ICON_FOLDER:
      return wxBitmap(folder);
    case ICON_TEXTBLOCK:
      return wxBitmap(xmblue);
    case ICON_BULLET_RED:
      return *_img_Bullet_red;
    case ICON_BULLET_YELLOW:
      return *_img_Bullet_yellow;
    case ICON_BULLET_GREEN:
      return *_img_Bullet_green;
  }
  return wxNullBitmap;
}

LogbookBitmap GetLogbookIcon(LogbookIcon icon) {
#if defined(LOGBOOK_HAS_DIP) && defined(wxHAS_SVG)
  const wxSize size = icon >= ICON_BULLET_RED ? wxSize(10, 10) : wxSize(16, 16);
  const wxBitmapBundle bundle = wxBitmapBundle::FromSVG(getSvg(icon), size);
  if (bundle.IsOk()) return bundle;
#endif
  return LogbookBitmap(getBitmap(icon));
}
