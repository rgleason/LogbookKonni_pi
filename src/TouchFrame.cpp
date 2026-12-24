/**
 * Title bar and resize handle for a dialog on Android.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "TouchFrame.h"

#include <wx/button.h>
#include <wx/dcclient.h>
#include <wx/math.h>
#include <wx/settings.h>
#include <wx/time.h>

#include "DpiUtils.h"
#include "UiColours.h"
#include "ocpn_plugin.h"

// Layout of all pages takes time, don't do it for each move of the finger.
static const int RESIZE_INTERVAL_MS = 80;

void SetDialogSizer(wxDialog* dialog, wxSizer* content) {
#ifdef __ANDROID__
  new TouchFrame(dialog, content, [=]() { dialog->Close(); }, true);
#else
  dialog->SetSizer(content);
#endif
  ApplyUiColours(dialog);
}

TouchFrame::TouchFrame(wxDialog* dialog, wxSizer* content,
                       const std::function<void()>& onClose, bool grow)
    : wxPanel(dialog, wxID_ANY),
      m_dialog(dialog),
      m_painted(false),
      m_mode(NONE),
      m_lastResize(0) {
  // As large as a tool of the OpenCPN toolbar, which follows the density of
  // the display and the settings of the user.
  m_height = wxMax(2 * GetCharHeight(),
                   wxRound(32 * GetOCPNGUIToolScaleFactor_PlugIn()));
  m_height = wxMin(m_height, wxMax(24, UsableArea().height / 8));

  m_title =
      new wxStaticText(this, wxID_ANY, dialog->GetTitle(), wxDefaultPosition,
                       wxDefaultSize, wxST_NO_AUTORESIZE);
  m_title->SetMinSize(wxSize(1, GetCharHeight()));
  wxFont font = m_title->GetFont();
  font.SetWeight(wxFONTWEIGHT_BOLD);
  m_title->SetFont(font);

  wxButton* close =
      new wxButton(this, wxID_ANY, "X", wxDefaultPosition,
                   wxSize(m_height, m_height), wxBU_EXACTFIT);
  close->SetMinSize(wxSize(m_height, m_height));
  close->Bind(wxEVT_BUTTON, [=](wxCommandEvent&) { onClose(); });

  wxBoxSizer* bar = new wxBoxSizer(wxHORIZONTAL);
  bar->Add(m_title, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, m_height / 4);
  bar->Add(close, 0, wxALIGN_CENTER_VERTICAL);
  SetSizer(bar);
  SetMinSize(wxSize(-1, m_height));

  const int size = m_height * 3 / 4;
  wxPanel* handle = new wxPanel(dialog, wxID_ANY, wxDefaultPosition,
                                wxSize(size, size));
  handle->SetMinSize(wxSize(size, size));
  handle->Bind(wxEVT_PAINT, [=](wxPaintEvent&) {
    wxPaintDC dc(handle);
    const wxSize s = handle->GetClientSize();
    dc.SetPen(wxPen(wxColour(128, 128, 128), wxMax(1, s.x / 12)));
    for (int i = 1; i <= 3; i++)
      dc.DrawLine(s.x - i * s.x / 4, s.y - 2, s.x - 2, s.y - i * s.y / 4);
  });

  wxBoxSizer* all = new wxBoxSizer(wxVERTICAL);
  all->Add(this, 0, wxEXPAND);
  all->Add(content, 1, wxEXPAND);
  all->Add(handle, 0, wxALIGN_RIGHT);
  dialog->SetSizer(all);

  if (grow) {
    wxSize s = dialog->GetSize();
    s.y += m_height + size;
    s.IncTo(all->GetMinSize());
    s.DecTo(UsableArea().GetSize());
    dialog->SetSize(s);
  }

  // The title and the position are often set after the dialog is created, and
  // not all ways to show a dialog send an event on Android.
  Bind(wxEVT_PAINT, [=](wxPaintEvent&) {
    wxPaintDC dc(this);
    if (m_title->GetLabel() != m_dialog->GetTitle())
      SetTitle(m_dialog->GetTitle());
    if (!m_painted) {
      m_painted = true;
      CallAfter([=]() { FitOnScreen(); });
    }
  });

  AttachDrag(this, MOVE);
  AttachDrag(m_title, MOVE);
  AttachDrag(handle, RESIZE);
}

void TouchFrame::SetTitle(const wxString& title) {
  m_title->SetLabel(title);
  Layout();
}

wxRect TouchFrame::UsableArea() const {
  // The window of OpenCPN doesn't include the system bars of Android.
  wxWindow* canvas = GetOCPNCanvasWindow();
  wxWindow* frame = canvas ? wxGetTopLevelParent(canvas) : NULL;
  if (frame) {
    const wxSize size = frame->GetClientSize();
    if (size.x > 0 && size.y > 0)
      return wxRect(frame->ClientToScreen(wxPoint(0, 0)), size);
  }
  return wxRect(wxPoint(0, 0), wxGetDisplaySize());
}

void TouchFrame::FitOnScreen() {
  const wxRect area = UsableArea();
  wxRect r = m_dialog->GetRect();
  r.width = wxMin(r.width, area.width);
  r.height = wxMin(r.height, area.height);
  r.x = wxMax(area.x, wxMin(r.x, area.x + area.width - r.width));
  r.y = wxMax(area.y, wxMin(r.y, area.y + area.height - r.height));
  if (r != m_dialog->GetRect()) m_dialog->SetSize(r);
  m_dialog->Layout();
}

// The window moves together with the dialog, so use screen positions.
void TouchFrame::AttachDrag(wxWindow* win, Mode mode) {
  win->Bind(wxEVT_LEFT_DOWN, [=](wxMouseEvent& ev) {
    m_mode = mode;
    m_startMouse = win->ClientToScreen(ev.GetPosition());
    m_startRect = m_dialog->GetRect();
    if (!win->HasCapture()) win->CaptureMouse();
  });
  win->Bind(wxEVT_MOTION, [=](wxMouseEvent& ev) {
    if (m_mode == mode && ev.LeftIsDown())
      DragTo(win->ClientToScreen(ev.GetPosition()), false);
  });
  win->Bind(wxEVT_LEFT_UP, [=](wxMouseEvent& ev) {
    if (m_mode == mode) DragTo(win->ClientToScreen(ev.GetPosition()), true);
    m_mode = NONE;
    if (win->HasCapture()) win->ReleaseMouse();
  });
  win->Bind(wxEVT_MOUSE_CAPTURE_LOST,
            [=](wxMouseCaptureLostEvent&) { m_mode = NONE; });
}

void TouchFrame::DragTo(const wxPoint& mouse, bool finished) {
  const wxRect area = UsableArea();
  const wxPoint d = mouse - m_startMouse;
  wxRect r = m_startRect;

  if (m_mode == MOVE) {
    r.x = wxMax(area.x, wxMin(r.x + d.x, area.x + area.width - r.width));
    r.y = wxMax(area.y, wxMin(r.y + d.y, area.y + area.height - r.height));
    m_dialog->Move(r.GetPosition());
  } else if (m_mode == RESIZE) {
    const wxLongLong now = wxGetUTCTimeMillis();
    if (!finished && now - m_lastResize < RESIZE_INTERVAL_MS) return;
    m_lastResize = now;
    r.width = wxMin(r.width + d.x, area.x + area.width - r.x);
    r.height = wxMin(r.height + d.y, area.y + area.height - r.y);
    r.width = wxMax(r.width, wxMin(8 * m_height, area.width));
    r.height = wxMax(r.height, wxMin(6 * m_height, area.height));
    m_dialog->SetSize(r);
    m_dialog->Layout();
  }
}
