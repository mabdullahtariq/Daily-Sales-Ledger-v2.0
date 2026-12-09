#pragma once

// Reading and writing sales records in the sales.csv format.
//
// The format is exactly the one the original program used:
//   SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod,TotalAmount
//   1,2025-11-01,Tea,10,80.00,Cash,800.00
// TotalAmount is written for Excel users but ignored when reading
// (it is always recalculated from Quantity x UnitPrice).

#include <string>
#include <vector>

#include "core/DateUtils.h"
#include "core/Sale.h"

// One row that could not be read, and why
struct RowIssue {
    int lineNumber = 0;          // line in the file (1 = heading row)
    std::string reason;          // a message for the user
};

struct SalesCsvContent {
    std::vector<Sale> sales;           // every valid row, in file order
    std::vector<RowIssue> issues;      // every row that was rejected
    int rowsRead = 0;                  // data rows found (valid + rejected), empty rows not counted
    bool hadHeadingRow = false;
};

namespace SalesCsv {

// The heading row written at the top of every file
extern const char* const kHeadingRow;

// Reads the text of a CSV file. Rows with a Sales ID that already appeared
// earlier in the same file are rejected (listed in 'issues').
SalesCsvContent parse(const std::string& csvText, DateOrder dateOrder = DateOrder::YearMonthDay);

// Reads a CSV file from disk. Returns false only if the file cannot be read.
bool readFile(const std::string& path, DateOrder dateOrder,
              SalesCsvContent& content, std::string& error);

// Builds the CSV text: UTF-8 BOM (so Excel shows Urdu/accents correctly),
// heading row, one line per sale, Windows line endings.
std::string build(const std::vector<Sale>& sales);

// Builds and saves in one step, safely (see FileIO::writeFileAtomically)
bool writeFile(const std::string& path, const std::vector<Sale>& sales,
               bool keepBackup, std::string& error);

} // namespace SalesCsv
