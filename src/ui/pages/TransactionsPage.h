#pragma once

// The Transactions page: the full list of sales with
//   - search (item name or Sales ID), payment-method filter, date filter
//   - sorting by clicking any column header
//   - Add / Edit / Delete (with confirmation) / Refresh / Export view
//   - a summary of the rows currently shown
// Keyboard: Ctrl+N add, Enter or double-click edit, Delete key delete,
// Ctrl+F search, F5 reload from disk.

#include <QWidget>
#include <vector>

class DateRangeBar;
class LedgerController;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableView;
class SalesFilterProxyModel;
class SalesTableModel;

class TransactionsPage : public QWidget {
    Q_OBJECT

public:
    explicit TransactionsPage(LedgerController* controller, QWidget* parent = nullptr);

    // Exposed for the automatic GUI tests
    SalesFilterProxyModel* proxy() const { return m_proxy; }
    QLineEdit* searchBox() const { return m_search; }
    QComboBox* methodFilter() const { return m_method; }
    QLabel* summaryLabel() const { return m_summary; }

public slots:
    void addTransaction();
    void editSelected();
    void deleteSelected();
    void reloadFromDisk();
    void exportView();
    void focusSearch();
    void clearFilters();
    void refresh();

private:
    std::vector<int> selectedIds() const;
    void updateFilters();
    void updateSummary();
    void updateButtons();
    void selectSale(int id);

    LedgerController* m_controller;
    SalesTableModel* m_model = nullptr;
    SalesFilterProxyModel* m_proxy = nullptr;

    QLineEdit* m_search = nullptr;
    QComboBox* m_method = nullptr;
    DateRangeBar* m_range = nullptr;
    QPushButton* m_clearFilters = nullptr;
    QPushButton* m_editButton = nullptr;
    QPushButton* m_deleteButton = nullptr;
    QTableView* m_table = nullptr;
    QStackedWidget* m_tableStack = nullptr;
    QLabel* m_emptyTitle = nullptr;
    QLabel* m_emptyText = nullptr;
    QPushButton* m_emptyAction = nullptr;
    QLabel* m_summary = nullptr;
};
