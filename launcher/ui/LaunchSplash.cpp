// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "LaunchSplash.h"

#include <QFontDatabase>
#include <QKeyEvent>
#include <QMouseEvent>
#include <cmath>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "launch/LaunchTask.h"
#include "launch/LogModel.h"
#include "minecraft/MinecraftInstance.h"
#include "tasks/Task.h"
#include "ui/ModernAnimations.h"
#include "ui/instanceview/InstanceMetaCache.h"

namespace {
QList<QPointer<LaunchSplash>>& splashes()
{
    static QList<QPointer<LaunchSplash>> s_list;
    return s_list;
}

QRectF lerp(const QRectF& a, const QRectF& b, qreal t)
{
    return QRectF(a.x() + (b.x() - a.x()) * t, a.y() + (b.y() - a.y()) * t, a.width() + (b.width() - a.width()) * t,
                  a.height() + (b.height() - a.height()) * t);
}

/// Source rect of `src` that has the aspect ratio of `dst`, centred (a "cover" crop).
QRectF coverCrop(const QSizeF& src, const QSizeF& dst)
{
    if (dst.isEmpty() || src.isEmpty())
        return QRectF(QPointF(0, 0), src);
    QSizeF crop = dst.scaled(src, Qt::KeepAspectRatio);
    return QRectF((src.width() - crop.width()) / 2, (src.height() - crop.height()) / 2, crop.width(), crop.height());
}

constexpr int kMargin = 56;
constexpr int kIcon = 92;
}  // namespace

LaunchSplash* LaunchSplash::start(QWidget* host, BaseInstance* instance, const QRect& origin)
{
    if (!host || !instance || !host->isVisible() || host->isMinimized())
        return nullptr;
    if (auto* old = activeFor(instance))
        delete old;
    auto* splash = new LaunchSplash(host, instance, origin);
    splashes().append(splash);
    return splash;
}

LaunchSplash* LaunchSplash::activeFor(const BaseInstance* instance)
{
    for (const auto& s : splashes()) {
        if (s && !s->m_dismissing && s->m_instance == instance)
            return s;
    }
    return nullptr;
}

LaunchSplash::LaunchSplash(QWidget* host, BaseInstance* instance, const QRect& origin)
    : QWidget(host), m_host(host), m_instance(instance), m_origin(origin)
{
    setObjectName(QStringLiteral("launchSplash"));
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::ArrowCursor);

    m_title = instance->name();
    const InstanceMeta& meta = InstanceMetaCache::instance()->get(instance);
    if (meta.loaded) {
        QStringList parts;
        parts << meta.loaderName();
        if (!meta.mcVersion.isEmpty())
            parts << QStringLiteral("Minecraft %1").arg(meta.mcVersion);
        if (meta.modCount > 0)
            parts << tr("%n mod(s)", "", meta.modCount);
        m_subtitle = parts.join(QStringLiteral("  ·  "));
        m_tint = meta.loaderColor();
    }
    m_icon = APPLICATION->icons()->getIcon(instance->iconKey()).pixmap(QSize(kIcon, kIcon), host->devicePixelRatioF());
    m_status = tr("Preparing…");

    m_hostShot = host->grab();
    setGeometry(host->rect());
    if (!m_origin.isValid() || m_origin.width() < 8) {
        m_origin = QRect(0, 0, width() * 3 / 5, height() * 3 / 5);
        m_origin.moveCenter(rect().center());
    }
    buildScene();
    host->installEventFilter(this);

    const bool animate = ModernAnimations::enabled();
    m_zoom.setDuration(animate ? 560 : 0);
    m_zoom.setStartValue(0.0);
    m_zoom.setEndValue(1.0);
    m_zoom.setEasingCurve(QEasingCurve::OutQuart);
    connect(&m_zoom, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_zoomT = v.toReal();
        update();
    });
    connect(&m_zoom, &QVariantAnimation::finished, this, [this] {
        m_zoomT = 1.0;
        m_hostShot = QPixmap();  // not needed any more
        m_content.start();
    });

    m_content.setDuration(animate ? 420 : 0);
    m_content.setStartValue(0.0);
    m_content.setEndValue(1.0);
    m_content.setEasingCurve(ModernAnimations::easing());
    connect(&m_content, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_contentT = v.toReal();
        update();
    });
    connect(&m_content, &QVariantAnimation::finished, this, [this] { m_pulse.start(); });

    m_fade.setDuration(animate ? 380 : 0);
    m_fade.setStartValue(1.0);
    m_fade.setEndValue(0.0);
    m_fade.setEasingCurve(QEasingCurve::InOutCubic);
    connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_fadeT = v.toReal();
        update();
    });
    connect(&m_fade, &QVariantAnimation::finished, this, &QWidget::close);

    // indeterminate bar: only the bar is repainted
    m_pulse.setInterval(16);
    connect(&m_pulse, &QTimer::timeout, this, [this] {
        m_pulseT = std::fmod(m_pulseT + 0.012, 1.0);
        if (m_total <= 0 && !m_dismissing)
            update(barRect().adjusted(-2, -2, 2, 2));
    });

    m_logRepaint.setSingleShot(true);
    m_logRepaint.setInterval(60);
    connect(&m_logRepaint, &QTimer::timeout, this, [this] { update(logRect().adjusted(-4, -4, 4, 4)); });

    m_safety.setSingleShot(true);
    m_safety.setInterval(120 * 1000);
    connect(&m_safety, &QTimer::timeout, this, [this] {
        if (!m_task)
            dismiss();
    });
    m_safety.start();

    // follow the launch
    connect(instance, &BaseInstance::launchTaskChanged, this, &LaunchSplash::onLaunchTask);
    if (auto* task = instance->getLaunchTask())
        onLaunchTask(task);

    show();
    raise();
    setFocus();
    m_zoom.start();
}

