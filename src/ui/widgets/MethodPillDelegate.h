#pragma once

// Draws the payment method in a table cell as a small coloured "pill"
// (Cash = teal, Card = blue, Other = violet), like modern web dashboards.

#include <QStyledItemDelegate>

class MethodPillDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
