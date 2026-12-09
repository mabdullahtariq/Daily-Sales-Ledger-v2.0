#pragma once

// Builds every chart in the app with Qt Charts, styled for the dark theme.
//
// Keeping all chart code in this one file means the pages only say WHAT to
// show ("revenue per day for these points"). It also means that moving to
// another chart library later (Qt Charts is deprecated from Qt 6.10 in
// favour of Qt Graphs) would only change this file.

#include <QString>
#include <vector>

#include "core/ReportService.h"

class QChart;
class QChartView;
class QWidget;

namespace ChartFactory {

// A chart view with antialiasing and a transparent background
QChartView* createView(QWidget* parent = nullptr);

// Shows 'chart' in 'view' and deletes the chart that was there before
void setChart(QChartView* view, QChart* chart);

// Revenue over time: an area chart for days, a column chart for months
QChart* revenueTrend(const std::vector<RevenuePoint>& points, TrendGrouping grouping);

// Share of revenue per payment method, as a doughnut (legend drawn by the page)
QChart* paymentDonut(const PaymentBreakdown& breakdown);

// Revenue per payment method as columns (Cash, Card, Other)
QChart* paymentColumns(const PaymentBreakdown& breakdown);

// The top 'maxItems' items as horizontal bars, by units sold or by revenue
QChart* topItems(const std::vector<ItemTotal>& items, bool byRevenue, int maxItems);

// A chart with only a centred message (used when there is no data)
QChart* emptyMessage(const QString& message);

// Charts animate when they change; the screenshot tool turns this off
void setAnimationsEnabled(bool enabled);

} // namespace ChartFactory
