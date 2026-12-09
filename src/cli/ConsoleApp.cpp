#include "cli/ConsoleApp.h"

#include <iomanip>
#include <iostream>

#include "core/Money.h"
#include "core/ReportService.h"
#include "core/StringUtils.h"
#include "core/Validation.h"
#include "storage/FileIO.h"

namespace {

// ---------------------------------------------------------------
// Printing records in a table (the same layout as the original)
// ---------------------------------------------------------------
void printLine(int width = 85)
{
    std::cout << std::string(static_cast<std::size_t>(width), '-') << "\n";
}

void printTableHeader()
{
    printLine();
    std::cout << std::left << std::setw(9) << "SalesID" << std::setw(13) << "Date" << std::setw(16) << "Item"
              << std::setw(9) << "Qty" << std::setw(11) << "Price" << std::setw(11) << "Method"
              << std::setw(12) << "Total" << "\n";
    printLine();
}

void printSaleRow(const Sale& s)
{
    std::cout << std::left << std::setw(9) << s.id << std::setw(13) << s.date << std::setw(16) << s.item
              << std::setw(9) << s.quantity << std::setw(11) << formatAmount(s.unitPriceCents)
              << std::setw(11) << paymentMethodToString(s.method) << std::setw(12)
              << formatAmount(s.totalCents()) << "\n";
}

void printIssues(const std::vector<RowIssue>& issues, std::size_t maxShown = 10)
{
    for (std::size_t i = 0; i < issues.size() && i < maxShown; ++i) {
        std::cout << "  Line " << issues[i].lineNumber << ": " << issues[i].reason << "\n";
    }
    if (issues.size() > maxShown) std::cout << "  ... and " << issues.size() - maxShown << " more.\n";
}

} // namespace

ConsoleApp::ConsoleApp(std::string dataFilePath) : m_dataFilePath(std::move(dataFilePath)) {}

std::string ConsoleApp::readLine(const std::string& prompt)
{
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        m_inputEnded = true;   // keyboard input closed (Ctrl+Z / end of a piped file)
        return "";
    }
    return line;
}

bool ConsoleApp::askYesNo(const std::string& prompt)
{
    const std::string answer = toLowerAscii(trim(readLine(prompt)));
    return answer == "y" || answer == "yes";
}

int ConsoleApp::run()
{
    LoadReport report;
    const bool loaded = m_service.open(m_dataFilePath, report);
    std::cout << "Data file: " << m_dataFilePath << "\n";
    if (!loaded) {
        std::cout << "Error: " << report.error << "\n"
                  << "The program will run, but changes are disabled to protect your file.\n";
    } else if (!report.fileExisted) {
        std::cout << "No data file yet. It will be created when you add the first record.\n";
    } else {
        std::cout << "Loaded " << report.loadedCount << " record(s).\n";
        if (!report.issues.empty()) {
            std::cout << "Note: " << report.issues.size() << " row(s) could not be loaded:\n";
            printIssues(report.issues);
            std::cout << "A full copy of the original file was saved to:\n  " << report.safetyCopyPath << "\n";
        }
    }

    std::cout << "\nWelcome to Daily Sales Ledger\n"
              << "This program helps you manage your sales records\n\n";

    while (true) {
        showMenu();
        const std::string choice = trim(readLine("Enter your choice (1-13): "));
        if (m_inputEnded) break;   // input was closed, so stop instead of looping forever

        if (choice == "1") addRecord();
        else if (choice == "2") viewRecords();
        else if (choice == "3") updateRecord();
        else if (choice == "4") deleteRecord();
        else if (choice == "5") searchRecords();
        else if (choice == "6") importFromCsv();
        else if (choice == "7") exportToCsv();
        else if (choice == "8") salesSummary();
        else if (choice == "9") dailySalesReport();
        else if (choice == "10") monthlySalesReport();
        else if (choice == "11") bestSellingItemReport();
        else if (choice == "12") paymentMethodReport();
        else if (choice == "13") {
            std::cout << "Thank you for using Daily Sales Ledger. Goodbye!\n";
            break;
        } else {
            std::cout << "Invalid choice. Please enter a number from 1 to 13.\n\n";
        }
    }
    return 0;
}

