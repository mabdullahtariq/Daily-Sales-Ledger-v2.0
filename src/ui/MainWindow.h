#pragma once

// The application window: a sidebar on the left, a header with the page
// title and the save status, and the five pages in a QStackedWidget
// (only one page is visible at a time).

#include <QMainWindow>

class AboutPage;
class DashboardPage;
class LedgerController;
class QLabel;
class QPushButton;
class QStackedWidget;
class ReportsPage;
class SettingsPage;
class TransactionsPage;
struct LoadReport;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum Page { Dashboard, Transactions, Reports, Settings, About };

    explicit MainWindow(LedgerController* controller, QWidget* parent = nullptr);

    void showPage(Page page);
    // Shows the welcome dialog the first time the app runs
    void runFirstRunIfNeeded();
    // Explains load problems found at start-up (skipped rows, unreadable file)
    void reportStartupLoad(const LoadReport& report, bool loadedOk);

    DashboardPage* dashboardPage() const { return m_dashboard; }
    TransactionsPage* transactionsPage() const { return m_transactions; }
    ReportsPage* reportsPage() const { return m_reports; }
    SettingsPage* settingsPage() const { return m_settings; }

private:
    QWidget* buildSidebar();
    QWidget* buildHeader();
    void updateStatus();
    void newTransaction();

    LedgerController* m_controller;
    QStackedWidget* m_stack = nullptr;
    QList<QPushButton*> m_navButtons;
    QLabel* m_title = nullptr;
    QLabel* m_subtitle = nullptr;
    QLabel* m_statusPill = nullptr;
    QLabel* m_sidebarStatusDot = nullptr;
    QLabel* m_sidebarStatusText = nullptr;
    QLabel* m_sidebarStatusDetail = nullptr;

    DashboardPage* m_dashboard = nullptr;
    TransactionsPage* m_transactions = nullptr;
    ReportsPage* m_reports = nullptr;
    SettingsPage* m_settings = nullptr;
    AboutPage* m_about = nullptr;
};
