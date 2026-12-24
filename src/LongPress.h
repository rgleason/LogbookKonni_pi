/**
 * Long press as a replacement for right click on touch screens.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef LOGBOOK_LONGPRESS_H
#define LOGBOOK_LONGPRESS_H

#include <wx/grid.h>
#include <wx/treectrl.h>

/**
 * Open the right click menus of the cells using a long press. Always active on
 * Android, elsewhere if OpenCPN uses the touch interface.
 */
void EnableLongPress(wxGrid* grid);

/** The same for the row labels, keeps the selection of several rows. */
void EnableLongPressRowLabels(wxGrid* grid);

/** The same for the column labels. */
void EnableLongPressColLabels(wxGrid* grid);

/** The same for the items of a tree. */
void EnableLongPress(wxTreeCtrl* tree);

/**
 * Resize the columns by dragging the border between two column labels using a
 * finger. wxGrid requires a mouse, which is moved over the border first.
 * Call this after EnableLongPressColLabels().
 */
void EnableTouchColResize(wxGrid* grid);

#endif  // LOGBOOK_LONGPRESS_H
