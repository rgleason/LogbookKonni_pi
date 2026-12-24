/**
 * Title bar and resize handle for a dialog on Android.
 *
 * Android draws no window borders, so a dialog can neither be moved, resized
 * nor closed. This adds a title bar with a close button above the contents of
 * the dialog and a handle to resize it in the bottom right corner.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef LOGBOOK_TOUCHFRAME_H
#define LOGBOOK_TOUCHFRAME_H

#include <functional>

#include <wx/dialog.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

/**
 * Use instead of dialog->SetSizer(content), before the dialog is centered. On
 * Android also adds a TouchFrame, its close button closes the dialog.
 */
void SetDialogSizer(wxDialog* dialog, wxSizer* content);

/** The title bar, a child window of the dialog. */
class TouchFrame : public wxPanel {
public:
  /**
   * Set a sizer for the dialog containing the title bar, content and handle.
   * @param onClose Called when the close button is used.
   * @param grow Enlarge the dialog, so that the content keeps its size.
   */
  TouchFrame(wxDialog* dialog, wxSizer* content,
             const std::function<void()>& onClose, bool grow);

  void SetTitle(const wxString& title);

  /** Move, and if required shrink, the dialog to be inside of OpenCPN. */
  void FitOnScreen();

private:
  enum Mode { NONE, MOVE, RESIZE };

  wxRect UsableArea() const;
  void AttachDrag(wxWindow* win, Mode mode);
  void DragTo(const wxPoint& mouse, bool finished);

  wxDialog* m_dialog;
  wxStaticText* m_title;
  int m_height;
  bool m_painted;
  Mode m_mode;
  wxPoint m_startMouse;
  wxRect m_startRect;
  wxLongLong m_lastResize;
};

#endif  // LOGBOOK_TOUCHFRAME_H
