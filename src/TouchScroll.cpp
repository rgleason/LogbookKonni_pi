/**
 * Scrolling area with large scroll bars.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "TouchScroll.h"

#include <cstdlib>

#include <wx/dcclient.h>
#include <wx/math.h>
#include <wx/settings.h>
#include <wx/stattext.h>

#include "DpiUtils.h"
#include "ocpn_plugin.h"

static bool isTouch() {
#ifdef __ANDROID__
  return true;
#else
  return IsTouchInterface_PlugIn();
#endif
}

TouchScroll::TouchScroll(wxWindow* parent)
    : wxPanel(parent, wxID_ANY),
      m_offset(0, 0),
      m_grab(-1),
      m_pressed(false),
      m_dragging(false) {
  UpdateBarSize();
  m_view = new wxPanel(this, wxID_ANY);
  m_page = new wxPanel(m_view, wxID_ANY);
  m_vertical = CreateBar(true);
  m_horizontal = CreateBar(false);
  SetMinSize(wxSize(4 * m_barSize, 4 * m_barSize));

  Bind(wxEVT_SIZE, [=](wxSizeEvent& ev) {
    UpdateLayout();
    ev.Skip();
  });
  const auto wheel = [=](wxMouseEvent& ev) {
    if (ev.GetWheelDelta() == 0) return;
    const int step = 3 * GetCharHeight() * ev.GetWheelRotation() /
                     ev.GetWheelDelta();
    if (ev.GetWheelAxis() == wxMOUSE_WHEEL_HORIZONTAL)
      ScrollTo(m_offset.x + step, m_offset.y);
    else if (ev.ShiftDown() || !m_vertical->IsShown())
      ScrollTo(m_offset.x - step, m_offset.y);
    else
      ScrollTo(m_offset.x, m_offset.y - step);
  };
  m_page->Bind(wxEVT_MOUSEWHEEL, wheel);
  m_vertical->Bind(wxEVT_MOUSEWHEEL, wheel);
  m_horizontal->Bind(wxEVT_MOUSEWHEEL, wheel);
#ifndef __ANDROID__
  // Using the Tab key. A touched control must not move below the finger.
  m_page->Bind(wxEVT_CHILD_FOCUS, [=](wxChildFocusEvent& ev) {
    ShowChild(ev.GetWindow());
    ev.Skip();
  });
#endif
}

// Follows the density of the display and the settings of the user.
void TouchScroll::UpdateBarSize() {
  m_barSize =
      wxMax(DIP(this, 22), wxRound(24 * GetOCPNGUIToolScaleFactor_PlugIn()));
  if (isTouch()) m_barSize = wxMax(m_barSize, 3 * GetCharHeight() / 2);
}

void TouchScroll::SetContent(wxSizer* sizer) {
  m_page->SetSizer(sizer);
  AttachDrag(m_page);
  UpdateLayout();
}

wxSize TouchScroll::GetContentSize() const {
  wxSize size = m_page->GetSizer() ? m_page->GetSizer()->CalcMin() : wxSize();
#ifdef __ANDROID__
  // The size of a notebook doesn't include its tabs, there are two levels.
  size.y += 6 * GetCharHeight();
#endif
  return size;
}

void TouchScroll::UpdateLayout() {
  UpdateBarSize();  // the window can be moved to another display
  const wxSize all = GetClientSize();
  const wxSize content = GetContentSize();

  // One bar needs space, which can make the other one necessary.
  bool v = content.y > all.y;
  const bool h = content.x > all.x - (v ? m_barSize : 0);
  v = content.y > all.y - (h ? m_barSize : 0);
  wxSize view(all.x - (v ? m_barSize : 0), all.y - (h ? m_barSize : 0));
  view.IncTo(wxSize(1, 1));

  m_view->SetSize(0, 0, view.x, view.y);
  m_vertical->Show(v);
  m_horizontal->Show(h);
  if (v) m_vertical->SetSize(view.x, 0, m_barSize, view.y);
  if (h) m_horizontal->SetSize(0, view.y, view.x, m_barSize);

  wxSize page = content;
  page.IncTo(view);
  if (page != m_page->GetSize()) m_page->SetSize(page);
  m_page->Layout();
  ScrollTo(m_offset.x, m_offset.y);
}

void TouchScroll::ScrollTo(int x, int y) {
  const wxSize view = m_view->GetSize();
  const wxSize page = m_page->GetSize();
  m_offset.x = wxMax(0, wxMin(x, page.x - view.x));
  m_offset.y = wxMax(0, wxMin(y, page.y - view.y));
  // -1 is not a position but the default value.
  if (m_offset.x == 1) m_offset.x = 0;
  if (m_offset.y == 1) m_offset.y = 0;
  if (m_page->GetPosition() != wxPoint(-m_offset.x, -m_offset.y))
    m_page->Move(-m_offset.x, -m_offset.y);
  m_vertical->Refresh();
  m_horizontal->Refresh();
}

wxPanel* TouchScroll::CreateBar(bool vertical) {
  wxPanel* bar = new wxPanel(this, wxID_ANY);
  bar->Hide();
  bar->Bind(wxEVT_PAINT, [=](wxPaintEvent&) { PaintBar(bar, vertical); });
  bar->Bind(wxEVT_LEFT_DOWN, [=](wxMouseEvent& ev) {
    DragBar(bar, vertical, ev.GetPosition(), true);
    if (!bar->HasCapture()) bar->CaptureMouse();
  });
  bar->Bind(wxEVT_MOTION, [=](wxMouseEvent& ev) {
    if (m_grab >= 0 && ev.LeftIsDown())
      DragBar(bar, vertical, ev.GetPosition(), false);
  });
  bar->Bind(wxEVT_LEFT_UP, [=](wxMouseEvent&) {
    m_grab = -1;
    if (bar->HasCapture()) bar->ReleaseMouse();
  });
  bar->Bind(wxEVT_MOUSE_CAPTURE_LOST,
            [=](wxMouseCaptureLostEvent&) { m_grab = -1; });
  return bar;
}

void TouchScroll::GetThumb(wxPanel* bar, bool vertical, int* start,
                           int* size) const {
  const wxSize s = bar->GetClientSize();
  const int length = wxMax(1, vertical ? s.y : s.x);
  const int page =
      wxMax(1, vertical ? m_page->GetSize().y : m_page->GetSize().x);
  const int view = vertical ? m_view->GetSize().y : m_view->GetSize().x;
  const int offset = vertical ? m_offset.y : m_offset.x;
  *size = wxMin(length, wxMax(2 * m_barSize, wxRound(double(length) * view /
                                                     page)));
  *start = page > view
               ? wxRound(double(length - *size) * offset / (page - view))
               : 0;
}

void TouchScroll::PaintBar(wxPanel* bar, bool vertical) {
  wxPaintDC dc(bar);
  const wxSize s = bar->GetClientSize();
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.SetBrush(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_SCROLLBAR)));
  dc.DrawRectangle(0, 0, s.x, s.y);

  int start, size;
  GetThumb(bar, vertical, &start, &size);
  const int margin = m_barSize / 8;
  dc.SetBrush(wxBrush(wxColour(120, 120, 120)));
  if (vertical)
    dc.DrawRoundedRectangle(margin, start + margin, s.x - 2 * margin,
                            size - 2 * margin, m_barSize / 5);
  else
    dc.DrawRoundedRectangle(start + margin, margin, size - 2 * margin,
                            s.y - 2 * margin, m_barSize / 5);
}

void TouchScroll::DragBar(wxPanel* bar, bool vertical, const wxPoint& pos,
                          bool begin) {
  int start, size;
  GetThumb(bar, vertical, &start, &size);
  const int mouse = vertical ? pos.y : pos.x;
  // Outside of the thumb its center jumps to the finger.
  if (begin)
    m_grab = mouse >= start && mouse < start + size ? mouse - start : size / 2;

  const wxSize s = bar->GetClientSize();
  const int range = (vertical ? s.y : s.x) - size;
  if (range <= 0) return;
  const int hidden = vertical ? m_page->GetSize().y - m_view->GetSize().y
                              : m_page->GetSize().x - m_view->GetSize().x;
  const int offset = wxRound(double(mouse - m_grab) * hidden / range);
  if (begin && mouse >= start && mouse < start + size) return;
  if (vertical)
    ScrollTo(m_offset.x, offset);
  else
    ScrollTo(offset, m_offset.y);
}

// Drag the page at each place which isn't used by a control. The page moves
// with the finger, so use screen positions.
void TouchScroll::AttachDrag(wxWindow* win) {
  if (wxDynamicCast(win, wxPanel) || wxDynamicCast(win, wxStaticText)) {
    win->Bind(wxEVT_LEFT_DOWN, [=](wxMouseEvent& ev) {
      m_pressed = isTouch();
      m_dragging = false;
      m_startMouse = win->ClientToScreen(ev.GetPosition());
      m_startOffset = m_offset;
      ev.Skip();
    });
    win->Bind(wxEVT_MOTION, [=](wxMouseEvent& ev) {
      if (!m_pressed || !ev.LeftIsDown()) {
        ev.Skip();
        return;
      }
      const wxPoint d = win->ClientToScreen(ev.GetPosition()) - m_startMouse;
      if (!m_dragging) {
        // A finger is never still.
        const int tolerance = GetCharHeight() / 2;
        if (abs(d.x) <= tolerance && abs(d.y) <= tolerance) return;
        m_dragging = true;
        if (!win->HasCapture()) win->CaptureMouse();
      }
      ScrollTo(m_startOffset.x - d.x, m_startOffset.y - d.y);
    });
    win->Bind(wxEVT_LEFT_UP, [=](wxMouseEvent& ev) {
      m_pressed = m_dragging = false;
      if (win->HasCapture()) win->ReleaseMouse();
      ev.Skip();
    });
    win->Bind(wxEVT_MOUSE_CAPTURE_LOST, [=](wxMouseCaptureLostEvent&) {
      m_pressed = m_dragging = false;
    });
  }
  const wxWindowList& children = win->GetChildren();
  for (wxWindowList::const_iterator it = children.begin();
       it != children.end(); ++it)
    AttachDrag(*it);
}

void TouchScroll::ShowChild(wxWindow* child) {
  if (!child || child == m_page) return;
  const wxSize view = m_view->GetSize();
  const wxSize size = child->GetSize();
  const wxPoint pos = m_page->ScreenToClient(
      child->GetParent()->ClientToScreen(child->GetPosition()));
  int x = m_offset.x, y = m_offset.y;
  // Don't scroll for windows larger than the view, e.g. a notebook.
  if (size.x <= view.x)
    x = wxMin(pos.x, wxMax(x, pos.x + size.x - view.x));
  if (size.y <= view.y)
    y = wxMin(pos.y, wxMax(y, pos.y + size.y - view.y));
  if (x != m_offset.x || y != m_offset.y) ScrollTo(x, y);
}
