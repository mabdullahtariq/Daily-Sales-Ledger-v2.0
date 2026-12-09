#include "ui/pages/DashboardPage.h"

#include <QButtonGroup>
#include <QChartView>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTableView>
#include <QVBoxLayout>
#include <set>

#include "core/ReportService.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/Theme.h"
#include "ui/models/SalesTableModel.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/ChartFactory.h"
#include "ui/widgets/DateRangeBar.h"
#include "ui/widgets/KpiCard.h"
#include "ui/widgets/MethodPillDelegate.h"
#include "ui/widgets/RankedList.h"

namespace {

void setupCompactTable(QTableView* table)
{
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(40);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->setShowGrid(false);
    table->setAlternatingRowColors(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setHighlightSections(false);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

} // namespace

DashboardPage::DashboardPage(LedgerController* controller, QWidget* parent)
    : QWidget(parent), m_controller(controller)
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

    // ---- Filter row ----
    auto* filterRow = new QHBoxLayout;
    filterRow->setSpacing(10);
    m_periodNote = makeLabel(QString(), "muted");
    filterRow->addWidget(m_periodNote, 1);
    filterRow->addWidget(makeLabel("Period", "muted"));
    m_range = new DateRangeBar;
    filterRow->addWidget(m_range);
    layout->addLayout(filterRow);

    // ---- Empty state (only when there are no records at all) ----
    m_emptyBanner = new Card;
    {
        auto* row = new QHBoxLayout;
        row->setSpacing(16);
        auto* icon = new QLabel;
        icon->setPixmap(Icons::pixmap("receipt", Theme::kAccent, 40));
        row->addWidget(icon);
        auto* text = new QVBoxLayout;
        text->addWidget(makeLabel("No transactions yet", "emptyTitle"));
        QLabel* hint = makeLabel("Add your first sale, or import the sales.csv from the original program "
                                 "(or any Excel CSV) to see your business at a glance.",
                                 "muted");
        hint->setWordWrap(true);
        text->addWidget(hint);
        row->addLayout(text, 1);
        auto* importButton = new QPushButton("Import CSV");
        importButton->setIcon(Icons::get("import", QColor("#DCE2EC")));
        auto* addButton = new QPushButton("Add transaction");
        addButton->setProperty("variant", "primary");
        addButton->setIcon(Icons::get("plus", Qt::white));
        row->addWidget(importButton);
        row->addWidget(addButton);
        static_cast<Card*>(m_emptyBanner)->body()->addLayout(row);
        connect(importButton, &QPushButton::clicked, this, &DashboardPage::importRequested);
        connect(addButton, &QPushButton::clicked, this, &DashboardPage::addTransactionRequested);
    }
    layout->addWidget(m_emptyBanner);

    // ---- KPI cards ----
    auto* kpis = new QGridLayout;
    kpis->setSpacing(16);
    m_revenue = new KpiCard("revenue", "Total Revenue", Theme::kAccent);
    m_transactions = new KpiCard("receipt", "Total Transactions", Theme::kTeal);
    m_units = new KpiCard("box", "Units Sold", Theme::kViolet);
    m_average = new KpiCard("average", "Average Transaction Value", Theme::kAmber);
    kpis->addWidget(m_revenue, 0, 0);
    kpis->addWidget(m_transactions, 0, 1);
    kpis->addWidget(m_units, 0, 2);
    kpis->addWidget(m_average, 0, 3);
    for (int c = 0; c < 4; ++c) kpis->setColumnStretch(c, 1);
    layout->addLayout(kpis);

    // ---- Revenue chart + payment methods ----
    auto* chartsRow = new QHBoxLayout;
    chartsRow->setSpacing(16);

    auto* revenueCard = new Card("Revenue", "Revenue over the selected period");
    std::vector<QPushButton*> grouping;
    revenueCard->headerActions()->addWidget(makeSegmented({"Daily", "Monthly"}, grouping, this));
    m_dailyButton = grouping[0];
    m_monthlyButton = grouping[1];
    m_dailyButton->setToolTip("Revenue per day");
    m_monthlyButton->setToolTip("Revenue per month");
    m_revenueChart = ChartFactory::createView();
    m_revenueChart->setFixedHeight(292);
    revenueCard->body()->addWidget(m_revenueChart);
    chartsRow->addWidget(revenueCard, 2);

    auto* paymentCard = new Card("Payment methods", "Share of revenue");
    m_paymentChart = ChartFactory::createView();
    m_paymentChart->setFixedHeight(176);
    paymentCard->body()->addWidget(m_paymentChart);
    const char* names[3] = {"Cash", "Card", "Other"};
    for (int i = 0; i < 3; ++i) {
        paymentCard->body()->addWidget(buildPaymentLegendRow(
            names[i], Theme::paymentColor(paymentMethodFromIndex(i)), m_paymentAmount[i], m_paymentShare[i]));
    }
    m_paymentTotal = makeLabel(QString(), "faint");
    paymentCard->body()->addWidget(m_paymentTotal);
    paymentCard->body()->addStretch();
    chartsRow->addWidget(paymentCard, 1);
    layout->addLayout(chartsRow);

    // ---- Best sellers + recent transactions ----
    auto* bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(16);

    auto* bestCard = new Card("Best-selling items", "Top 5 in the selected period");
    std::vector<QPushButton*> metric;
    bestCard->headerActions()->addWidget(makeSegmented({"Quantity", "Revenue"}, metric, this));
    m_byQuantity = metric[0];
    m_byRevenue = metric[1];
    m_bestSellers = new RankedList;
    bestCard->body()->addWidget(m_bestSellers);
    bottomRow->addWidget(bestCard, 1);

    auto* recentCard = new Card("Recent transactions", "The latest sales in your ledger");
    auto* viewAll = new QPushButton("View all");
    viewAll->setProperty("variant", "ghost");
    viewAll->setIcon(Icons::get("chevron", QColor("#AAB4C6")));
    viewAll->setLayoutDirection(Qt::RightToLeft);
    viewAll->setToolTip("Open the Transactions page (Ctrl+2)");
    recentCard->headerActions()->addWidget(viewAll);
    m_recentModel = new SalesTableModel(this);
    m_recentTable = new QTableView;
    m_recentTable->setModel(m_recentModel);
    setupCompactTable(m_recentTable);
    m_recentTable->setItemDelegateForColumn(SalesTableModel::MethodColumn, new MethodPillDelegate(m_recentTable));
    m_recentTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_recentTable->horizontalHeader()->setSectionResizeMode(SalesTableModel::ItemColumn, QHeaderView::Stretch);
    m_recentTable->setMinimumHeight(40 * 7 + 38);
    recentCard->body()->addWidget(m_recentTable);
    m_recentEmpty = makeLabel("Transactions you add will appear here.", "muted");
    m_recentEmpty->setAlignment(Qt::AlignCenter);
    recentCard->body()->addWidget(m_recentEmpty);
    bottomRow->addWidget(recentCard, 2);
    layout->addLayout(bottomRow);
    layout->addStretch();

    // ---- Connections ----
    connect(controller, &LedgerController::dataChanged, this, &DashboardPage::refresh);
    connect(m_range, &DateRangeBar::rangeChanged, this, &DashboardPage::refresh);
    connect(m_dailyButton, &QPushButton::toggled, this, &DashboardPage::refresh);
    connect(m_byQuantity, &QPushButton::toggled, this, &DashboardPage::refreshBestSellers);
    connect(viewAll, &QPushButton::clicked, this, &DashboardPage::showTransactionsRequested);

    m_monthlyButton->setChecked(true);
    refresh();
}

QWidget* DashboardPage::buildPaymentLegendRow(const QString& name, const QColor& color, QLabel*& amount, QLabel*& share)
{
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 2, 0, 2);
    layout->setSpacing(10);
    auto* dot = new QLabel;
    dot->setFixedSize(10, 10);
    dot->setStyleSheet(QString("background: %1; border-radius: 5px;").arg(color.name()));
    layout->addWidget(dot);
    layout->addWidget(new QLabel(name), 1);
    amount = new QLabel;
    amount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(amount);
    share = makeLabel(QString(), "muted");
    share->setMinimumWidth(52);
    share->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(share);
    return row;
}

