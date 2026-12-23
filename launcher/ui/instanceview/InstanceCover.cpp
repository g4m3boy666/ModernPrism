// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "InstanceCover.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

InstanceCover::InstanceCover(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TranslucentBackground);
}

void InstanceCover::setOverlay(QWidget* overlay)
{
    m_overlay = overlay;
    if (m_overlay) {
        m_overlay->setParent(this);
        m_overlay->show();
        m_overlay->raise();
        setFixedHeight(kBannerHeight + m_overlay->sizeHint().height() / 2);
    }
    updateGeometry();
    resizeEvent(nullptr);
}

void InstanceCover::setCover(const QPixmap& cover, const QColor& tint, const QPixmap& fallbackIcon)
{
    m_cover = cover;
    m_tint = tint;
    m_icon = fallbackIcon;
    update();
}

QSize InstanceCover::sizeHint() const
{
    const int overlayH = m_overlay ? m_overlay->sizeHint().height() : 0;
    return QSize(240, kBannerHeight + overlayH / 2);
}

void InstanceCover::resizeEvent(QResizeEvent*)
{
    if (!m_overlay)
        return;
    const QSize s = m_overlay->sizeHint();
    m_overlay->setGeometry((width() - s.width()) / 2, kBannerHeight - s.height() / 2, s.width(), s.height());
}

void InstanceCover::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const QRectF banner(0, 0, width(), kBannerHeight);
    QPainterPath clip;
    clip.addRoundedRect(banner, 16, 16);
    p.setClipPath(clip);

    const QColor bg = palette().color(QPalette::Base);
    if (!m_cover.isNull()) {
        QSizeF target = QSizeF(m_cover.size() / m_cover.devicePixelRatio()).scaled(banner.size(), Qt::KeepAspectRatioByExpanding);
        QRectF dst(QPointF(0, 0), target);
        dst.moveCenter(banner.center());
        p.drawPixmap(dst, m_cover, QRectF(m_cover.rect()));
    } else {
        QColor a = m_tint.isValid() ? m_tint : palette().color(QPalette::Highlight);
        QLinearGradient g(banner.topLeft(), banner.bottomRight());
        g.setColorAt(0.0, a.darker(110));
        g.setColorAt(1.0, bg);
        p.fillRect(banner, g);
        if (!m_icon.isNull()) {
            p.setOpacity(0.16);
            const qreal big = banner.height() * 1.3;
            p.drawPixmap(QRectF(banner.right() - big * 0.75, banner.top() - big * 0.15, big, big), m_icon, QRectF(m_icon.rect()));
            p.setOpacity(1.0);
        }
    }
    // fade into the panel
    QLinearGradient fade(banner.topLeft(), banner.bottomLeft());
    QColor clear = bg;
    clear.setAlpha(0);
    fade.setColorAt(0.35, clear);
    fade.setColorAt(1.0, bg);
    p.fillRect(banner, fade);
}
