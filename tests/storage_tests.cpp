// Tests for the storage layer: CSV parsing/writing, safe file saving,
// settings, report export, and compatibility with the original sales.csv.

#include <string>
#include <vector>

#include "core/DateUtils.h"
#include "services/ReportExporter.h"
#include "storage/AppSettings.h"
#include "storage/CsvParser.h"
#include "storage/FileIO.h"
#include "storage/SalesCsv.h"
#include "TestHelpers.h"

#ifndef _WIN32
#include <unistd.h>   // geteuid: permission tests need a normal (non-admin) user
#endif

namespace {

Sale makeSale(int id, const std::string& date, const std::string& item, int qty, Cents price, PaymentMethod m)
{
    Sale s;
    s.id = id;
    s.date = date;
    s.item = item;
    s.quantity = qty;
    s.unitPriceCents = price;
    s.method = m;
    return s;
}

bool sameSale(const Sale& a, const Sale& b)
{
    return a.id == b.id && a.date == b.date && a.item == b.item && a.quantity == b.quantity
           && a.unitPriceCents == b.unitPriceCents && a.method == b.method;
}

bool runningAsAdmin()
{
#ifdef _WIN32
    return false;
#else
    return geteuid() == 0;   // root ignores file permissions
#endif
}

const std::string kTestData = TEST_DATA_DIR;   // set by tests/CMakeLists.txt

} // namespace

static void testCsvParser()
{
    std::cout << "CsvParser\n";
    CsvDocument doc = Csv::parse("a,b,c\n1,\"Rice, 5kg\",\"Chai \"\"Special\"\"\"\r\n\n2,x,y");
    CHECK_EQ(doc.records.size(), std::size_t(3));      // the empty line is skipped
    CHECK_EQ(doc.records[1].fields[1], std::string("Rice, 5kg"));
    CHECK_EQ(doc.records[1].fields[2], std::string("Chai \"Special\""));
    CHECK_EQ(doc.records[2].fields[2], std::string("y"));   // last line without a line break
    CHECK_EQ(doc.records[2].lineNumber, 4);                   // line numbers count the empty line

    doc = Csv::parse("\xEF\xBB\xBFSalesID,Date\n1,2025-11-01\n");
    CHECK_EQ(doc.records[0].fields[0], std::string("SalesID"));   // BOM removed

    doc = Csv::parse("SalesID;SalesDate;ItemName\n1;2025-11-01;Tea, green\n");
    CHECK_EQ(doc.delimiter, ';');
    CHECK_EQ(doc.records[1].fields[2], std::string("Tea, green"));

    doc = Csv::parse("1,\"two\nlines\",3\n4,5,6\n");
    CHECK_EQ(doc.records.size(), std::size_t(2));
    CHECK_EQ(doc.records[0].fields[1], std::string("two\nlines"));
    CHECK_EQ(doc.records[1].lineNumber, 3);

    CHECK_EQ(Csv::escapeField("Tea"), std::string("Tea"));
    CHECK_EQ(Csv::escapeField("Rice, 5kg"), std::string("\"Rice, 5kg\""));
    CHECK_EQ(Csv::escapeField("Chai \"Special\""), std::string("\"Chai \"\"Special\"\"\""));
    CHECK_EQ(Csv::joinFields({"1", "a,b", "c"}), std::string("1,\"a,b\",c"));

    CHECK(Csv::isValidUtf8("Caf\xC3\xA9 \xDA\x86\xD8\xA7\xD8\xA6\xDB\x92"));   // Café چائے
    CHECK(!Csv::isValidUtf8("Caf\xE9"));                                         // Windows-1252 é
    CHECK(!Csv::isValidUtf8("\xC3"));                                            // cut-off character
    CHECK_EQ(Csv::windows1252ToUtf8("Caf\xE9 \x80"), std::string("Caf\xC3\xA9 \xE2\x82\xAC"));
    // a whole Windows-1252 file is converted automatically
    doc = Csv::parse("Caf\xE9,1\n");
    CHECK_EQ(doc.records[0].fields[0], std::string("Caf\xC3\xA9"));
}

