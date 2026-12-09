// Daily Sales Ledger and Business Reporting System

// A menu-driven C++ console program that:
//   - adds, views, updates, deletes and searches sales records
//   - saves records in sales.csv (loaded at start, saved after every change)
//   - imports and exports CSV files that open in Microsoft Excel
//   - shows a sales summary, daily and monthly reports,
//     a best-selling item report and a payment method analysis
//
// Records are kept in an array of structures (Sale).

#include <iostream>
#include <fstream>
#include <string>
using namespace std;

const int MAX_SALES = 500;              // the array can hold 500 records
const string DATA_FILE = "sales.csv";   // the file where records are saved

// The three payment methods the program accepts
const string METHOD_NAMES[3] = {"Cash", "Card", "Other"};

// One sales transaction
struct Sale {
    int id;
    string date;      // YYYY-MM-DD
    string item;
    int quantity;
    double price;     // unit price
    string method;    // Cash, Card or Other
};

// Used by the best-selling item report to add up all sales of one item
struct ItemTotal {
    string name;
    int quantity;     // total units sold
    double revenue;   // total money earned
};

Sale sales[MAX_SALES];
int salesCount = 0;   // how many records are in the array right now

// Results of the last CSV file that was read (set by readCsv)
int importedCount = 0;
int skippedCount = 0;
int duplicateCount = 0;

// ---------------------------------------------------------------
// Helper functions
// ---------------------------------------------------------------

// Show a message and read one whole line typed by the user
string readText(string prompt) {
    string line;
    cout << prompt;
    getline(cin, line);
    return line;
}

// Remove spaces from the start and end of the text
// ('\r' is removed too, because Windows files end lines with it)
string trim(string s) {
    int start = 0;
    int end = (int)s.length() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r')) end--;
    return s.substr(start, end - start + 1);
}

// Change capital letters to small letters (A is 65, a is 97, so add 32)
string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] + 32;
    }
    return s;
}

// Turn text such as "125" into the number 125
// (call it only after checking that the text has digits only)
int toInt(string s) {
    int result = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        result = result * 10 + (s[i] - '0');
    }
    return result;
}

// Turn text such as "250.75" into the number 250.75
// All digits make one number (25075), then we divide by 10
// once for every digit after the dot (25075 / 100 = 250.75).
double toDouble(string s) {
    double number = 0;
    double divisor = 1;
    bool afterDot = false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '.') {
            afterDot = true;
        } else {
            number = number * 10 + (s[i] - '0');
            if (afterDot) divisor = divisor * 10;
        }
    }
    return number / divisor;
}

// A whole number of 1 or more, with at most maxDigits digits.
// Only digits are allowed, so 0 and negative numbers are rejected.
bool isPositiveWholeNumber(string s, int maxDigits) {
    if (s.length() == 0 || (int)s.length() > maxDigits) return false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return toInt(s) > 0;
}

// A price from 0 to 1000000000: digits with at most one dot
bool isValidPrice(string s) {
    int dots = 0;
    int digits = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '.') dots++;
        else if (s[i] >= '0' && s[i] <= '9') digits++;
        else return false;
    }
    if (dots > 1 || digits == 0) return false;
    return toDouble(s) <= 1000000000;
}

// Check that a date is real and written as YYYY-MM-DD
bool isValidDate(string d) {
    if (d.length() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && (d[i] < '0' || d[i] > '9')) return false;
    }
    int year = toInt(d.substr(0, 4));
    int month = toInt(d.substr(5, 2));
    int day = toInt(d.substr(8, 2));
    if (month < 1 || month > 12 || day < 1) return false;

    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && leapYear) maxDay = 29;
    return day <= maxDay;
}

// Check that a month is written as YYYY-MM (used by the monthly report)
bool isValidMonth(string m) {
    if (m.length() != 7 || m[4] != '-') return false;
    for (int i = 0; i < 7; i++) {
        if (i != 4 && (m[i] < '0' || m[i] > '9')) return false;
    }
    int month = toInt(m.substr(5, 2));
    return month >= 1 && month <= 12;
}

// Returns 0 for Cash, 1 for Card, 2 for Other (capital letters do not matter),
// or -1 if the text is not one of the three payment methods
int methodIndex(string method) {
    string m = toLower(trim(method));
    for (int i = 0; i < 3; i++) {
        if (m == toLower(METHOD_NAMES[i])) return i;
    }
    return -1;
}