void ConsoleApp::showMenu() const
{
    std::cout << "Please choose an option:\n"
              << "1. Add New Sales Record\n"
              << "2. View All Sales Records\n"
              << "3. Update Existing Record\n"
              << "4. Delete Sales Record\n"
              << "5. Search Records by Item\n"
              << "6. Import Data from Excel (CSV)\n"
              << "7. Export Data to Excel (CSV)\n"
              << "8. View Sales Summary\n"
              << "9. Daily Sales Report\n"
              << "10. Monthly Sales Report\n"
              << "11. Best-Selling Item Report\n"
              << "12. Payment Method Analysis\n"
              << "13. Exit Program\n"
              << std::string(40, '-') << "\n";
}

// Option 1
void ConsoleApp::addRecord()
{
    std::cout << "Adding a new sales record...\n";
    Sale sale;
    std::string error;

    // Each value is checked as soon as it is typed, like the original program
    if (!parseSalesId(readLine("Enter sales ID (next free: " + std::to_string(m_service.ledger().nextAvailableId())
                               + "): "),
                      sale.id, error)) {
        std::cout << error << "\n\n";
        return;
    }
    if (m_service.ledger().findSale(sale.id)) {
        std::cout << "A record with that Sales ID already exists.\n\n";
        return;
    }
    sale.date = trim(readLine("Enter sale date (YYYY-MM-DD): "));
    if (!validateDate(sale.date, error)) {
        std::cout << error << "\n\n";
        return;
    }
    sale.item = trim(readLine("Enter item name: "));
    if (!validateItemName(sale.item, error)) {
        std::cout << error << "\n\n";
        return;
    }
    if (!parseQuantity(readLine("Enter quantity: "), sale.quantity, error)
        || !parseUnitPrice(readLine("Enter unit price (PKR): "), sale.unitPriceCents, error)
        || !parseMethod(readLine("Enter payment method (Cash/Card/Other): "), sale.method, error)) {
        std::cout << error << "\n\n";
        return;
    }

    if (!m_service.addSale(sale, error)) {
        std::cout << error << "\n\n";
        return;
    }
    std::cout << "Sales record added successfully! Total: " << formatPKR(sale.totalCents()) << "\n\n";
}

// Option 2
void ConsoleApp::viewRecords()
{
    if (m_service.sales().empty()) {
        std::cout << "No sales records found yet.\n\n";
        return;
    }
    std::cout << "\nAll Sales Records (prices in PKR):\n";
    printTableHeader();
    for (const Sale& sale : m_service.sales()) printSaleRow(sale);
    printLine();
    std::cout << "\n";
}

// Option 3
void ConsoleApp::updateRecord()
{
    std::cout << "Updating a sales record...\n";
    int id = 0;
    std::string error;
    if (!parseSalesId(readLine("Enter the Sales ID you want to update: "), id, error)) {
        std::cout << error << "\n\n";
        return;
    }
    const Sale* current = m_service.ledger().findSale(id);
    if (!current) {
        std::cout << "No record found with that Sales ID.\n\n";
        return;
    }
    Sale updated = *current;   // a copy; the ledger is only changed by updateSale()

    std::cout << "\nCurrent record:\n";
    printTableHeader();
    printSaleRow(updated);
    printLine();

    std::cout << "What would you like to change?\n"
              << "1. Date\n2. Item Name\n3. Quantity\n4. Unit Price\n5. Payment Method\n6. Cancel\n";
    const std::string choice = trim(readLine("Please choose an option (1-6): "));

    bool valid = true;
    if (choice == "1") {
        updated.date = trim(readLine("Enter new date (YYYY-MM-DD): "));
        valid = validateDate(updated.date, error);
    } else if (choice == "2") {
        updated.item = trim(readLine("Enter new item name: "));
        valid = validateItemName(updated.item, error);
    } else if (choice == "3") {
        valid = parseQuantity(readLine("Enter new quantity: "), updated.quantity, error);
    } else if (choice == "4") {
        valid = parseUnitPrice(readLine("Enter new unit price (PKR): "), updated.unitPriceCents, error);
    } else if (choice == "5") {
        valid = parseMethod(readLine("Enter new payment method (Cash/Card/Other): "), updated.method, error);
    } else if (choice == "6") {
        std::cout << "Update cancelled.\n\n";
        return;
    } else {
        std::cout << "Invalid choice. Please select from 1 to 6.\n\n";
        return;
    }

    if (!valid || !m_service.updateSale(updated, error)) {
        std::cout << error << "\n\n";
        return;
    }
    std::cout << "Record updated successfully! The total amount is recalculated automatically.\n\n";
}

