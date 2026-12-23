// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QColor>
#include <QPixmap>
#include <QWidget>

/**
 * Banner at the top of the instance detail panel: latest screenshot of the instance
 * (or a tinted gradient), fading into the panel, with an overlay widget (the icon button)
 * centred on its bottom edge.
 */
class InstanceCover : public QWidget {
   public:
    explicit InstanceCover(QWidget* parent = nullptr);

    /// The widget drawn over the bottom edge of the banner (e.g. the "change icon" button).
    void setOverlay(QWidget* overlay);
    /// `cover` may be null: a gradient tinted with `tint` is shown instead.
    void setCover(const QPixmap& cover, const QColor& tint, const QPixmap& fallbackIcon);

    QSize sizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

   private:
    QWidget* m_overlay = nullptr;
    QPixmap m_cover;
    QPixmap m_icon;
    QColor m_tint;
    static constexpr int kBannerHeight = 128;
};
