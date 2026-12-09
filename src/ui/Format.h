#pragma once

// Conversions between the backend (std::string, cents, ISO dates) and what
// the screens show (QString, "PKR 1,250.00", "08 Nov 2025").
// Using these everywhere keeps money and dates formatted the same way.

#include <QDate>
#include <QString>
#include <string>

#include "core/Money.h"

namespace Format {

// std::string (UTF-8) <-> QString
inline QString qs(const std::string& text) { return QString::fromStdString(text); }
inline std::string toStd(const QString& text) { return text.toStdString(); }

// 125075 -> "PKR 1,250.75"
QString pkr(Cents cents);
// 125075 -> "1,250.75"
QString amount(Cents cents);
// 125075 -> "PKR 1.25K", 125000000 -> "PKR 1.25M" (short form for charts and KPI notes)
QString pkrShort(Cents cents);
// 1234567 -> "1,234,567"
QString number(long long value);

// "2025-11-08" -> "08 Nov 2025"
QString displayDate(const std::string& isoDate);
// "2025-11" -> "Nov 2025"
QString displayMonth(const std::string& isoMonth);

// "2025-11-08" <-> QDate
QDate toQDate(const std::string& isoDate);
std::string toIso(const QDate& date);

} // namespace Format
