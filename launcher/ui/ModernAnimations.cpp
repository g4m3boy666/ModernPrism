// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "ModernAnimations.h"

#include <QApplication>
#include <QDialog>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVariantAnimation>
#include <QGuiApplication>
#include <QMainWindow>
#include <QPointer>
#include <QPropertyAnimation>
#include <QWidget>

#include "Application.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"

namespace ModernAnimations {

bool enabled()
{
    auto* app = APPLICATION_DYN;
    if (!app || !app->settings())
        return true;
    auto setting = app->settings()->getSetting("UIAnimations");
    return !setting || setting->get().toBool();
}

namespace {

/*
 * Snapshot-based transition.
 *
 * Animating a live widget tree (QGraphicsOpacityEffect) re-renders every child on every frame,
 * which is what made page switches and panels stutter. Instead, the target is rendered ONCE into
 * a pixmap and this light widget, laid over it, blends that picture in: each frame is just one
 * or two pixmap blits, whatever the complexity of the page underneath.
 */
class SnapshotFader : public QWidget {
   public:
    SnapshotFader(QWidget* target, QPixmap from, QPixmap to, int durationMs, int slide)
        : QWidget(target->isWindow() ? target : target->parentWidget())
        , m_target(target)
        , m_from(std::move(from))
        , m_to(std::move(to))
        , m_slide(slide)
    {
        setObjectName(QStringLiteral("_modernFader"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_OpaquePaintEvent);
        m_background = target->palette().color(QPalette::Window);
        syncGeometry();
        target->installEventFilter(this);

        m_anim.setDuration(durationMs);
        m_anim.setStartValue(0.0);
        m_anim.setEndValue(1.0);
        m_anim.setEasingCurve(easing());
        QObject::connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_progress = v.toReal();
            update();
        });
        QObject::connect(&m_anim, &QVariantAnimation::finished, this, [this] { deleteLater(); });
        show();
        raise();
        m_anim.start();
    }

    QWidget* target() const { return m_target; }

    /// Zoom mode: the new picture grows out of `rect` (or, reversed, the old one shrinks into it).
    void setArea(const QRect& area)
    {
        m_area = area;
        syncGeometry();
    }

    void setZoom(const QRect& rect, bool reverse)
    {
        m_zoomRect = rect;
        m_reverse = reverse;
        m_zoom = rect.isValid();
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_target) {
            switch (event->type()) {
                case QEvent::Move:
                case QEvent::Resize:
                    syncGeometry();
                    break;
                case QEvent::Hide:
                    deleteLater();
                    break;
                default:
                    break;
            }
        }
        return false;
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.fillRect(rect(), m_background);
        const qreal t = m_progress;
        if (m_zoom) {
            paintZoom(p, t);
            return;
        }
        if (!m_from.isNull()) {
            p.setOpacity(1.0 - t);
            p.drawPixmap(QPointF(0, -m_slide * 0.35 * t), m_from);
        }
        if (!m_to.isNull()) {
            p.setOpacity(t);
            p.drawPixmap(QPointF(0, m_slide * (1.0 - t)), m_to);
        }
    }

   private:
    static QRectF lerp(const QRectF& a, const QRectF& b, qreal t)
    {
        return QRectF(a.x() + (b.x() - a.x()) * t, a.y() + (b.y() - a.y()) * t, a.width() + (b.width() - a.width()) * t,
                      a.height() + (b.height() - a.height()) * t);
    }

    void paintZoom(QPainter& p, qreal t)
    {
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF full = rect();
        // the picture that stays in the back recedes a little and dims
        const QPixmap& back = m_reverse ? m_to : m_from;
        const QPixmap& front = m_reverse ? m_from : m_to;
        const qreal k = m_reverse ? 1.0 - t : t;  // 0 = card size, 1 = full size
        if (!back.isNull()) {
            const qreal s = 1.0 - 0.04 * k;
            QRectF r(0, 0, full.width() * s, full.height() * s);
            r.moveCenter(full.center());
            p.drawPixmap(r, back, QRectF(back.rect()));
            p.fillRect(full, QColor(0, 0, 0, int(110 * k)));
        }
        if (!front.isNull()) {
            const QRectF r = lerp(QRectF(m_zoomRect), full, k);
            const qreal radius = 14.0 * (1.0 - k);
            QPainterPath clip;
            clip.addRoundedRect(r, radius, radius);
            p.save();
            p.setClipPath(clip);
            p.setOpacity(qMin(1.0, k * 2.2));
            p.drawPixmap(r, front, QRectF(front.rect()));
            p.restore();
        }
    }