// Option 4
void ConsoleApp::deleteRecord()
{
    std::cout << "Deleting a sales record...\n";
    int id = 0;
    std::string error;
    if (!parseSalesId(readLine("Enter the Sales ID you want to delete: "), id, error)) {
        std::cout << error << "\n\n";
        return;
    }
    const Sale* sale = m_service.ledger().findSale(id);
    if (!sale) {
        std::cout << "No record found with that Sales ID.\n\n";
        return;
    }

    std::cout << "\nRecord to be deleted:\n";
    printTableHeader();
    printSaleRow(*sale);
    printLine();

    if (!askYesNo("Are you sure you want to delete this record? (Y/N): ")) {
        std::cout << "Deletion cancelled. The record was not deleted.\n\n";
        return;
    }
    if (!m_service.removeSale(id, error)) {
        std::cout << error << "\n\n";
        return;
    }
    std::cout << "Sales record deleted successfully!\n\n";
}

// Option 5
void ConsoleApp::searchRecords()
{
    const std::string search = trim(readLine("Enter item name to search for: "));
    if (search.empty()) {
        std::cout << "Please enter an item name to search.\n\n";
        return;
    }
    const std::vector<Sale> results = m_service.ledger().searchByItem(search);
    if (results.empty()) {
        std::cout << "No records found for '" << search << "'.\n\n";
        return;
    }
    std::cout << "\nSearch results for '" << search << "':\n";
    printTableHeader();
    for (const Sale& sale : results) printSaleRow(sale);
    printLine();
    std::cout << "Found " << results.size() << " record(s)\n\n";
}

// Option 6
void ConsoleApp::importFromCsv()
{
    std::cout << "Importing data from Excel...\n"
              << "In Excel, use File > Save As > CSV UTF-8 first.\n"
              << "Columns: SalesID, SalesDate, ItemName, Quantity, UnitPrice, PaymentMethod\n"
              << "The first row should be the heading row.\n";

    const std::string fileName = trim(readLine("Enter the CSV file name (or press Enter to cancel): "));
    if (fileName.empty()) {
        std::cout << "Import cancelled.\n\n";
        return;
    }
    const std::string order = trim(readLine(
        "Dates in the file: 1 = YYYY-MM-DD (default), 2 = DD/MM/YYYY, 3 = MM/DD/YYYY: "));
    const DateOrder dateOrder = order == "2" ? DateOrder::DayMonthYear
                                : order == "3" ? DateOrder::MonthDayYear
                                               : DateOrder::YearMonthDay;

    ImportPlan plan;
    std::string error;
    if (!m_service.prepareImport(fileName, dateOrder, plan, error)) {
        std::cout << error << " Check the name and the folder.\n\n";
        return;
    }

    int added = 0;
    if (!m_service.commitImport(plan, added, error)) {
        std::cout << error << "\nNo records were imported.\n\n";
        return;
    }

    std::cout << "Records imported: " << added << "\n"
              << "Rows skipped (invalid data): " << plan.issues.size() << "\n"
              << "Rows skipped (Sales ID already exists): " << plan.duplicateIds.size() << "\n"
              << "Total records now: " << m_service.sales().size() << "\n";
    if (!plan.issues.empty()) {
        std::cout << "Rows that were skipped:\n";
        printIssues(plan.issues);
    }
    std::cout << "\n";
}

// Option 7
void ConsoleApp::exportToCsv()
{
    std::string fileName = trim(readLine("Enter a file name, or press Enter for sales_export.csv: "));
    if (fileName.empty()) fileName = "sales_export.csv";

    if (FileIO::fileExists(fileName) && !askYesNo("'" + fileName + "' already exists. Replace it? (Y/N): ")) {
        std::cout << "Export cancelled.\n\n";
        return;
    }
    std::string error;
    if (!m_service.exportSales(fileName, m_service.sales(), error)) {
        std::cout << "Export failed: " << error << "\n\n";
        return;
    }
    std::cout << "Exported " << m_service.sales().size() << " record(s) to '" << fileName << "'.\n"
              << "You can now open this file in Excel.\n\n";
}

