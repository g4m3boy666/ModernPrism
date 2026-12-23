// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "InstancePageView.h"

#include <QAction>
#include <QDateTime>
#include <QEvent>
#include <QLinearGradient>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "MMCTime.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "settings/SettingsObject.h"
#include "ui/InstanceWindow.h"
#include "ui/instanceview/InstanceMetaCache.h"

namespace {
constexpr int kHeroHeight = 288;
constexpr int kHeroCompact = 196;  ///< on short windows
constexpr int kPad = 32;
constexpr int kButton = 52;

QRectF coverCrop(const QSizeF& src, const QSizeF& dst)
{
    if (dst.isEmpty() || src.isEmpty())
        return QRectF(QPointF(0, 0), src);
    const QSizeF crop = dst.scaled(src, Qt::KeepAspectRatio);
    // keep a bit more of the top of a screenshot: that is usually where the interesting part is
    return QRectF((src.width() - crop.width()) / 2, (src.height() - crop.height()) * 0.4, crop.width(), crop.height());
}
}  // namespace

/// The banner: cover, icon, name, pills and stats are painted; the buttons are child widgets.
class InstanceHero : public QWidget {
   public:
    explicit InstanceHero(QWidget* parent) : QWidget(parent)
    {
        setObjectName(QStringLiteral("instanceHero"));
        setFixedHeight(kHeroHeight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setAttribute(Qt::WA_OpaquePaintEvent);
    }

    void setInstance(MinecraftInstance* inst)
    {
        m_inst = inst;
        m_background = QPixmap();
        update();
    }
    void invalidate()
    {
        m_background = QPixmap();
        update();
    }

    /// Area right of the icon where the text goes, minus what the buttons take.
    void setButtonsLeft(int x) { m_buttonsLeft = x; }
    QRect iconBox() const
    {
        const int size = height() < kHeroHeight ? 92 : 112;
        return QRect(kPad, height() - kPad + 6 - size, size, size);
    }

   protected:
    void resizeEvent(QResizeEvent*) override { m_background = QPixmap(); }

    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        if (m_background.size() != size() * devicePixelRatioF())
            buildBackground();
        p.drawPixmap(0, 0, m_background);
        if (!m_inst)
            return;

        const InstanceMeta& meta = InstanceMetaCache::instance()->get(m_inst);

        // icon in a frosted rounded box
        const QRect box = iconBox();
        QPainterPath path;
        path.addRoundedRect(QRectF(box), 26, 26);
        p.fillPath(path, QColor(255, 255, 255, 28));
        p.setPen(QPen(QColor(255, 255, 255, 46), 1));
        p.drawPath(path);
        const QPixmap icon = APPLICATION->icons()->getIcon(m_inst->iconKey()).pixmap(QSize(80, 80), devicePixelRatioF());
        const int is = box.width() * 5 / 7;
        p.drawPixmap(QRect(box.center().x() - is / 2, box.center().y() - is / 2, is, is), icon);

        // text block
        const int x = box.right() + 26;
        const int maxW = qMax(80, m_buttonsLeft - x - 24);
        QFont titleFont = font();
        titleFont.setPointSizeF(titleFont.pointSizeF() * 2.3);
        titleFont.setWeight(QFont::Bold);
        const QFontMetrics tfm(titleFont);
        QFont pillFont = font();
        pillFont.setPointSizeF(pillFont.pointSizeF() * 0.92);
        pillFont.setWeight(QFont::DemiBold);
        const QFontMetrics pfm(pillFont);
        const int pillH = pfm.height() + 10;
        const QFontMetrics sfm(font());

        const int blockH = tfm.height() + 10 + pillH + 10 + sfm.height();
        int y = box.center().y() - blockH / 2;

        p.setFont(titleFont);
        p.setPen(Qt::white);
        p.drawText(QRect(x, y, maxW, tfm.height()), Qt::AlignLeft | Qt::AlignVCenter, tfm.elidedText(m_inst->name(), Qt::ElideRight, maxW));
        y += tfm.height() + 10;

        // pills: loader, Minecraft version, group
        struct Pill {
            QString text;
            QColor dot;
        };
        QList<Pill> pills;
        if (meta.loaded) {
            QString loader = meta.loaderName();
            if (!meta.loaderVersion.isEmpty())
                loader += QLatin1Char(' ') + meta.loaderVersion;
            pills << Pill{ loader, meta.loaderColor() };
            if (!meta.mcVersion.isEmpty())
                pills << Pill{ QStringLiteral("Minecraft %1").arg(meta.mcVersion), QColor() };
        }
        const QString group = APPLICATION->instances()->getInstanceGroup(m_inst->id());
        if (!group.isEmpty())
            pills << Pill{ group, QColor() };
        int px = x;
        p.setFont(pillFont);
        for (const auto& pill : pills) {
            const int dotW = pill.dot.isValid() ? 14 : 0;
            const int w = pfm.horizontalAdvance(pill.text) + 22 + dotW;
            if (px + w > x + maxW)
                break;
            const QRectF r(px, y, w, pillH);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 30));
            p.drawRoundedRect(r, pillH / 2.0, pillH / 2.0);
            if (dotW) {
                p.setBrush(pill.dot);
                p.drawEllipse(QRectF(px + 11, y + pillH / 2.0 - 4, 8, 8));
            }
            p.setPen(QColor(236, 238, 241));
            p.drawText(r.adjusted(11 + dotW, 0, -11, 0), Qt::AlignLeft | Qt::AlignVCenter, pill.text);
            px += w + 8;
        }
        y += pillH + 10;

        // stats
        const bool noDays = APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool();
        QStringList stats;
        if (meta.modCount >= 0)
            stats << QObject::tr("%n mod(s)", "", meta.modCount);
        if (m_inst->totalTimePlayed() > 0)
            stats << QObject::tr("%1 played").arg(Time::prettifyDuration(m_inst->totalTimePlayed(), noDays));
        if (m_inst->lastLaunch() > 0) {
            const auto last = QDateTime::fromMSecsSinceEpoch(m_inst->lastLaunch());
            stats << QObject::tr("Last played %1").arg(QLocale().toString(last.date(), QLocale::ShortFormat));
        } else {
            stats << QObject::tr("Never played");
        }
        if (m_inst->isRunning())
            stats.prepend(QObject::tr("Running"));
        p.setFont(font());
        p.setPen(QColor(200, 204, 210));
        p.drawText(QRect(x, y, maxW, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                   sfm.elidedText(stats.join(QStringLiteral("   ·   ")), Qt::ElideRight, maxW));
    }

   private:
    void buildBackground()
    {
        const qreal dpr = devicePixelRatioF();
        m_background = QPixmap(size() * dpr);
        m_background.setDevicePixelRatio(dpr);
        QPainter p(&m_background);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF full(QPointF(0, 0), QSizeF(size()));
        const QColor base = palette().color(QPalette::Window);
        p.fillRect(full, base);

        const InstanceMeta* meta = m_inst ? InstanceMetaCache::instance()->peek(m_inst->id()) : nullptr;
        const QPixmap cover = meta ? meta->coverPix() : QPixmap();
        if (!cover.isNull()) {
            // soft-focus version of the screenshot, so the (small) cover does not look pixelated this big
            const QImage soft = cover.toImage().scaled(cover.size() / 3, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            const QPixmap softPix = QPixmap::fromImage(soft);
            p.drawPixmap(full, softPix, coverCrop(QSizeF(softPix.size()), full.size()));
        } else if (m_inst) {
            const int hue = int(qHash(m_inst->name()) % 360);
            const QColor tint = meta && meta->loaded ? meta->loaderColor().darker(170) : QColor::fromHsv(hue, 110, 90);
            QLinearGradient g(full.topLeft(), full.bottomRight());
            g.setColorAt(0.0, tint);
            g.setColorAt(1.0, base);
            p.fillRect(full, g);
            const QPixmap icon = APPLICATION->icons()->getIcon(m_inst->iconKey()).pixmap(QSize(256, 256), dpr);
            const qreal big = full.height() * 1.35;
            p.setOpacity(0.10);
            p.drawPixmap(QRectF(full.right() - big * 0.9, full.top() - big * 0.12, big, big), icon, QRectF(icon.rect()));
            p.setOpacity(1.0);
        }
        // legibility on the left, and a fade into the page at the bottom
        QLinearGradient left(full.topLeft(), full.topRight());
        left.setColorAt(0.0, QColor(10, 11, 14, 190));
        left.setColorAt(0.65, QColor(10, 11, 14, 60));
        left.setColorAt(1.0, QColor(10, 11, 14, 30));
        p.fillRect(full, left);
        QLinearGradient bottom(full.topLeft(), full.bottomLeft());
        QColor clear = base;
        clear.setAlpha(0);
        bottom.setColorAt(0.0, QColor(10, 11, 14, 70));
        bottom.setColorAt(0.5, clear);
        bottom.setColorAt(1.0, base);
        p.fillRect(full, bottom);
    }

    QPointer<MinecraftInstance> m_inst;
    QPixmap m_background;
    int m_buttonsLeft = 100000;
};

