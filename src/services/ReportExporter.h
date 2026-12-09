#pragma once

// Writes a business report as a CSV file that opens neatly in Excel.
// The report has four sections, one after another:
//   1. Summary (revenue, transactions, units, average, highest sale)
//   2. Revenue per day or per month
//   3. Payment methods
//   4. Items ranked by quantity, with their revenue
// Both the console app and the desktop app use this, so exported reports
// always contain the same figures as the screens.

#include <string>
#include <vector>

#include "core/ReportService.h"
#include "core/Sale.h"

namespace ReportExporter {

// 'sales' should already be limited to the chosen date range;
// 'from' and 'to' are only printed in the heading ("" = all dates).
std::string buildReportCsv(const std::vector<Sale>& sales, const std::string& from,
                           const std::string& to, TrendGrouping grouping);

bool writeReportCsv(const std::string& path, const std::vector<Sale>& sales, const std::string& from,
                    const std::string& to, TrendGrouping grouping, std::string& error);

} // namespace ReportExporter