void LaunchSplash::onLaunchTask(LaunchTask* task)
{
    if (!task)
        return;
    m_safety.stop();
    setStatus(tr("Launching…"));
    // live game log in the small box, and the signal that the game window is up
    attachLog(task->getLogModel().get());
    connect(task, &LaunchTask::readyForLaunch, this, [this] {
        m_launched = true;
        m_task = nullptr;
        m_total = 0;
        setStatus(tr("Starting Minecraft…"));
    });
    connect(task, &Task::failed, this, [this] { dismiss(); });
    connect(task, &Task::aborted, this, [this] { dismiss(); });
    connect(task, &Task::succeeded, this, [this] { dismiss(); });
}

void LaunchSplash::attachLog(LogModel* log)
{
    if (m_log)
        disconnect(m_log, nullptr, this, nullptr);
    m_log = log;
    m_logLines.clear();
    if (!m_log)
        return;
    if (m_log->rowCount() > 0)
        onLogRows(qMax(0, m_log->rowCount() - 12), m_log->rowCount() - 1);
    connect(m_log, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex&, int first, int last) { onLogRows(first, last); });
}

void LaunchSplash::onLogRows(int first, int last)
{
    if (!m_log || m_dismissing)
        return;
    // lines that mean the game has opened its window (vanilla / Fabric / Quilt, Forge & NeoForge early window, old LWJGL 2)
    static const QStringList s_windowUp = { QStringLiteral("Backend library: LWJGL"), QStringLiteral("LWJGL Version:"),
                                            QStringLiteral("ImmediateWindowProvider"), QStringLiteral("EARLYDISPLAY"),
                                            QStringLiteral("Sound engine started") };
    first = qMax(first, last - 11);  // only the tail matters
    for (int row = first; row <= last; ++row) {
        const QModelIndex index = m_log->index(row, 0);
        QString line = index.data(Qt::DisplayRole).toString();
        const int level = index.data(LogModel::LevelRole).toInt();
        line.replace(QLatin1Char('\t'), QLatin1String("    "));
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        m_logLines.append({ line, level });
        if (m_launched) {
            for (const auto& marker : s_windowUp) {
                if (line.contains(marker, Qt::CaseInsensitive)) {
                    gameWindowShown();
                    break;
                }
            }
        }
    }
    while (m_logLines.size() > 12)
        m_logLines.removeFirst();
    if (!m_logRepaint.isActive())
        m_logRepaint.start();
}

void LaunchSplash::gameWindowShown()
{
    if (m_dismissing)
        return;
    setStatus(tr("Have fun!"));
    m_total = 1;
    m_current = 1;
    dismiss(900);
}

void LaunchSplash::trackTask(Task* task)
{
    if (!task)
        return;
    if (m_task)
        disconnect(m_task, nullptr, this, nullptr);
    m_task = task;
    m_current = task->getProgress();
    m_total = task->getTotalProgress();
    setStatus(task->getStatus().isEmpty() ? tr("Updating game files…") : task->getStatus());
    connect(task, &Task::status, this, &LaunchSplash::setStatus);
    connect(task, &Task::progress, this, [this](qint64 current, qint64 total) {
        m_current = current;
        m_total = total;
        update(barRect().adjusted(-2, -2, 2, 2));
    });
    connect(task, &Task::finished, this, [this] {
        m_task = nullptr;
        m_total = 0;
        if (!m_launched)
            setStatus(tr("Launching…"));
    });
    if (!task->isRunning() && !task->isFinished())
        QMetaObject::invokeMethod(task, &Task::start, Qt::QueuedConnection);
}

