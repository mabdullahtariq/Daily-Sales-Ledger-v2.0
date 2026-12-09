#include "ui/models/SalesTableModel.h"

#include <QColor>

#include "ui/Format.h"
#include "ui/Theme.h"

SalesTableModel::SalesTableModel(QObject* parent) : QAbstractTableModel(parent) {}

void SalesTableModel::setSales(const std::vector<Sale>& sales)
{
    beginResetModel();   // tells the view that everything is about to change
    m_sales = sales;
    endResetModel();
}

int SalesTableModel::rowOfId(int id) const
{
    for (int row = 0; row < static_cast<int>(m_sales.size()); ++row) {
        if (m_sales[static_cast<std::size_t>(row)].id == id) return row;
    }
    return -1;
}

int SalesTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_sales.size());
}

int SalesTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant SalesTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) return {};
    const Sale& sale = saleAt(index.row());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case IdColumn: return QString("#%1").arg(sale.id);
        case DateColumn: return Format::displayDate(sale.date);
        case ItemColumn: return Format::qs(sale.item);
        case QuantityColumn: return Format::number(sale.quantity);
        case PriceColumn: return Format::amount(sale.unitPriceCents);
        case MethodColumn: return Format::qs(paymentMethodToString(sale.method));
        case TotalColumn: return Format::amount(sale.totalCents());
        }
        break;

    case SortRole:
        switch (index.column()) {
        case IdColumn: return sale.id;
        case DateColumn: return Format::qs(sale.date) + QString("#%1").arg(sale.id, 10, 10, QChar('0'));
        case ItemColumn: return Format::qs(sale.item).toLower();
        case QuantityColumn: return sale.quantity;
        case PriceColumn: return static_cast<qlonglong>(sale.unitPriceCents);
        case MethodColumn: return paymentMethodIndex(sale.method);
        case TotalColumn: return static_cast<qlonglong>(sale.totalCents());
        }
        break;

    case Qt::TextAlignmentRole:
        if (index.column() == QuantityColumn || index.column() == PriceColumn || index.column() == TotalColumn) {
            return QVariant(Qt::AlignRight | Qt::AlignVCenter);
        }
        return QVariant(Qt::AlignLeft | Qt::AlignVCenter);

    case Qt::ForegroundRole:
        if (index.column() == IdColumn || index.column() == DateColumn) return Theme::kMuted;
        if (index.column() == TotalColumn) return QColor("#F5F7FB");
        break;

    case Qt::ToolTipRole:
        return QString("Sales ID %1 · %2 × %3 = %4")
            .arg(sale.id)
            .arg(sale.quantity)
            .arg(Format::pkr(sale.unitPriceCents), Format::pkr(sale.totalCents()));

    case MethodRole:
        return paymentMethodIndex(sale.method);

    case SaleIdRole:
        return sale.id;
    }
    return {};
}

QVariant SalesTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal) return {};
    if (role == Qt::TextAlignmentRole) {
        if (section == QuantityColumn || section == PriceColumn || section == TotalColumn) {
            return QVariant(Qt::AlignRight | Qt::AlignVCenter);
        }
        return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
    }
    if (role != Qt::DisplayRole) return {};
    switch (section) {
    case IdColumn: return "ID";
    case DateColumn: return "Date";
    case ItemColumn: return "Item";
    case QuantityColumn: return "Qty";
    case PriceColumn: return "Unit price (PKR)";
    case MethodColumn: return "Payment";
    case TotalColumn: return "Total (PKR)";
    }
    return {};
}
