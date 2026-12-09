#pragma once

// Every rule about what counts as valid sales data lives in this one file.
// The console app, the GUI and the CSV importer all call these functions,
// so the rules can never differ between them.
//
// The parse...() / validate...() functions follow one pattern:
//   - they return true when the value is valid
//   - otherwise they return false and put a message for the user in 'error'

#include <string>

#include "core/Money.h"
#include "core/PaymentMethod.h"
#include "core/Sale.h"

constexpr int kMaxSalesIdDigits = 9;      // Sales ID: 1 to 999,999,999
constexpr int kMaxQuantity = 999999;      // Quantity: 1 to 999,999

// A real calendar date written as YYYY-MM-DD (leap years included)
bool isValidDate(const std::string& date);

// A month written as YYYY-MM (used by the monthly report)
bool isValidMonth(const std::string& month);

bool parseSalesId(const std::string& text, int& id, std::string& error);
bool parseQuantity(const std::string& text, int& quantity, std::string& error);
bool parseUnitPrice(const std::string& text, Cents& cents, std::string& error);
bool parseMethod(const std::string& text, PaymentMethod& method, std::string& error);
bool validateDate(const std::string& date, std::string& error);
bool validateItemName(const std::string& item, std::string& error);   // not empty, one line, max 120 characters

// Checks every field of a complete Sale (used before storing it)
bool validateSale(const Sale& sale, std::string& error);
