/**
 * Scrolling area with large scroll bars.
 *
 * Replaces wxScrolledWindow, whose scroll bars are too small for a finger and
 * which doesn't scroll reliably on Android. The page is simply moved behind the
 * visible area, so this works the same way on all systems. On touch screens the
 * page can also be dragged.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef LOGBOOK_TOUCHSCROLL_H
#define LOGBOOK_TOUCHSCROLL_H

#include <wx/panel.h>
#include <wx/sizer.h>

class TouchScroll : public wxPanel {
public:
  explicit TouchScroll(wxWindow* parent);

  /** The parent for all controls which are scrolled. */
  wxWindow* GetPage() const { return m_page; }

  /** Set the sizer of the page, after all controls have been created. */
  void SetContent(wxSizer* sizer);

  /** Size required to show the whole page without scrolling. */
  wxSize GetContentSize() const;

  /** Scroll to this position in pixels, limited to the size of the page. */
  void ScrollTo(int x, int y);

private:
  void UpdateBarSize();
  void UpdateLayout();
  wxPanel* CreateBar(bool vertical);
  void PaintBar(wxPanel* bar, bool vertical);
  void DragBar(wxPanel* bar, bool vertical, const wxPoint& pos, bool start);
  void GetThumb(wxPanel* bar, bool vertical, int* start, int* size) const;
  void AttachDrag(wxWindow* win);
  void ShowChild(wxWindow* child);

  wxPanel* m_view;
  wxPanel* m_page;
  wxPanel* m_vertical;
  wxPanel* m_horizontal;
  int m_barSize;
  wxPoint m_offset;
  int m_grab;  // position in the thumb, -1 if the bar is not dragged
  bool m_pressed;
  bool m_dragging;
  wxPoint m_startMouse;
  wxPoint m_startOffset;
};

#endif  // LOGBOOK_TOUCHSCROLL_H
