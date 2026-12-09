// Automatic tests for the core business logic.
//
// No test framework is needed: CHECK prints a message when something is
// wrong and counts the failure. The program returns 0 only if every check
// passed, which is what CTest looks at.
//
// The "parity" tests use the same 10 sales as tests/parity_sales.csv.
// Their expected numbers were taken from the ORIGINAL console program's
// output, to prove the new code calculates exactly the same results.

#include <cmath>
#include <string>
#include <vector>

#include "core/Money.h"
#include "core/PaymentMethod.h"
#include "core/ReportService.h"
#include "core/SalesLedger.h"
#include "core/StringUtils.h"
#include "core/Validation.h"
#include "TestHelpers.h"

// Shortcut for building a Sale in one line
static Sale makeSale(int id, const std::string& date, const std::string& item, int qty,
                     Cents priceCents, PaymentMethod method)
{
    Sale s;
    s.id = id;
    s.date = date;
    s.item = item;
    s.quantity = qty;
    s.unitPriceCents = priceCents;
    s.method = method;
    return s;
}

// The parity dataset (same rows as tests/parity_sales.csv)
static SalesLedger makeParityLedger()
{
    using PM = PaymentMethod;
    SalesLedger ledger;
    std::string error;
    const std::vector<Sale> rows = {
        makeSale(1, "2025-11-01", "Tea", 10, 8000, PM::Cash),
        makeSale(2, "2025-11-01", "Coffee", 2, 35000, PM::Card),
        makeSale(3, "2025-11-02", "Samosa", 12, 6000, PM::Cash),
        makeSale(4, "2025-11-02", "tea", 5, 8000, PM::Other),
        makeSale(5, "2025-11-15", "Chicken Biryani", 3, 55000, PM::Card),
        makeSale(6, "2025-12-01", "Coffee", 4, 35000, PM::Cash),
        makeSale(7, "2025-12-01", "Mineral Water", 6, 10000, PM::Cash),
        makeSale(8, "2025-12-03", "Cake Slice", 6, 30000, PM::Card),
        makeSale(9, "2025-12-03", "Notebook", 1, 0, PM::Other),
        makeSale(10, "2025-12-10", "Fresh Juice", 2, 24999, PM::Card),
    };
    for (const Sale& s : rows) {
        if (!ledger.addSale(s, error)) std::cout << "  setup error: " << error << "\n";
    }
    return ledger;
}

// ---------------------------------------------------------------

static void testStringUtils()
{
    std::cout << "StringUtils\n";
    CHECK_EQ(trim("  Tea \r"), std::string("Tea"));
    CHECK_EQ(trim("   "), std::string(""));
    CHECK_EQ(toLowerAscii("CaKe 2"), std::string("cake 2"));
    CHECK(containsIgnoreCase("Chicken Biryani", "BIRY"));
    CHECK(!containsIgnoreCase("Tea", "coffee"));
    CHECK(isAllDigits("0123"));
    CHECK(!isAllDigits(""));
    CHECK(!isAllDigits("12a"));
}

static void testMoney()
{
    std::cout << "Money\n";
    CHECK_EQ(parseCents("250.75").value_or(-1), 25075);
    CHECK_EQ(parseCents("250.7").value_or(-1), 25070);   // .7 means 70 paisa
    CHECK_EQ(parseCents("250").value_or(-1), 25000);
    CHECK_EQ(parseCents("5.").value_or(-1), 500);         // accepted by the original too
    CHECK_EQ(parseCents(".5").value_or(-1), 50);
    CHECK_EQ(parseCents("0").value_or(-1), 0);
    CHECK_EQ(parseCents("00012.30").value_or(-1), 1230);
    CHECK_EQ(parseCents("1000000000").value_or(-1), kMaxUnitPriceCents);
    CHECK(!parseCents("1000000000.01"));                  // above the maximum
    CHECK(!parseCents("99999999999999999999999"));        // must not overflow
    CHECK(!parseCents("1.999"));                          // more than 2 decimals
    CHECK(!parseCents(""));
    CHECK(!parseCents("."));
    CHECK(!parseCents("1.2.3"));
    CHECK(!parseCents("-5"));
    CHECK(!parseCents("1,250"));
    CHECK(!parseCents("abc"));

    CHECK_EQ(formatAmount(25075), std::string("250.75"));
    CHECK_EQ(formatAmount(5), std::string("0.05"));
    CHECK_EQ(formatAmount(0), std::string("0.00"));
    CHECK_EQ(formatPKR(0), std::string("PKR 0.00"));
    CHECK_EQ(formatPKR(99), std::string("PKR 0.99"));
    CHECK_EQ(formatPKR(100000), std::string("PKR 1,000.00"));
    CHECK_EQ(formatPKR(125000075), std::string("PKR 1,250,000.75"));
    CHECK_EQ(formatPKR(kMaxUnitPriceCents), std::string("PKR 1,000,000,000.00"));
}

