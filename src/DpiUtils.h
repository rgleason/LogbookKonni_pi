/**
 * Sizes and icons which follow the display scaling.
 *
 * All fixed sizes in the sources and all sizes in the configuration are
 * device independent pixels, i.e. pixels on a display using 100% scaling.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef LOGBOOK_DPIUTILS_H
#define LOGBOOK_DPIUTILS_H

#include <wx/bitmap.h>
#include <wx/math.h>
#include <wx/version.h>
#include <wx/window.h>

// The wxWidgets 3.1.0 used for Android has neither FromDIP() nor bundles.
#if wxCHECK_VERSION(3, 2, 0)
#include <wx/bmpbndl.h>
#define LOGBOOK_HAS_DIP
typedef wxBitmapBundle LogbookBitmap;
#else
typedef wxBitmap LogbookBitmap;
#endif

/**
 * Scale of the text on Android compared to a display using 100% scaling. There,
 * wxWidgets uses physical pixels for everything but the text. 1 elsewhere.
 */
double GetUiScale();

/** Convert a fixed size to pixels. Default values (-1) are kept. */
inline int DIP(const wxWindow* w, int size) {
#ifdef LOGBOOK_HAS_DIP
  return wxWindow::FromDIP(size, w);
#else
  wxUnusedVar(w);
  return size > 0 ? wxRound(size * GetUiScale()) : size;
#endif
}

inline wxSize DIP(const wxWindow* w, const wxSize& size) {
#ifdef LOGBOOK_HAS_DIP
  return wxWindow::FromDIP(size, w);
#else
  return wxSize(DIP(w, size.x), DIP(w, size.y));
#endif
}

/** Convert pixels to a size to save. Only 0, a hidden column, becomes 0. */
inline int PixelsToDIP(const wxWindow* w, int pixels) {
#ifdef LOGBOOK_HAS_DIP
  const int size = wxWindow::ToDIP(pixels, w);
  return pixels > 0 && size < 1 ? 1 : size;
#else
  wxUnusedVar(w);
  return pixels > 0 ? wxMax(1, wxRound(pixels / GetUiScale())) : pixels;
#endif
}

/** Initial size of a dialog in pixels, not larger than parent's display. */
wxSize DialogSize(const wxWindow* parent, const wxSize& size);

class wxGrid;

enum LogbookIcon {
  ICON_BACK,
  ICON_FORWARD,
  ICON_UP,
  ICON_DOWN,
  ICON_FOLDER,
  ICON_TEXTBLOCK,
  ICON_BULLET_RED,
  ICON_BULLET_YELLOW,
  ICON_BULLET_GREEN
};

/** Return an icon used in the windows. */
LogbookBitmap GetLogbookIcon(LogbookIcon icon);

/** Draw such an icon, used if there is no SVG support. */
wxImage DrawLogbookIcon(LogbookIcon icon, int size);

/** Return the icon of the help button. */
LogbookBitmap GetHelpIcon();

/** Widen all visible columns which are too narrow for their label. */
void FitColsToLabels(wxGrid* grid);

/** Use a bold font of the same size. */
void SetBoldFont(wxWindow* window);

#endif  // LOGBOOK_DPIUTILS_H