static void testDateUtils()
{
    std::cout << "DateUtils\n";
    CHECK_EQ(normalizeDate("2025-11-08", DateOrder::YearMonthDay).value_or("?"), std::string("2025-11-08"));
    CHECK_EQ(normalizeDate("2025/1/8", DateOrder::YearMonthDay).value_or("?"), std::string("2025-01-08"));
    CHECK_EQ(normalizeDate("2025-11-08 00:00:00", DateOrder::YearMonthDay).value_or("?"), std::string("2025-11-08"));
    CHECK_EQ(normalizeDate("08/11/2025", DateOrder::DayMonthYear).value_or("?"), std::string("2025-11-08"));
    CHECK_EQ(normalizeDate("11/08/2025", DateOrder::MonthDayYear).value_or("?"), std::string("2025-11-08"));
    CHECK_EQ(normalizeDate("8.11.2025", DateOrder::DayMonthYear).value_or("?"), std::string("2025-11-08"));
    CHECK_EQ(normalizeDate("2025-11-08", DateOrder::DayMonthYear).value_or("?"), std::string("2025-11-08"));
    CHECK(!normalizeDate("08/11/2025", DateOrder::YearMonthDay));   // day-first needs the option
    CHECK(!normalizeDate("31/02/2025", DateOrder::DayMonthYear));   // not a real date
    CHECK(!normalizeDate("08/11/25", DateOrder::DayMonthYear));     // 2-digit year
    CHECK(!normalizeDate("", DateOrder::YearMonthDay));
    CHECK(!normalizeDate("yesterday", DateOrder::YearMonthDay));

    CHECK_EQ(addDays("2025-02-28", 1), std::string("2025-03-01"));
    CHECK_EQ(addDays("2024-02-28", 1), std::string("2024-02-29"));
    CHECK_EQ(addDays("2025-12-31", 1), std::string("2026-01-01"));
    CHECK_EQ(addDays("2026-01-01", -1), std::string("2025-12-31"));
    CHECK_EQ(addMonths("2025-12", 1), std::string("2026-01"));
    CHECK_EQ(addMonths("2025-01", -1), std::string("2024-12"));
}

static void testOriginalFileCompatibility()
{
    std::cout << "SalesCsv: original sales.csv compatibility\n";
    // parity_sales.csv is in exactly the format the original program wrote
    SalesCsvContent content;
    std::string error;
    CHECK(SalesCsv::readFile(kTestData + "/parity_sales.csv", DateOrder::YearMonthDay, content, error));
    CHECK(content.hadHeadingRow);
    CHECK_EQ(content.sales.size(), std::size_t(10));
    CHECK(content.issues.empty());
    CHECK(sameSale(content.sales[0], makeSale(1, "2025-11-01", "Tea", 10, 8000, PaymentMethod::Cash)));
    CHECK(sameSale(content.sales[9], makeSale(10, "2025-12-10", "Fresh Juice", 2, 24999, PaymentMethod::Card)));

    // Writing the same records produces the original layout, line for line
    // (plus a BOM and Windows line endings, which the original reader ignores)
    std::string written = SalesCsv::build(content.sales);
    CHECK(written.compare(0, 3, Csv::kUtf8Bom) == 0);
    written.erase(0, 3);
    std::string withoutCr;
    for (char c : written) {
        if (c != '\r') withoutCr += c;
    }
    CHECK_EQ(withoutCr, readText(kTestData + "/parity_sales.csv"));
}

