// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>

#include <QMouseEvent>
#include <QScroller>
#include <QScrollerProperties>
#include <QTimer>

#include "qt_common/config/uisettings.h"
#include "qt_common/game_list/model.h"
#include "lichii/game/common.h"
#include "lichii/game/game_card.h"
#include "lichii/game/game_grid.h"

GameGrid::GameGrid(QWidget* parent) : QListView{parent} {
    m_gameCard = new GameCard(this);
    setItemDelegate(m_gameCard);

    setViewMode(QListView::ListMode);
    setResizeMode(QListView::Fixed);
    setUniformItemSizes(true);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setContextMenuPolicy(Qt::CustomContextMenu);

    setSpacing(10);
    setWordWrap(true);
    setTextElideMode(Qt::ElideRight);
    setFlow(QListView::LeftToRight);
    setWrapping(true);

    // The cover under the mouse and the current one rise a little, animated (~60 fps).
    setMouseTracking(true);
    lift_timer = new QTimer(this);
    lift_timer->setInterval(16);
    connect(lift_timer, &QTimer::timeout, this, &GameGrid::StepLifts);
    m_gameCard->lift_of = [this](const QModelIndex& index) {
        return lifts.value(QPersistentModelIndex(index.siblingAtColumn(0)), 0.0);
    };
}

void GameGrid::SetHovered(const QModelIndex& index) {
    const QPersistentModelIndex next(index.isValid() ? index.siblingAtColumn(0) : QModelIndex{});
    if (next == hovered) {
        return;
    }
    hovered = next;
    lift_timer->start();
}

void GameGrid::mouseMoveEvent(QMouseEvent* event) {
    SetHovered(indexAt(event->position().toPoint()));
    QListView::mouseMoveEvent(event);
}

void GameGrid::leaveEvent(QEvent* event) {
    SetHovered({});
    QListView::leaveEvent(event);
}

void GameGrid::currentChanged(const QModelIndex& current, const QModelIndex& previous) {
    QListView::currentChanged(current, previous);
    lift_timer->start();
}

void GameGrid::StepLifts() {
    const QPersistentModelIndex current(currentIndex().siblingAtColumn(0));
    for (const QPersistentModelIndex& raised : {hovered, current}) {
        if (raised.isValid() && !lifts.contains(raised)) {
            lifts.insert(raised, 0.0);
        }
    }
    bool moving = false;
    for (auto it = lifts.begin(); it != lifts.end();) {
        const qreal target = it.key() == hovered || it.key() == current ? 1.0 : 0.0;
        // Eases out: a fifth of the way each frame.
        qreal value = it.value() + (target - it.value()) * 0.2;
        if (std::abs(target - value) < 0.01) {
            value = target;
        } else {
            moving = true;
        }
        if (value == 0.0 && target == 0.0) {
            it = lifts.erase(it);
            continue;
        }
        it.value() = value;
        ++it;
    }
    viewport()->update();
    if (!moving) {
        lift_timer->stop();
    }
}

void GameGrid::SetModel(GameListModel* model) {
    QListView::setModel(model);
    UpdateIconSize();
}

void GameGrid::ApplyFilter(const QString& edit_filter_text, GameListModel* model) {
    int row_count = model->rowCount();

    for (int i = 0; i < row_count; ++i) {
        QStandardItem* item = model->item(i, 0);
        if (!item)
            continue;

        if (Lichii::FilterMatches(edit_filter_text, item)) {
            setRowHidden(i, false);
        } else {
            setRowHidden(i, true);
        }
    }
}

void GameGrid::UpdateIconSize() {
    const u32 icon_size = UISettings::values.game_cover_size.GetValue();

    int heightMargin = 0;
    // The card hugs the icon; the title wraps to the icon's width, so extra width is only
    // needed for the "no icon" case. Leftover row space becomes the gap between cards.
    int widthMargin = 24;

    if (UISettings::values.show_game_name) {
        switch (icon_size) {
        case 128:
        case 160:
            heightMargin = 65;
            break;
        case 0:
            widthMargin = 120;
            heightMargin = 120;
            break;
        case 44:
        case 64:
            heightMargin = 77;
            break;
        case 32:
        case 256:
            heightMargin = 81;
            break;
        }
    } else {
        widthMargin = 24;
        heightMargin = 24;
    }

    const int view_width = viewport()->width();

    const double spacing = 0.01;
    const int min_item_width = icon_size + widthMargin;

    int columns = std::max(1, (view_width - 16) / min_item_width);
    int stretched_width = ((view_width) - (spacing * (columns - 1))) / columns;

    // Covers are 3:4 boxes (GameCard), with room above them to rise.
    QSize grid_size(stretched_width,
                    GameCard::CoverHeight(static_cast<int>(icon_size)) + GameCard::MaxLift +
                        heightMargin);
    if (gridSize() != grid_size) {
        setUpdatesEnabled(false);

        setGridSize(grid_size);
        m_gameCard->setSize(grid_size, grid_size, stretched_width - min_item_width, columns);

        setUpdatesEnabled(true);
    }
}

QModelIndex GameGrid::indexAt(const QPoint& point) const {
    QModelIndex index = QListView::indexAt(point);
    if (!index.isValid())
        return {};
    if (m_gameCard && !m_gameCard->hitTest(point, index, this, visualRect(index)))
        return {};
    return index;
}
