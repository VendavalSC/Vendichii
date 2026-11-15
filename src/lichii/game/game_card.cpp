// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>

#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <QTextLayout>
#include <QTextOption>
#include "game_card.h"
#include "qt_common/config/uisettings.h"
#include "qt_common/game_list/game_list_p.h"
#include "qt_common/game_list/model.h"

bool GameCard::PortraitCovers() {
    return !UISettings::values.steamgriddb_api_key.GetValue().empty();
}

GameCard::GameCard(QObject* parent) : QStyledItemDelegate{parent} {
    setObjectName("GameCard");
}

void GameCard::paint(QPainter* painter, const QStyleOptionViewItem& option,
                     const QModelIndex& index) const {
    if (!index.isValid())
        return;

    // Vendichii's library card: the cover with rounded corners, a leaf green ring when selected
    // (wind blue on hover), and the title and play time under it, aligned to the cover's left.
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    constexpr int radius = 9;
    const QRect cardRect = getCardRect(option, index);
    const bool selected = option.state & QStyle::State_Selected;

    const u32 icon_size = UISettings::values.game_cover_size.GetValue();
    const bool portrait = PortraitCovers();
    const QPixmap cover_pixmap =
        index.data(portrait ? GameListItemPath::CoverRole : GameListItemPath::SquareCoverRole)
            .value<QPixmap>();
    const QPixmap icon_pixmap = cover_pixmap.isNull()
                                    ? index.data(Qt::DecorationRole).value<QPixmap>()
                                    : cover_pixmap;

    // The cover (3:4 box art, or square), raised by the hover and selection animation.
    const qreal lift = lift_of ? lift_of(index) : 0.0;
    const int cover_width = static_cast<int>(icon_size);
    const int cover_height = CoverHeight(static_cast<int>(icon_size));
    const QRect iconRect{cardRect.left() + (cardRect.width() - cover_width) / 2,
                         cardRect.top() + cardMargin + MaxLift -
                             static_cast<int>(std::lround(lift * MaxLift)),
                         cover_width, cover_height};

    if (selected || lift > 0.0) {
        QColor ring = selected ? QColor(0x5d, 0xbb, 0x47) : QColor(0x5a, 0xa9, 0xe0);
        if (!selected) {
            ring.setAlphaF(0.6 * lift);
        }
        painter->setPen(QPen(ring, 2));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(QRectF(iconRect).adjusted(-4, -4, 4, 4), radius + 3, radius + 3);
    }

    QPainterPath clip_path;
    clip_path.addRoundedRect(iconRect, radius, radius);
    if (icon_pixmap.isNull()) {
        painter->fillPath(clip_path, QColor(0x0e, 0x13, 0x1b));
    } else {
        painter->save();
        painter->setClipPath(clip_path);
        if (portrait) {
            // Box art fills its frame, cropped at the edges.
            const QSize filled =
                icon_pixmap.size().scaled(iconRect.size(), Qt::KeepAspectRatioByExpanding);
            const qreal scale = static_cast<qreal>(filled.width()) / icon_pixmap.width();
            const QRectF source((filled.width() - iconRect.width()) / 2.0 / scale,
                                (filled.height() - iconRect.height()) / 2.0 / scale,
                                iconRect.width() / scale, iconRect.height() / scale);
            painter->drawPixmap(QRectF(iconRect), icon_pixmap, source);
        } else {
            // A square cover is fitted whole, centered.
            const QSize fitted = icon_pixmap.size().scaled(iconRect.size(), Qt::KeepAspectRatio);
            const QRect target(iconRect.left() + (iconRect.width() - fitted.width()) / 2,
                               iconRect.top() + (iconRect.height() - fitted.height()) / 2,
                               fitted.width(), fitted.height());
            painter->drawPixmap(target, icon_pixmap);
        }
        painter->restore();
    }

    if (UISettings::values.show_game_name.GetValue()) {
        const int text_left = iconRect.left();
        const int text_width = std::max(iconRect.width(), 60);
        const QString title = index.data(Qt::DisplayRole).toString().split(QLatin1Char('\n')).first();

        QFont title_font = option.font;
        title_font.setPixelSize(13);
        title_font.setWeight(QFont::Medium);
        const QFontMetrics title_metrics(title_font);
        painter->setFont(title_font);
        painter->setPen(selected ? QColor(Qt::white) : QColor(0xe4, 0xea, 0xf2));
        const int title_top =
            cardRect.top() + cardMargin + MaxLift + cover_height + 10;
        painter->drawText(QRect(text_left, title_top, text_width, title_metrics.height()),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          title_metrics.elidedText(title, Qt::ElideRight, text_width));

        // Play time (the play time column of the same row), or the file type.
        QString detail = index.siblingAtColumn(GameListModel::COLUMN_PLAY_TIME)
                             .data(Qt::DisplayRole)
                             .toString();
        const QString file_type =
            index.siblingAtColumn(GameListModel::COLUMN_FILE_TYPE).data(Qt::DisplayRole).toString();
        if (detail.isEmpty()) {
            detail = tr("Not played");
        }
        if (!file_type.isEmpty()) {
            detail += QStringLiteral(" ") + QChar(0x00B7) + QStringLiteral(" ") + file_type;
        }
        QFont detail_font = option.font;
        detail_font.setPixelSize(11);
        painter->setFont(detail_font);
        painter->setPen(QColor(0x56, 0x62, 0x74));
        const QFontMetrics detail_metrics(detail_font);
        painter->drawText(QRect(text_left, title_top + title_metrics.height() + 1, text_width,
                                detail_metrics.height()),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          detail_metrics.elidedText(detail, Qt::ElideRight, text_width));
    }

    painter->restore();
}

QRect GameCard::getCardRect(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    const int cell_width = option.rect.width();

    const int card_width = cell_width - m_padding;

    int card_left, card_top, card_height;

    if (m_columns >= 1) {
        // grid mode

        // center everything in-line, such that the leftmost and rightmost cards
        // have ~ equal padding to the edge of the viewport
        // spacing between each card is larger, but equal to each other
        const int column = index.row() % m_columns;

        const int row_width = m_columns * cell_width;
        const int total_gap = row_width - cardMargin * 2 - m_columns * card_width;
        const int gap = (m_columns > 1) ? (total_gap / (m_columns - 1)) : 0;
        card_left =
            option.rect.left() - column * cell_width + cardMargin + column * (card_width + gap) + 4;

        // fill cell vertically
        card_top = option.rect.top() + cardMargin;
        card_height = option.rect.height() - cardMargin - 1;
    } else {
        // carousel mode
        card_left = option.rect.left() + cardMargin + 4;

        // the delegate itself takes up the full height, but the card itself
        // gets centered
        const int content_height = m_contentSize.height() - cardMargin;
        const int cell_height = option.rect.height();

        card_height = std::min(content_height, cell_height - cardMargin * 2) - 1;
        card_top = option.rect.top() + (cell_height - card_height) / 2;
    }

    return QRect(card_left, card_top, card_width - cardMargin, card_height);
}

bool GameCard::hitTest(const QPoint& point, const QModelIndex& index, const QWidget* widget,
                       const QRect& cellRect) const {
    QStyleOptionViewItem option;
    option.initFrom(widget);
    option.rect = cellRect;
    return getCardRect(option, index).contains(point);
}

QSize GameCard::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    return m_size;
}

void GameCard::setSize(const QSize& newSize, const QSize& contentSize, const int padding,
                       const int columns) {
    m_size = newSize;
    m_contentSize = contentSize;
    m_padding = padding;
    m_columns = columns;
}