static void testSalesCsvRows()
{
    std::cout << "SalesCsv: row checking\n";
    const std::string text =
        "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod,TotalAmount\n"
        "1,2025-11-01,Tea,10,80.00,cash,999\n"            // line 2: ok (wrong total ignored, method any case)
        "abc,2025-11-01,Tea,1,80,Cash\n"                   // line 3: bad ID
        "3,2025-02-30,Tea,1,80,Cash\n"                     // line 4: bad date
        "4,2025-11-01,,1,80,Cash\n"                        // line 5: empty item
        "5,2025-11-01,Tea,0,80,Cash\n"                     // line 6: quantity 0
        "6,2025-11-01,Tea,1,1.999,Cash\n"                  // line 7: 3 decimals
        "7,2025-11-01,Tea,1,80,Cheque\n"                   // line 8: bad method
        "8,2025-11-01,Tea\n"                               // line 9: too few values
        ",,,,,,\n"                                         // line 10: empty Excel row, ignored
        "1,2025-11-02,Coffee,1,350,Card\n"                 // line 11: repeated ID
        "12,2025-11-03,\"Rice, 5kg\",2,\"1,250.00\",Other\n"   // line 12: ok, quoted comma + thousands
        "13,2025-11-03,Notebook,1,PKR 80,Cash\n"           // line 13: ok, PKR prefix
        "14,2025-11-03,Pen,1,\"12,5\",Cash\n";             // line 14: decimal comma, rejected

    const SalesCsvContent c = SalesCsv::parse(text);
    CHECK_EQ(c.sales.size(), std::size_t(3));
    CHECK_EQ(c.rowsRead, 12);
    CHECK_EQ(c.issues.size(), std::size_t(9));
    const std::vector<int> badLines = {3, 4, 5, 6, 7, 8, 9, 11, 14};
    std::size_t matched = 0;
    for (int line : badLines) {
        for (const RowIssue& issue : c.issues) {
            if (issue.lineNumber == line) {
                ++matched;
                break;
            }
        }
    }
    CHECK_EQ(matched, badLines.size());
    CHECK(c.issues[0].reason.find("abc") != std::string::npos);       // the message names the value
    CHECK(c.issues.back().reason.find("12,5") != std::string::npos);
    CHECK(c.sales[0].method == PaymentMethod::Cash);
    CHECK_EQ(c.sales[1].item, std::string("Rice, 5kg"));
    CHECK_EQ(c.sales[1].unitPriceCents, 125000);
    CHECK_EQ(c.sales[2].unitPriceCents, 8000);

    // No heading row: the first line is data
    SalesCsvContent noHeading = SalesCsv::parse("1,2025-11-01,Tea,1,80,Cash\n2,2025-11-01,Tea,1,80,Cash\n");
    CHECK(!noHeading.hadHeadingRow);
    CHECK_EQ(noHeading.sales.size(), std::size_t(2));

    // Columns rearranged in Excel: found by their names
    SalesCsvContent moved = SalesCsv::parse(
        "ItemName,PaymentMethod,SalesID,UnitPrice,Quantity,SalesDate\nTea,Card,7,80.50,3,2025-11-09\n");
    CHECK_EQ(moved.sales.size(), std::size_t(1));
    CHECK(sameSale(moved.sales[0], makeSale(7, "2025-11-09", "Tea", 3, 8050, PaymentMethod::Card)));

    // Excel day-first dates are rejected by default, accepted with the option
    const std::string excelDates = "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod\n1,08/11/2025,Tea,1,80,Cash\n";
    CHECK_EQ(SalesCsv::parse(excelDates).sales.size(), std::size_t(0));
    CHECK_EQ(SalesCsv::parse(excelDates, DateOrder::DayMonthYear).sales.at(0).date, std::string("2025-11-08"));

    // Semicolon file from a European Excel
    CHECK_EQ(SalesCsv::parse("SalesID;SalesDate;ItemName;Quantity;UnitPrice;PaymentMethod\n1;2025-11-08;Tea;1;80;Cash\n")
                 .sales.size(), std::size_t(1));

    // Empty file and heading-only file
    CHECK(SalesCsv::parse("").sales.empty());
    CHECK(SalesCsv::parse(SalesCsv::kHeadingRow).sales.empty());
}

static void testRoundTrip()
{
    std::cout << "SalesCsv: export/import round trip\n";
    const std::vector<Sale> original = {
        makeSale(1, "2025-11-01", "Tea", 10, 8000, PaymentMethod::Cash),
        makeSale(2, "2025-11-01", "Rice, 5kg bag", 1, 125050, PaymentMethod::Card),
        makeSale(3, "2025-11-02", "Chai \"Special\"", 3, 5, PaymentMethod::Other),
        makeSale(4, "2025-11-02", "\xDA\x86\xD8\xA7\xD8\xA6\xDB\x92", 2, 9900, PaymentMethod::Cash),   // چائے (Urdu)
        makeSale(5, "2025-11-03", "Café crème", 1, 0, PaymentMethod::Card),
        makeSale(999999999, "2024-02-29", "Max values", 999999, kMaxUnitPriceCents, PaymentMethod::Other),
    };
    TempFolder temp;
    const std::string path = temp.file("round_trip.csv");
    std::string error;
    CHECK(SalesCsv::writeFile(path, original, false, error));

    SalesCsvContent back;
    CHECK(SalesCsv::readFile(path, DateOrder::YearMonthDay, back, error));
    CHECK(back.issues.empty());
    CHECK_EQ(back.sales.size(), original.size());
    for (std::size_t i = 0; i < original.size() && i < back.sales.size(); ++i) {
        CHECK(sameSale(original[i], back.sales[i]));
    }
    // Writing again gives exactly the same bytes (nothing drifts)
    CHECK_EQ(SalesCsv::build(back.sales), readText(path));
}

