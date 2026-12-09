#include "ui/widgets/MethodPillDelegate.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>

#include "core/PaymentMethod.h"
#include "ui/Theme.h"
#include "ui/models/SalesTableModel.h"

void MethodPillDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // Draw the normal cell background first (selection, alternating rows),
    // but without the text: the text is drawn inside the pill below.
    QStyleOptionViewItem plain = option;
    initStyleOption(&plain, index);
    plain.text.clear();
    QStyle* style = plain.widget ? plain.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &plain, painter, plain.widget);

    const QString text = index.data(Qt::DisplayRole).toString();
    const QColor color = Theme::paymentColor(paymentMethodFromIndex(index.data(SalesTableModel::MethodRole).toInt()));

    QFont font = option.font;
    font.setPointSizeF(font.pointSizeF() * 0.9);
    font.setWeight(QFont::DemiBold);
    const QFontMetrics metrics(font);
    const int width = metrics.horizontalAdvance(text) + 20;
    const int height = metrics.height() + 6;
    const QRect pill(option.rect.left() + 10, option.rect.center().y() - height / 2 + 1, width, height);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QColor background = color;
    background.setAlpha(38);
    QPainterPath path;
    path.addRoundedRect(pill, height / 2.0, height / 2.0);
    painter->fillPath(path, background);
    painter->setPen(color);
    painter->setFont(font);
    painter->drawText(pill, Qt::AlignCenter, text);
    painter->restore();
}
