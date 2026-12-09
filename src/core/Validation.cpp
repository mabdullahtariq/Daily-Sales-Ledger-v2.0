#include "core/Validation.h"

#include "core/StringUtils.h"

namespace {
// "2025" -> 2025. Only call after checking that the text is all digits.
int digitsToInt(const std::string& text)
{
    int result = 0;
    for (char c : text) result = result * 10 + (c - '0');
    return result;
}

bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}
} // namespace

bool isValidDate(const std::string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    }

    const int year = digitsToInt(date.substr(0, 4));
    const int month = digitsToInt(date.substr(5, 2));
    const int day = digitsToInt(date.substr(8, 2));
    if (year < 1 || month < 1 || month > 12 || day < 1) return false;

    const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    if (month == 2 && isLeapYear(year)) maxDay = 29;
    return day <= maxDay;
}

bool isValidMonth(const std::string& month)
{
    if (month.size() != 7 || month[4] != '-') return false;
    for (int i = 0; i < 7; ++i) {
        if (i != 4 && (month[i] < '0' || month[i] > '9')) return false;
    }
    const int year = digitsToInt(month.substr(0, 4));
    const int monthNumber = digitsToInt(month.substr(5, 2));
    return year >= 1 && monthNumber >= 1 && monthNumber <= 12;
}

bool parseSalesId(const std::string& text, int& id, std::string& error)
{
    const std::string t = trim(text);
    // The digit limit is checked first, so digitsToInt can never overflow
    if (!isAllDigits(t) || static_cast<int>(t.size()) > kMaxSalesIdDigits || digitsToInt(t) == 0) {
        error = "Sales ID must be a whole number from 1 to 999999999.";
        return false;
    }
    id = digitsToInt(t);
    return true;
}

bool parseQuantity(const std::string& text, int& quantity, std::string& error)
{
    const std::string t = trim(text);
    if (!isAllDigits(t) || t.size() > 6 || digitsToInt(t) == 0) {
        error = "Quantity must be a whole number from 1 to 999999.";
        return false;
    }
    quantity = digitsToInt(t);
    return true;
}

bool parseUnitPrice(const std::string& text, Cents& cents, std::string& error)
{
    const std::optional<Cents> parsed = parseCents(trim(text));
    if (!parsed) {
        error = "Unit price must be a number from 0 to 1000000000 with at most 2 decimal places.";
        return false;
    }
    cents = *parsed;
    return true;
}

bool parseMethod(const std::string& text, PaymentMethod& method, std::string& error)
{
    const std::optional<PaymentMethod> parsed = parsePaymentMethod(text);
    if (!parsed) {
        error = "Payment method must be Cash, Card or Other.";
        return false;
    }
    method = *parsed;
    return true;
}

bool validateDate(const std::string& date, std::string& error)
{
    if (!isValidDate(date)) {
        error = "Invalid date. Please use a real date in the format YYYY-MM-DD.";
        return false;
    }
    return true;
}

bool validateItemName(const std::string& item, std::string& error)
{
    if (trim(item).empty()) {
        error = "Item name cannot be empty.";
        return false;
    }
    // Commas and quotation marks ARE allowed: the CSV writer puts such names
    // inside quotes ("Rice, 5kg"), which Excel understands.
    // A line break is not allowed, because one record must stay one line.
    if (item.find('\n') != std::string::npos || item.find('\r') != std::string::npos) {
        error = "Item name must be on a single line.";
        return false;
    }
    // Count characters, not bytes: in UTF-8 an Urdu or accented letter takes
    // 2-3 bytes, and every byte after the first looks like 10xxxxxx.
    int characters = 0;
    for (unsigned char c : item) {
        if ((c & 0xC0) != 0x80) ++characters;
    }
    if (characters > 120) {
        error = "Item name is too long (maximum 120 characters).";
        return false;
    }
    return true;
}

bool validateSale(const Sale& sale, std::string& error)
{
    if (sale.id < 1 || sale.id > 999999999) {
        error = "Sales ID must be a whole number from 1 to 999999999.";
        return false;
    }
    if (!validateDate(sale.date, error)) return false;
    if (!validateItemName(sale.item, error)) return false;
    if (sale.quantity < 1 || sale.quantity > kMaxQuantity) {
        error = "Quantity must be a whole number from 1 to 999999.";
        return false;
    }
    if (sale.unitPriceCents < 0 || sale.unitPriceCents > kMaxUnitPriceCents) {
        error = "Unit price must be a number from 0 to 1000000000 with at most 2 decimal places.";
        return false;
    }
    return true;
}
