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

#ifdef __ANDROID__
// wxQt: the handle of a window is its QWidget.
#include <QtWidgets/QWidget>

// The header of this class is missing in OCPNAndroidCommon, the library has it.
// Only declare the functions used here, never create or delete an object.
class QScroller {
public:
  static bool hasScroller(QObject* target);
  static QScroller* scroller(QObject* target);
  void stop();
};
#endif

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

namespace {
struct ColResize {
  int col = wxNOT_FOUND;
  int startX = 0;
  int startWidth = 0;
  int x = 0;
  wxLongLong last = 0;
};
}  // namespace

// Return the column whose right border is near x, or wxNOT_FOUND. The middle of
// each label is never part of the border, so that it can still be touched.
static int findColBorder(wxGrid* grid, int x) {
  const int reach = grid->GetCharHeight();
  int found = wxNOT_FOUND, distance = 0, right = 0, previous = wxNOT_FOUND;
  for (int pos = 0; pos <= grid->GetNumberCols(); pos++) {
    int width = 3 * reach;  // the empty space behind the last column
    int col = wxNOT_FOUND;
    if (pos < grid->GetNumberCols()) {
      col = grid->GetColAt(pos);
      width = grid->GetColSize(col);
      if (width <= 0) continue;  // hidden
    }
    if (previous != wxNOT_FOUND) {
      const int d = x - right;
      const int limit =
          wxMin(reach, (d < 0 ? grid->GetColSize(previous) : width) / 3);
      if (abs(d) <= limit && (found == wxNOT_FOUND || abs(d) < distance)) {
        found = previous;
        distance = abs(d);
      }
    }
    right += width;
    previous = col;
  }
  return found;
}

// Qt scrolls the table if a finger is moved. It then sends a release of the
// button far outside of the screen and no more events to the window.
static void stopScrolling(wxWindow* win) {
#ifdef __ANDROID__
  for (QWidget* w = static_cast<QWidget*>(win->GetHandle()); w;
       w = w->parentWidget())
    if (QScroller::hasScroller(w)) QScroller::scroller(w)->stop();
#else
  wxUnusedVar(win);
#endif
}

void EnableTouchColResize(wxGrid* grid) {
  wxWindow* win = grid->GetGridColLabelWindow();
  auto resize = std::make_shared<ColResize>();

  const auto update = [=](bool finished) {
    // Drawing a large table takes time, don't do it for each move.
    const wxLongLong now = wxGetUTCTimeMillis();
    if (!finished && now - resize->last < 60) return;
    resize->last = now;
    // A width of 0 hides the column.
    const int width = wxMax(resize->startWidth + resize->x - resize->startX,
                            grid->GetCharHeight());
    if (width != grid->GetColSize(resize->col))
      grid->SetColSize(resize->col, width);
  };

  const auto start = [=](wxMouseEvent& ev) {
    resize->col = wxNOT_FOUND;
    if (isTouch() && grid->CanDragColSize(0)) {
      int x, y;
      grid->CalcUnscrolledPosition(ev.GetX(), 0, &x, &y);
      resize->col = findColBorder(grid, x);
    }
    if (resize->col == wxNOT_FOUND) {
      ev.Skip();
      return;
    }
    if (grid->IsCellEditControlEnabled()) grid->DisableCellEditControl();
    stopScrolling(win);
    resize->x = resize->startX = win->ClientToScreen(ev.GetPosition()).x;
    resize->startWidth = grid->GetColSize(resize->col);
    if (!win->HasCapture()) win->CaptureMouse();
  };
  win->Bind(wxEVT_LEFT_DOWN, start);
  // Touching twice in a short time is a double click.
  win->Bind(wxEVT_LEFT_DCLICK, start);
  win->Bind(wxEVT_MOTION, [=](wxMouseEvent& ev) {
    if (resize->col == wxNOT_FOUND) {
      ev.Skip();
    } else if (ev.LeftIsDown()) {
      stopScrolling(win);
      resize->x = win->ClientToScreen(ev.GetPosition()).x;
      update(false);
    }
  });
  win->Bind(wxEVT_LEFT_UP, [=](wxMouseEvent& ev) {
    if (resize->col == wxNOT_FOUND) {
      ev.Skip();
      return;
    }
    // Don't use the position of this event, it can be outside of the screen.
    // Only touching the border doesn't change anything.
    if (resize->x != resize->startX) update(true);
    resize->col = wxNOT_FOUND;
    if (win->HasCapture()) win->ReleaseMouse();
  });
  win->Bind(wxEVT_MOUSE_CAPTURE_LOST, [=](wxMouseCaptureLostEvent& ev) {
    if (resize->col == wxNOT_FOUND) ev.Skip();
    resize->col = wxNOT_FOUND;
  });
}
