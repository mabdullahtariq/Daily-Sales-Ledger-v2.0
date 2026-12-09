#include "ui/ScreenshotTool.h"

#include <QApplication>
#include <QDate>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>

#include "storage/AppSettings.h"
#include "ui/LedgerController.h"
#include "ui/MainWindow.h"
#include "ui/dialogs/FirstRunDialog.h"
#include "ui/dialogs/ImportDialog.h"
#include "ui/dialogs/TransactionDialog.h"
#include "ui/widgets/ChartFactory.h"
#include "ui/widgets/DateRangeBar.h"

namespace ScreenshotTool {

namespace {

// Lets Qt finish layouts and painting before a picture is taken
void settle(int milliseconds = 250)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
    QApplication::processEvents();
}

bool save(QWidget* widget, const QString& folder, const QString& name)
{
    settle();
    const QString path = QDir(folder).filePath(name + ".png");
    const bool ok = widget->grab().save(path);
    std::cout << (ok ? "saved " : "FAILED ") << path.toStdString() << "\n";
    return ok;
}

} // namespace

int run(const QString& outputFolder)
{
    QDir().mkpath(outputFolder);
    QTemporaryDir temp(QDir::tempPath() + "/SalesLedgerDemo-XXXXXX");   // deleted automatically at the end
    if (!temp.isValid()) return 1;

    // Pictures that do not change from one run to the next
    ChartFactory::setAnimationsEnabled(false);
    DateRangeBar::setReferenceDate(QDate(2026, 12, 8));

    AppSettings settings(QDir(temp.path()).filePath("config/settings.ini").toStdString());
    settings.setDataFilePath(QDir(temp.path()).filePath("Documents/DailySalesLedger/sales.csv").toStdString());
    LedgerController controller(settings);
    LoadReport report;
    controller.openConfiguredFile(report);

    MainWindow window(&controller);
    window.resize(1440, 900);
    window.show();
    int failures = 0;

    // 1. First launch: welcome dialog and the empty dashboard
    {
        FirstRunDialog welcome(&controller, &window);
        welcome.show();
        failures += save(&welcome, outputFolder, "07-first-run") ? 0 : 1;
        welcome.close();
    }
    window.showPage(MainWindow::Dashboard);
    failures += save(&window, outputFolder, "08-empty-dashboard") ? 0 : 1;

    // 2. Load the sample data
    int added = 0;
    QString error;
    controller.commitImport(controller.prepareSampleImport(), added, error);
    controller.markFirstRunCompleted();

    window.showPage(MainWindow::Dashboard);
    window.resize(1440, 1210);   // the whole dashboard in one picture
    failures += save(&window, outputFolder, "01-dashboard") ? 0 : 1;
    window.resize(1440, 900);
    window.showPage(MainWindow::Transactions);
    failures += save(&window, outputFolder, "02-transactions") ? 0 : 1;

    window.showPage(MainWindow::Reports);
    window.resize(1440, 1660);   // the whole report page in one picture
    failures += save(&window, outputFolder, "03-reports") ? 0 : 1;
    window.resize(1440, 900);
    window.showPage(MainWindow::Settings);
    failures += save(&window, outputFolder, "04-settings") ? 0 : 1;
    window.showPage(MainWindow::About);
    failures += save(&window, outputFolder, "09-about") ? 0 : 1;

    // 3. Dialogs
    {
        TransactionDialog dialog(&controller, &window);
        dialog.show();
        failures += save(&dialog, outputFolder, "05-add-transaction") ? 0 : 1;
        dialog.close();
    }
    {
        // An Excel-style file with some problems, to show the import check
        const QString csvPath = QDir(temp.path()).filePath("from_excel.csv");
        QFile csv(csvPath);
        if (csv.open(QIODevice::WriteOnly)) {
            csv.write("SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod\r\n"
                      "5001,2026-12-09,Doodh Patti Chai,4,120.00,Cash\r\n"
                      "5002,2026-12-09,\"Club Sandwich, with Fries\",2,850.00,Card\r\n"
                      "5003,2026-12-09,Chicken Biryani,3,650.00,Other\r\n"
                      "5004,09/12/2026,Cold Coffee,2,480.00,Card\r\n"
                      "5005,2026-12-09,Masala Fries,0,380.00,Cash\r\n"
                      "1001,2026-12-09,Kashmiri Chai,1,250.00,Cash\r\n"
                      "5006,2026-12-09,Cheesecake Slice,1,690.999,Card\r\n"
                      "5007,2026-12-09,Paratha Roll,2,450.00,Cheque\r\n");
            csv.close();
        }
        ImportDialog dialog(&controller, csvPath, &window);
        dialog.show();
        failures += save(&dialog, outputFolder, "06-import-check") ? 0 : 1;
        dialog.close();
    }

    std::cout << (failures == 0 ? "All screenshots saved.\n" : "Some screenshots failed.\n");
    return failures == 0 ? 0 : 1;
}

} // namespace ScreenshotTool
