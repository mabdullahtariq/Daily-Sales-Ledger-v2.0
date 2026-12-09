#pragma once

// SalesFilterProxyModel sits between the SalesTableModel and the table view
// and decides which rows are visible (search text, payment method, date
// range) and in which order (clicking a column header sorts by it).

#include <QSortFilterProxyModel>
#include <optional>
#include <string>
#include <vector>

#include "core/Sale.h"

class SalesTableModel;

class SalesFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT

public:
    explicit SalesFilterProxyModel(QObject* parent = nullptr);

    // Matches the item name (any part, any case) or the Sales ID
    void setSearchText(const QString& text);
    // std::nullopt = all methods
    void setMethodFilter(std::optional<PaymentMethod> method);
    // ISO dates, "" = no limit
    void setDateRange(const std::string& from, const std::string& to);

    // The sales currently visible, in the order shown
    std::vector<Sale> visibleSales() const;
    bool hasActiveFilters() const;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    const SalesTableModel* salesModel() const;

    QString m_search;
    std::optional<PaymentMethod> m_method;
    std::string m_from;
    std::string m_to;
};
