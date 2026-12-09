#pragma once

// ReportService turns a list of sales into business figures.
// The functions only read the sales they are given; they change nothing.
// The console app prints these results and the GUI draws them as
// KPI cards, tables and charts, so both always show the same numbers.

#include <array>
#include <string>
#include <vector>

#include "core/Money.h"
#include "core/Sale.h"

// Option 8 in the original program
struct SalesSummary {
    Cents totalRevenueCents = 0;
    long long totalUnits = 0;
    int transactionCount = 0;
    Cents averageTransactionCents = 0;   // rounded to the nearest cent
    bool hasHighest = false;             // false when there are no sales
    Sale highestTransaction;             // the sale with the biggest total
};

// Options 9 and 10: all sales of one day or one month
struct PeriodReport {
    std::string period;                  // "2025-11-08" or "2025-11"
    std::vector<Sale> sales;
    Cents totalRevenueCents = 0;
    long long totalUnits = 0;
};

// Option 11: all sales of one item added together
struct ItemTotal {
    std::string name;                    // spelling of the first sale seen
    long long quantity = 0;
    Cents revenueCents = 0;
    int transactionCount = 0;
};

// Option 12: one row of the payment method analysis
struct MethodTotal {
    PaymentMethod method = PaymentMethod::Cash;
    int transactionCount = 0;
    Cents revenueCents = 0;
    double percentOfRevenue = 0.0;       // 0 to 100
};

struct PaymentBreakdown {
    std::array<MethodTotal, kPaymentMethodCount> methods;   // Cash, Card, Other
    Cents totalRevenueCents = 0;
};

// One point on a revenue trend chart
struct RevenuePoint {
    std::string period;                  // "2025-11-08" (daily) or "2025-11" (monthly)
    Cents revenueCents = 0;
    long long units = 0;
    int transactionCount = 0;
};

enum class TrendGrouping { Daily, Monthly };

namespace ReportService {

SalesSummary summarize(const std::vector<Sale>& sales);

PeriodReport periodReport(const std::vector<Sale>& sales, const std::string& period);

// All items, ranked by quantity sold (highest first). Item names are
// combined ignoring capital letters ("Tea" and "tea" are one item).
// Items with equal quantity keep the order they first appeared in,
// exactly like the bubble sort in the original program.
std::vector<ItemTotal> bestSellingItems(const std::vector<Sale>& sales);

// Position in 'items' of the item with the highest revenue, or -1 if empty.
// When two items tie, the one ranked higher by quantity wins.
int highestRevenueIndex(const std::vector<ItemTotal>& items);

PaymentBreakdown paymentBreakdown(const std::vector<Sale>& sales);

// Same items ranked by revenue instead (highest first, ties keep their order)
std::vector<ItemTotal> topItemsByRevenue(const std::vector<Sale>& sales);

// Revenue per day or per month, sorted from oldest to newest.
// Only days/months that have sales are included.
std::vector<RevenuePoint> revenueTrend(const std::vector<Sale>& sales, TrendGrouping grouping);

// Like revenueTrend, but also includes the days/months between 'from' and
// 'to' that had no sales (with zero revenue), so a chart has no gaps.
// 'from' and 'to' are ISO dates; when empty, the first/last sale is used.
// At most 1000 points are returned.
std::vector<RevenuePoint> revenueTrendFilled(const std::vector<Sale>& sales, TrendGrouping grouping,
                                             const std::string& from, const std::string& to);

// The sales whose date is between 'from' and 'to' (both included).
// An empty 'from' or 'to' means "no limit" on that side.
std::vector<Sale> filterByDateRange(const std::vector<Sale>& sales,
                                    const std::string& from, const std::string& to);

// The earliest / latest sale date, or "" when there are no sales
std::string earliestDate(const std::vector<Sale>& sales);
std::string latestDate(const std::vector<Sale>& sales);

// The most recent sales first (by date, then by Sales ID), at most 'limit'
std::vector<Sale> mostRecent(const std::vector<Sale>& sales, int limit);

} // namespace ReportService
