#pragma once

// Date helpers that work on ISO text dates ("2025-11-08").
// ISO dates sort correctly as plain text, so the program never needs a
// special date type: comparing two strings compares the two dates.

#include <optional>
#include <string>

// The order of day, month and year in a date read from a CSV file.
// Excel often saves dates in the Windows regional format, e.g. 08/11/2025.
enum class DateOrder {
    YearMonthDay,   // 2025-11-08 (the program's own format, always accepted)
    DayMonthYear,   // 08/11/2025
    MonthDayYear    // 11/08/2025
};

// Turns a date written in 'order' into "YYYY-MM-DD".
// Accepts '-', '/' or '.' as separators, one- or two-digit day and month,
// and ignores a time part such as " 00:00:00" that Excel sometimes adds.
// Year-first dates ("2025-11-08", "2025/11/8") are accepted in every order.
// Returns std::nullopt if the text is not a real date.
std::optional<std::string> normalizeDate(const std::string& text, DateOrder order);

// Adds (or with a negative number, subtracts) days: ("2025-02-28", 1) -> "2025-03-01".
// The input must be a valid ISO date.
std::string addDays(const std::string& isoDate, int days);

// Adds months to a "YYYY-MM" month: ("2025-12", 1) -> "2026-01"
std::string addMonths(const std::string& isoMonth, int months);

// Builds "YYYY-MM-DD" from numbers (no checking)
std::string makeIsoDate(int year, int month, int day);