void LaunchSplash::setStatus(const QString& status)
{
    if (status.isEmpty() || status == m_status)
        return;
    m_status = status;
    update();
}

void LaunchSplash::dismiss(int delayMs)
{
    if (m_dismissing)
        return;
    if (delayMs > 0) {
        QTimer::singleShot(delayMs, this, [this] { dismiss(0); });
        return;
    }
    m_dismissing = true;
    m_pulse.stop();
    m_zoom.stop();
    m_content.stop();
    if (!ModernAnimations::enabled() || !m_host) {
        close();
        return;
    }
    // picture of the window under the splash, to fade into
    hide();
    m_fadeShot = m_host->grab();
    show();
    raise();
    m_fade.start();
}

QRect LaunchSplash::logRect() const
{
    // wide windows: a box on the right, level with the title block; narrow ones: across the top
    const QFontMetrics fm(font());
    const int lines = 8;
    const int h = 34 + lines * (fm.height() + 2) + 12;
    if (width() >= 1100) {
        const int w = qMin(620, width() * 2 / 5);
        return QRect(width() - kMargin - w, height() - kMargin - h, w, h);
    }
    return QRect(kMargin, 64, width() - 2 * kMargin, h);
}

void LaunchSplash::paintLog(QPainter& p)
{
    if (!m_log)
        return;
    const QRect r = logRect();
    QPainterPath box;
    box.addRoundedRect(QRectF(r), 14, 14);
    p.fillPath(box, QColor(8, 9, 12, 175));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, 34), 1));
    p.drawPath(box);

    QFont header = font();
    header.setPointSizeF(header.pointSizeF() * 0.85);
    header.setWeight(QFont::DemiBold);
    const QFontMetrics hfm(header);
    p.setFont(header);
    p.setPen(QColor(255, 255, 255, 150));
    const QRect headRect(r.left() + 14, r.top() + 10, r.width() - 28, hfm.height());
    p.drawText(headRect, Qt::AlignLeft | Qt::AlignVCenter, tr("GAME LOG"));
    p.setPen(QColor(255, 255, 255, 100));
    p.drawText(headRect, Qt::AlignRight | Qt::AlignVCenter, tr("Click to open the console"));

    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSizeF(font().pointSizeF() * 0.82);
    const QFontMetrics mfm(mono);
    const int lineH = mfm.height() + 2;
    const QRect text = r.adjusted(14, 34, -14, -12);
    const int fit = qMax(1, text.height() / lineH);
    p.setFont(mono);
    p.save();
    p.setClipRect(text);
    int y = text.bottom() - lineH + 1;
    for (int i = m_logLines.size() - 1; i >= 0 && i >= m_logLines.size() - fit; --i) {
        const auto& line = m_logLines[i];
        QColor c(205, 209, 215);
        switch (static_cast<MessageLevelValue>(line.level)) {
            case MessageLevelValue::Launcher:
                c = palette().color(QPalette::Highlight);
                break;
            case MessageLevelValue::Warning:
                c = QColor(255, 179, 92);
                break;
            case MessageLevelValue::Error:
            case MessageLevelValue::Fatal:
                c = QColor(255, 105, 135);
                break;
            case MessageLevelValue::Debug:
            case MessageLevelValue::Trace:
                c = QColor(150, 155, 163);
                break;
            default:
                break;
        }
        p.setPen(c);
        p.drawText(QRect(text.left(), y, text.width(), lineH), Qt::AlignLeft | Qt::AlignVCenter,
                   mfm.elidedText(line.text, Qt::ElideRight, text.width()));
        y -= lineH;
    }
    p.restore();
}

QRect LaunchSplash::barRect() const
{
    int w = qMin(560, width() - 2 * kMargin);
    if (width() >= 1100)
        w = qMin(w, logRect().left() - kMargin - 40);
    return QRect(kMargin, height() - kMargin - 6, w, 6);
}