static void testSafeSaving()
{
    std::cout << "FileIO: safe saving and errors\n";
    TempFolder temp;
    const std::string path = temp.file("new folder/sales.csv");   // the folder does not exist yet
    std::string error;

    CHECK(FileIO::writeFileAtomically(path, "version 1", true, error));
    CHECK_EQ(readText(path), std::string("version 1"));
    CHECK(!FileIO::fileExists(path + ".bak"));                    // nothing to back up the first time

    CHECK(FileIO::writeFileAtomically(path, "version 2", true, error));
    CHECK_EQ(readText(path), std::string("version 2"));
    CHECK_EQ(readText(path + ".bak"), std::string("version 1"));  // previous version kept
    CHECK(!FileIO::fileExists(path + ".tmp"));                    // no leftovers

    CHECK(FileIO::writeFileAtomically(path, "version 3", false, error));
    CHECK(!FileIO::fileExists(path + ".bak"));

    // Missing file
    std::string contents;
    CHECK(!FileIO::readWholeFile(temp.file("missing.csv"), contents, error));
    CHECK(!error.empty());

    // The target is a folder: refused, nothing created
    std::filesystem::create_directories(temp.file("a folder.csv"));
    CHECK(!FileIO::writeFileAtomically(temp.file("a folder.csv"), "x", true, error));
    CHECK(!FileIO::readWholeFile(temp.file("a folder.csv"), contents, error));

    // The "folder" is really a file: cannot save there
    writeText(temp.file("not_a_folder"), "x");
    CHECK(!FileIO::writeFileAtomically(temp.file("not_a_folder/sales.csv"), "x", true, error));
    CHECK(!error.empty());

    // Read-only folder (like a locked or protected location)
    const std::string lockedFolder = temp.file("locked");
    std::filesystem::create_directories(lockedFolder);
    writeText(lockedFolder + "/sales.csv", "precious data");
    std::filesystem::permissions(lockedFolder, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec,
                                 std::filesystem::perm_options::replace);
    if (runningAsAdmin()) {
        std::cout << "  (read-only folder test skipped: running as administrator/root ignores permissions)\n";
    } else {
        CHECK(!FileIO::writeFileAtomically(lockedFolder + "/sales.csv", "overwrite!", true, error));
        CHECK(!error.empty());
        CHECK_EQ(readText(lockedFolder + "/sales.csv"), std::string("precious data"));   // untouched
    }
    std::filesystem::permissions(lockedFolder, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace);

    // Unreadable file
    writeText(temp.file("secret.csv"), "x");
    std::filesystem::permissions(temp.file("secret.csv"), std::filesystem::perms::none,
                                 std::filesystem::perm_options::replace);
    if (!runningAsAdmin()) {
        CHECK(!FileIO::readWholeFile(temp.file("secret.csv"), contents, error));
    }
    std::filesystem::permissions(temp.file("secret.csv"), std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace);
}

static void testSettings()
{
    std::cout << "AppSettings\n";
    TempFolder temp;
    AppSettings settings(temp.file("config/settings.ini"));
    CHECK(!settings.load());                       // first run: no file yet
    CHECK(!settings.firstRunCompleted());
    CHECK(settings.dataFilePath() == AppSettings::defaultDataFilePath());

    const std::string custom = temp.file("My Data/ledger.csv");
    settings.setDataFilePath(custom);
    settings.setFirstRunCompleted(true);
    std::string error;
    CHECK(settings.save(error));

    AppSettings again(temp.file("config/settings.ini"));   // like restarting the program
    CHECK(again.load());
    CHECK_EQ(again.dataFilePath(), custom);
    CHECK(again.firstRunCompleted());

    const std::string defaultPath = AppSettings::defaultDataFilePath();
    CHECK(defaultPath.find("DailySalesLedger") != std::string::npos);
    CHECK(defaultPath.find("sales.csv") != std::string::npos);
    CHECK(defaultPath.find("Documents") != std::string::npos);
}

static void testReportExport()
{
    std::cout << "ReportExporter\n";
    SalesCsvContent content;
    std::string error;
    SalesCsv::readFile(kTestData + "/parity_sales.csv", DateOrder::YearMonthDay, content, error);

    const std::string csv = ReportExporter::buildReportCsv(content.sales, "2025-11-01", "2025-12-31", TrendGrouping::Monthly);
    CHECK(csv.find("Total revenue,8569.98") != std::string::npos);
    CHECK(csv.find("Average transaction value,857.00") != std::string::npos);
    CHECK(csv.find("2025-11,5,32,4270.00") != std::string::npos);
    CHECK(csv.find("Card,4,4649.98,54.26") != std::string::npos);
    CHECK(csv.find("1,Tea,15,1200.00,2") != std::string::npos);

    TempFolder temp;
    CHECK(ReportExporter::writeReportCsv(temp.file("report.csv"), content.sales, "", "", TrendGrouping::Daily, error));
    CHECK(readText(temp.file("report.csv")).find("REVENUE BY DAY") != std::string::npos);

    // Empty data still gives a valid report
    CHECK(ReportExporter::buildReportCsv({}, "", "", TrendGrouping::Daily).find("Total revenue,0.00") != std::string::npos);
}

int main()
{
    std::cout << "Running storage tests...\n";
    testCsvParser();
    testDateUtils();
    testOriginalFileCompatibility();
    testSalesCsvRows();
    testRoundTrip();
    testSafeSaving();
    testSettings();
    testReportExport();
    return finishTests();
}
