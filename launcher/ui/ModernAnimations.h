// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QEasingCurve>
#include <QObject>
#include <QPixmap>

class QWidget;

/**
 * Small, self-contained helpers for the UI animations of Prism Modern.
 * Everything is purely cosmetic: when animations are disabled
 * (setting "UIAnimations") every helper becomes a no-op.
 */
namespace ModernAnimations {

/// Whether the user enabled UI animations.
bool enabled();

/// Fade a widget's contents in (and optionally slide it up by `slide` pixels).
/// Snapshot based: the widget is rendered once, then only a picture is animated.
void fadeIn(QWidget* widget, int durationMs = 200, int slide = 0);

/// Picture of a widget as it looks now (null when animations are disabled).
QPixmap snapshot(QWidget* widget);

/// Cross-fade from `from` (usually a snapshot() taken before a change) to the widget's current look.
void crossFade(QWidget* widget, const QPixmap& from, int durationMs = 200, int slide = 0);

/// The widget's new look grows out of `origin` (widget coordinates) over `from`, its old look.
/// With `area`, only that part of the widget is animated (`from` must then be a grab of that area).
/// An invalid `origin` cross-fades instead.
void zoomFrom(QWidget* widget, const QPixmap& from, const QRect& origin, int durationMs = 320, const QRect& area = QRect());

/// The old look `from` shrinks into `target` (widget coordinates), revealing the widget's new look.
void zoomTo(QWidget* widget, const QPixmap& from, const QRect& target, int durationMs = 280, const QRect& area = QRect());

/// Install the application-wide window animator (fade-in of windows/dialogs,
/// native menu/combo/tooltip effects). Call once after the QApplication exists.
void install();

/// Standard easing used everywhere, so all motion feels consistent.
inline QEasingCurve easing()
{
    return QEasingCurve::OutCubic;
}

}  // namespace ModernAnimations
