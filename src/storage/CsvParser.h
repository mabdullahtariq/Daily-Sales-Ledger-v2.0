#pragma once

// A small, complete CSV reader and writer (RFC 4180, the format Excel uses).
//
// What it handles that the original splitLine() did not:
//   - values in quotes:            "Rice, 5kg"      -> Rice, 5kg
//   - quotes inside quoted values: "Chai ""Special"" -> Chai "Special"
//   - the UTF-8 "BOM" mark that Excel puts at the start of "CSV UTF-8" files
//   - Windows (\r\n) and Unix (\n) line endings
//   - semicolon-separated files (Excel in some regional settings)
//   - files saved by Excel in the old Windows-1252 encoding (converted to UTF-8)

#include <string>
#include <vector>

struct CsvRecord {
    std::vector<std::string> fields;
    int lineNumber = 0;          // line in the file where the record starts (1 = first line)
};

struct CsvDocument {
    std::vector<CsvRecord> records;
    char delimiter = ',';
};

namespace Csv {

// Splits the whole text of a CSV file into records and fields.
CsvDocument parse(std::string text);

// Puts a value in quotes when it contains a comma, quote or line break,
// and doubles any quotes inside it. Other values are returned unchanged.
std::string escapeField(const std::string& value);

// Joins values into one CSV line (without the line ending)
std::string joinFields(const std::vector<std::string>& values);

// True when the bytes are valid UTF-8 text
bool isValidUtf8(const std::string& text);

// Converts text in the Windows-1252 encoding (Excel's "CSV (Comma delimited)")
// to UTF-8
std::string windows1252ToUtf8(const std::string& text);

// The 3 bytes Excel uses to recognise a UTF-8 file
extern const char* const kUtf8Bom;

} // namespace Csv
