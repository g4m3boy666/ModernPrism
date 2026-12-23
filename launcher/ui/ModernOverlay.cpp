// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "ModernOverlay.h"

#include <QApplication>
#include <QDialog>
#include <QFrame>
#include <QImage>
#include <QPaintEvent>
#include <QTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QShortcut>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "Application.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"
#include "ui/ModernAnimations.h"

namespace {
constexpr const char* kOverlayProperty = "_modernOverlay";
constexpr const char* kWindowFlagsProperty = "_modernOriginalFlags";
constexpr int kSlide = 28;
constexpr int kInDuration = 240;
constexpr int kOutDuration = 170;
constexpr int kShadowPad = 28;

QWidget* findMainWindow()
{
    for (auto* w : QApplication::topLevelWidgets()) {
        // objectName comes from MainWindow.ui; only Prism's main window uses it
        if (w->objectName() == QLatin1String("MainWindow") && qobject_cast<QMainWindow*>(w)) {
            return w;
        }
    }
    return nullptr;
}
}  // namespace

bool ModernOverlay::enabled()
{
    auto* app = APPLICATION_DYN;
    if (!app || !app->settings())
        return true;
    auto setting = app->settings()->getSetting("UIOverlays");
    return !setting || setting->get().toBool();
}

ModernOverlay* ModernOverlay::overlayFor(const QWidget* content)
{
    if (!content)
        return nullptr;
    return qobject_cast<ModernOverlay*>(content->property(kOverlayProperty).value<QObject*>());
}

bool ModernOverlay::present(QWidget* content)
{
    if (!content || !enabled() || overlayFor(content))
        return false;
    QWidget* host = findMainWindow();
    if (!host || host == content || !host->isVisible() || host->isMinimized())
        return false;

    new ModernOverlay(host, content);
    return true;
}

ModernOverlay::ModernOverlay(QWidget* host, QWidget* content) : QWidget(host), m_host(host), m_content(content)
{
    setObjectName(QStringLiteral("modernOverlay"));
    // Fully painted by us from a cached picture of the main window: Qt never has to repaint
    // the main window under the panel (the main cause of stutter with translucent overlays).
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_NoSystemBackground);
    setGeometry(host->rect());
    host->installEventFilter(this);

    // BEGIN: panel
    m_panel = new QFrame(this);
    m_panel->setObjectName(QStringLiteral("overlayPanel"));
    m_panel->setAttribute(Qt::WA_StyledBackground, true);

    auto* layout = new QVBoxLayout(m_panel);
    layout->setContentsMargins(20, 14, 20, 16);
    layout->setSpacing(10);

    auto* header = new QHBoxLayout;
    header->setSpacing(10);
    m_title = new QLabel(content->windowTitle(), m_panel);
    m_title->setObjectName(QStringLiteral("overlayTitle"));
    QFont titleFont = m_title->font();
    titleFont.setWeight(QFont::Bold);
    if (titleFont.pointSizeF() > 0)
        titleFont.setPointSizeF(titleFont.pointSizeF() + 5);
    m_title->setFont(titleFont);
    m_title->setTextFormat(Qt::PlainText);
    header->addWidget(m_title, 1);

    auto* closeBox = new QVBoxLayout;
    closeBox->setSpacing(2);
    auto* closeButton = new QToolButton(m_panel);
    closeButton->setObjectName(QStringLiteral("overlayClose"));
    closeButton->setText(QStringLiteral("✕"));
    closeButton->setToolTip(tr("Close"));
    closeButton->setFixedSize(34, 34);
    closeButton->setCursor(Qt::PointingHandCursor);
    connect(closeButton, &QToolButton::clicked, this, &ModernOverlay::requestClose);
    auto* escLabel = new QLabel(tr("ESC"), m_panel);
    escLabel->setObjectName(QStringLiteral("overlayEsc"));
    escLabel->setAlignment(Qt::AlignHCenter);
    closeBox->addWidget(closeButton, 0, Qt::AlignHCenter);
    closeBox->addWidget(escLabel, 0, Qt::AlignHCenter);
    header->addLayout(closeBox);
    layout->addLayout(header);
    // END: panel

    // BEGIN: embed the content
    content->setProperty(kWindowFlagsProperty, int(content->windowFlags()));
    content->setProperty(kOverlayProperty, QVariant::fromValue<QObject*>(this));
    content->setParent(m_panel, Qt::Widget);
    layout->addWidget(content, 1);
    content->installEventFilter(this);
    connect(content, &QWidget::windowTitleChanged, m_title, &QLabel::setText);
    // END: embed

    // Dialogs already handle Escape themselves (reject). Other windows get it from us.
    if (!qobject_cast<QDialog*>(content)) {
        auto* esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        esc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(esc, &QShortcut::activated, this, &ModernOverlay::requestClose);
    }

    layoutPanel();
    m_panel->hide();
    captureBackdrop();  // before show(): the overlay itself must not be in the picture
    show();
    raise();
    content->show();
    animateIn();
    content->setFocus();
}

