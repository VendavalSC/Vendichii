// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QListView>
#include <QPersistentModelIndex>
#include <QString>

class QTimer;

class GameCard;
class GameListModel;

class GameGrid : public QListView {
    Q_OBJECT

public:
    explicit GameGrid(QWidget* parent = nullptr);

    void SetModel(GameListModel* model);
    void ApplyFilter(const QString& edit_filter_text, GameListModel* model);
    void UpdateIconSize();

    QModelIndex indexAt(const QPoint& point) const override;

protected:
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void currentChanged(const QModelIndex& current, const QModelIndex& previous) override;

private:
    /// Moves every cover's lift a step toward raised (hovered or current) or lowered.
    void StepLifts();
    void SetHovered(const QModelIndex& index);

    GameCard* m_gameCard = nullptr;
    QHash<QPersistentModelIndex, qreal> lifts;
    QPersistentModelIndex hovered;
    QTimer* lift_timer = nullptr;
};
