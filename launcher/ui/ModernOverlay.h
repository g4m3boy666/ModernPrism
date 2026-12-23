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
#include <QPixmap>
#include <functional>
#include <QPointer>
#include <QWidget>

class QFrame;
class QLabel;
class QVariantAnimation;

/**
 * Discord / Modrinth style in-window panel.
 *
 * Instead of opening a separate window, a dialog or window (settings, instance editor...)
 * is re-parented into a panel that slides in over the main window on top of a dimmed backdrop.
 * The embedded widget keeps all of its behaviour: buttons, close handling, saving, etc.
 *
 * Closing: the ✕ button behaves like the window's title-bar close button (QWidget::close()),
 * Escape behaves like it did in the window (QDialog: reject, other windows: close).
 */
class ModernOverlay : public QWidget {
    Q_OBJECT
   public:
    /// Embed `content` into an overlay over the main window.
    /// Returns false (and does nothing) when that isn't possible or disabled; the caller then
    /// shows `content` as a regular window, exactly as upstream Prism does.
    static bool present(QWidget* content);

    /// Overlay currently hosting `content`, if any.
    static ModernOverlay* overlayFor(const QWidget* content);

    /// Whether the user wants panels instead of windows (setting "UIOverlays").
    static bool enabled();

    ~ModernOverlay() override;

    /// Bring this overlay to the front.
    void activate();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

   private:
    ModernOverlay(QWidget* host, QWidget* content);

    void requestClose();
    void animateIn();
    void animateOut();
    void detachContent();
    void layoutPanel();
    QRect panelTargetRect() const;
    QPixmap panelPicture() const;
    void captureBackdrop();
    const QPixmap& shadowFor(const QSize& size);
    void runAnimation(qreal from, qreal to, int duration, QEasingCurve curve, std::function<void()> done);

    QWidget* m_host = nullptr;
    QPointer<QWidget> m_content;
    QFrame* m_panel = nullptr;
    QLabel* m_title = nullptr;
    QPixmap m_shot;            // picture of the panel, animated instead of the live widgets
    QPixmap m_sharpBackdrop;   // main window, frozen when the panel opened
    QPixmap m_backdrop;        // same, blurred
    QPixmap m_shadow;          // cached panel shadow
    QSize m_shadowSize;
    QVariantAnimation* m_anim = nullptr;
    qreal m_progress = 0.0;  // 0 = hidden, 1 = fully shown
    bool m_closing = false;
};