ModernOverlay::~ModernOverlay()
{
    // Destroyed while still hosting something (e.g. the main window went away):
    // let the content run its normal close logic, and never delete it ourselves.
    if (m_content && m_content->parent() == m_panel) {
        m_content->removeEventFilter(this);
        if (!m_closing) {
            m_closing = true;
            m_content->close();
        }
        detachContent();
    }
}

void ModernOverlay::activate()
{
    show();
    raise();
    if (m_content)
        m_content->setFocus();
}

void ModernOverlay::requestClose()
{
    if (m_content) {
        // same as clicking the close button of the window: runs closeEvent (saving, confirmation...)
        m_content->close();
    }
}

QRect ModernOverlay::panelTargetRect() const
{
    const QRect r = rect();
    const int mx = qBound(10, r.width() / 28, 44);
    const int my = qBound(10, r.height() / 24, 36);
    QRect target = r.adjusted(mx, my, -mx, -my);
    // keep very large screens readable
    if (target.width() > 1500) {
        target.setWidth(1500);
        target.moveLeft(r.center().x() - 750);
    }
    return target;
}

void ModernOverlay::layoutPanel()
{
    if (!m_panel)
        return;
    m_panel->setGeometry(panelTargetRect());
}

QPixmap ModernOverlay::panelPicture() const
{
    // Rendered once per animation; hidden widgets render fine, so this also works after close.
    QPixmap shot = m_panel->grab();
    if (m_content && !shot.isNull() && m_content->isHidden()) {
        const QPixmap contentShot = m_content->grab();
        if (!contentShot.isNull()) {
            QPainter p(&shot);
            p.drawPixmap(m_content->geometry().topLeft(), contentShot);
        }
    }
    return shot;
}

void ModernOverlay::captureBackdrop()
{
    // One render of the main window, blurred and kept: while the panel is open the
    // (expensive) main window is never repainted under it again.
    const QPixmap host = m_host->grab();
    if (host.isNull()) {
        m_backdrop = QPixmap();
        return;
    }
    const qreal dpr = host.devicePixelRatio();
    QImage img = host.toImage();
    const QSize small = (img.size() / 10).expandedTo(QSize(1, 1));
    img = img.scaled(small, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
              .scaled(host.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPixmap blurred = QPixmap::fromImage(img);
    blurred.setDevicePixelRatio(dpr);
    m_sharpBackdrop = host;
    m_backdrop = blurred;
}

const QPixmap& ModernOverlay::shadowFor(const QSize& size)
{
    if (m_shadow.isNull() || m_shadowSize != size) {
        const qreal dpr = devicePixelRatioF();
        const QSize full = size + QSize(2 * kShadowPad, 2 * kShadowPad);
        m_shadow = QPixmap(full * dpr);
        m_shadow.setDevicePixelRatio(dpr);
        m_shadow.fill(Qt::transparent);
        QPainter p(&m_shadow);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        const QRectF base(kShadowPad, kShadowPad, size.width(), size.height());
        for (int i = 12; i >= 1; --i) {
            p.setBrush(QColor(0, 0, 0, 5 * (13 - i) / 2));
            const qreal s = i * 1.7;
            p.drawRoundedRect(base.adjusted(-s, -s + 6, s, s + 6), 18 + s, 18 + s);
        }
        m_shadowSize = size;
    }
    return m_shadow;
}

void ModernOverlay::runAnimation(qreal from, qreal to, int duration, QEasingCurve curve, std::function<void()> done)
{
    if (m_anim) {
        m_anim->stop();
        m_anim->deleteLater();
    }
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(duration);
    m_anim->setStartValue(from);
    m_anim->setEndValue(to);
    m_anim->setEasingCurve(curve);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_progress = v.toReal();
        update();
    });
    connect(m_anim, &QVariantAnimation::finished, this, [this, done] {
        m_anim->deleteLater();
        m_anim = nullptr;
        if (done)
            done();
    });
    m_anim->start();
}

