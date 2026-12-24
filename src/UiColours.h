/**
 * Colours of the windows, following the colour scheme of OpenCPN.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef LOGBOOK_UICOLOURS_H
#define LOGBOOK_UICOLOURS_H

#include <wx/colour.h>
#include <wx/grid.h>

#include "ocpn_plugin.h"

/** Set the scheme used by ApplyUiColours(). */
void SetUiColourScheme(PI_ColorScheme scheme);

/**
 * Use the colours of the current scheme for a window and all its children,
 * after they have been created.
 */
void ApplyUiColours(wxWindow* window);

/**
 * Set the background of a dialog, e.g. to yellow for a warning. On Android the
 * usual SetBackgroundColour() isn't visible.
 */
void SetDialogBackground(wxWindow* dialog, const wxColour& background);

/** Return black or white, whichever is easier to read on this background. */
wxColour ReadableTextColour(const wxColour& background);

/**
 * Highlight a cell using a text colour which is readable on the background.
 * White means not highlighted, this uses the colours of the grid.
 */
void SetCellHighlight(wxGrid* grid, int row, int col,
                      const wxColour& background);

#endif  // LOGBOOK_UICOLOURS_H
