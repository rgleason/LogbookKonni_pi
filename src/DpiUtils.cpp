/**
 * Sizes which follow the display scaling.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "DpiUtils.h"

#include <wx/display.h>
#include <wx/gdicmn.h>

wxSize DialogSize(const wxWindow* parent, const wxSize& size) {
  wxSize s = DIP(parent, size);
#ifdef LOGBOOK_HAS_DIP
  const int n = parent ? wxDisplay::GetFromWindow(parent) : wxNOT_FOUND;
  const wxRect r = wxDisplay(n == wxNOT_FOUND ? 0 : n).GetClientArea();
  if (r.width > 0 && r.height > 0) s.DecTo(r.GetSize());
#endif
  return s;
}
