// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 Tayou <git@tayou.org>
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

#include "VisualGroup.h"

#include <QApplication>
#include <QDebug>
#include <QModelIndex>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>
#include <utility>

#include "Application.h"

#include "InstanceList.h"
#include "InstanceView.h"
#include "icons/IconList.h"

VisualGroup::VisualGroup(QString text, InstanceView* view) : view(view), text(std::move(text)), collapsed(false) {}

VisualGroup::VisualGroup(const VisualGroup* other) : view(other->view), text(other->text), collapsed(other->collapsed) {}

void VisualGroup::update()
{
    auto temp_items = items();
    auto itemsPerRow = view->itemsPerRow();

    int numRows = qMax(1, qCeil((qreal)temp_items.size() / (qreal)itemsPerRow));
    rows = QList<VisualRow>(numRows);

    int maxRowHeight = 0;
    int positionInRow = 0;
    int currentRow = 0;
    int offsetFromTop = 0;
    for (auto item : temp_items) {
        if (positionInRow == itemsPerRow) {
            rows[currentRow].height = maxRowHeight;
            rows[currentRow].top = offsetFromTop;
            currentRow++;
            if (currentRow >= rows.size()) {
                currentRow = rows.size() - 1;
            }
            offsetFromTop += maxRowHeight + view->spacing();
            positionInRow = 0;
            maxRowHeight = 0;
        }
        QStyleOptionViewItem viewItemOption;
        view->initViewItemOption(&viewItemOption);

        auto itemHeight = view->itemDelegate()->sizeHint(viewItemOption, item).height();
        if (itemHeight > maxRowHeight) {
            maxRowHeight = itemHeight;
        }
        rows[currentRow].items.append(item);
        positionInRow++;
    }
    rows[currentRow].height = maxRowHeight;
    rows[currentRow].top = offsetFromTop;
}

QPair<int, int> VisualGroup::positionOf(const QModelIndex& index) const
{
    int y = 0;
    for (auto& row : rows) {
        for (auto x = 0; x < row.items.size(); x++) {
            if (row.items[x] == index) {
                return qMakePair(x, y);
            }
        }
        y++;
    }
    qWarning() << "Item" << index.row() << index.data(Qt::DisplayRole).toString() << "not found in visual group" << text;
    return qMakePair(0, 0);
}

int VisualGroup::rowTopOf(const QModelIndex& index) const
{
    auto position = positionOf(index);
    return rows[position.second].top;
}

int VisualGroup::rowHeightOf(const QModelIndex& index) const
{
    auto position = positionOf(index);
    return rows[position.second].height;
}

VisualGroup::HitResults VisualGroup::hitScan(const QPoint& pos) const
{
    VisualGroup::HitResults results = VisualGroup::NoHit;
    int y_start = verticalPosition();
    int body_start = y_start + headerHeight();
    int body_end = body_start + contentHeight();
    int y = pos.y();
    // int x = pos.x();
    if (y < y_start) {
        results = VisualGroup::NoHit;
    } else if (y < body_start) {
        results = VisualGroup::HeaderHit;
        int collapseSize = headerHeight() - 4;

        // the icon
        QRect iconRect = QRect(view->m_leftMargin + 2, 2 + y_start, view->width() - 4, collapseSize);
        if (iconRect.contains(pos)) {
            results |= VisualGroup::CheckboxHit;
        }
    } else if (y < body_end) {
        results |= VisualGroup::BodyHit;
    }
    return results;
}

static QFont headerFont()
{
    QFont font(QApplication::font());
    font.setWeight(QFont::Bold);
    if (font.pointSizeF() > 0)
        font.setPointSizeF(font.pointSizeF() + 1.5);
    return font;
}