void LaunchSplash::buildScene()
{
    const QSize s = size();
    const qreal dpr = devicePixelRatioF();
    m_scene = QPixmap(s * dpr);
    m_scene.setDevicePixelRatio(dpr);
    QPainter p(&m_scene);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRectF full(QPointF(0, 0), QSizeF(s));
    const QColor bg(12, 13, 16);
    p.fillRect(full, bg);

    const InstanceMeta* meta = m_instance ? InstanceMetaCache::instance()->peek(m_instance->id()) : nullptr;
    const QPixmap cover = meta ? meta->coverPix() : QPixmap();
    if (!cover.isNull()) {
        // soften the (small) cover: it is shown much bigger than it was saved
        const QImage small = cover.toImage().scaled(cover.size() / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const QPixmap soft = QPixmap::fromImage(small);
        p.drawPixmap(full, soft, coverCrop(QSizeF(soft.size()), full.size()));
    } else {
        const int hue = int(qHash(m_title) % 360);
        QColor a = m_tint.isValid() ? m_tint.darker(150) : QColor::fromHsv(hue, 120, 110);
        QRadialGradient g(full.width() * 0.75, full.height() * 0.3, full.width() * 0.8);
        g.setColorAt(0.0, a);
        g.setColorAt(1.0, bg);
        p.fillRect(full, g);
        if (!m_icon.isNull()) {
            const qreal big = full.height() * 0.9;
            p.setOpacity(0.10);
            p.drawPixmap(QRectF(full.right() - big * 0.85, full.top() - big * 0.05, big, big), m_icon, QRectF(m_icon.rect()));
            p.setOpacity(1.0);
        }
    }

    // legibility: dark at the bottom and on the left, where the text is
    QLinearGradient bottom(full.topLeft(), full.bottomLeft());
    bottom.setColorAt(0.0, QColor(8, 9, 12, 60));
    bottom.setColorAt(0.45, QColor(8, 9, 12, 90));
    bottom.setColorAt(1.0, QColor(8, 9, 12, 245));
    p.fillRect(full, bottom);
    QLinearGradient left(full.topLeft(), full.topRight());
    left.setColorAt(0.0, QColor(8, 9, 12, 150));
    left.setColorAt(0.6, QColor(8, 9, 12, 0));
    p.fillRect(full, left);
}

void LaunchSplash::paintContent(QPainter& p, qreal t)
{
    if (t <= 0.0)
        return;
    const qreal slide = 26.0 * (1.0 - t);
    p.save();
    p.setOpacity(p.opacity() * t);
    p.translate(0, slide);

    const QRect bar = barRect();
    const QColor accent = palette().color(QPalette::Highlight);
    const QColor muted(200, 204, 210);

    // status
    QFont statusFont = font();
    statusFont.setPointSizeF(statusFont.pointSizeF() * 1.1);
    const QFontMetrics sfm(statusFont);
    const QRect statusRect(bar.left(), bar.top() - 14 - sfm.height(), width() - 2 * kMargin, sfm.height());
    p.setFont(statusFont);
    p.setPen(muted);
    p.drawText(statusRect, Qt::AlignLeft | Qt::AlignVCenter, sfm.elidedText(m_status, Qt::ElideRight, statusRect.width()));

    // icon + title + subtitle
    QFont titleFont = font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 2.6);
    titleFont.setWeight(QFont::Bold);
    const QFontMetrics tfm(titleFont);
    QFont subFont = font();
    subFont.setPointSizeF(subFont.pointSizeF() * 1.15);
    subFont.setWeight(QFont::DemiBold);
    const QFontMetrics subfm(subFont);

    const int blockBottom = statusRect.top() - 26;
    const QRect iconBox(kMargin, blockBottom - kIcon, kIcon, kIcon);
    QPainterPath box;
    box.addRoundedRect(QRectF(iconBox), 22, 22);
    p.fillPath(box, QColor(255, 255, 255, 26));
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.drawPath(box);
    if (!m_icon.isNull()) {
        const QRect ir = iconBox.adjusted(12, 12, -12, -12);
        p.drawPixmap(ir, m_icon);
    }

    const int textX = iconBox.right() + 24;
    const int textW = width() - textX - kMargin;
    const int textH = tfm.height() + (m_subtitle.isEmpty() ? 0 : subfm.height() + 6);
    int y = iconBox.center().y() - textH / 2;
    p.setFont(titleFont);
    p.setPen(Qt::white);
    p.drawText(QRect(textX, y, textW, tfm.height()), Qt::AlignLeft | Qt::AlignVCenter, tfm.elidedText(m_title, Qt::ElideRight, textW));
    y += tfm.height() + 6;
    if (!m_subtitle.isEmpty()) {
        p.setFont(subFont);
        if (m_tint.isValid()) {
            p.setPen(Qt::NoPen);
            p.setBrush(m_tint);
            p.drawEllipse(QRectF(textX, y + subfm.height() / 2.0 - 4, 8, 8));
        }
        p.setPen(muted);
        p.drawText(QRect(textX + 16, y, textW - 16, subfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                   subfm.elidedText(m_subtitle, Qt::ElideRight, textW - 16));
    }

    // progress bar
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 34));
    p.drawRoundedRect(QRectF(bar), 3, 3);
    p.setBrush(accent);
    if (m_total > 0) {
        const qreal f = qBound(0.0, qreal(m_current) / qreal(m_total), 1.0);
        p.drawRoundedRect(QRectF(bar.left(), bar.top(), qMax(6.0, bar.width() * f), bar.height()), 3, 3);
    } else {
        // a segment sweeping across the track
        const qreal seg = bar.width() * 0.28;
        const qreal x = bar.left() - seg + (bar.width() + seg) * QEasingCurve(QEasingCurve::InOutSine).valueForProgress(m_pulseT);
        p.setClipRect(bar);
        p.drawRoundedRect(QRectF(x, bar.top(), seg, bar.height()), 3, 3);
        p.setClipping(false);
    }

    paintLog(p);

    // hint
    QFont hintFont = font();
    hintFont.setPointSizeF(hintFont.pointSizeF() * 0.9);
    p.setFont(hintFont);
    p.setPen(QColor(255, 255, 255, 120));
    p.drawText(rect().adjusted(0, 22, -28, 0), Qt::AlignTop | Qt::AlignRight, tr("Esc to hide"));
    p.restore();
}

