// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include <QApplication>
#include <QDebug>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "InstanceMetaCache.h"
#include "InstanceView.h"


ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

/*
 * Prism Modern: instances are painted as rounded "cards" (Modrinth / CurseForge style).
 * Every colour is derived from the current palette, so the cards also look right with
 * the other built-in and custom themes.
 */
namespace Card {
constexpr int width = 176;       // must match InstanceView::m_itemWidth
constexpr int maxLift = 3;       // px the card rises when hovered
constexpr int bannerHeight = 96;
constexpr int iconSize = 42;
constexpr int iconPad = 4;       // ring around the icon, in card colour
constexpr int side = 12;         // horizontal padding
constexpr int pillHeight = 20;
constexpr int bottomPad = 12;
constexpr int playRadius = 19;
constexpr qreal radius = 14.0;
constexpr int shadowPad = 8;

QColor mix(const QColor& a, const QColor& b, qreal t)
{
    t = qBound<qreal>(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t, a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QFont nameFont(const QFont& base)
{
    QFont f = base;
    f.setWeight(QFont::DemiBold);
    return f;
}

QFont smallFont(const QFont& base)
{
    QFont f = base;
    f.setWeight(QFont::DemiBold);
    if (f.pointSizeF() > 0)
        f.setPointSizeF(qMax<qreal>(7.0, f.pointSizeF() - 1.5));
    return f;
}

/// Card geometry, all relative to the (possibly lifted) card rectangle.
struct Layout {
    QRectF card, banner, iconBox, name, pill, play;

    Layout(const QRectF& itemRect, qreal lift, const QFont& font)
    {
        card = itemRect.adjusted(1.5, 1.5 + maxLift, -1.5, -1.5).translated(0, -lift);
        banner = QRectF(card.left(), card.top(), card.width(), bannerHeight);
        iconBox = QRectF(card.left() + side, banner.bottom() - iconSize / 2.0 - 4, iconSize, iconSize);
        const QFontMetricsF fm(nameFont(font));
        const qreal nameTop = banner.bottom() + iconSize / 2.0 + 4;
        name = QRectF(card.left() + side, nameTop, card.width() - 2 * side, fm.lineSpacing() * 2);
        pill = QRectF(card.left() + side, name.bottom() + 6, card.width() - 2 * side, pillHeight);
        play = QRectF(card.right() - 10 - 2 * playRadius, banner.bottom() - 10 - 2 * playRadius, 2 * playRadius, 2 * playRadius);
    }

    static int heightFor(const QFont& font)
    {
        const QFontMetricsF fm(nameFont(font));
        return qCeil(maxLift + 3 + bannerHeight + iconSize / 2.0 + 4 + fm.lineSpacing() * 2 + 6 + pillHeight + bottomPad);
    }
};

/// Soft drop shadow for a card of `size`, cached (all cards share the same size).
QPixmap shadow(const QSize& size, qreal dpr)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QStringLiteral("%1x%2@%3").arg(size.width()).arg(size.height()).arg(dpr);
    auto it = cache.find(key);
    if (it != cache.end())
        return *it;
    if (cache.size() > 64)
        cache.clear();

    QPixmap pix((size + QSize(2 * shadowPad, 2 * shadowPad)) * dpr);
    pix.setDevicePixelRatio(dpr);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    const QRectF base(shadowPad, shadowPad, size.width(), size.height());
    const int layers = 6;
    for (int i = layers; i >= 1; --i) {
        p.setBrush(QColor(0, 0, 0, 26 * (layers - i + 1) / layers));
        const qreal spread = i * 1.1;
        p.drawRoundedRect(base.adjusted(-spread, -spread, spread, spread), radius + spread, radius + spread);
    }
    p.end();
    return *cache.insert(key, pix);
}

/// Up to two lines of text, the second one elided.
void drawTwoLines(QPainter* painter, const QRectF& rect, const QString& text, const QFont& font)
{
    const QFontMetricsF fm(font);
    QTextLayout layout(text, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    layout.beginLayout();
    QStringList lines;
    int consumed = 0;
    while (lines.size() < 2) {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(rect.width());
        if (lines.size() == 1) {
            lines << fm.elidedText(text.mid(line.textStart()), Qt::ElideRight, rect.width());
        } else {
            lines << text.mid(line.textStart(), line.textLength()).trimmed();
        }
        consumed = line.textStart() + line.textLength();
    }
    layout.endLayout();
    Q_UNUSED(consumed);
    painter->setFont(font);
    for (int i = 0; i < lines.size(); ++i) {
        painter->drawText(QRectF(rect.left(), rect.top() + i * fm.lineSpacing(), rect.width(), fm.lineSpacing()),
                          Qt::AlignLeft | Qt::AlignVCenter, lines[i]);
    }
}
}  // namespace Card

QRect ListViewDelegate::playButtonRect(const QRect& itemRect, const QFont& font)
{
    // hit-testing happens on hovered cards, so use the fully lifted geometry
    return Card::Layout(itemRect, Card::maxLift, font).play.toAlignedRect();
}

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text = index.data().toString();

    const auto* view = qobject_cast<const InstanceView*>(opt.widget);
    qreal hover = view ? view->hoverProgress(index) : ((opt.state & QStyle::State_MouseOver) ? 1.0 : 0.0);
    hover = 1.0 - (1.0 - hover) * (1.0 - hover);  // ease-out
    const bool selected = opt.state & QStyle::State_Selected;
    const bool enabled = opt.state & QStyle::State_Enabled;

    auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());
    const InstanceMeta& meta = InstanceMetaCache::instance()->get(instance);

