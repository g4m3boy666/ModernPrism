// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QPixmap>
#include <QPointer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

class BaseInstance;
class LaunchTask;
class LogModel;
class Task;

/**
 * Full-window "big picture" launch screen.
 *
 * The instance cover zooms out of where Play was clicked until it fills the main window,
 * then shows the instance name, the launch progress and a live tail of the game log. It stays
 * until the game's window is up (detected from the log, or the launcher losing the focus to it).
 * Purely cosmetic: it never blocks the launch; Escape or a click hides it.
 */
class LaunchSplash : public QWidget {
    Q_OBJECT
   public:
    /// Show the splash over `host` (a top-level window) for `instance`, growing out of `origin` (host coordinates).
    static LaunchSplash* start(QWidget* host, BaseInstance* instance, const QRect& origin);
    /// The splash showing `instance`, if any.
    static LaunchSplash* activeFor(const BaseInstance* instance);

    /// Show the progress of a launch step (downloads...) instead of a progress dialog.
    void trackTask(Task* task);

    /// Show the tail of this log in the log box (the launch task's log; also used by the dev screenshot mode).
    void attachLog(LogModel* log);

    /// Fade away (immediately or after `delayMs`).
    void dismiss(int delayMs = 0);

   protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    LaunchSplash(QWidget* host, BaseInstance* instance, const QRect& origin);
    void buildScene();
    void setStatus(const QString& status);
    void onLaunchTask(LaunchTask* task);
    void paintContent(QPainter& p, qreal t);
    void paintLog(QPainter& p);
    QRect barRect() const;
    QRect logRect() const;
    void onLogRows(int first, int last);
    /// The game's window is up: the splash has done its job.
    void gameWindowShown();

    QPointer<QWidget> m_host;
    QPointer<BaseInstance> m_instance;
    QPointer<Task> m_task;
    QPointer<LogModel> m_log;
    struct LogLine {
        QString text;
        int level;
    };
    QList<LogLine> m_logLines;  ///< the last few lines of the game log
    QTimer m_logRepaint;        ///< throttles repaints while the log scrolls fast
    QRect m_origin;
    QPixmap m_hostShot;  ///< the window as it was, behind the zoom
    QPixmap m_scene;     ///< full-size background (cover + gradients)
    QPixmap m_icon;
    QColor m_tint;
    QString m_title;
    QString m_subtitle;
    QString m_status;
    qint64 m_current = 0;
    qint64 m_total = 0;

    QVariantAnimation m_zoom;     ///< 0..1 the cover grows to the full window
    QVariantAnimation m_content;  ///< 0..1 title and progress slide in
    QVariantAnimation m_fade;     ///< 1..0 on dismiss
    QTimer m_pulse;               ///< indeterminate progress bar
    QTimer m_safety;              ///< never stay forever
    qreal m_zoomT = 0.0;
    qreal m_contentT = 0.0;
    qreal m_fadeT = 1.0;
    qreal m_pulseT = 0.0;
    bool m_dismissing = false;
    bool m_launched = false;
    QPixmap m_fadeShot;  ///< the window under the splash, for the fade-out
};
