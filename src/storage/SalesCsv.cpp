#include "storage/SalesCsv.h"

#include <algorithm>
#include <map>

#include "core/Money.h"
#include "core/StringUtils.h"
#include "core/Validation.h"
#include "storage/CsvParser.h"
#include "storage/FileIO.h"

namespace SalesCsv {

const char* const kHeadingRow =
    "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod,TotalAmount";

namespace {

// Which column holds which value. The default is the original column order.
struct ColumnMap {
    int id = 0, date = 1, item = 2, quantity = 3, price = 4, method = 5;
    int highest() const { return std::max({id, date, item, quantity, price, method}); }
};

// "Sales ID" / "sales_id" / "SalesID" -> "salesid"
std::string simplifyHeading(const std::string& heading)
{
    std::string out;
    for (char c : toLowerAscii(trim(heading))) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
    }
    return out;
}

// If the heading row uses known names, find each column by name, so a file
// whose columns were rearranged in Excel still imports correctly.
// Returns false if some required column is missing (then the original
// fixed order is used, exactly as the original program did).
bool mapColumnsByName(const std::vector<std::string>& headings, ColumnMap& map)
{
    ColumnMap found;
    found.id = found.date = found.item = found.quantity = found.price = found.method = -1;
    for (int i = 0; i < static_cast<int>(headings.size()); ++i) {
        const std::string h = simplifyHeading(headings[static_cast<std::size_t>(i)]);
        if (h == "salesid" || h == "id" || h == "saleid" || h == "transactionid") found.id = i;
        else if (h == "salesdate" || h == "date" || h == "saledate") found.date = i;
        else if (h == "itemname" || h == "item" || h == "product" || h == "productname") found.item = i;
        else if (h == "quantity" || h == "qty") found.quantity = i;
        else if (h == "unitprice" || h == "price" || h == "unitpricepkr" || h == "pricepkr") found.price = i;
        else if (h == "paymentmethod" || h == "method" || h == "payment") found.method = i;
    }
    if (found.id < 0 || found.date < 0 || found.item < 0 || found.quantity < 0 || found.price < 0
        || found.method < 0) {
        return false;
    }
    map = found;
    return true;
}

// Tidies prices the way Excel may save them: "PKR 1,250.00" or "1,250.00".
// The commas are removed only if they are real thousands separators, so a
// value such as "12,5" (a European decimal comma) is still rejected.
std::string cleanPriceText(const std::string& text)
{
    std::string t = trim(text);
    const std::string lower = toLowerAscii(t);
    if (lower.compare(0, 3, "pkr") == 0) t = trim(t.substr(3));
    else if (lower.compare(0, 3, "rs.") == 0) t = trim(t.substr(3));
    else if (lower.compare(0, 2, "rs") == 0) t = trim(t.substr(2));

    if (t.find(',') == std::string::npos) return t;

    // The part before the dot must look like 1,250 or 12,345,678:
    // a first group of 1-3 digits, then groups of exactly 3 digits.
    const std::string wholePart = t.substr(0, t.find('.'));
    std::vector<std::string> groups(1);
    for (char c : wholePart) {
        if (c == ',') groups.emplace_back();
        else groups.back() += c;
    }
    for (std::size_t g = 0; g < groups.size(); ++g) {
        const bool rightSize = (g == 0) ? (groups[g].size() >= 1 && groups[g].size() <= 3)
                                        : (groups[g].size() == 3);
        if (!rightSize || !isAllDigits(groups[g])) return t;   // not thousands separators
    }

    std::string cleaned;
    for (char c : t) {
        if (c != ',') cleaned += c;
    }
    return cleaned;
}

std::string field(const std::vector<std::string>& fields, int index)
{
    return index < static_cast<int>(fields.size()) ? trim(fields[static_cast<std::size_t>(index)]) : "";
}

bool isEmptyRow(const std::vector<std::string>& fields)
{
    for (const std::string& f : fields) {
        if (!trim(f).empty()) return false;
    }
    return true;
}

} // namespace

