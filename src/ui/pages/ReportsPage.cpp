#include "ui/pages/ReportsPage.h"

#include <QChartView>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

#include "core/ReportService.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/Theme.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/ChartFactory.h"
#include "ui/widgets/DateRangeBar.h"
#include "ui/widgets/Toast.h"

namespace {

QTableWidget* makeReportTable(const QStringList& headers)
{
    auto* table = new QTableWidget(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->horizontalHeader()->setHighlightSections(false);
    // The first column (names) takes the free space; number columns fit their content
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setMinimumSectionSize(64);
    if (auto* item = table->horizontalHeaderItem(0)) item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    for (int c = 1; c < headers.size(); ++c) {
        if (auto* item = table->horizontalHeaderItem(c)) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    return table;
}

void setCell(QTableWidget* table, int row, int column, const QString& text, bool rightAligned = true)
{
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment((rightAligned ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    table->setItem(row, column, item);
}

} // namespace

ReportsPage::ReportsPage(LedgerController* controller, QWidget* parent) : QWidget(parent), m_controller(controller)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);
    auto* content = new QWidget;
    scroll->setWidget(content);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 22, 28, 28);
    layout->setSpacing(18);

    // ---- Report options ----
    auto* options = new QHBoxLayout;
    options->setSpacing(8);
    options->addWidget(makeLabel("Period", "muted"));
    m_range = new DateRangeBar;
    options->addWidget(m_range);
    options->addSpacing(8);
    options->addWidget(makeLabel("Group by", "muted"));
    m_grouping = new QComboBox;
    m_grouping->addItems({"Day", "Month"});
    m_grouping->setToolTip("Daily or monthly sales report");
    options->addWidget(m_grouping);
    options->addStretch();
    auto* exportTransactions = new QPushButton("Export transactions");
    exportTransactions->setIcon(Icons::get("export", QColor("#DCE2EC")));
    exportTransactions->setToolTip("Save the transactions of this period as a CSV file");
    auto* exportReport = new QPushButton("Export report");
    exportReport->setProperty("variant", "primary");
    exportReport->setIcon(Icons::get("export", Qt::white));
    exportReport->setToolTip("Save this report (summary, trend, payments, items) as a CSV file for Excel");
    options->addWidget(exportTransactions);
    options->addWidget(exportReport);
    layout->addLayout(options);

    m_rangeNote = makeLabel(QString(), "muted");
    layout->addWidget(m_rangeNote);

    // ---- Transaction summary ----
    auto* statsCard = new Card;
    auto* stats = new QGridLayout;
    stats->setHorizontalSpacing(24);
    const QStringList statNames = {"Revenue", "Transactions", "Units sold", "Average transaction", "Highest sale"};
    for (int i = 0; i < 5; ++i) {
        auto* box = new QVBoxLayout;
        box->setSpacing(4);
        box->addWidget(makeLabel(statNames[i], "kpiLabel"));
        m_statValues[i] = makeLabel("-", "statValue");
        m_statValues[i]->setTextInteractionFlags(Qt::TextSelectableByMouse);
        box->addWidget(m_statValues[i]);
        m_statNotes[i] = makeLabel(QString(), "kpiNote");
        box->addWidget(m_statNotes[i]);
        stats->addLayout(box, 0, i);
        stats->setColumnStretch(i, 1);
    }
    statsCard->body()->addLayout(stats);
    layout->addWidget(statsCard);

    // ---- Revenue trend ----
    auto* trendCard = new Card("Revenue trend", "How revenue developed over the selected period");
    m_trendChart = ChartFactory::createView();
    m_trendChart->setMinimumHeight(290);
    trendCard->body()->addWidget(m_trendChart);
    layout->addWidget(trendCard);

    // ---- Payment comparison + product performance ----
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    auto* paymentCard = new Card("Payment-method comparison", "Revenue and transactions per method");
    m_paymentChart = ChartFactory::createView();
    m_paymentChart->setMinimumHeight(220);
    paymentCard->body()->addWidget(m_paymentChart);
    m_paymentTable = makeReportTable({"Method", "Transactions", "Revenue (PKR)", "Share"});
    m_paymentTable->setFixedHeight(36 * 3 + 40);
    paymentCard->body()->addWidget(m_paymentTable);
    row->addWidget(paymentCard, 1);

    auto* itemsCard = new Card("Best-selling products", "Top 8 items in the selected period");
    std::vector<QPushButton*> metric;
    itemsCard->headerActions()->addWidget(makeSegmented({"By quantity", "By revenue"}, metric, this));
    m_itemsByQuantity = metric[0];
    m_itemsByRevenue = metric[1];
    m_itemsChart = ChartFactory::createView();
    m_itemsChart->setMinimumHeight(372);
    itemsCard->body()->addWidget(m_itemsChart);
    row->addWidget(itemsCard, 1);
    layout->addLayout(row);

    // ---- Tables ----
    auto* tablesRow = new QHBoxLayout;
    tablesRow->setSpacing(16);
    auto* periodCard = new Card("Sales by period", "Daily or monthly totals");
    m_periodTable = makeReportTable({"Period", "Transactions", "Units", "Revenue (PKR)"});
    m_periodTable->setMinimumHeight(320);
    periodCard->body()->addWidget(m_periodTable);
    tablesRow->addWidget(periodCard, 2);

    auto* itemsTableCard = new Card("Quantity versus revenue", "Every item, ranked by units sold");
    m_itemsTable = makeReportTable({"Item", "Units", "Revenue (PKR)", "Share", "Avg price"});
    m_itemsTable->setMinimumHeight(320);
    itemsTableCard->body()->addWidget(m_itemsTable);
    tablesRow->addWidget(itemsTableCard, 3);
    layout->addLayout(tablesRow);

    connect(m_range, &DateRangeBar::rangeChanged, this, &ReportsPage::refresh);
    connect(m_grouping, qOverload<int>(&QComboBox::currentIndexChanged), this, &ReportsPage::refresh);
    connect(m_itemsByQuantity, &QPushButton::toggled, this, &ReportsPage::refreshTopItemsChart);
    connect(exportReport, &QPushButton::clicked, this, &ReportsPage::exportReport);
    connect(exportTransactions, &QPushButton::clicked, this, &ReportsPage::exportTransactions);
    connect(controller, &LedgerController::dataChanged, this, &ReportsPage::refresh);

    m_grouping->setCurrentIndex(1);   // monthly by default
    refresh();
}

void ReportsPage::refresh()
{
    const std::vector<Sale> sales = ReportService::filterByDateRange(m_controller->sales(), m_range->from(), m_range->to());
    const TrendGrouping grouping = m_grouping->currentIndex() == 0 ? TrendGrouping::Daily : TrendGrouping::Monthly;
    m_rangeNote->setText(QString("%1  ·  %2 transaction(s) in this period")
                             .arg(m_range->description(), Format::number(static_cast<long long>(sales.size()))));

    // Summary
    const SalesSummary summary = ReportService::summarize(sales);
    m_statValues[0]->setText(Format::pkr(summary.totalRevenueCents));
    m_statValues[1]->setText(Format::number(summary.transactionCount));
    m_statValues[2]->setText(Format::number(summary.totalUnits));
    m_statValues[3]->setText(Format::pkr(summary.averageTransactionCents));
    m_statValues[4]->setText(summary.hasHighest ? Format::pkr(summary.highestTransaction.totalCents()) : "-");
    const std::vector<RevenuePoint> trend = ReportService::revenueTrend(sales, grouping);
    m_statNotes[0]->setText(trend.empty() ? QString()
                                          : QString("Across %1 %2").arg(trend.size()).arg(grouping == TrendGrouping::Daily ? "day(s) with sales" : "month(s)"));
    m_statNotes[1]->setText(summary.transactionCount > 0 && !trend.empty()
                                ? QString("%1 per %2 on average")
                                      .arg(static_cast<double>(summary.transactionCount) / static_cast<double>(trend.size()), 0, 'f', 1)
                                      .arg(grouping == TrendGrouping::Daily ? "day" : "month")
                                : QString());
    m_statNotes[2]->setText(summary.transactionCount > 0
                                ? QString("%1 per transaction").arg(static_cast<double>(summary.totalUnits) / summary.transactionCount, 0, 'f', 1)
                                : QString());
    m_statNotes[3]->setText("Revenue ÷ transactions");
    m_statNotes[4]->setText(summary.hasHighest ? QString("#%1 · %2")
                                                     .arg(summary.highestTransaction.id)
                                                     .arg(Format::qs(summary.highestTransaction.item))
                                               : QString());

    // Trend chart (with empty days/months shown as zero)
    const std::string from = m_range->from().empty() ? ReportService::earliestDate(sales) : m_range->from();
    const std::string to = m_range->to().empty() ? ReportService::latestDate(sales) : m_range->to();
    ChartFactory::setChart(m_trendChart, sales.empty() ? ChartFactory::emptyMessage("No sales in this period")
                                                       : ChartFactory::revenueTrend(
                                                             ReportService::revenueTrendFilled(sales, grouping, from, to), grouping));

    // Payment comparison
    const PaymentBreakdown payments = ReportService::paymentBreakdown(sales);
    ChartFactory::setChart(m_paymentChart, ChartFactory::paymentColumns(payments));
    m_paymentTable->setRowCount(3);
    for (int i = 0; i < 3; ++i) {
        const MethodTotal& m = payments.methods[static_cast<std::size_t>(i)];
        setCell(m_paymentTable, i, 0, Format::qs(paymentMethodToString(m.method)), false);
        m_paymentTable->item(i, 0)->setForeground(Theme::paymentColor(m.method));
        setCell(m_paymentTable, i, 1, Format::number(m.transactionCount));
        setCell(m_paymentTable, i, 2, Format::amount(m.revenueCents));
        setCell(m_paymentTable, i, 3, QString("%1%").arg(m.percentOfRevenue, 0, 'f', 2));
    }

    refreshTopItemsChart();

    // Sales by period (newest first)
    m_periodTable->setRowCount(static_cast<int>(trend.size()));
    for (int i = 0; i < static_cast<int>(trend.size()); ++i) {
        const RevenuePoint& p = trend[trend.size() - 1 - static_cast<std::size_t>(i)];
        setCell(m_periodTable, i, 0,
                grouping == TrendGrouping::Daily ? Format::displayDate(p.period) : Format::displayMonth(p.period), false);
        setCell(m_periodTable, i, 1, Format::number(p.transactionCount));
        setCell(m_periodTable, i, 2, Format::number(p.units));
        setCell(m_periodTable, i, 3, Format::amount(p.revenueCents));
    }

    // Quantity versus revenue per item
    const std::vector<ItemTotal> items = ReportService::bestSellingItems(sales);
    m_itemsTable->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const ItemTotal& item = items[static_cast<std::size_t>(i)];
        const double share = summary.totalRevenueCents > 0
                                 ? 100.0 * static_cast<double>(item.revenueCents) / static_cast<double>(summary.totalRevenueCents)
                                 : 0.0;
        // Average price actually paid per unit, rounded to the nearest cent
        const Cents averagePrice = item.quantity > 0 ? (item.revenueCents + item.quantity / 2) / item.quantity : 0;
        setCell(m_itemsTable, i, 0, QString("%1.  %2").arg(i + 1).arg(Format::qs(item.name)), false);
        setCell(m_itemsTable, i, 1, Format::number(item.quantity));
        setCell(m_itemsTable, i, 2, Format::amount(item.revenueCents));
        setCell(m_itemsTable, i, 3, QString("%1%").arg(share, 0, 'f', 1));
        setCell(m_itemsTable, i, 4, Format::amount(averagePrice));
    }
}

