/**
 * Colours of the windows, following the colour scheme of OpenCPN.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 */
#include "UiColours.h"

#include <cmath>

#include <wx/settings.h>
#include <wx/statline.h>

#ifdef __ANDROID__
// wxQt: the handle of a window is its QWidget.
#include <QtCore/QString>
#include <QtWidgets/QWidget>
#endif

static PI_ColorScheme s_scheme = PI_GLOBAL_COLOR_SCHEME_DAY;
static bool s_applied = false;
static wxColour s_back, s_text;  // not valid for the colours of the system

static bool isDay() {
  return s_scheme == PI_GLOBAL_COLOR_SCHEME_DAY ||
         s_scheme == PI_GLOBAL_COLOR_SCHEME_RGB;
}

// Relative luminance and contrast as defined by the WCAG.
static double luminance(const wxColour& c) {
  const double rgb[] = {c.Red() / 255.0, c.Green() / 255.0, c.Blue() / 255.0};
  double linear[3];
  for (int i = 0; i < 3; i++)
    linear[i] = rgb[i] <= 0.03928 ? rgb[i] / 12.92
                                  : std::pow((rgb[i] + 0.055) / 1.055, 2.4);
  return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2];
}

static double contrast(const wxColour& a, const wxColour& b) {
  const double la = luminance(a), lb = luminance(b);
  return (wxMax(la, lb) + 0.05) / (wxMin(la, lb) + 0.05);
}

wxColour ReadableTextColour(const wxColour& background) {
  const wxColour black(0, 0, 0), white(255, 255, 255);
  return contrast(black, background) >= contrast(white, background) ? black
                                                                    : white;
}

#ifdef __ANDROID__
static wxString css(const wxColour& c) {
  return wxString::Format("rgb(%d,%d,%d)", c.Red(), c.Green(), c.Blue());
}

// Qt draws the controls on Android using its own images and ignores the colours
// set by wxWidgets, but not a style sheet. This is also used for all children.
static void setStyleSheet(wxWindow* window, const wxColour& back,
                          const wxColour& text, const wxColour& dialog) {
  wxString sheet;
  if (back.IsOk()) {
    const wxColour pressed = back.ChangeLightness(75);
    sheet << "QWidget { background-color: " << css(back)
          << "; color: " << css(text) << "; }"
          << " QPushButton, QLineEdit, QTextEdit, QPlainTextEdit, QComboBox,"
          << " QAbstractSpinBox { border: 1px solid #808080; }"
          << " QPushButton { border-radius: 4px; padding: 2px; }"
          << " QPushButton:pressed { background-color: " << css(pressed)
          << "; }";
  }
  if (dialog.IsOk())
    sheet << " QDialog { background-color: " << css(dialog) << "; }";
  QWidget* widget = static_cast<QWidget*>(window->GetHandle());
  if (widget) widget->setStyleSheet(QString::fromUtf8(sheet.utf8_str()));
}
#endif

static void colourGrid(wxGrid* grid, const wxColour& back,
                       const wxColour& text, const wxColour& label,
                       const wxColour& labelText, const wxColour& line) {
  grid->SetDefaultCellBackgroundColour(back);
  grid->SetDefaultCellTextColour(text);
  grid->SetLabelBackgroundColour(label);
  grid->SetLabelTextColour(labelText);
  grid->SetGridLineColour(line);
  grid->ForceRefresh();
}

static void colourChildren(wxWindow* window, const wxColour& back,
                           const wxColour& text, const wxColour& line);

static void colourWindow(wxWindow* window, const wxColour& back,
                         const wxColour& text, const wxColour& line) {
  if (wxGrid* grid = wxDynamicCast(window, wxGrid)) {
    if (back.IsOk())
      colourGrid(grid, back, text, back, text, line);
    else
      colourGrid(grid, wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW),
                 wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT),
                 wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE),
                 wxSystemSettings::GetColour(wxSYS_COLOUR_BTNTEXT),
                 wxSystemSettings::GetColour(wxSYS_COLOUR_3DLIGHT));
    return;
  }
#ifndef __WXOSX__
  // macOS doesn't use the colours for all controls, which results in dark text
  // on a dark background. OpenCPN doesn't set them there either.
  if (!wxDynamicCast(window, wxStaticLine)) {
    window->SetBackgroundColour(back);
    window->SetForegroundColour(text);
  }
#endif
  colourChildren(window, back, text, line);
}

static void colourChildren(wxWindow* window, const wxColour& back,
                           const wxColour& text, const wxColour& line) {
  const wxWindowList& children = window->GetChildren();
  for (wxWindowList::const_iterator it = children.begin();
       it != children.end(); ++it)
    colourWindow(*it, back, text, line);
}

void SetUiColourScheme(PI_ColorScheme scheme) { s_scheme = scheme; }

void ApplyUiColours(wxWindow* window) {
  if (!window) return;
  // Leave the windows alone if the system already uses a dark theme.
  const wxColour system = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
  const bool day = isDay() || luminance(system) < 0.2;
  if (day && !s_applied) return;

  wxColour back, text, line;
  if (!day) {
    s_applied = true;
    GetGlobalColor("DILG1", &back);
    GetGlobalColor("DILG3", &text);
    GetGlobalColor("GREY2", &line);
    // The text of some schemes is hardly visible.
    if (contrast(text, back) < 4) text = ReadableTextColour(back);
  }
  s_back = back;
  s_text = text;
  colourWindow(window, back, text, line);
#ifdef __ANDROID__
  setStyleSheet(window, back, text, wxNullColour);
#endif
  window->Refresh();
}

void SetDialogBackground(wxWindow* dialog, const wxColour& background) {
  if (dialog->GetBackgroundColour() == background) return;
  dialog->SetBackgroundColour(background);
#ifdef __ANDROID__
  setStyleSheet(dialog, s_back, s_text, background);
#endif
}

void SetCellHighlight(wxGrid* grid, int row, int col,
                      const wxColour& background) {
  const bool none = background == wxColour(255, 255, 255);
  grid->SetCellBackgroundColour(row, col, none ? wxNullColour : background);
  grid->SetCellTextColour(
      row, col, none ? wxNullColour : ReadableTextColour(background));
}