static void testPaymentMethod()
{
    std::cout << "PaymentMethod\n";
    CHECK(parsePaymentMethod("cash") == PaymentMethod::Cash);
    CHECK(parsePaymentMethod("  CARD ") == PaymentMethod::Card);
    CHECK(parsePaymentMethod("Other") == PaymentMethod::Other);
    CHECK(!parsePaymentMethod("UPI"));
    CHECK(!parsePaymentMethod(""));
    CHECK_EQ(paymentMethodToString(PaymentMethod::Card), std::string("Card"));
    CHECK_EQ(paymentMethodIndex(PaymentMethod::Other), 2);
    CHECK(paymentMethodFromIndex(1) == PaymentMethod::Card);
}

static void testValidation()
{
    std::cout << "Validation\n";
    CHECK(isValidDate("2025-11-08"));
    CHECK(isValidDate("2024-02-29"));    // leap year
    CHECK(isValidDate("2000-02-29"));    // divisible by 400: leap year
    CHECK(!isValidDate("1900-02-29"));   // divisible by 100: not a leap year
    CHECK(!isValidDate("2023-02-29"));
    CHECK(!isValidDate("2025-04-31"));
    CHECK(!isValidDate("2025-13-01"));
    CHECK(!isValidDate("2025-00-10"));
    CHECK(!isValidDate("2025-1-01"));
    CHECK(!isValidDate("08/11/2025"));   // Excel's regional format
    CHECK(!isValidDate("0000-01-01"));

    CHECK(isValidMonth("2025-11"));
    CHECK(!isValidMonth("2025-13"));
    CHECK(!isValidMonth("2025/11"));

    std::string error;
    int number = 0;
    CHECK(parseSalesId("123456789", number, error));
    CHECK_EQ(number, 123456789);
    CHECK(!parseSalesId("1234567890", number, error));   // 10 digits
    CHECK(!parseSalesId("0", number, error));
    CHECK(!parseSalesId("-4", number, error));
    CHECK(!parseSalesId("", number, error));

    CHECK(parseQuantity(" 999999 ", number, error));
    CHECK_EQ(number, 999999);
    CHECK(!parseQuantity("1000000", number, error));
    CHECK(!parseQuantity("0", number, error));
    CHECK(!parseQuantity("2.5", number, error));

    Cents cents = 0;
    CHECK(parseUnitPrice(" 80.00 ", cents, error));
    CHECK_EQ(cents, 8000);
    CHECK(!parseUnitPrice("1.999", cents, error));
    CHECK(error.find("2 decimal places") != std::string::npos);   // the message explains why

    PaymentMethod method = PaymentMethod::Cash;
    CHECK(parseMethod("card", method, error));
    CHECK(method == PaymentMethod::Card);
    CHECK(!parseMethod("cheque", method, error));

    CHECK(validateItemName("Chicken Biryani", error));
    CHECK(validateItemName("Chai \"special\"", error));   // quotes are fine
    CHECK(!validateItemName("   ", error));
    CHECK(validateItemName("Rice, 5kg", error));           // commas are allowed (CSV quotes them)
    CHECK(!validateItemName("two\nlines", error));
}