void ReportsPage::refreshTopItemsChart()
{
    const std::vector<Sale> sales = ReportService::filterByDateRange(m_controller->sales(), m_range->from(), m_range->to());
    const bool byRevenue = m_itemsByRevenue->isChecked();
    ChartFactory::setChart(m_itemsChart, ChartFactory::topItems(byRevenue ? ReportService::topItemsByRevenue(sales)
                                                                          : ReportService::bestSellingItems(sales),
                                                                byRevenue, 8));
}

void ReportsPage::exportReport()
{
    const std::vector<Sale> sales = ReportService::filterByDateRange(m_controller->sales(), m_range->from(), m_range->to());
    const QString suggested = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                              + QString("/sales_report_%1.csv").arg(QDate::currentDate().toString("yyyy-MM-dd"));
    const QString path = QFileDialog::getSaveFileName(this, "Export report", suggested, "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QString error;
    const TrendGrouping grouping = m_grouping->currentIndex() == 0 ? TrendGrouping::Daily : TrendGrouping::Monthly;
    if (!m_controller->exportReport(path, sales, Format::qs(m_range->from()), Format::qs(m_range->to()), grouping, error)) {
        QMessageBox::critical(this, "Export failed", error);
        return;
    }
    Toast::show(window(), QString("Report saved to %1").arg(QFileInfo(path).fileName()));
}

void ReportsPage::exportTransactions()
{
    const std::vector<Sale> sales = ReportService::filterByDateRange(m_controller->sales(), m_range->from(), m_range->to());
    if (sales.empty()) {
        Toast::show(window(), "There are no transactions in this period.", Toast::Info);
        return;
    }
    const QString suggested = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/sales_export.csv";
    const QString path = QFileDialog::getSaveFileName(this, "Export transactions", suggested, "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QString error;
    if (!m_controller->exportSales(path, sales, error)) {
        QMessageBox::critical(this, "Export failed", error);
        return;
    }
    Toast::show(window(), QString("Exported %1 transaction(s) to %2").arg(sales.size()).arg(QFileInfo(path).fileName()));
}
