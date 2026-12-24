/**
 * Long press as a replacement for right click on touch screens.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "LongPress.h"

#include <cstdlib>
#include <functional>
#include <memory>

#include <wx/time.h>

#include "ocpn_plugin.h"

static const int LONG_PRESS_MS = 600;

typedef std::function<void(const wxPoint&)> PressHandler;

namespace {
struct Press {
  bool active = false;
  wxPoint pos;
  wxLongLong start;
};

struct Selection {
  wxArrayInt rows;
  wxGridCellCoordsArray topLeft, bottomRight;
};
}  // namespace

static bool isTouch() {
#ifdef __ANDROID__
  return true;
#else
  return IsTouchInterface_PlugIn();
#endif
}

// The menu is opened when the finger is lifted. If it is opened earlier,
// lifting the finger closes it again on Android.
static void attach(wxWindow* win, const PressHandler& onDown,
                   const PressHandler& onLongPress) {
  auto press = std::make_shared<Press>();

  win->Bind(wxEVT_LEFT_DOWN, [=](wxMouseEvent& ev) {
    press->active = isTouch();
    press->pos = ev.GetPosition();
    press->start = wxGetUTCTimeMillis();
    if (press->active && onDown) onDown(press->pos);
    ev.Skip();
  });
  win->Bind(wxEVT_MOTION, [=](wxMouseEvent& ev) {
    if (press->active) {
      const wxPoint d = ev.GetPosition() - press->pos;
      // A finger is never still, don't start to drag or select because of it.
      const int tolerance = win->GetCharHeight();
      if (abs(d.x) <= tolerance && abs(d.y) <= tolerance) return;
      press->active = false;
    }
    ev.Skip();
  });
  win->Bind(wxEVT_LEFT_UP, [=](wxMouseEvent& ev) {
    if (press->active && wxGetUTCTimeMillis() - press->start >= LONG_PRESS_MS) {
      const wxPoint pos = press->pos;
      // The window has to handle the button first.
      win->CallAfter([=]() { onLongPress(pos); });
    }
    press->active = false;
    ev.Skip();
  });
  const auto cancel = [=](wxMouseEvent& ev) {
    press->active = false;
    ev.Skip();
  };
  win->Bind(wxEVT_LEFT_DCLICK, cancel);
  win->Bind(wxEVT_RIGHT_DOWN, cancel);
}

// The grid finds the cell or label and sends its own right click event.
static void sendRightClick(wxGrid* grid, wxWindow* win, const wxPoint& pos) {
  if (grid->IsCellEditControlEnabled()) grid->DisableCellEditControl();
  wxMouseEvent ev(wxEVT_RIGHT_DOWN);
  ev.SetEventObject(win);
  ev.SetPosition(pos);
  win->GetEventHandler()->ProcessEvent(ev);
}

void EnableLongPress(wxGrid* grid) {
  wxWindow* win = grid->GetGridWindow();
  attach(win, PressHandler(),
         [=](const wxPoint& pos) { sendRightClick(grid, win, pos); });
}

void EnableLongPressColLabels(wxGrid* grid) {
  wxWindow* win = grid->GetGridColLabelWindow();
  attach(win, PressHandler(),
         [=](const wxPoint& pos) { sendRightClick(grid, win, pos); });
}

void EnableLongPressRowLabels(wxGrid* grid) {
  wxWindow* win = grid->GetGridRowLabelWindow();
  auto selection = std::make_shared<Selection>();

  // Touching a label selects only this row.
  const auto save = [=](const wxPoint&) {
    selection->rows = grid->GetSelectedRows();
    selection->topLeft = grid->GetSelectionBlockTopLeft();
    selection->bottomRight = grid->GetSelectionBlockBottomRight();
  };
  const auto open = [=](const wxPoint& pos) {
    int x, y;
    grid->CalcUnscrolledPosition(0, pos.y, &x, &y);
    const int row = grid->YToRow(y);
    bool selected = selection->rows.Index(row) != wxNOT_FOUND;
    const size_t blocks =
        wxMin(selection->topLeft.GetCount(), selection->bottomRight.GetCount());
    for (size_t i = 0; i < blocks; i++)
      selected = selected || (row >= selection->topLeft[i].GetRow() &&
                              row <= selection->bottomRight[i].GetRow());
    if (row != wxNOT_FOUND && selected) {
      grid->ClearSelection();
      for (size_t i = 0; i < blocks; i++)
        grid->SelectBlock(selection->topLeft[i], selection->bottomRight[i],
                          true);
      for (size_t i = 0; i < selection->rows.GetCount(); i++)
        if (!grid->IsInSelection(selection->rows[i], 0))
          grid->SelectRow(selection->rows[i], true);
    }
    sendRightClick(grid, win, pos);
  };
  attach(win, save, open);
}

void EnableLongPress(wxTreeCtrl* tree) {
  attach(tree, PressHandler(), [=](const wxPoint& pos) {
    int flags = 0;
    const wxTreeItemId item = tree->HitTest(pos, flags);
    if (!item.IsOk()) return;
    wxTreeEvent ev(wxEVT_TREE_ITEM_RIGHT_CLICK, tree, item);
    ev.SetPoint(pos);
    tree->GetEventHandler()->ProcessEvent(ev);
  });
}