static void testLedger()
{
    std::cout << "SalesLedger\n";
    SalesLedger ledger;
    std::string error;

    CHECK(ledger.isEmpty());
    CHECK_EQ(ledger.nextAvailableId(), 1);

    CHECK(ledger.addSale(makeSale(5, "2025-11-08", "  Tea  ", 3, 8000, PaymentMethod::Cash), error));
    CHECK_EQ(ledger.count(), 1);
    CHECK_EQ(ledger.findSale(5)->item, std::string("Tea"));   // spaces trimmed
    CHECK_EQ(ledger.nextAvailableId(), 6);

    // duplicate ID is rejected and nothing is added
    CHECK(!ledger.addSale(makeSale(5, "2025-11-09", "Coffee", 1, 100, PaymentMethod::Card), error));
    CHECK(error.find("already exists") != std::string::npos);
    CHECK_EQ(ledger.count(), 1);

    // invalid sales are rejected and nothing is added
    CHECK(!ledger.addSale(makeSale(6, "2025-02-30", "Coffee", 1, 100, PaymentMethod::Card), error));
    CHECK(!ledger.addSale(makeSale(6, "2025-11-09", "", 1, 100, PaymentMethod::Card), error));
    CHECK(!ledger.addSale(makeSale(6, "2025-11-09", "Coffee", 0, 100, PaymentMethod::Card), error));
    CHECK(!ledger.addSale(makeSale(0, "2025-11-09", "Coffee", 1, 100, PaymentMethod::Card), error));
    CHECK(!ledger.addSale(makeSale(6, "2025-11-09", "Coffee", 1, -1, PaymentMethod::Card), error));
    CHECK_EQ(ledger.count(), 1);

    CHECK(ledger.addSale(makeSale(6, "2025-11-09", "Coffee", 2, 35000, PaymentMethod::Card), error));

    // update changes the fields, and the total is recalculated automatically
    Sale changed = *ledger.findSale(6);
    changed.quantity = 4;
    CHECK(ledger.updateSale(changed, error));
    CHECK_EQ(ledger.findSale(6)->totalCents(), 140000);

    // an invalid update leaves the old record untouched
    changed.date = "2025-13-01";
    CHECK(!ledger.updateSale(changed, error));
    CHECK_EQ(ledger.findSale(6)->date, std::string("2025-11-09"));

    // updating a record that does not exist
    CHECK(!ledger.updateSale(makeSale(99, "2025-11-09", "X", 1, 1, PaymentMethod::Cash), error));

    // search ignores capital letters
    CHECK_EQ(ledger.searchByItem("COF").size(), std::size_t(1));
    CHECK_EQ(ledger.searchByItem("zzz").size(), std::size_t(0));

    // delete keeps the order of the remaining records
    CHECK(ledger.addSale(makeSale(7, "2025-11-10", "Cake", 1, 30000, PaymentMethod::Other), error));
    CHECK(ledger.removeSale(6));
    CHECK(!ledger.removeSale(6));   // already gone
    CHECK_EQ(ledger.count(), 2);
    CHECK_EQ(ledger.sales()[0].id, 5);
    CHECK_EQ(ledger.sales()[1].id, 7);
    CHECK(ledger.findSale(6) == nullptr);

    // more than the original 500-record limit
    SalesLedger big;
    for (int id = 1; id <= 1500; ++id) {
        big.addSale(makeSale(id, "2025-11-08", "Tea", 1, 8000, PaymentMethod::Cash), error);
    }
    CHECK_EQ(big.count(), 1500);
}

