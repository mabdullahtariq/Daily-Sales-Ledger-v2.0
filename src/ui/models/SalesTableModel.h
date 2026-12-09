#pragma once

// SalesTableModel shows a list of sales in a QTableView (Qt's model/view
// pattern: the model holds the data, the view only draws it).
//
// Display text is formatted ("PKR 1,250.00", "08 Nov 2025"), but sorting
// uses the raw values through SortRole, so 9 sorts before 10 and dates sort
// by date, not alphabetically.

#include <QAbstractTableModel>
#include <vector>

#include "core/Sale.h"

class SalesTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column { IdColumn, DateColumn, ItemColumn, QuantityColumn, PriceColumn, MethodColumn, TotalColumn, ColumnCount };
    enum Role {
        SortRole = Qt::UserRole + 1,   // raw value used for sorting
        MethodRole,                    // payment method as int (for the pill delegate)
        SaleIdRole                     // the Sales ID of the row
    };

    explicit SalesTableModel(QObject* parent = nullptr);

    void setSales(const std::vector<Sale>& sales);
    const Sale& saleAt(int row) const { return m_sales[static_cast<std::size_t>(row)]; }
    const std::vector<Sale>& sales() const { return m_sales; }
    int rowOfId(int id) const;   // -1 if not shown

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    std::vector<Sale> m_sales;
};