void LaunchSplash::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRectF full = rect();

    if (m_dismissing) {
        // the window comes back while the scene grows slightly and fades
        if (!m_fadeShot.isNull())
            p.drawPixmap(full, m_fadeShot, QRectF(m_fadeShot.rect()));
        p.setOpacity(m_fadeT);
        const qreal s = 1.0 + 0.05 * (1.0 - m_fadeT);
        QRectF r(0, 0, full.width() * s, full.height() * s);
        r.moveCenter(full.center());
        p.drawPixmap(r, m_scene, QRectF(m_scene.rect()));
        paintContent(p, 1.0);
        return;
    }

    if (m_zoomT < 1.0) {
        // behind: the launcher recedes and darkens
        if (!m_hostShot.isNull()) {
            const qreal s = 1.0 - 0.06 * m_zoomT;
            QRectF r(0, 0, full.width() * s, full.height() * s);
            r.moveCenter(full.center());
            p.fillRect(full, QColor(8, 9, 12));
            p.drawPixmap(r, m_hostShot, QRectF(m_hostShot.rect()));
            p.fillRect(full, QColor(8, 9, 12, int(200 * m_zoomT)));
        }
        // front: the cover grows out of the card / button
        const QRectF r = lerp(QRectF(m_origin), full, m_zoomT);
        const qreal radius = 16.0 * (1.0 - m_zoomT);
        QPainterPath clip;
        clip.addRoundedRect(r, radius, radius);
        p.save();
        p.setClipPath(clip);
        p.setOpacity(qMin(1.0, 0.35 + m_zoomT * 1.6));
        const qreal dpr = m_scene.devicePixelRatio();
        const QRectF src = coverCrop(QSizeF(m_scene.size()) / dpr, r.size());
        p.drawPixmap(r, m_scene, QRectF(src.topLeft() * dpr, src.size() * dpr));
        p.restore();
        return;
    }

    p.drawPixmap(full, m_scene, QRectF(m_scene.rect()));
    paintContent(p, m_contentT);
}

void LaunchSplash::mousePressEvent(QMouseEvent* event)
{
    if (m_log && m_contentT > 0.5 && logRect().contains(event->position().toPoint())) {
        if (auto* inst = qobject_cast<MinecraftInstance*>(m_instance.data()))
            APPLICATION->showInstanceWindow(inst, QStringLiteral("console"));
    }
    dismiss();
}

void LaunchSplash::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Space || event->key() == Qt::Key_Return) {
        dismiss();
        return;
    }
    QWidget::keyPressEvent(event);
}

bool LaunchSplash::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_host) {
        if (event->type() == QEvent::Resize) {
            setGeometry(m_host->rect());
            buildScene();
            update();
        } else if (event->type() == QEvent::WindowDeactivate && m_launched && !m_dismissing) {
            // the game window took the focus
            QTimer::singleShot(400, this, [this] {
                if (m_host && !m_host->isActiveWindow())
                    gameWindowShown();
            });
        } else if (event->type() == QEvent::Hide) {
            // e.g. "close the launcher after the game started": nothing to show any more
            deleteLater();
        }
    }
    return false;
}