// Linear search: returns the position of the sale with this ID, or -1
int findSale(int id) {
    for (int i = 0; i < salesCount; i++) {
        if (sales[i].id == id) return i;
    }
    return -1;
}

// ---------------------------------------------------------------
// CSV files (Excel can open and save these)
// A CSV file is plain text: one record per line, values separated by commas.
// ---------------------------------------------------------------

// Split one line at every comma. Returns how many values the line has.
int splitLine(string line, string fields[], int maxFields) {
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == ',') {
            if (count < maxFields) fields[count] = current;
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    if (count < maxFields) fields[count] = current;   // the last value
    count++;
    return count;
}

// Write every record to a CSV file. Returns false if the file cannot be created.
bool writeCsv(string filename) {
    ofstream file(filename.c_str());
    if (!file) return false;

    file.setf(ios::fixed);    // prices always have 2 decimals
    file.precision(2);
    file << "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod,TotalAmount" << endl;
    for (int i = 0; i < salesCount; i++) {
        file << sales[i].id << "," << sales[i].date << "," << sales[i].item << ","
             << sales[i].quantity << "," << sales[i].price << "," << sales[i].method << ","
             << sales[i].quantity * sales[i].price << endl;
    }
    file.close();
    return true;
}

// Read a CSV file and add its rows to the array.
// Bad rows and rows with an ID that already exists are skipped and counted.
// Returns false if the file cannot be opened.
bool readCsv(string filename) {
    importedCount = 0;
    skippedCount = 0;
    duplicateCount = 0;

    ifstream file(filename.c_str());
    if (!file) return false;

    string line;
    getline(file, line);              // the first line is the heading row, skip it

    while (getline(file, line)) {
        string fields[8];
        int fieldCount = splitLine(line, fields, 8);
        string idText = trim(fields[0]);
        string date = trim(fields[1]);
        string item = trim(fields[2]);
        string qtyText = trim(fields[3]);
        string priceText = trim(fields[4]);
        string method = trim(fields[5]);

        // ignore empty rows (Excel sometimes saves rows with only commas)
        if (idText == "" && date == "" && item == "" && qtyText == "" && priceText == "") continue;

        // check every value; if anything is wrong the row is skipped
        if (fieldCount < 6 || !isPositiveWholeNumber(idText, 9) || !isValidDate(date) ||
            item == "" || !isPositiveWholeNumber(qtyText, 6) || !isValidPrice(priceText) ||
            methodIndex(method) == -1 || salesCount >= MAX_SALES) {
            skippedCount++;
            continue;
        }

        int id = toInt(idText);
        if (findSale(id) != -1) {     // do not allow two records with the same ID
            duplicateCount++;
            continue;
        }

        sales[salesCount].id = id;
        sales[salesCount].date = date;
        sales[salesCount].item = item;
        sales[salesCount].quantity = toInt(qtyText);
        sales[salesCount].price = toDouble(priceText);
        sales[salesCount].method = METHOD_NAMES[methodIndex(method)];
        salesCount++;
        importedCount++;
    }
    file.close();
    return true;
}

// Called after every change, so sales.csv always matches the program
void saveSales() {
    if (!writeCsv(DATA_FILE)) {
        cout << "Warning: could not save to " << DATA_FILE << "." << endl;
        cout << "If the file is open in Excel, close it and make the change again." << endl;
    }
}

// Called once when the program starts
void loadSales() {
    salesCount = 0;
    if (!readCsv(DATA_FILE)) return;      // no file yet, so start with no records

    if (skippedCount > 0 || duplicateCount > 0) {
        cout << "Note: " << skippedCount << " row(s) had invalid data and "
             << duplicateCount << " row(s) had a repeated Sales ID. They were not loaded." << endl;
    }
    if (salesCount >= MAX_SALES) {
        cout << "Warning: only " << MAX_SALES << " records can be loaded."
             << " Keep a backup copy of " << DATA_FILE << "." << endl;
    }
}

// ---------------------------------------------------------------
// Printing records in a table
// (cout.width(n) sets the width of the next value, so the columns line up)
// ---------------------------------------------------------------

void printLine() {
    cout << string(85, '-') << endl;
}

void printHeader() {
    printLine();
    cout.width(9);  cout << "SalesID";
    cout.width(13); cout << "Date";
    cout.width(16); cout << "Item";
    cout.width(9);  cout << "Qty";
    cout.width(11); cout << "Price";
    cout.width(11); cout << "Method";
    cout.width(12); cout << "Total" << endl;
    printLine();
}

