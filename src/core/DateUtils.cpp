#include "core/DateUtils.h"

#include <vector>

#include "core/StringUtils.h"
#include "core/Validation.h"

namespace {

// Splits "08/11/2025" into {"08", "11", "2025"} at '-', '/' or '.'
std::vector<std::string> splitDateParts(const std::string& text)
{
    std::vector<std::string> parts(1);
    for (char c : text) {
        if (c == '-' || c == '/' || c == '.') parts.emplace_back();
        else parts.back() += c;
    }
    return parts;
}

int toNumber(const std::string& digits)
{
    int n = 0;
    for (char c : digits) n = n * 10 + (c - '0');
    return n;
}

// Days since 1970-01-01 for a calendar date (and back again).
// Well-known algorithm by Howard Hinnant; it works for every year >= 1.
long long daysFromCivil(int y, int m, int d)
{
    y -= m <= 2 ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;
    const long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void civilFromDays(long long z, int& y, int& m, int& d)
{
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yoe + era * 400 + (m <= 2 ? 1 : 0));
}

std::string twoDigits(int n)
{
    return (n < 10 ? "0" : "") + std::to_string(n);
}

} // namespace

std::string makeIsoDate(int year, int month, int day)
{
    std::string y = std::to_string(year);
    while (y.size() < 4) y = "0" + y;
    return y + "-" + twoDigits(month) + "-" + twoDigits(day);
}

std::optional<std::string> normalizeDate(const std::string& text, DateOrder order)
{
    std::string t = trim(text);
    // Ignore a time part: "2025-11-08 00:00:00" or "2025-11-08T00:00"
    const std::size_t timeStart = t.find_first_of(" T");
    if (timeStart != std::string::npos) t = t.substr(0, timeStart);

    const std::vector<std::string> parts = splitDateParts(t);
    if (parts.size() != 3) return std::nullopt;
    for (const std::string& p : parts) {
        if (!isAllDigits(p) || p.size() > 4) return std::nullopt;
    }

    int year = 0, month = 0, day = 0;
    if (parts[0].size() == 4) {                       // year first: always Y-M-D
        year = toNumber(parts[0]);
        month = toNumber(parts[1]);
        day = toNumber(parts[2]);
    } else if (parts[2].size() == 4 && order == DateOrder::DayMonthYear) {
        day = toNumber(parts[0]);
        month = toNumber(parts[1]);
        year = toNumber(parts[2]);
    } else if (parts[2].size() == 4 && order == DateOrder::MonthDayYear) {
        month = toNumber(parts[0]);
        day = toNumber(parts[1]);
        year = toNumber(parts[2]);
    } else {
        return std::nullopt;                          // e.g. 08/11/25 (2-digit year)
    }
    if (parts[1].size() > 2 || (parts[0].size() != 4 && parts[0].size() > 2)) return std::nullopt;

    const std::string iso = makeIsoDate(year, month, day);
    if (!isValidDate(iso)) return std::nullopt;       // e.g. 31/02/2025
    return iso;
}

std::string addDays(const std::string& isoDate, int days)
{
    const int y = toNumber(isoDate.substr(0, 4));
    const int m = toNumber(isoDate.substr(5, 2));
    const int d = toNumber(isoDate.substr(8, 2));
    int ny = 0, nm = 0, nd = 0;
    civilFromDays(daysFromCivil(y, m, d) + days, ny, nm, nd);
    return makeIsoDate(ny, nm, nd);
}

std::string addMonths(const std::string& isoMonth, int months)
{
    const int y = toNumber(isoMonth.substr(0, 4));
    const int m = toNumber(isoMonth.substr(5, 2));
    int total = y * 12 + (m - 1) + months;            // months counted from year 0
    const int ny = total / 12;
    const int nm = total % 12 + 1;
    return makeIsoDate(ny, nm, 1).substr(0, 7);
}
