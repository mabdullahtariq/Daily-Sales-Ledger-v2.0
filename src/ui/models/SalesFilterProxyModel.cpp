#include "ui/models/SalesFilterProxyModel.h"

#include "ui/Format.h"
#include "ui/models/SalesTableModel.h"

SalesFilterProxyModel::SalesFilterProxyModel(QObject* parent) : QSortFilterProxyModel(parent)
{
    setSortRole(SalesTableModel::SortRole);   // sort by raw values, not display text
    setDynamicSortFilter(true);
}

void SalesFilterProxyModel::setSearchText(const QString& text)
{
    m_search = text.trimmed();
    invalidate();   // re-run filterAcceptsRow for every row
}

void SalesFilterProxyModel::setMethodFilter(std::optional<PaymentMethod> method)
{
    m_method = method;
    invalidate();
}

void SalesFilterProxyModel::setDateRange(const std::string& from, const std::string& to)
{
    m_from = from;
    m_to = to;
    invalidate();
}

bool SalesFilterProxyModel::hasActiveFilters() const
{
    return !m_search.isEmpty() || m_method.has_value() || !m_from.empty() || !m_to.empty();
}

const SalesTableModel* SalesFilterProxyModel::salesModel() const
{
    return qobject_cast<const SalesTableModel*>(sourceModel());
}

bool SalesFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& /*sourceParent*/) const
{
    const SalesTableModel* model = salesModel();
    if (!model) return true;
    const Sale& sale = model->saleAt(sourceRow);

    if (m_method && sale.method != *m_method) return false;
    if (!m_from.empty() && sale.date < m_from) return false;   // ISO dates compare as text
    if (!m_to.empty() && sale.date > m_to) return false;

    if (!m_search.isEmpty()) {
        const bool itemMatches = Format::qs(sale.item).contains(m_search, Qt::CaseInsensitive);
        QString idSearch = m_search;
        if (idSearch.startsWith('#')) idSearch.remove(0, 1);
        const bool idMatches = QString::number(sale.id) == idSearch;
        if (!itemMatches && !idMatches) return false;
    }
    return true;
}

std::vector<Sale> SalesFilterProxyModel::visibleSales() const
{
    std::vector<Sale> result;
    const SalesTableModel* model = salesModel();
    if (!model) return result;
    result.reserve(static_cast<std::size_t>(rowCount()));
    for (int row = 0; row < rowCount(); ++row) {
        result.push_back(model->saleAt(mapToSource(index(row, 0)).row()));
    }
    return result;
}