void printSale(Sale s) {
    cout.width(9);  cout << s.id;
    cout.width(13); cout << s.date;
    cout.width(16); cout << s.item;
    cout.width(9);  cout << s.quantity;
    cout.width(11); cout << s.price;
    cout.width(11); cout << s.method;
    cout.width(12); cout << s.quantity * s.price << endl;
}

// ---------------------------------------------------------------
// Menu options 1 to 7: managing records
// ---------------------------------------------------------------

// Option 1
void addRecord() {
    cout << "Adding a new sales record..." << endl;

    if (salesCount >= MAX_SALES) {
        cout << "The ledger is full (" << MAX_SALES << " records)." << endl << endl;
        return;
    }

    Sale s;

    string idText = trim(readText("Enter sales ID: "));
    if (!isPositiveWholeNumber(idText, 9)) {
        cout << "Sales ID must be a whole number greater than 0." << endl << endl;
        return;
    }
    s.id = toInt(idText);
    if (findSale(s.id) != -1) {
        cout << "A record with that Sales ID already exists." << endl << endl;
        return;
    }

    s.date = trim(readText("Enter sale date (YYYY-MM-DD): "));
    if (!isValidDate(s.date)) {
        cout << "Invalid date. Please use the format YYYY-MM-DD." << endl << endl;
        return;
    }

    s.item = trim(readText("Enter item name: "));
    if (s.item == "" || s.item.find(',') != string::npos) {
        cout << "Item name cannot be empty or contain a comma." << endl << endl;
        return;
    }

    string qtyText = trim(readText("Enter quantity: "));
    if (!isPositiveWholeNumber(qtyText, 6)) {
        cout << "Quantity must be a whole number from 1 to 999999." << endl << endl;
        return;
    }
    s.quantity = toInt(qtyText);

    string priceText = trim(readText("Enter unit price: "));
    if (!isValidPrice(priceText)) {
        cout << "Price must be a number from 0 to 1000000000." << endl << endl;
        return;
    }
    s.price = toDouble(priceText);

    int m = methodIndex(readText("Enter payment method (Cash/Card/Other): "));
    if (m == -1) {
        cout << "Payment method must be Cash, Card or Other." << endl << endl;
        return;
    }
    s.method = METHOD_NAMES[m];

    // the record is stored only after every check has passed
    sales[salesCount] = s;
    salesCount++;
    saveSales();
    cout << "Sales record added successfully!" << endl << endl;
}

// Option 2
void viewRecords() {
    if (salesCount == 0) {
        cout << "No sales records found yet." << endl << endl;
        return;
    }

    cout << endl << "All Sales Records:" << endl;
    printHeader();
    for (int i = 0; i < salesCount; i++) {
        printSale(sales[i]);
    }
    printLine();
    cout << endl;
}

// Option 3
void updateRecord() {
    cout << "Updating a sales record..." << endl;

    string idText = trim(readText("Enter the Sales ID you want to update: "));
    if (!isPositiveWholeNumber(idText, 9)) {
        cout << "Sales ID must be a whole number greater than 0." << endl << endl;
        return;
    }
    int pos = findSale(toInt(idText));
    if (pos == -1) {
        cout << "No record found with that Sales ID." << endl << endl;
        return;
    }

    // p is a pointer to the record inside the array.
    // Changing p->date changes sales[pos].date directly.
    Sale *p = &sales[pos];

    cout << endl << "Current record:" << endl;
    printHeader();
    printSale(*p);
    printLine();

    cout << "What would you like to change?" << endl;
    cout << "1. Date" << endl;
    cout << "2. Item Name" << endl;
    cout << "3. Quantity" << endl;
    cout << "4. Unit Price" << endl;
    cout << "5. Payment Method" << endl;
    cout << "6. Cancel" << endl;
    string choice = trim(readText("Please choose an option (1-6): "));

    if (choice == "1") {
        string date = trim(readText("Enter new date (YYYY-MM-DD): "));
        if (!isValidDate(date)) {
            cout << "Invalid date. Please use the format YYYY-MM-DD." << endl << endl;
            return;
        }
        p->date = date;
    } else if (choice == "2") {
        string item = trim(readText("Enter new item name: "));
        if (item == "" || item.find(',') != string::npos) {
            cout << "Item name cannot be empty or contain a comma." << endl << endl;
            return;
        }
        p->item = item;
    } else if (choice == "3") {
        string qtyText = trim(readText("Enter new quantity: "));
        if (!isPositiveWholeNumber(qtyText, 6)) {
            cout << "Quantity must be a whole number from 1 to 999999." << endl << endl;
            return;
        }
        p->quantity = toInt(qtyText);
    } else if (choice == "4") {
        string priceText = trim(readText("Enter new unit price: "));
        if (!isValidPrice(priceText)) {
            cout << "Price must be a number from 0 to 1000000000." << endl << endl;
            return;
        }
        p->price = toDouble(priceText);
    } else if (choice == "5") {
        int m = methodIndex(readText("Enter new payment method (Cash/Card/Other): "));
        if (m == -1) {
            cout << "Payment method must be Cash, Card or Other." << endl << endl;
            return;
        }
        p->method = METHOD_NAMES[m];
    } else if (choice == "6") {
        cout << "Update cancelled." << endl << endl;
        return;
    } else {
        cout << "Invalid choice. Please select from 1 to 6." << endl << endl;
        return;
    }

    saveSales();
    cout << "Record updated successfully! The total amount is recalculated automatically." << endl << endl;
}