    const QPalette& pal = opt.palette;
    const QColor window = pal.color(QPalette::Window);
    const QColor text = pal.color(QPalette::Text);
    const QColor accent = pal.color(QPalette::Highlight);
    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;

    const Card::Layout L(opt.rect, Card::maxLift * hover, opt.font);
    QPainterPath cardPath;
    cardPath.addRoundedRect(L.card, Card::radius, Card::radius);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    // BEGIN: shadow (cached, only blitted)
    painter->save();
    painter->setOpacity(0.5 + 0.5 * hover);
    painter->drawPixmap(L.card.topLeft() + QPointF(-Card::shadowPad, -Card::shadowPad + 2 + 3 * hover),
                        Card::shadow(L.card.size().toSize(), dpr));
    painter->restore();
    // END: shadow

    // BEGIN: card body
    QColor body = Card::mix(window, text, 0.045 + 0.04 * hover);
    if (selected)
        body = Card::mix(body, accent, 0.10);
    painter->setPen(Qt::NoPen);
    painter->setBrush(body);
    painter->drawPath(cardPath);
    // END: card body

    // BEGIN: banner (latest screenshot, or a tinted gradient)
    {
        painter->save();
        painter->setClipPath(cardPath);
        painter->setClipRect(L.banner, Qt::IntersectClip);
        const QPixmap& cover = meta.coverPix();
        if (!cover.isNull()) {
            // centre-crop to the banner, with a gentle zoom on hover
            const qreal zoom = 1.0 + 0.06 * hover;
            QSizeF target = QSizeF(cover.size() / cover.devicePixelRatio()).scaled(L.banner.size() * zoom, Qt::KeepAspectRatioByExpanding);
            QRectF dst(QPointF(0, 0), target);
            dst.moveCenter(L.banner.center());
            painter->drawPixmap(dst, cover, QRectF(cover.rect()));
        } else {
            // per-instance hue so every card is recognisable, tinted towards the loader colour
            const int hue = int(qHash(opt.text) % 360);
            QColor a = QColor::fromHsv(hue, 120, 120);
            a = Card::mix(a, meta.loaderColor(), 0.35);
            QLinearGradient g(L.banner.topLeft(), L.banner.bottomRight());
            g.setColorAt(0.0, a);
            g.setColorAt(1.0, Card::mix(a, window, 0.65));
            painter->fillRect(L.banner, g);
            // big faded icon as texture
            painter->setOpacity(0.18 + 0.06 * hover);
            const qreal big = L.banner.height() * 1.25;
            QRectF bigRect(L.banner.right() - big * 0.8, L.banner.top() - big * 0.12, big, big);
            painter->drawPixmap(bigRect, opt.icon.pixmap(QSize(qRound(big), qRound(big)), dpr), QRectF());
            painter->setOpacity(1.0);
        }
        // fade the banner into the card body
        QLinearGradient fade(L.banner.topLeft(), L.banner.bottomLeft());
        QColor clear = body;
        clear.setAlpha(0);
        fade.setColorAt(0.45, clear);
        fade.setColorAt(1.0, body);
        painter->fillRect(L.banner, fade);
        painter->restore();
    }
    // END: banner

