// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <functional>

#include <QStyledItemDelegate>

/**
 * A stylized "card"-like delegate for the game grid view.
 * Adapted from QML
 */
class GameCard : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit GameCard(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

    QRect getCardRect(const QStyleOptionViewItem &option, const QModelIndex &index) const;

    bool hitTest(const QPoint& point, const QModelIndex& index,
                 const QWidget* widget, const QRect& cellRect) const;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    void setSize(const QSize& newSize, const QSize& contentSize, const int padding, const int columns);

    /// How far a cover is raised, 0 to 1 (GameGrid animates it on hover and selection).
    std::function<qreal(const QModelIndex&)> lift_of;
    /// Pixels a fully raised cover moves up.
    static constexpr int MaxLift = 7;
    /// Box-shaped (3:4) covers while box art can be fetched (a SteamGridDB key is set), square
    /// game icons otherwise.
    static bool PortraitCovers();
    static int CoverHeight(int width) {
        return PortraitCovers() ? width * 4 / 3 : width;
    }

private:
    static constexpr int cardMargin = 8;

    QSize m_size;
    QSize m_contentSize;
    int m_padding;
    int m_columns;
};