void ModernOverlay::animateIn()
{
    if (!ModernAnimations::enabled()) {
        m_progress = 1.0;
        m_panel->show();
        update();
        return;
    }
    // Let pending layouts / show events of the content settle, then picture it once.
    QTimer::singleShot(0, this, [this] {
        if (m_closing)
            return;
        layoutPanel();
        m_shot = panelPicture();
        m_panel->hide();
        runAnimation(0.0, 1.0, kInDuration, QEasingCurve::OutCubic, [this] {
            m_shot = QPixmap();
            m_panel->show();
            if (m_content)
                m_content->setFocus();
            update();
        });
    });
}

void ModernOverlay::animateOut()
{
    if (!ModernAnimations::enabled() || !isVisible()) {
        hide();
        deleteLater();  // the destructor detaches the content
        return;
    }
    // The content is already hidden: animate a picture of the panel as it last looked.
    if (m_shot.isNull())
        m_shot = panelPicture();
    m_panel->hide();
    runAnimation(m_progress, 0.0, kOutDuration, QEasingCurve::InCubic, [this] {
        hide();
        deleteLater();  // the destructor detaches the content
    });
}

void ModernOverlay::detachContent()
{
    if (!m_content || m_content->parent() != m_panel)
        return;
    QWidget* content = m_content;
    content->removeEventFilter(this);
    content->setProperty(kOverlayProperty, QVariant());
    const auto flags = Qt::WindowFlags(content->property(kWindowFlagsProperty).toInt());
    m_panel->layout()->removeWidget(content);
    // Back to a (hidden) top-level window, so it is never destroyed together with the overlay
    content->setParent(nullptr, flags ? flags : Qt::Window);
}

bool ModernOverlay::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_host && event->type() == QEvent::Resize) {
        // the frozen backdrop is simply stretched; it is blurred and dimmed, so that's invisible
        setGeometry(m_host->rect());
    } else if (watched == m_content && event->type() == QEvent::Hide && !m_closing) {
        // Only react when the content itself was hidden (closed / accepted / rejected),
        // not when the whole main window gets hidden or minimized.
        if (m_content->isHidden()) {
            m_closing = true;
            animateOut();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ModernOverlay::resizeEvent(QResizeEvent* event)
{
    layoutPanel();
    QWidget::resizeEvent(event);
}

void ModernOverlay::mousePressEvent(QMouseEvent* event)
{
    // Swallow clicks on the backdrop so the main window underneath stays untouched.
    event->accept();
}

void ModernOverlay::paintEvent(QPaintEvent* event)
{
    QPainter p(this);
    p.setClipRegion(event->region());
    const qreal t = m_progress;

    // backdrop: the frozen main window, cross-faded from sharp to blurred, then dimmed
    if (!m_sharpBackdrop.isNull()) {
        p.drawPixmap(rect(), m_sharpBackdrop);
        if (!m_backdrop.isNull()) {
            p.setOpacity(t);
            p.drawPixmap(rect(), m_backdrop);
            p.setOpacity(1.0);
        }
    } else {
        p.fillRect(rect(), palette().color(QPalette::Window));
    }
    p.fillRect(rect(), QColor(4, 5, 8, int(150 * t)));

    // panel (a picture while animating, the real widgets otherwise) + cached shadow
    QRect panelRect = panelTargetRect();
    const bool animating = !m_shot.isNull();
    if (animating) {
        const int slide = m_closing ? qRound(kSlide * 0.6 * (1.0 - t)) : qRound(kSlide * (1.0 - t));
        panelRect.translate(0, slide);
    }
    p.setOpacity(t);
    p.drawPixmap(panelRect.topLeft() - QPoint(kShadowPad, kShadowPad), shadowFor(panelRect.size()));
    if (animating) {
        p.drawPixmap(panelRect.topLeft(), m_shot);
    }
}