// Option 4
void deleteRecord() {
    cout << "Deleting a sales record..." << endl;

    string idText = trim(readText("Enter the Sales ID you want to delete: "));
    if (!isPositiveWholeNumber(idText, 9)) {
        cout << "Sales ID must be a whole number greater than 0." << endl << endl;
        return;
    }
    int pos = findSale(toInt(idText));
    if (pos == -1) {
        cout << "No record found with that Sales ID." << endl << endl;
        return;
    }

    // show the record and ask for confirmation
    cout << endl << "Record to be deleted:" << endl;
    printHeader();
    printSale(sales[pos]);
    printLine();

    string answer = trim(readText("Are you sure you want to delete this record? (Y/N): "));
    if (answer != "Y" && answer != "y") {
        cout << "Deletion cancelled. The record was not deleted." << endl << endl;
        return;
    }

    // move every later record one place back to fill the gap
    for (int i = pos; i < salesCount - 1; i++) {
        sales[i] = sales[i + 1];
    }
    salesCount--;
    saveSales();
    cout << "Sales record deleted successfully!" << endl << endl;
}

// Option 5: finds every record whose item name contains the search text
void searchRecords() {
    string search = trim(readText("Enter item name to search for: "));
    if (search == "") {
        cout << "Please enter an item name to search." << endl << endl;
        return;
    }

    int found = 0;
    for (int i = 0; i < salesCount; i++) {
        // find() returns string::npos when the text is not inside the item name
        if (toLower(sales[i].item).find(toLower(search)) != string::npos) {
            if (found == 0) {
                cout << endl << "Search results for '" << search << "':" << endl;
                printHeader();
            }
            printSale(sales[i]);
            found++;
        }
    }

    if (found == 0) {
        cout << "No records found for '" << search << "'." << endl << endl;
    } else {
        printLine();
        cout << "Found " << found << " record(s)" << endl << endl;
    }
}

// Option 6
void importFromExcel() {
    cout << "Importing data from Excel..." << endl;
    cout << "In Excel, use File > Save As > CSV first." << endl;
    cout << "Columns in this order: SalesID, SalesDate (YYYY-MM-DD), ItemName, Quantity, UnitPrice, PaymentMethod" << endl;
    cout << "The first row must be the heading row." << endl;

    string filename = trim(readText("Enter the CSV file name (or press Enter to cancel): "));
    if (filename == "") {
        cout << "Import cancelled." << endl << endl;
        return;
    }

    if (!readCsv(filename)) {
        cout << "Could not open '" << filename << "'. Check the name and the folder." << endl << endl;
        return;
    }

    if (importedCount > 0) saveSales();

    cout << "Records imported: " << importedCount << endl;
    cout << "Rows skipped (invalid data or ledger full): " << skippedCount << endl;
    cout << "Rows skipped (Sales ID already exists): " << duplicateCount << endl;
    cout << "Total records now: " << salesCount << endl << endl;
}

// Option 7
void exportToExcel() {
    string filename = trim(readText("Enter a file name, or press Enter for sales_export.csv: "));
    if (filename == "") filename = "sales_export.csv";

    if (!writeCsv(filename)) {
        cout << "Export failed: could not create '" << filename << "'." << endl;
        cout << "If a file with that name is open in Excel, close it and try again." << endl << endl;
        return;
    }

    cout << "Exported " << salesCount << " record(s) to '" << filename << "'." << endl;
    cout << "You can now open this file in Excel." << endl << endl;
}

// ---------------------------------------------------------------
// Menu options 8 to 12: business reports
// ---------------------------------------------------------------

