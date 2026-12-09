#include "core/SalesLedger.h"

#include "core/StringUtils.h"
#include "core/Validation.h"

bool SalesLedger::addSale(Sale sale, std::string& error)
{
    sale.item = trim(sale.item);
    sale.date = trim(sale.date);

    if (!validateSale(sale, error)) return false;
    if (indexOf(sale.id) != -1) {
        error = "A record with Sales ID " + std::to_string(sale.id) + " already exists.";
        return false;
    }

    m_sales.push_back(sale);   // stored only after every check has passed
    return true;
}

bool SalesLedger::updateSale(Sale updated, std::string& error)
{
    updated.item = trim(updated.item);
    updated.date = trim(updated.date);

    const int position = indexOf(updated.id);
    if (position == -1) {
        error = "No record found with Sales ID " + std::to_string(updated.id) + ".";
        return false;
    }
    if (!validateSale(updated, error)) return false;   // the old record stays unchanged

    m_sales[position] = updated;
    return true;
}

bool SalesLedger::removeSale(int id)
{
    const int position = indexOf(id);
    if (position == -1) return false;

    // erase() moves every later sale one place back, keeping the order,
    // exactly like the loop in the original deleteRecord().
    m_sales.erase(m_sales.begin() + position);
    return true;
}

const Sale* SalesLedger::findSale(int id) const
{
    const int position = indexOf(id);
    return position == -1 ? nullptr : &m_sales[position];
}

std::vector<Sale> SalesLedger::searchByItem(const std::string& text) const
{
    const std::string search = trim(text);
    std::vector<Sale> results;
    for (const Sale& sale : m_sales) {
        if (containsIgnoreCase(sale.item, search)) results.push_back(sale);
    }
    return results;
}

std::vector<Sale> SalesLedger::salesInPeriod(const std::string& period) const
{
    std::vector<Sale> results;
    for (const Sale& sale : m_sales) {
        // compare(0, n, period) == 0 means "the date starts with period"
        if (sale.date.compare(0, period.size(), period) == 0) results.push_back(sale);
    }
    return results;
}

int SalesLedger::nextAvailableId() const
{
    int highest = 0;
    for (const Sale& sale : m_sales) {
        if (sale.id > highest) highest = sale.id;
    }
    return highest < 999999999 ? highest + 1 : highest;
}

int SalesLedger::indexOf(int id) const
{
    for (int i = 0; i < count(); ++i) {
        if (m_sales[i].id == id) return i;
    }
    return -1;
}
