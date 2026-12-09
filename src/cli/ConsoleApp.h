#pragma once

// The console (terminal) front end.
//
// It offers the same 13 menu options as the original program, with the same
// wording, but contains no business rules of its own: every action is passed
// to LedgerService, exactly like the desktop app does. This class only reads
// what the user types and prints the results.

#include <string>

#include "services/LedgerService.h"

class ConsoleApp {
public:
    explicit ConsoleApp(std::string dataFilePath);

    // Runs the menu until the user chooses Exit. Returns the program exit code.
    int run();

private:
    // Menu options 1-12 (13 is Exit)
    void addRecord();
    void viewRecords();
    void updateRecord();
    void deleteRecord();
    void searchRecords();
    void importFromCsv();
    void exportToCsv();
    void salesSummary();
    void dailySalesReport();
    void monthlySalesReport();
    void bestSellingItemReport();
    void paymentMethodReport();

    void showMenu() const;
    void printPeriodReport(const std::string& periodName, const std::string& period);

    // Shows 'prompt' and reads one line (returns "" when input has ended)
    std::string readLine(const std::string& prompt);
    bool askYesNo(const std::string& prompt);

    std::string m_dataFilePath;
    LedgerService m_service;
    bool m_inputEnded = false;
};