static void testReportsMatchOriginalProgram()
{
    std::cout << "ReportService (parity with the original program)\n";
    const SalesLedger ledger = makeParityLedger();
    CHECK_EQ(ledger.count(), 10);

    // Option 8 - original printed: 8569.98 / 51 / 10 / 857.00 / ID 8 Cake Slice (1800.00)
    const SalesSummary summary = ReportService::summarize(ledger.sales());
    CHECK_EQ(summary.totalRevenueCents, 856998);
    CHECK_EQ(summary.totalUnits, 51LL);
    CHECK_EQ(summary.transactionCount, 10);
    CHECK_EQ(summary.averageTransactionCents, 85700);   // 856.998 rounds to 857.00
    CHECK(summary.hasHighest);
    CHECK_EQ(summary.highestTransaction.id, 8);
    CHECK_EQ(summary.highestTransaction.totalCents(), 180000);

    // Option 9 - original printed: 2 sales, 1120.00, 17 units
    const PeriodReport day = ReportService::periodReport(ledger.sales(), "2025-11-02");
    CHECK_EQ(day.sales.size(), std::size_t(2));
    CHECK_EQ(day.totalRevenueCents, 112000);
    CHECK_EQ(day.totalUnits, 17LL);

    // Option 10 - original printed: 5 sales, 4299.98, 19 units
    const PeriodReport month = ReportService::periodReport(ledger.sales(), "2025-12");
    CHECK_EQ(month.sales.size(), std::size_t(5));
    CHECK_EQ(month.totalRevenueCents, 429998);
    CHECK_EQ(month.totalUnits, 19LL);
    CHECK_EQ(ledger.salesInPeriod("2025-12").size(), std::size_t(5));

    // Option 11 - original ranking (ties at 6 units keep first-seen order):
    // Tea 15 / Samosa 12 / Coffee 6 / Mineral Water 6 / Cake Slice 6 /
    // Chicken Biryani 3 / Fresh Juice 2 / Notebook 1; highest revenue Coffee 2100.00
    const std::vector<ItemTotal> items = ReportService::bestSellingItems(ledger.sales());
    const std::vector<std::string> expectedOrder = {
        "Tea", "Samosa", "Coffee", "Mineral Water", "Cake Slice",
        "Chicken Biryani", "Fresh Juice", "Notebook"};
    CHECK_EQ(items.size(), expectedOrder.size());
    for (std::size_t i = 0; i < items.size() && i < expectedOrder.size(); ++i) {
        CHECK_EQ(items[i].name, expectedOrder[i]);
    }
    CHECK_EQ(items[0].quantity, 15LL);                 // "Tea" + "tea" combined
    CHECK_EQ(items[0].revenueCents, 120000);
    CHECK_EQ(items[0].transactionCount, 2);
    const int bestRevenue = ReportService::highestRevenueIndex(items);
    CHECK_EQ(items[bestRevenue].name, std::string("Coffee"));
    CHECK_EQ(items[bestRevenue].revenueCents, 210000);

    // Option 12 - original printed: Cash 4 / 3520.00 / 41.07,
    // Card 4 / 4649.98 / 54.26, Other 2 / 400.00 / 4.67
    const PaymentBreakdown payments = ReportService::paymentBreakdown(ledger.sales());
    CHECK_EQ(payments.totalRevenueCents, 856998);
    CHECK_EQ(payments.methods[0].transactionCount, 4);
    CHECK_EQ(payments.methods[0].revenueCents, 352000);
    CHECK(std::fabs(payments.methods[0].percentOfRevenue - 41.07) < 0.005);
    CHECK_EQ(payments.methods[1].transactionCount, 4);
    CHECK_EQ(payments.methods[1].revenueCents, 464998);
    CHECK(std::fabs(payments.methods[1].percentOfRevenue - 54.26) < 0.005);
    CHECK_EQ(payments.methods[2].transactionCount, 2);
    CHECK_EQ(payments.methods[2].revenueCents, 40000);
    CHECK(std::fabs(payments.methods[2].percentOfRevenue - 4.67) < 0.005);

    // Option 5 - original found 2 records for "TEA"
    CHECK_EQ(ledger.searchByItem("TEA").size(), std::size_t(2));
}

static void testTrendsAndEmptyData()
{
    std::cout << "ReportService (trends and empty data)\n";
    const SalesLedger ledger = makeParityLedger();

    const std::vector<RevenuePoint> monthly =
        ReportService::revenueTrend(ledger.sales(), TrendGrouping::Monthly);
    CHECK_EQ(monthly.size(), std::size_t(2));
    CHECK_EQ(monthly[0].period, std::string("2025-11"));
    CHECK_EQ(monthly[0].revenueCents, 427000);   // 856998 - 429998
    CHECK_EQ(monthly[1].period, std::string("2025-12"));
    CHECK_EQ(monthly[1].revenueCents, 429998);

    const std::vector<RevenuePoint> daily =
        ReportService::revenueTrend(ledger.sales(), TrendGrouping::Daily);
    CHECK_EQ(daily.size(), std::size_t(6));       // 6 different dates
    CHECK_EQ(daily.front().period, std::string("2025-11-01"));
    CHECK_EQ(daily.back().period, std::string("2025-12-10"));

    // Empty data must never crash or divide by zero
    const std::vector<Sale> none;
    const SalesSummary summary = ReportService::summarize(none);
    CHECK_EQ(summary.transactionCount, 0);
    CHECK_EQ(summary.averageTransactionCents, 0);
    CHECK(!summary.hasHighest);
    CHECK(ReportService::bestSellingItems(none).empty());
    CHECK_EQ(ReportService::highestRevenueIndex({}), -1);
    const PaymentBreakdown payments = ReportService::paymentBreakdown(none);
    CHECK_EQ(payments.totalRevenueCents, 0);
    CHECK(payments.methods[0].percentOfRevenue == 0.0);
    CHECK(ReportService::revenueTrend(none, TrendGrouping::Daily).empty());
    CHECK(ReportService::periodReport(none, "2025-11").sales.empty());

    // Only free items: total revenue 0, percentages stay 0 (no division by zero)
    std::vector<Sale> freeItems = {makeSale(1, "2025-11-08", "Sample", 2, 0, PaymentMethod::Cash)};
    CHECK(ReportService::paymentBreakdown(freeItems).methods[0].percentOfRevenue == 0.0);
}

