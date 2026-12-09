// Automatic tests for the desktop app, run without a screen
// (ctest starts them with "-platform offscreen").
//
// They check that what the user SEES matches the stored data:
// dashboard KPI cards, the transactions table filters and summary,
// the reports page, and that everything updates after a change.

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "storage/AppSettings.h"
#include "ui/LedgerController.h"
#include "ui/MainWindow.h"
#include "ui/models/SalesFilterProxyModel.h"
#include "ui/models/SalesTableModel.h"
#include "ui/pages/DashboardPage.h"
#include "ui/pages/ReportsPage.h"
#include "ui/pages/TransactionsPage.h"
#include "ui/widgets/ChartFactory.h"
#include "ui/widgets/KpiCard.h"

namespace {
Sale makeSale(int id, const std::string& date, const std::string& item, int qty, Cents price, PaymentMethod m)
{
    Sale s;
    s.id = id;
    s.date = date;
    s.item = item;
    s.quantity = qty;
    s.unitPriceCents = price;
    s.method = m;
    return s;
}
} // namespace

class GuiTests : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_temp;
    std::unique_ptr<LedgerController> m_controller;
    std::unique_ptr<MainWindow> m_window;

    QString dataFile() const { return m_temp.filePath("Documents/DailySalesLedger/sales.csv"); }
    AppSettings makeSettings() const
    {
        AppSettings settings(m_temp.filePath("config/settings.ini").toStdString());
        settings.setDataFilePath(dataFile().toStdString());
        return settings;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_temp.isValid());
        ChartFactory::setAnimationsEnabled(false);
        m_controller = std::make_unique<LedgerController>(makeSettings());
        LoadReport report;
        QVERIFY(m_controller->openConfiguredFile(report));
        m_window = std::make_unique<MainWindow>(m_controller.get());
        m_window->show();
    }

    void emptyLedgerShowsZeros()
    {
        DashboardPage* dashboard = m_window->dashboardPage();
        QCOMPARE(dashboard->revenueCard()->value(), QString("PKR 0.00"));
        QCOMPARE(dashboard->transactionsCard()->value(), QString("0"));
        QCOMPARE(dashboard->averageCard()->value(), QString("PKR 0.00"));
        QCOMPARE(m_window->transactionsPage()->proxy()->rowCount(), 0);
    }

    void dashboardMatchesImportedData()
    {
        // The parity dataset: the original program reported PKR 8569.98, 51 units, average 857.00
        ImportPlan plan;
        QString error;
        QVERIFY(m_controller->prepareImport(QString(TEST_DATA_DIR) + "/parity_sales.csv", DateOrder::YearMonthDay, plan, error));
        int added = 0;
        QVERIFY(m_controller->commitImport(plan, added, error));
        QCOMPARE(added, 10);

        DashboardPage* dashboard = m_window->dashboardPage();
        QCOMPARE(dashboard->revenueCard()->value(), QString("PKR 8,569.98"));
        QCOMPARE(dashboard->transactionsCard()->value(), QString("10"));
        QCOMPARE(dashboard->unitsCard()->value(), QString("51"));
        QCOMPARE(dashboard->averageCard()->value(), QString("PKR 857.00"));
    }

    void dashboardUpdatesAfterAddEditDelete()
    {
        QString error;
        QVERIFY(m_controller->addSale(makeSale(11, "2025-12-11", "Tea", 2, 8000, PaymentMethod::Cash), error));
        DashboardPage* dashboard = m_window->dashboardPage();
        QCOMPARE(dashboard->revenueCard()->value(), QString("PKR 8,729.98"));
        QCOMPARE(dashboard->transactionsCard()->value(), QString("11"));

        Sale edited = *m_controller->ledger().findSale(11);
        edited.quantity = 10;
        QVERIFY(m_controller->updateSale(edited, error));
        QCOMPARE(dashboard->revenueCard()->value(), QString("PKR 9,369.98"));

        QVERIFY(m_controller->removeSales({11}, error));
        QCOMPARE(dashboard->revenueCard()->value(), QString("PKR 8,569.98"));
        QCOMPARE(dashboard->unitsCard()->value(), QString("51"));

        // A duplicate ID is refused and nothing changes on screen
        QVERIFY(!m_controller->addSale(makeSale(1, "2025-12-11", "Tea", 2, 8000, PaymentMethod::Cash), error));
        QVERIFY(error.contains("already exists"));
        QCOMPARE(dashboard->transactionsCard()->value(), QString("10"));
    }

    void transactionFiltersAndSummary()
    {
        TransactionsPage* page = m_window->transactionsPage();
        QCOMPARE(page->proxy()->rowCount(), 10);

        page->searchBox()->setText("TEA");                       // item search ignores case
        QCOMPARE(page->proxy()->rowCount(), 2);
        QVERIFY(page->summaryLabel()->text().contains("Showing 2 of 10"));
        QVERIFY(page->summaryLabel()->text().contains("PKR 1,200.00"));

        page->searchBox()->setText("#8");                        // search by Sales ID
        QCOMPARE(page->proxy()->rowCount(), 1);

        page->searchBox()->clear();
        page->methodFilter()->setCurrentIndex(2);                // Card
        QCOMPARE(page->proxy()->rowCount(), 4);
        QVERIFY(page->summaryLabel()->text().contains("PKR 4,649.98"));

        page->proxy()->setDateRange("2025-12-01", "2025-12-31"); // Card in December
        QCOMPARE(page->proxy()->rowCount(), 2);

        page->clearFilters();
        QCOMPARE(page->proxy()->rowCount(), 10);
        QVERIFY(!page->proxy()->hasActiveFilters());
    }

    void sortingUsesRealValues()
    {
        SalesFilterProxyModel* proxy = m_window->transactionsPage()->proxy();
        proxy->sort(SalesTableModel::TotalColumn, Qt::DescendingOrder);
        QCOMPARE(proxy->index(0, SalesTableModel::IdColumn).data(SalesTableModel::SaleIdRole).toInt(), 8);   // 1,800.00
        proxy->sort(SalesTableModel::IdColumn, Qt::AscendingOrder);
        QCOMPARE(proxy->index(9, SalesTableModel::IdColumn).data(SalesTableModel::SaleIdRole).toInt(), 10);  // 10 after 9
        proxy->sort(SalesTableModel::DateColumn, Qt::DescendingOrder);
        QCOMPARE(proxy->index(0, SalesTableModel::IdColumn).data(SalesTableModel::SaleIdRole).toInt(), 10);  // newest
    }

    void reportsPageMatchesData()
    {
        ReportsPage* reports = m_window->reportsPage();
        QCOMPARE(reports->revenueValue()->text(), QString("PKR 8,569.98"));
        QCOMPARE(reports->itemsTable()->rowCount(), 8);
        QVERIFY(reports->itemsTable()->item(0, 0)->text().contains("Tea"));
        QCOMPARE(reports->itemsTable()->item(0, 1)->text(), QString("15"));
    }

    void dataSurvivesRestart()
    {
        LedgerController restarted(makeSettings());
        LoadReport report;
        QVERIFY(restarted.openConfiguredFile(report));
        QCOMPARE(report.loadedCount, 10);
        MainWindow second(&restarted);
        QCOMPARE(second.dashboardPage()->revenueCard()->value(), QString("PKR 8,569.98"));
    }

    void pageNavigationWorks()
    {
        for (int page = MainWindow::Dashboard; page <= MainWindow::About; ++page) {
            m_window->showPage(static_cast<MainWindow::Page>(page));
            QVERIFY(m_window->findChild<QLabel*>("PageTitle")->text().length() > 0);
        }
        QVERIFY(m_window->findChild<QLabel*>("StatusPill")->text().contains("All changes saved"));
    }

    void cleanupTestCase()
    {
        m_window.reset();
        m_controller.reset();
    }
};

QTEST_MAIN(GuiTests)
#include "gui_tests.moc"