// Prism Modern: group header = chevron + (icon) + bold title + item count pill + fading rule
void VisualGroup::drawHeader(QPainter* painter, const QStyleOptionViewItem& option) const
{
    const QString& iconKey = APPLICATION->instances()->getGroupIconKey(text);
    const bool hasIcon = !iconKey.isEmpty();
    const QString& textToDraw = text.isEmpty() ? QObject::tr("Ungrouped") : text;

    const QPalette& pal = option.palette;
    const QColor textColor = pal.color(QPalette::Text);
    QColor muted = textColor;
    muted.setAlphaF(0.55f);

    const QFont font = headerFont();
    const QFontMetrics fm(font);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const int top = option.rect.top() + 10;
    const int lineHeight = fm.height();
    const int centerY = top + lineHeight / 2;
    int x = option.rect.left() + 4;

    // BEGIN: chevron
    {
        QPen pen(muted, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter->setPen(pen);
        painter->setBrush(Qt::NoBrush);
        constexpr qreal s = 4.0;
        const QPointF c(x + 6, centerY);
        QPolygonF arrow;
        if (collapsed) {
            arrow << QPointF(c.x() - s / 2, c.y() - s) << QPointF(c.x() + s / 2, c.y()) << QPointF(c.x() - s / 2, c.y() + s);
        } else {
            arrow << QPointF(c.x() - s, c.y() - s / 2) << QPointF(c.x(), c.y() + s / 2) << QPointF(c.x() + s, c.y() - s / 2);
        }
        painter->drawPolyline(arrow);
        x += 18;
    }
    // END: chevron

    // BEGIN: icon
    if (hasIcon) {
        const int iconSize = int(lineHeight * 1.1);
        QRect iconRect(x, centerY - iconSize / 2, iconSize, iconSize);
        APPLICATION->icons()->getIcon(iconKey).paint(painter, iconRect, Qt::AlignCenter);
        x += iconSize + 8;
    }
    // END: icon

    // BEGIN: title
    painter->setFont(font);
    painter->setPen(textColor);
    const int maxTitleWidth = qMax(40, option.rect.right() - x - 80);
    const QString title = fm.elidedText(textToDraw, Qt::ElideRight, maxTitleWidth);
    const int titleWidth = fm.horizontalAdvance(title);
    painter->drawText(QRect(x, top, titleWidth + 2, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, title);
    x += titleWidth + 10;
    // END: title

    // BEGIN: count pill
    {
        int count = 0;
        for (const auto& row : rows)
            count += row.items.size();
        QFont pillFont(QApplication::font());
        pillFont.setWeight(QFont::DemiBold);
        if (pillFont.pointSizeF() > 0)
            pillFont.setPointSizeF(pillFont.pointSizeF() - 1);
        const QFontMetrics pfm(pillFont);
        const QString countText = QString::number(count);
        const int pillH = pfm.height() + 4;
        const int pillW = qMax(pillH, pfm.horizontalAdvance(countText) + 14);
        QRectF pill(x, centerY - pillH / 2.0, pillW, pillH);
        QColor pillBg = textColor;
        pillBg.setAlphaF(0.08f);
        painter->setPen(Qt::NoPen);
        painter->setBrush(pillBg);
        painter->drawRoundedRect(pill, pillH / 2.0, pillH / 2.0);
        painter->setFont(pillFont);
        painter->setPen(muted);
        painter->drawText(pill, Qt::AlignCenter, countText);
        x += pillW + 12;
    }
    // END: count pill

    // BEGIN: fading rule
    {
        const int right = option.rect.right() - 4;
        if (right > x) {
            QLinearGradient grad(x, 0, right, 0);
            QColor c = textColor;
            c.setAlphaF(0.12f);
            grad.setColorAt(0.0, c);
            c.setAlphaF(0.0f);
            grad.setColorAt(1.0, c);
            painter->setPen(QPen(QBrush(grad), 1.0));
            painter->setRenderHint(QPainter::Antialiasing, false);
            painter->drawLine(x, centerY + 1, right, centerY + 1);
        }
    }
    // END: fading rule

    painter->restore();
}

int VisualGroup::totalHeight() const
{
    return headerHeight() + contentHeight();
}

int VisualGroup::headerHeight()
{
    const QFontMetrics fontMetrics(headerFont());
    return fontMetrics.height() + 10 /* top */ + 14 /* gap before the cards */;
}

int VisualGroup::contentHeight() const
{
    if (collapsed) {
        return 0;
    }
    auto last = rows[numRows() - 1];
    return last.top + last.height;
}

int VisualGroup::numRows() const
{
    return (int)rows.size();
}

int VisualGroup::verticalPosition() const
{
    return m_verticalPosition;
}

QList<QModelIndex> VisualGroup::items() const
{
    QList<QModelIndex> indices;
    for (int i = 0; i < view->model()->rowCount(); ++i) {
        const QModelIndex index = view->model()->index(i, 0);
        if (index.data(InstanceViewRoles::GroupRole).toString() == text) {
            indices.append(index);
        }
    }
    return indices;
}
