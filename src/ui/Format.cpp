#include "ui/Format.h"

#include <QLocale>

namespace Format {

QString pkr(Cents cents)
{
    return qs(formatPKR(cents));   // the backend already formats PKR with separators
}

QString amount(Cents cents)
{
    QString text = pkr(cents);
    return text.mid(4);             // drop "PKR "
}

QString pkrShort(Cents cents)
{
    const double rupees = static_cast<double>(cents) / 100.0;
    if (rupees >= 1e9) return QString("PKR %1B").arg(rupees / 1e9, 0, 'f', 2);
    if (rupees >= 1e6) return QString("PKR %1M").arg(rupees / 1e6, 0, 'f', 2);
    if (rupees >= 1e4) return QString("PKR %1K").arg(rupees / 1e3, 0, 'f', 1);
    return pkr(cents);
}

QString number(long long value)
{
    return QLocale(QLocale::English).toString(value);
}

QDate toQDate(const std::string& isoDate)
{
    return QDate::fromString(qs(isoDate), Qt::ISODate);
}

std::string toIso(const QDate& date)
{
    return toStd(date.toString(Qt::ISODate));
}

QString displayDate(const std::string& isoDate)
{
    const QDate date = toQDate(isoDate);
    // English month names on every PC, so dates always look the same
    return date.isValid() ? QLocale(QLocale::English).toString(date, "dd MMM yyyy") : qs(isoDate);
}

QString displayMonth(const std::string& isoMonth)
{
    const QDate date = toQDate(isoMonth + "-01");
    return date.isValid() ? QLocale(QLocale::English).toString(date, "MMM yyyy") : qs(isoMonth);
}

} // namespace Format