// Option 8: totals for all records
void salesSummary() {
    if (salesCount == 0) {
        cout << "No sales records found yet." << endl << endl;
        return;
    }

    double totalRevenue = 0;
    int totalUnits = 0;
    int highest = 0;                       // position of the biggest sale

    for (int i = 0; i < salesCount; i++) {
        totalRevenue += sales[i].quantity * sales[i].price;
        totalUnits += sales[i].quantity;
        if (sales[i].quantity * sales[i].price > sales[highest].quantity * sales[highest].price) {
            highest = i;
        }
    }

    double average = totalRevenue / salesCount;   // salesCount is at least 1 here

    cout << endl << "Sales Summary" << endl;
    cout << string(50, '-') << endl;
    cout << "Total revenue:              " << totalRevenue << endl;
    cout << "Total units sold:           " << totalUnits << endl;
    cout << "Number of transactions:     " << salesCount << endl;
    cout << "Average transaction value:  " << average << endl;
    cout << "Highest-value transaction:  Sales ID " << sales[highest].id << " - "
         << sales[highest].item << " (" << sales[highest].quantity * sales[highest].price << ")" << endl;
    cout << string(50, '-') << endl << endl;
}

// Used by the daily and the monthly report.
// A sale matches when its date starts with the period:
// "2025-11-08" for one day, "2025-11" for a whole month.
void periodReport(string periodName, string period) {
    double totalRevenue = 0;
    int totalUnits = 0;
    int found = 0;

    for (int i = 0; i < salesCount; i++) {
        if (sales[i].date.substr(0, period.length()) == period) {
            if (found == 0) {
                cout << endl << "Sales for " << periodName << " " << period << ":" << endl;
                printHeader();
            }
            printSale(sales[i]);
            totalRevenue += sales[i].quantity * sales[i].price;
            totalUnits += sales[i].quantity;
            found++;
        }
    }

    if (found == 0) {
        cout << "No sales found for " << periodName << " " << period << "." << endl << endl;
        return;
    }

    printLine();
    cout << "Total revenue:          " << totalRevenue << endl;
    cout << "Number of transactions: " << found << endl;
    cout << "Total units sold:       " << totalUnits << endl << endl;
}

// Option 9
void dailySalesReport() {
    string date = trim(readText("Enter the date (YYYY-MM-DD): "));
    if (!isValidDate(date)) {
        cout << "Invalid date. Please use the format YYYY-MM-DD." << endl << endl;
        return;
    }
    periodReport("date", date);
}

// Option 10
void monthlySalesReport() {
    string month = trim(readText("Enter the month (YYYY-MM): "));
    if (!isValidMonth(month)) {
        cout << "Invalid month. Please use the format YYYY-MM, for example 2025-11." << endl << endl;
        return;
    }
    periodReport("month", month);
}

// Option 11: add up the sales of each item, then rank the items
void bestSellingItemReport() {
    if (salesCount == 0) {
        cout << "No sales records found yet." << endl << endl;
        return;
    }

    ItemTotal items[MAX_SALES];
    int itemCount = 0;

    // Step 1: combine all sales of the same item (capital letters do not matter)
    for (int i = 0; i < salesCount; i++) {
        int found = -1;
        for (int j = 0; j < itemCount; j++) {
            if (toLower(items[j].name) == toLower(sales[i].item)) found = j;
        }

        if (found == -1) {                  // first time we see this item
            items[itemCount].name = sales[i].item;
            items[itemCount].quantity = sales[i].quantity;
            items[itemCount].revenue = sales[i].quantity * sales[i].price;
            itemCount++;
        } else {                            // item is already in the list
            items[found].quantity += sales[i].quantity;
            items[found].revenue += sales[i].quantity * sales[i].price;
        }
    }

    // Step 2: bubble sort by total quantity, highest first
    for (int i = 0; i < itemCount - 1; i++) {
        for (int j = 0; j < itemCount - 1 - i; j++) {
            if (items[j].quantity < items[j + 1].quantity) {
                ItemTotal temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
            }
        }
    }

    // Step 3: find the item with the highest revenue
    int bestRevenue = 0;
    for (int i = 1; i < itemCount; i++) {
        if (items[i].revenue > items[bestRevenue].revenue) bestRevenue = i;
    }

    cout << endl << "Best-Selling Item Report" << endl;
    cout << "Highest quantity sold: " << items[0].name << " (" << items[0].quantity << " units)" << endl;
    cout << "Highest revenue:       " << items[bestRevenue].name << " (" << items[bestRevenue].revenue << ")" << endl;

    cout << endl << "All items ranked by quantity sold:" << endl;
    cout << string(60, '-') << endl;
    cout.width(7);  cout << "Rank";
    cout.width(25); cout << "Item";
    cout.width(12); cout << "Units sold";
    cout.width(16); cout << "Revenue" << endl;
    cout << string(60, '-') << endl;
    for (int i = 0; i < itemCount; i++) {
        cout.width(7);  cout << i + 1;
        cout.width(25); cout << items[i].name;
        cout.width(12); cout << items[i].quantity;
        cout.width(16); cout << items[i].revenue << endl;
    }
    cout << string(60, '-') << endl << endl;
}

