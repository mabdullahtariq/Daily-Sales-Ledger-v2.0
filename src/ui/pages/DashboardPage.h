#pragma once

// The Dashboard: an overview of the business.
//   - 4 KPI cards (revenue, transactions, units, average sale)
//   - revenue chart (daily or monthly)
//   - payment method doughnut with amounts
//   - best-selling items (by quantity or by revenue)
//   - the most recent transactions
// The date filter at the top applies to everything except "Recent
// transactions". Every number comes from ReportService, which works on the
// records stored in sales.csv - nothing is hard-coded.

#include <QWidget>

class DateRangeBar;
class KpiCard;
class LedgerController;
class QChartView;
class QFrame;
class QLabel;
class QPushButton;
class QTableView;
class QVBoxLayout;
class RankedList;
class SalesTableModel;

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(LedgerController* controller, QWidget* parent = nullptr);

    // Exposed for the automatic GUI tests
    KpiCard* revenueCard() const { return m_revenue; }
    KpiCard* transactionsCard() const { return m_transactions; }
    KpiCard* unitsCard() const { return m_units; }
    KpiCard* averageCard() const { return m_average; }
    DateRangeBar* dateRange() const { return m_range; }

public slots:
    void refresh();

signals:
    void addTransactionRequested();
    void importRequested();
    void showTransactionsRequested();

private:
    QWidget* buildPaymentLegendRow(const QString& name, const QColor& color, QLabel*& amount, QLabel*& share);
    void refreshBestSellers();

    LedgerController* m_controller;
    DateRangeBar* m_range = nullptr;
    QFrame* m_emptyBanner = nullptr;
    QLabel* m_periodNote = nullptr;

    KpiCard* m_revenue = nullptr;
    KpiCard* m_transactions = nullptr;
    KpiCard* m_units = nullptr;
    KpiCard* m_average = nullptr;

    QChartView* m_revenueChart = nullptr;
    QPushButton* m_dailyButton = nullptr;
    QPushButton* m_monthlyButton = nullptr;

    QChartView* m_paymentChart = nullptr;
    QLabel* m_paymentAmount[3] = {};
    QLabel* m_paymentShare[3] = {};
    QLabel* m_paymentTotal = nullptr;

    RankedList* m_bestSellers = nullptr;
    QPushButton* m_byQuantity = nullptr;
    QPushButton* m_byRevenue = nullptr;

    SalesTableModel* m_recentModel = nullptr;
    QTableView* m_recentTable = nullptr;
    QLabel* m_recentEmpty = nullptr;
};
