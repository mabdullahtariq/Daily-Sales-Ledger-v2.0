#include "core/ReportService.h"

#include <algorithm>
#include <map>

#include "core/DateUtils.h"
#include "core/StringUtils.h"

namespace ReportService {

SalesSummary summarize(const std::vector<Sale>& sales)
{
    SalesSummary summary;
    if (sales.empty()) return summary;   // all zeros, hasHighest = false

    int highest = 0;   // position of the biggest sale (the first one wins a tie)
    for (int i = 0; i < static_cast<int>(sales.size()); ++i) {
        summary.totalRevenueCents += sales[i].totalCents();
        summary.totalUnits += sales[i].quantity;
        if (sales[i].totalCents() > sales[highest].totalCents()) highest = i;
    }

    summary.transactionCount = static_cast<int>(sales.size());
    // Integer division rounds down, so add half the divisor first to round
    // to the nearest cent (e.g. 1000 / 3 = 333.33... -> 333)
    summary.averageTransactionCents =
        (summary.totalRevenueCents + summary.transactionCount / 2) / summary.transactionCount;
    summary.hasHighest = true;
    summary.highestTransaction = sales[highest];
    return summary;
}

PeriodReport periodReport(const std::vector<Sale>& sales, const std::string& period)
{
    PeriodReport report;
    report.period = period;
    for (const Sale& sale : sales) {
        if (sale.date.compare(0, period.size(), period) == 0) {
            report.sales.push_back(sale);
            report.totalRevenueCents += sale.totalCents();
            report.totalUnits += sale.quantity;
        }
    }
    return report;
}

std::vector<ItemTotal> bestSellingItems(const std::vector<Sale>& sales)
{
    std::vector<ItemTotal> items;
    std::map<std::string, int> positionByKey;   // lower-case name -> position in 'items'

    // Step 1: add up the sales of each item
    for (const Sale& sale : sales) {
        const std::string key = toLowerAscii(sale.item);
        auto found = positionByKey.find(key);
        if (found == positionByKey.end()) {          // first time we see this item
            positionByKey[key] = static_cast<int>(items.size());
            ItemTotal total;
            total.name = sale.item;
            items.push_back(total);
            found = positionByKey.find(key);
        }
        ItemTotal& total = items[found->second];
        total.quantity += sale.quantity;
        total.revenueCents += sale.totalCents();
        total.transactionCount += 1;
    }

    // Step 2: rank by quantity, highest first.
    // stable_sort keeps tied items in their original order (like bubble sort).
    std::stable_sort(items.begin(), items.end(),
                     [](const ItemTotal& a, const ItemTotal& b) { return a.quantity > b.quantity; });
    return items;
}

int highestRevenueIndex(const std::vector<ItemTotal>& items)
{
    if (items.empty()) return -1;
    int best = 0;
    for (int i = 1; i < static_cast<int>(items.size()); ++i) {
        if (items[i].revenueCents > items[best].revenueCents) best = i;
    }
    return best;
}

PaymentBreakdown paymentBreakdown(const std::vector<Sale>& sales)
{
    PaymentBreakdown breakdown;
    for (int i = 0; i < kPaymentMethodCount; ++i) {
        breakdown.methods[i].method = paymentMethodFromIndex(i);
    }

    for (const Sale& sale : sales) {
        MethodTotal& row = breakdown.methods[paymentMethodIndex(sale.method)];
        row.transactionCount += 1;
        row.revenueCents += sale.totalCents();
        breakdown.totalRevenueCents += sale.totalCents();
    }

    for (MethodTotal& row : breakdown.methods) {
        if (breakdown.totalRevenueCents > 0) {   // avoid dividing by zero
            row.percentOfRevenue = 100.0 * static_cast<double>(row.revenueCents)
                                   / static_cast<double>(breakdown.totalRevenueCents);
        }
    }
    return breakdown;
}

std::vector<RevenuePoint> revenueTrend(const std::vector<Sale>& sales, TrendGrouping grouping)
{
    // "2025-11-08" -> keep 10 characters for a day, 7 ("2025-11") for a month
    const std::size_t keyLength = (grouping == TrendGrouping::Daily) ? 10 : 7;

    // std::map keeps its keys sorted, and ISO dates sort correctly as text
    std::map<std::string, RevenuePoint> points;
    for (const Sale& sale : sales) {
        const std::string key = sale.date.substr(0, keyLength);
        RevenuePoint& point = points[key];
        point.period = key;
        point.revenueCents += sale.totalCents();
        point.units += sale.quantity;
        point.transactionCount += 1;
    }

    std::vector<RevenuePoint> result;
    for (const auto& entry : points) result.push_back(entry.second);
    return result;
}

std::vector<ItemTotal> topItemsByRevenue(const std::vector<Sale>& sales)
{
    std::vector<ItemTotal> items = bestSellingItems(sales);
    std::stable_sort(items.begin(), items.end(),
                     [](const ItemTotal& a, const ItemTotal& b) { return a.revenueCents > b.revenueCents; });
    return items;
}

std::vector<RevenuePoint> revenueTrendFilled(const std::vector<Sale>& sales, TrendGrouping grouping,
                                             const std::string& from, const std::string& to)
{
    const std::vector<RevenuePoint> withSales = revenueTrend(sales, grouping);
    if (sales.empty() && (from.empty() || to.empty())) return withSales;

    const bool daily = (grouping == TrendGrouping::Daily);
    std::string first = from.empty() ? earliestDate(sales) : from;
    std::string last = to.empty() ? latestDate(sales) : to;
    if (!daily) {                       // work with "YYYY-MM"
        first = first.substr(0, 7);
        last = last.substr(0, 7);
    }
    if (first > last) return {};

    // Put the existing points in a map so each period can be looked up
    std::map<std::string, RevenuePoint> byPeriod;
    for (const RevenuePoint& p : withSales) byPeriod[p.period] = p;

    std::vector<RevenuePoint> result;
    std::string period = first;
    while (period <= last && result.size() < 1000) {
        auto found = byPeriod.find(period);
        if (found != byPeriod.end()) {
            result.push_back(found->second);
        } else {
            RevenuePoint empty;
            empty.period = period;
            result.push_back(empty);
        }
        period = daily ? addDays(period, 1) : addMonths(period, 1);
    }
    return result;
}

std::vector<Sale> filterByDateRange(const std::vector<Sale>& sales,
                                    const std::string& from, const std::string& to)
{
    std::vector<Sale> result;
    for (const Sale& sale : sales) {
        if (!from.empty() && sale.date < from) continue;   // ISO dates compare as text
        if (!to.empty() && sale.date > to) continue;
        result.push_back(sale);
    }
    return result;
}

std::string earliestDate(const std::vector<Sale>& sales)
{
    std::string earliest;
    for (const Sale& sale : sales) {
        if (earliest.empty() || sale.date < earliest) earliest = sale.date;
    }
    return earliest;
}

std::string latestDate(const std::vector<Sale>& sales)
{
    std::string latest;
    for (const Sale& sale : sales) {
        if (sale.date > latest) latest = sale.date;
    }
    return latest;
}

std::vector<Sale> mostRecent(const std::vector<Sale>& sales, int limit)
{
    std::vector<Sale> sorted = sales;
    std::stable_sort(sorted.begin(), sorted.end(), [](const Sale& a, const Sale& b) {
        if (a.date != b.date) return a.date > b.date;
        return a.id > b.id;
    });
    if (limit >= 0 && static_cast<int>(sorted.size()) > limit) sorted.resize(static_cast<std::size_t>(limit));
    return sorted;
}

} // namespace ReportService
