// Entry point of the console version of Daily Sales Ledger.
//
// Usage:
//   ledger_console                 uses the same data file as the desktop app
//   ledger_console --file my.csv   uses another data file
//   ledger_console --help

#include <iostream>
#include <string>

#include "cli/ConsoleApp.h"
#include "storage/AppSettings.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    // Let the Windows console show UTF-8 text (Urdu, accents, the PKR sign...)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::string dataFile;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--file" || arg == "-f") && i + 1 < argc) {
            dataFile = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Daily Sales Ledger (console)\n\n"
                      << "  ledger_console                 use the data file chosen in the desktop app\n"
                      << "                                 (default: Documents/DailySalesLedger/sales.csv)\n"
                      << "  ledger_console --file <path>   use another CSV data file\n";
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << " (try --help)\n";
            return 1;
        }
    }

    if (dataFile.empty()) {
        AppSettings settings;   // shared with the desktop app
        settings.load();
        dataFile = settings.dataFilePath();
    }

    ConsoleApp app(dataFile);
    return app.run();
}