    void syncGeometry()
    {
        if (!m_target)
            return;
        if (m_area.isValid())
            setGeometry(m_area.translated(m_target->isWindow() ? QPoint() : m_target->pos()));
        else
            setGeometry(m_target->isWindow() ? m_target->rect() : m_target->geometry());
    }

    QPointer<QWidget> m_target;
    QPixmap m_from;
    QPixmap m_to;
    QColor m_background;
    QVariantAnimation m_anim;
    qreal m_progress = 0.0;
    int m_slide = 0;
    QRect m_zoomRect;
    QRect m_area;
    bool m_zoom = false;
    bool m_reverse = false;
};

void removeFaders(QWidget* target)
{
    QWidget* host = target->isWindow() ? target : target->parentWidget();
    if (!host)
        return;
    for (auto* child : host->findChildren<QWidget*>(QStringLiteral("_modernFader"), Qt::FindDirectChildrenOnly)) {
        if (static_cast<SnapshotFader*>(child)->target() == target)
            delete child;
    }
}

}  // namespace

QPixmap snapshot(QWidget* widget)
{
    if (!widget || !enabled() || widget->size().isEmpty())
        return {};
    return widget->grab();
}

void crossFade(QWidget* widget, const QPixmap& from, int durationMs, int slide)
{
    if (!widget || !enabled() || (!widget->isWindow() && !widget->parentWidget()))
        return;
    removeFaders(widget);
    QPixmap to = widget->grab();
    if (to.isNull())
        return;
    new SnapshotFader(widget, from, std::move(to), durationMs, slide);
}

static void zoom(QWidget* widget, const QPixmap& from, const QRect& rect, bool reverse, int durationMs, const QRect& area)
{
    if (!widget || !enabled() || (!widget->isWindow() && !widget->parentWidget()) || from.isNull())
        return;
    removeFaders(widget);
    QPixmap to = area.isValid() ? widget->grab(area) : widget->grab();
    if (to.isNull())
        return;
    auto* fader = new SnapshotFader(widget, from, std::move(to), durationMs, rect.isValid() ? 0 : 14);
    if (area.isValid())
        fader->setArea(area);
    if (rect.isValid())
        fader->setZoom(area.isValid() ? rect.translated(-area.topLeft()) : rect, reverse);
}

void zoomFrom(QWidget* widget, const QPixmap& from, const QRect& origin, int durationMs, const QRect& area)
{
    zoom(widget, from, origin, false, durationMs, area);
}

void zoomTo(QWidget* widget, const QPixmap& from, const QRect& target, int durationMs, const QRect& area)
{
    zoom(widget, from, target, true, durationMs, area);
}

void fadeIn(QWidget* widget, int durationMs, int slide)
{
    crossFade(widget, QPixmap(), durationMs, slide);
}

namespace {

class WindowAnimator : public QObject {
   public:
    using QObject::QObject;

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::Show || !watched->isWidgetType())
            return false;

        auto* w = static_cast<QWidget*>(watched);
        if (!w->isWindow() || !(qobject_cast<QDialog*>(w) || qobject_cast<QMainWindow*>(w)))
            return false;
        if (w->property("_modernShown").toBool() || !enabled())
            return false;
        w->setProperty("_modernShown", true);

        // Window opacity is not supported on Wayland; fade the contents instead there.
        if (QGuiApplication::platformName().startsWith("wayland")) {
            if (auto* dlg = qobject_cast<QDialog*>(w))
                fadeIn(dlg, 160);
            return false;
        }

        w->setWindowOpacity(0.0);
        auto* anim = new QPropertyAnimation(w, "windowOpacity", w);
        anim->setDuration(180);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setEasingCurve(easing());
        anim->start(QAbstractAnimation::DeleteWhenStopped);
        return false;
    }
};

}  // namespace

void install()
{
    static bool installed = false;
    if (installed)
        return;
    installed = true;

    // Native Qt effects (honoured by most platforms on X11/Windows/macOS)
    const bool on = enabled();
    QApplication::setEffectEnabled(Qt::UI_AnimateMenu, on);
    QApplication::setEffectEnabled(Qt::UI_FadeMenu, on);
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, on);
    QApplication::setEffectEnabled(Qt::UI_AnimateTooltip, on);
    QApplication::setEffectEnabled(Qt::UI_FadeTooltip, on);

    qApp->installEventFilter(new WindowAnimator(qApp));
}

}  // namespace ModernAnimations
