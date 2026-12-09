#pragma once

// The Reports page. Choose a date range (a single day, a month, a custom
// range...) and a grouping (daily or monthly); everything below updates:
//   - transaction summary (revenue, transactions, units, average, highest sale)
//   - revenue trend chart
//   - payment-method comparison (chart + table)
//   - product performance: top items by quantity or revenue (chart)
//   - breakdown per day/month, and quantity-versus-revenue per item (tables)
// "Export report" saves all of it as one CSV that opens in Excel.

#include <QWidget>

class DateRangeBar;
class LedgerController;
class QChartView;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class ReportsPage : public QWidget {
    Q_OBJECT

public:
    explicit ReportsPage(LedgerController* controller, QWidget* parent = nullptr);

    DateRangeBar* dateRange() const { return m_range; }
    QLabel* revenueValue() const { return m_statValues[0]; }
    QTableWidget* itemsTable() const { return m_itemsTable; }

public slots:
    void refresh();
    void exportReport();
    void exportTransactions();

private:
    void refreshTopItemsChart();

    LedgerController* m_controller;
    DateRangeBar* m_range = nullptr;
    QComboBox* m_grouping = nullptr;
    QLabel* m_rangeNote = nullptr;

    QLabel* m_statValues[5] = {};
    QLabel* m_statNotes[5] = {};

    QChartView* m_trendChart = nullptr;
    QChartView* m_paymentChart = nullptr;
    QTableWidget* m_paymentTable = nullptr;
    QChartView* m_itemsChart = nullptr;
    QPushButton* m_itemsByQuantity = nullptr;
    QPushButton* m_itemsByRevenue = nullptr;
    QTableWidget* m_periodTable = nullptr;
    QLabel* m_periodTitle = nullptr;
    QTableWidget* m_itemsTable = nullptr;
};
