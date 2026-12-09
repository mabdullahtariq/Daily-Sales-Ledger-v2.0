#include "services/ReportExporter.h"

#include <cstdio>

#include "core/Money.h"
#include "storage/CsvParser.h"
#include "storage/FileIO.h"

namespace ReportExporter {

namespace {
std::string percentText(double value)
{
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return buffer;
}

void addLine(std::string& text, const std::vector<std::string>& values)
{
    text += Csv::joinFields(values) + "\r\n";
}
} // namespace

std::string buildReportCsv(const std::vector<Sale>& sales, const std::string& from,
                           const std::string& to, TrendGrouping grouping)
{
    std::string text = Csv::kUtf8Bom;
    const std::string range = (from.empty() ? std::string("first sale") : from) + " to "
                              + (to.empty() ? std::string("last sale") : to);

    addLine(text, {"Daily Sales Ledger - Business Report"});
    addLine(text, {"Period", range});
    addLine(text, {"Currency", "PKR"});
    text += "\r\n";

    // 1. Summary
    const SalesSummary summary = ReportService::summarize(sales);
    addLine(text, {"SUMMARY"});
    addLine(text, {"Total revenue", formatAmount(summary.totalRevenueCents)});
    addLine(text, {"Number of transactions", std::to_string(summary.transactionCount)});
    addLine(text, {"Total units sold", std::to_string(summary.totalUnits)});
    addLine(text, {"Average transaction value", formatAmount(summary.averageTransactionCents)});
    if (summary.hasHighest) {
        const Sale& h = summary.highestTransaction;
        addLine(text, {"Highest-value transaction",
                       "Sales ID " + std::to_string(h.id) + " - " + h.item + " (" + formatAmount(h.totalCents()) + ")"});
    }
    text += "\r\n";

    // 2. Revenue per period
    const bool daily = grouping == TrendGrouping::Daily;
    addLine(text, {daily ? "REVENUE BY DAY" : "REVENUE BY MONTH"});
    addLine(text, {daily ? "Date" : "Month", "Transactions", "Units sold", "Revenue"});
    for (const RevenuePoint& p : ReportService::revenueTrend(sales, grouping)) {
        addLine(text, {p.period, std::to_string(p.transactionCount), std::to_string(p.units),
                       formatAmount(p.revenueCents)});
    }
    text += "\r\n";

    // 3. Payment methods
    const PaymentBreakdown payments = ReportService::paymentBreakdown(sales);
    addLine(text, {"PAYMENT METHODS"});
    addLine(text, {"Method", "Transactions", "Revenue", "% of revenue"});
    for (const MethodTotal& m : payments.methods) {
        addLine(text, {paymentMethodToString(m.method), std::to_string(m.transactionCount),
                       formatAmount(m.revenueCents), percentText(m.percentOfRevenue)});
    }
    text += "\r\n";

    // 4. Items
    addLine(text, {"ITEMS RANKED BY QUANTITY SOLD"});
    addLine(text, {"Rank", "Item", "Units sold", "Revenue", "Transactions"});
    const std::vector<ItemTotal> items = ReportService::bestSellingItems(sales);
    for (std::size_t i = 0; i < items.size(); ++i) {
        addLine(text, {std::to_string(i + 1), items[i].name, std::to_string(items[i].quantity),
                       formatAmount(items[i].revenueCents), std::to_string(items[i].transactionCount)});
    }
    return text;
}

bool writeReportCsv(const std::string& path, const std::vector<Sale>& sales, const std::string& from,
                    const std::string& to, TrendGrouping grouping, std::string& error)
{
    return FileIO::writeFileAtomically(path, buildReportCsv(sales, from, to, grouping), false, error);
}

} // namespace ReportExporter