namespace {
/// Lays the hero's buttons out over the banner.
class HeroLayouter : public QObject {
   public:
    HeroLayouter(InstanceHero* hero, QToolButton* back, QList<QToolButton*> right)
        : QObject(hero), m_hero(hero), m_back(back), m_right(std::move(right))
    {
        hero->installEventFilter(this);
    }
    bool eventFilter(QObject*, QEvent* e) override
    {
        if (e->type() == QEvent::Resize || e->type() == QEvent::Show || e->type() == QEvent::LayoutRequest)
            relayout();
        return false;
    }
    void relayout()
    {
        const QSize bs = m_back->sizeHint();
        m_back->setGeometry(kPad - 10, 18, bs.width(), bs.height());
        const QRect box = m_hero->iconBox();
        int x = m_hero->width() - kPad;
        for (int i = m_right.size() - 1; i >= 0; --i) {
            auto* b = m_right[i];
            if (!b->isVisible() && !b->isVisibleTo(m_hero))
                continue;
            const int w = std::max({ b->sizeHint().width(), b->minimumWidth(), kButton });
            x -= w;
            b->setGeometry(x, box.center().y() - kButton / 2, w, kButton);
            x -= 10;
        }
        m_hero->setButtonsLeft(x);
        m_hero->update();
    }

