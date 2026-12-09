// Entry point of the Daily Sales Ledger desktop application.
//
// Start-up sequence:
//   1. apply the dark theme
//   2. read the settings (which data file to use)
//   3. open the data file through LedgerController -> LedgerService
//   4. show the main window, report any load problems
//   5. on the very first run, show the welcome dialog
//
// Developer option:  DailySalesLedger --screenshots <folder>
//   renders every page with the sample data into PNG files (used for the README).

#include <QApplication>
#include <QTimer>

#include "storage/AppSettings.h"
#include "ui/AppInfo.h"
#include "ui/LedgerController.h"
#include "ui/MainWindow.h"
#include "ui/ScreenshotTool.h"
#include "ui/Theme.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(AppInfo::kName);
    QApplication::setApplicationVersion(AppInfo::kVersion);
    QApplication::setOrganizationName("DailySalesLedger");
    Theme::apply(app);

    const QStringList args = QApplication::arguments();
    const int screenshotArg = static_cast<int>(args.indexOf("--screenshots"));
    if (screenshotArg >= 0 && screenshotArg + 1 < args.size()) {
        return ScreenshotTool::run(args.at(screenshotArg + 1));
    }

    AppSettings settings;   // %APPDATA%\DailySalesLedger\settings.ini (shared with the console app)
    settings.load();

    LedgerController controller(settings);
    LoadReport report;
    const bool loaded = controller.openConfiguredFile(report);

    MainWindow window(&controller);
    window.show();

    // Dialogs are shown once the window is on screen
    QTimer::singleShot(0, &window, [&window, &report, loaded]() {
        window.reportStartupLoad(report, loaded);
        window.runFirstRunIfNeeded();
    });
    return app.exec();
}