    // BEGIN: border
    {
        QColor border = Card::mix(window, text, 0.10 + 0.10 * hover);
        qreal width = 1.0;
        if (selected) {
            border = accent;
            width = 2.0;
        }
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(border, width));
        painter->drawPath(cardPath);
    }
    // END: border

    // BEGIN: icon on a ring that cuts into the banner
    {
        const QRectF ring = L.iconBox.adjusted(-Card::iconPad, -Card::iconPad, Card::iconPad, Card::iconPad);
        painter->setPen(Qt::NoPen);
        painter->setBrush(body);
        painter->drawRoundedRect(ring, 12, 12);
        QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
        const QPixmap pm = opt.icon.pixmap(L.iconBox.size().toSize(), dpr, mode);
        painter->drawPixmap(L.iconBox, pm, QRectF(pm.rect()));
    }
    // END: icon

    // BEGIN: name
    {
        QPalette::ColorGroup cg = enabled ? QPalette::Normal : QPalette::Disabled;
        painter->setPen(pal.color(cg, QPalette::Text));
        Card::drawTwoLines(painter, L.name, opt.text, Card::nameFont(opt.font));
    }
    // END: name

    // BEGIN: loader pill + version
    if (meta.loaded) {
        const QFont small = Card::smallFont(opt.font);
        const QFontMetricsF sfm(small);
        painter->setFont(small);
        const QString loader = meta.loaderName();
        const qreal pillW = sfm.horizontalAdvance(loader) + 22;
        QRectF pill(L.pill.left(), L.pill.top(), pillW, L.pill.height());
        QColor lc = meta.loaderColor();
        QColor pillBg = lc;
        pillBg.setAlphaF(0.16);
        painter->setPen(Qt::NoPen);
        painter->setBrush(pillBg);
        painter->drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
        painter->setBrush(lc);
        painter->drawEllipse(QPointF(pill.left() + 9, pill.center().y()), 3, 3);
        painter->setPen(lc.lighter(115));
        painter->drawText(pill.adjusted(15, 0, -6, 0), Qt::AlignVCenter | Qt::AlignLeft, loader);
        if (!meta.mcVersion.isEmpty()) {
            QColor muted = text;
            muted.setAlphaF(0.6);
            painter->setPen(muted);
            painter->drawText(QRectF(pill.right() + 8, pill.top(), L.pill.right() - pill.right() - 8, pill.height()),
                              Qt::AlignVCenter | Qt::AlignLeft, sfm.elidedText(meta.mcVersion, Qt::ElideRight, L.pill.right() - pill.right() - 8));
        }
    }
    // END: pill

    // BEGIN: status (running / crashed)
    if (instance && (instance->isRunning() || instance->hasCrashed() || instance->hasVersionBroken())) {
        const bool running = instance->isRunning();
        const QColor c = running ? QColor(0x1b, 0xd9, 0x6a) : QColor(0xff, 0x49, 0x6e);
        const QFont small = Card::smallFont(opt.font);
        const QString label = running ? tr("Playing") : tr("Crashed");
        const QFontMetricsF sfm(small);
        QRectF tag(L.card.left() + 10, L.card.top() + 10, sfm.horizontalAdvance(label) + 24, 20);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(10, 12, 16, 200));
        painter->drawRoundedRect(tag, 10, 10);
        painter->setBrush(c);
        painter->drawEllipse(QPointF(tag.left() + 10, tag.center().y()), 3.5, 3.5);
        painter->setFont(small);
        painter->setPen(QColor(0xe6, 0xe8, 0xeb));
        painter->drawText(tag.adjusted(17, 0, -6, 0), Qt::AlignVCenter | Qt::AlignLeft, label);
    }
    // END: status

    // BEGIN: play button (fades & pops in on hover)
    if (hover > 0.01 && instance && !instance->isRunning() && enabled) {
        const qreal scale = 0.75 + 0.25 * hover;
        QRectF play(0, 0, L.play.width() * scale, L.play.height() * scale);
        play.moveCenter(L.play.center());
        const bool overPlay = view && view->isHoveringPlay(index);
        painter->setOpacity(hover);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, 90));
        painter->drawEllipse(play.translated(0, 2));
        painter->setBrush(overPlay ? accent.lighter(115) : accent);
        painter->drawEllipse(play);
        // triangle
        const qreal t = play.width() * 0.22;
        const QPointF c = play.center() + QPointF(t * 0.18, 0);
        QPolygonF tri;
        tri << c + QPointF(-t * 0.8, -t) << c + QPointF(t, 0) << c + QPointF(-t * 0.8, t);
        painter->setBrush(pal.color(QPalette::HighlightedText));
        painter->drawPolygon(tri);
        painter->setOpacity(1.0);
    }
    // END: play

    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    // every card has the same size: a clean, aligned grid
    return QSize(Card::width, Card::Layout::heightFor(option.font));
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    const Card::Layout L(option.rect, 0, option.font);
    editor->setGeometry(L.name.adjusted(-4, -2, 4, 2).toAlignedRect());
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