// Option 12: transactions, revenue and share of revenue for each payment method
void paymentMethodReport() {
    if (salesCount == 0) {
        cout << "No sales records found yet." << endl << endl;
        return;
    }

    int count[3] = {0, 0, 0};           // number of sales for Cash, Card, Other
    double revenue[3] = {0, 0, 0};      // revenue for Cash, Card, Other
    double totalRevenue = 0;

    for (int i = 0; i < salesCount; i++) {
        int m = methodIndex(sales[i].method);    // 0, 1 or 2
        count[m]++;
        revenue[m] += sales[i].quantity * sales[i].price;
        totalRevenue += sales[i].quantity * sales[i].price;
    }

    cout << endl << "Payment Method Analysis" << endl;
    cout << string(60, '-') << endl;
    cout.width(15); cout << "Method";
    cout.width(15); cout << "Transactions";
    cout.width(18); cout << "Revenue";
    cout.width(12); cout << "% of revenue" << endl;
    cout << string(60, '-') << endl;

    for (int i = 0; i < 3; i++) {
        double percent = 0;
        if (totalRevenue > 0) percent = revenue[i] * 100 / totalRevenue;   // avoid dividing by 0
        cout.width(15); cout << METHOD_NAMES[i];
        cout.width(15); cout << count[i];
        cout.width(18); cout << revenue[i];
        cout.width(12); cout << percent << endl;
    }

    cout << string(60, '-') << endl;
    cout << "Total revenue: " << totalRevenue << endl << endl;
}

// ---------------------------------------------------------------
// Main program
// ---------------------------------------------------------------

void showMenu() {
    cout << "Please choose an option:" << endl;
    cout << "1. Add New Sales Record" << endl;
    cout << "2. View All Sales Records" << endl;
    cout << "3. Update Existing Record" << endl;
    cout << "4. Delete Sales Record" << endl;
    cout << "5. Search Records by Item" << endl;
    cout << "6. Import Data from Excel (CSV)" << endl;
    cout << "7. Export Data to Excel (CSV)" << endl;
    cout << "8. View Sales Summary" << endl;
    cout << "9. Daily Sales Report" << endl;
    cout << "10. Monthly Sales Report" << endl;
    cout << "11. Best-Selling Item Report" << endl;
    cout << "12. Payment Method Analysis" << endl;
    cout << "13. Exit Program" << endl;
    cout << string(40, '-') << endl;
}

int main() {
    cout.setf(ios::fixed);     // decimal numbers always show 2 digits after the dot
    cout.precision(2);
    cout.setf(ios::left);      // table columns line up on the left

    loadSales();
    cout << "Loaded " << salesCount << " record(s) from " << DATA_FILE << "." << endl << endl;

    cout << "Welcome to Daily Sales Ledger" << endl;
    cout << "This program helps you manage your sales records" << endl << endl;

    bool running = true;
    while (running) {
        showMenu();
        string choice = trim(readText("Enter your choice (1-13): "));

        if (cin.fail()) break;     // input was closed, so stop instead of looping forever

        if (choice == "1") addRecord();
        else if (choice == "2") viewRecords();
        else if (choice == "3") updateRecord();
        else if (choice == "4") deleteRecord();
        else if (choice == "5") searchRecords();
        else if (choice == "6") importFromExcel();
        else if (choice == "7") exportToExcel();
        else if (choice == "8") salesSummary();
        else if (choice == "9") dailySalesReport();
        else if (choice == "10") monthlySalesReport();
        else if (choice == "11") bestSellingItemReport();
        else if (choice == "12") paymentMethodReport();
        else if (choice == "13") {
            cout << "Thank you for using Daily Sales Ledger. Goodbye!" << endl;
            running = false;
        } else {
            cout << "Invalid choice. Please enter a number from 1 to 13." << endl << endl;
        }
    }
    return 0;
}
