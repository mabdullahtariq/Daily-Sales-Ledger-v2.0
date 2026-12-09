#pragma once

// A short ranked list with a bar under each row, e.g. the top 5 items:
//   1  Chicken Biryani                PKR 210,600.00
//      ███████████████████████░░░░░
// The bar shows each value relative to the first (largest) one.

#include <QWidget>
#include <vector>

class QVBoxLayout;

class RankedList : public QWidget {
    Q_OBJECT

public:
    struct Row {
        QString name;
        QString valueText;
        double value = 0;
    };

    explicit RankedList(const QString& accent = "blue", QWidget* parent = nullptr);
    void setRows(const std::vector<Row>& rows, const QString& emptyText);

private:
    QVBoxLayout* m_layout = nullptr;
    QString m_accent;
};