static void testDashboardHelpers()
{
    std::cout << "ReportService (date ranges, filled trends, recent sales)\n";
    const SalesLedger ledger = makeParityLedger();
    const std::vector<Sale>& sales = ledger.sales();

    CHECK_EQ(ReportService::earliestDate(sales), std::string("2025-11-01"));
    CHECK_EQ(ReportService::latestDate(sales), std::string("2025-12-10"));
    CHECK(ReportService::earliestDate({}).empty());

    // Date range: both ends included, empty = open
    CHECK_EQ(ReportService::filterByDateRange(sales, "2025-11-02", "2025-12-01").size(), std::size_t(5));
    CHECK_EQ(ReportService::filterByDateRange(sales, "", "2025-11-01").size(), std::size_t(2));
    CHECK_EQ(ReportService::filterByDateRange(sales, "2025-12-03", "").size(), std::size_t(3));
    CHECK_EQ(ReportService::filterByDateRange(sales, "", "").size(), std::size_t(10));
    CHECK(ReportService::filterByDateRange(sales, "2026-01-01", "2026-12-31").empty());

    // Filled daily trend: every day from Nov 1 to Dec 10 = 40 points
    const std::vector<RevenuePoint> daily =
        ReportService::revenueTrendFilled(sales, TrendGrouping::Daily, "", "");
    CHECK_EQ(daily.size(), std::size_t(40));
    CHECK_EQ(daily[1].period, std::string("2025-11-02"));
    CHECK_EQ(daily[1].revenueCents, 112000);
    CHECK_EQ(daily[2].revenueCents, 0);                    // Nov 3: no sales, still shown
    Cents sum = 0;
    for (const RevenuePoint& p : daily) sum += p.revenueCents;
    CHECK_EQ(sum, 856998);                                  // nothing lost or doubled

    const std::vector<RevenuePoint> months =
        ReportService::revenueTrendFilled(sales, TrendGrouping::Monthly, "2025-09-15", "2026-01-31");
    CHECK_EQ(months.size(), std::size_t(5));                // Sep, Oct, Nov, Dec, Jan
    CHECK_EQ(months[0].period, std::string("2025-09"));
    CHECK_EQ(months[2].revenueCents, 427000);
    CHECK_EQ(months[4].period, std::string("2026-01"));
    CHECK(ReportService::revenueTrendFilled({}, TrendGrouping::Daily, "", "").empty());

    // Most recent first: by date, then highest ID
    const std::vector<Sale> recent = ReportService::mostRecent(sales, 3);
    CHECK_EQ(recent.size(), std::size_t(3));
    CHECK_EQ(recent[0].id, 10);
    CHECK_EQ(recent[1].id, 9);    // 2025-12-03, higher ID first
    CHECK_EQ(recent[2].id, 8);

    // Top items by revenue: Coffee 2100, Cake Slice 1800, Chicken Biryani 1650 ...
    const std::vector<ItemTotal> byRevenue = ReportService::topItemsByRevenue(sales);
    CHECK_EQ(byRevenue[0].name, std::string("Coffee"));
    CHECK_EQ(byRevenue[1].name, std::string("Cake Slice"));
    CHECK_EQ(byRevenue[2].name, std::string("Chicken Biryani"));
    CHECK_EQ(byRevenue.back().name, std::string("Notebook"));
}

int main()
{
    std::cout << "Running core tests...\n";
    testStringUtils();
    testMoney();
    testPaymentMethod();
    testValidation();
    testLedger();
    testReportsMatchOriginalProgram();
    testTrendsAndEmptyData();
    testDashboardHelpers();

    return finishTests();
}