void DashboardPage::refresh()
{
    const std::vector<Sale>& all = m_controller->sales();
    const std::vector<Sale> sales = ReportService::filterByDateRange(all, m_range->from(), m_range->to());

    m_emptyBanner->setVisible(all.empty());
    m_periodNote->setText(all.empty() ? QString("Showing: %1").arg(m_range->description())
                                      : QString("Showing %1 of %2 transactions  ·  %3")
                                            .arg(Format::number(static_cast<long long>(sales.size())),
                                                 Format::number(static_cast<long long>(all.size())),
                                                 m_range->description()));

    // KPI cards
    const SalesSummary summary = ReportService::summarize(sales);
    m_revenue->setValue(Format::pkr(summary.totalRevenueCents));
    m_revenue->setNote(summary.hasHighest
                           ? QString("Highest sale: %1 (#%2)")
                                 .arg(Format::pkr(summary.highestTransaction.totalCents()))
                                 .arg(summary.highestTransaction.id)
                           : QString("No sales in this period"));
    m_transactions->setValue(Format::number(summary.transactionCount));
    std::set<std::string> days;
    for (const Sale& s : sales) days.insert(s.date);
    m_transactions->setNote(QString("Over %1 trading day(s)").arg(days.size()));
    m_units->setValue(Format::number(summary.totalUnits));
    m_units->setNote(QString("%1 different item(s)").arg(ReportService::bestSellingItems(sales).size()));
    m_average->setValue(Format::pkr(summary.averageTransactionCents));
    m_average->setNote("Revenue ÷ number of transactions");

    // Revenue chart (gaps filled so days without sales show as zero)
    const TrendGrouping grouping = m_dailyButton->isChecked() ? TrendGrouping::Daily : TrendGrouping::Monthly;
    const std::string from = m_range->from().empty() ? ReportService::earliestDate(sales) : m_range->from();
    const std::string to = m_range->to().empty() ? ReportService::latestDate(sales) : m_range->to();
    ChartFactory::setChart(m_revenueChart,
                           sales.empty() ? ChartFactory::emptyMessage("No sales in this period")
                                         : ChartFactory::revenueTrend(
                                               ReportService::revenueTrendFilled(sales, grouping, from, to), grouping));

    // Payment methods
    const PaymentBreakdown payments = ReportService::paymentBreakdown(sales);
    ChartFactory::setChart(m_paymentChart, ChartFactory::paymentDonut(payments));
    for (int i = 0; i < 3; ++i) {
        m_paymentAmount[i]->setText(Format::pkr(payments.methods[static_cast<std::size_t>(i)].revenueCents));
        m_paymentShare[i]->setText(
            QString("%1%").arg(payments.methods[static_cast<std::size_t>(i)].percentOfRevenue, 0, 'f', 1));
    }
    m_paymentTotal->setText(QString("Total %1 from %2 transaction(s)")
                                .arg(Format::pkr(payments.totalRevenueCents), Format::number(summary.transactionCount)));

    refreshBestSellers();

    // Recent transactions (always the latest overall, not filtered)
    const std::vector<Sale> recent = ReportService::mostRecent(all, 7);
    m_recentModel->setSales(recent);
    m_recentTable->setVisible(!recent.empty());
    m_recentEmpty->setVisible(recent.empty());
}

void DashboardPage::refreshBestSellers()
{
    const std::vector<Sale> sales =
        ReportService::filterByDateRange(m_controller->sales(), m_range->from(), m_range->to());
    const bool byRevenue = m_byRevenue->isChecked();
    const std::vector<ItemTotal> items =
        byRevenue ? ReportService::topItemsByRevenue(sales) : ReportService::bestSellingItems(sales);

    std::vector<RankedList::Row> rows;
    for (std::size_t i = 0; i < items.size() && i < 5; ++i) {
        RankedList::Row row;
        row.name = Format::qs(items[i].name);
        row.value = byRevenue ? static_cast<double>(items[i].revenueCents) : static_cast<double>(items[i].quantity);
        row.valueText = byRevenue ? Format::pkr(items[i].revenueCents)
                                  : QString("%1 units").arg(Format::number(items[i].quantity));
        rows.push_back(row);
    }
    m_bestSellers->setRows(rows, "No items sold in this period");
}