// Option 8
void ConsoleApp::salesSummary()
{
    if (m_service.sales().empty()) {
        std::cout << "No sales records found yet.\n\n";
        return;
    }
    const SalesSummary s = ReportService::summarize(m_service.sales());
    std::cout << "\nSales Summary\n" << std::string(50, '-') << "\n"
              << "Total revenue:              " << formatPKR(s.totalRevenueCents) << "\n"
              << "Total units sold:           " << s.totalUnits << "\n"
              << "Number of transactions:     " << s.transactionCount << "\n"
              << "Average transaction value:  " << formatPKR(s.averageTransactionCents) << "\n"
              << "Highest-value transaction:  Sales ID " << s.highestTransaction.id << " - "
              << s.highestTransaction.item << " (" << formatPKR(s.highestTransaction.totalCents()) << ")\n"
              << std::string(50, '-') << "\n\n";
}

void ConsoleApp::printPeriodReport(const std::string& periodName, const std::string& period)
{
    const PeriodReport report = ReportService::periodReport(m_service.sales(), period);
    if (report.sales.empty()) {
        std::cout << "No sales found for " << periodName << " " << period << ".\n\n";
        return;
    }
    std::cout << "\nSales for " << periodName << " " << period << ":\n";
    printTableHeader();
    for (const Sale& sale : report.sales) printSaleRow(sale);
    printLine();
    std::cout << "Total revenue:          " << formatPKR(report.totalRevenueCents) << "\n"
              << "Number of transactions: " << report.sales.size() << "\n"
              << "Total units sold:       " << report.totalUnits << "\n\n";
}

// Option 9
void ConsoleApp::dailySalesReport()
{
    const std::string date = trim(readLine("Enter the date (YYYY-MM-DD): "));
    std::string error;
    if (!validateDate(date, error)) {
        std::cout << error << "\n\n";
        return;
    }
    printPeriodReport("date", date);
}

// Option 10
void ConsoleApp::monthlySalesReport()
{
    const std::string month = trim(readLine("Enter the month (YYYY-MM): "));
    if (!isValidMonth(month)) {
        std::cout << "Invalid month. Please use the format YYYY-MM, for example 2025-11.\n\n";
        return;
    }
    printPeriodReport("month", month);
}

// Option 11
void ConsoleApp::bestSellingItemReport()
{
    if (m_service.sales().empty()) {
        std::cout << "No sales records found yet.\n\n";
        return;
    }
    const std::vector<ItemTotal> items = ReportService::bestSellingItems(m_service.sales());
    const ItemTotal& topRevenue = items[static_cast<std::size_t>(ReportService::highestRevenueIndex(items))];

    std::cout << "\nBest-Selling Item Report\n"
              << "Highest quantity sold: " << items[0].name << " (" << items[0].quantity << " units)\n"
              << "Highest revenue:       " << topRevenue.name << " (" << formatPKR(topRevenue.revenueCents) << ")\n\n"
              << "All items ranked by quantity sold:\n";
    printLine(60);
    std::cout << std::left << std::setw(7) << "Rank" << std::setw(25) << "Item" << std::setw(12) << "Units sold"
              << std::setw(16) << "Revenue (PKR)" << "\n";
    printLine(60);
    for (std::size_t i = 0; i < items.size(); ++i) {
        std::cout << std::left << std::setw(7) << i + 1 << std::setw(25) << items[i].name << std::setw(12)
                  << items[i].quantity << std::setw(16) << formatAmount(items[i].revenueCents) << "\n";
    }
    printLine(60);
    std::cout << "\n";
}

// Option 12
void ConsoleApp::paymentMethodReport()
{
    if (m_service.sales().empty()) {
        std::cout << "No sales records found yet.\n\n";
        return;
    }
    const PaymentBreakdown breakdown = ReportService::paymentBreakdown(m_service.sales());

    std::cout << "\nPayment Method Analysis\n";
    printLine(60);
    std::cout << std::left << std::setw(15) << "Method" << std::setw(15) << "Transactions" << std::setw(18)
              << "Revenue (PKR)" << std::setw(12) << "% of revenue" << "\n";
    printLine(60);
    for (const MethodTotal& row : breakdown.methods) {
        std::cout << std::left << std::setw(15) << paymentMethodToString(row.method) << std::setw(15)
                  << row.transactionCount << std::setw(18) << formatAmount(row.revenueCents) << std::fixed
                  << std::setprecision(2) << row.percentOfRevenue << "\n";
    }
    printLine(60);
    std::cout << "Total revenue: " << formatPKR(breakdown.totalRevenueCents) << "\n\n";
}