SalesCsvContent parse(const std::string& csvText, DateOrder dateOrder)
{
    SalesCsvContent content;
    const CsvDocument document = Csv::parse(csvText);
    if (document.records.empty()) return content;

    // Is the first row a heading row? It is, unless it already holds a sale.
    ColumnMap columns;
    std::size_t firstDataRow = 0;
    {
        const std::vector<std::string>& first = document.records[0].fields;
        int id = 0;
        std::string ignored;
        if (!parseSalesId(field(first, 0), id, ignored)) {
            content.hadHeadingRow = true;
            firstDataRow = 1;
            mapColumnsByName(first, columns);   // keeps the original order if names are unknown
        }
    }

    std::map<int, int> lineOfId;   // Sales ID -> line where it first appeared

    for (std::size_t r = firstDataRow; r < document.records.size(); ++r) {
        const CsvRecord& record = document.records[r];
        if (isEmptyRow(record.fields)) continue;   // Excel sometimes saves rows of only commas
        ++content.rowsRead;

        auto reject = [&](const std::string& reason) {
            content.issues.push_back({record.lineNumber, reason});
        };

        if (static_cast<int>(record.fields.size()) <= columns.highest()) {
            reject("Expected at least 6 values but found " + std::to_string(record.fields.size()) + ".");
            continue;
        }

        Sale sale;
        std::string error;
        const std::string idText = field(record.fields, columns.id);
        if (!parseSalesId(idText, sale.id, error)) {
            reject("Sales ID '" + idText + "' is not a whole number from 1 to 999999999.");
            continue;
        }

        const std::string dateText = field(record.fields, columns.date);
        const std::optional<std::string> date = normalizeDate(dateText, dateOrder);
        if (!date) {
            reject("Date '" + dateText + "' is not a valid date"
                   + (dateOrder == DateOrder::YearMonthDay
                          ? std::string(" in YYYY-MM-DD format.")
                          : std::string(" in the selected date format.")));
            continue;
        }
        sale.date = *date;

        sale.item = field(record.fields, columns.item);
        if (!validateItemName(sale.item, error)) {
            reject(error);
            continue;
        }

        const std::string quantityText = field(record.fields, columns.quantity);
        if (!parseQuantity(quantityText, sale.quantity, error)) {
            reject("Quantity '" + quantityText + "' is not a whole number from 1 to 999999.");
            continue;
        }

        const std::string priceText = field(record.fields, columns.price);
        if (!parseUnitPrice(cleanPriceText(priceText), sale.unitPriceCents, error)) {
            reject("Unit price '" + priceText + "' is not a number from 0 to 1000000000 with at most 2 decimals.");
            continue;
        }

        const std::string methodText = field(record.fields, columns.method);
        if (!parseMethod(methodText, sale.method, error)) {
            reject("Payment method '" + methodText + "' is not Cash, Card or Other.");
            continue;
        }

        auto seen = lineOfId.find(sale.id);
        if (seen != lineOfId.end()) {
            reject("Sales ID " + std::to_string(sale.id) + " is repeated (first used on line "
                   + std::to_string(seen->second) + ").");
            continue;
        }
        lineOfId[sale.id] = record.lineNumber;
        content.sales.push_back(sale);
    }
    return content;
}

bool readFile(const std::string& path, DateOrder dateOrder, SalesCsvContent& content, std::string& error)
{
    std::string text;
    if (!FileIO::readWholeFile(path, text, error)) return false;
    content = parse(text, dateOrder);
    return true;
}

std::string build(const std::vector<Sale>& sales)
{
    std::string text = Csv::kUtf8Bom;
    text += kHeadingRow;
    text += "\r\n";
    for (const Sale& sale : sales) {
        text += Csv::joinFields({std::to_string(sale.id), sale.date, sale.item,
                                 std::to_string(sale.quantity), formatAmount(sale.unitPriceCents),
                                 paymentMethodToString(sale.method), formatAmount(sale.totalCents())});
        text += "\r\n";
    }
    return text;
}

bool writeFile(const std::string& path, const std::vector<Sale>& sales, bool keepBackup, std::string& error)
{
    return FileIO::writeFileAtomically(path, build(sales), keepBackup, error);
}

} // namespace SalesCsv