   private:
    InstanceHero* m_hero;
    QToolButton* m_back;
    QList<QToolButton*> m_right;
};
}  // namespace

InstancePageView::InstancePageView(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("instancePage"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_hero = new InstanceHero(this);
    layout->addWidget(m_hero);

    m_back = new QToolButton(m_hero);
    m_back->setObjectName(QStringLiteral("heroBack"));
    m_back->setIcon(QIcon(QStringLiteral(":/modern/arrow-left.svg")));
    m_back->setIconSize(QSize(18, 18));
    m_back->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_back->setCursor(Qt::PointingHandCursor);
    connect(m_back, &QToolButton::clicked, this, &InstancePageView::backRequested);

    m_settings = new QToolButton(m_hero);
    m_settings->setObjectName(QStringLiteral("heroAction"));
    m_settings->setIcon(QIcon(QStringLiteral(":/modern/settings.svg")));
    m_settings->setIconSize(QSize(22, 22));
    m_settings->setCursor(Qt::PointingHandCursor);
    connect(m_settings, &QToolButton::clicked, this, [this] {
        if (m_window)
            m_window->selectPage(QStringLiteral("settings"));
    });

    m_folder = new QToolButton(m_hero);
    m_folder->setObjectName(QStringLiteral("heroAction"));
    m_folder->setIcon(QIcon(QStringLiteral(":/modern/folder.svg")));
    m_folder->setIconSize(QSize(22, 22));
    m_folder->setCursor(Qt::PointingHandCursor);
    connect(m_folder, &QToolButton::clicked, this, [this] {
        if (m_folderAction)
            m_folderAction->trigger();
    });

    m_more = new QToolButton(m_hero);
    m_more->setObjectName(QStringLiteral("heroAction"));
    m_more->setIcon(QIcon(QStringLiteral(":/modern/more.svg")));
    m_more->setIconSize(QSize(22, 22));
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setCursor(Qt::PointingHandCursor);
    m_moreMenu = new QMenu(m_more);
    m_more->setMenu(m_moreMenu);
    connect(m_moreMenu, &QMenu::aboutToShow, this, [this] {
        m_moreMenu->clear();
        if (m_moreBuilder)
            m_moreBuilder(m_moreMenu);
    });

    m_play = new QToolButton(m_hero);
    m_play->setObjectName(QStringLiteral("heroPlay"));
    m_play->setIconSize(QSize(22, 22));
    m_play->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_play->setPopupMode(QToolButton::MenuButtonPopup);
    m_play->setMinimumWidth(176);
    m_play->setCursor(Qt::PointingHandCursor);
    m_launchMenu = new QMenu(m_play);
    m_play->setMenu(m_launchMenu);
    connect(m_launchMenu, &QMenu::aboutToShow, this, [this] {
        m_launchMenu->clear();
        if (auto* inst = instance())
            inst->populateLaunchMenu(m_launchMenu);
    });
    connect(m_play, &QToolButton::clicked, this, [this] {
        auto* inst = instance();
        if (!inst)
            return;
        if (inst->isRunning())
            APPLICATION->kill(inst);
        else
            emit playRequested();
    });

    new HeroLayouter(m_hero, m_back, { m_settings, m_folder, m_more, m_play });

    // the instance pages; they scroll as a whole when the window is smaller than what a page needs
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("instancePageScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_body = new QWidget(scroll);
    m_body->setObjectName(QStringLiteral("instancePageBody"));
    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(kPad - 8, 0, kPad - 8, 14);
    scroll->setWidget(m_body);
    layout->addWidget(scroll, 1);

    auto* esc = new QShortcut(QKeySequence(Qt::Key_Escape), this, this, [this] { emit backRequested(); });
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    auto* kill = new QShortcut(QKeySequence(tr("Ctrl+K")), this, this, [this] {
        if (auto* inst = instance(); inst && inst->isRunning())
            APPLICATION->kill(inst);
    });
    kill->setContext(Qt::WidgetWithChildrenShortcut);

    connect(InstanceMetaCache::instance(), &InstanceMetaCache::metaUpdated, this, [this](const QString& id) {
        if (auto* inst = instance(); inst && inst->id() == id)
            m_hero->invalidate();
    });

    retranslate();
}

MinecraftInstance* InstancePageView::instance() const
{
    return m_window ? m_window->instance() : nullptr;
}

void InstancePageView::setInstanceWindow(InstanceWindow* window)
{
    for (const auto& c : m_instanceConnections)
        disconnect(c);
    m_instanceConnections.clear();
    if (m_window && m_window != window) {
        m_bodyLayout->removeWidget(m_window);
    }
    m_window = window;
    m_hero->setInstance(window ? window->instance() : nullptr);
    if (window) {
        window->setParent(m_body, Qt::Widget);
        window->setEmbedded();
        m_bodyLayout->addWidget(window);
        window->show();
        auto* inst = window->instance();
        m_instanceConnections << connect(inst, &BaseInstance::runningStatusChanged, this, &InstancePageView::updatePlayButton);
        m_instanceConnections << connect(inst, &BaseInstance::propertiesChanged, m_hero, [this] { m_hero->update(); });
        m_instanceConnections << connect(inst, &BaseInstance::statusChanged, this, &InstancePageView::updatePlayButton);
    }
    updatePlayButton();
}

void InstancePageView::setFolderAction(QAction* action)
{
    m_folderAction = action;
    if (action && action->menu()) {
        m_folder->setMenu(action->menu());
        m_folder->setPopupMode(QToolButton::MenuButtonPopup);
    }
}

QRect InstancePageView::heroRect() const
{
    return m_hero->geometry();
}

void InstancePageView::updatePlayButton()
{
    auto* inst = instance();
    const bool running = inst && inst->isRunning();
    m_play->setText(running ? tr("STOP") : tr("PLAY"));
    m_play->setIcon(QIcon(running ? QStringLiteral(":/modern/stop.svg") : QStringLiteral(":/modern/play.svg")));
    m_play->setEnabled(inst && (running || inst->canLaunch()));
    m_play->setToolTip(running ? tr("Kill the running instance") : tr("Launch the instance"));
    if (m_play->property("running").toBool() != running) {
        m_play->setProperty("running", running);
        m_play->style()->unpolish(m_play);
        m_play->style()->polish(m_play);
    }
    m_hero->update();
    QCoreApplication::postEvent(m_hero, new QEvent(QEvent::LayoutRequest));
}

void InstancePageView::retranslate()
{
    m_back->setText(tr("Library"));
    m_back->setToolTip(tr("Back to the library (Esc)"));
    m_settings->setToolTip(tr("Instance settings"));
    m_folder->setToolTip(tr("Open the instance folder"));
    m_more->setToolTip(tr("More actions"));
    updatePlayButton();
}

void InstancePageView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_hero->setFixedHeight(height() < 760 ? kHeroCompact : kHeroHeight);
}

void InstancePageView::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslate();
    QWidget::changeEvent(event);
}

void InstancePageView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::BackButton) {
        emit backRequested();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}
