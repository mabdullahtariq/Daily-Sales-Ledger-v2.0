// Tests for LedgerService: the layer both front ends use.
// Covers persistence across restarts, failed saves, imports, exports,
// backups and protection against data loss.

#include <string>
#include <vector>

#include "core/ReportService.h"
#include "services/LedgerService.h"
#include "storage/FileIO.h"
#include "TestHelpers.h"

#ifndef _WIN32
#include <unistd.h>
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

bool runningAsAdmin()
{
#ifdef _WIN32
    return false;
#else
    return geteuid() == 0;
#endif
}

int countFilesIn(const std::string& folder)
{
    std::error_code ec;
    int n = 0;
    for (auto it = std::filesystem::directory_iterator(std::filesystem::u8path(folder), ec);
         !ec && it != std::filesystem::directory_iterator(); ++it) {
        ++n;
    }
    return n;
}

const std::string kTestData = TEST_DATA_DIR;

} // namespace

static void testPersistenceAcrossRestarts()
{
    std::cout << "Persistence after restart\n";
    TempFolder temp;
    const std::string path = temp.file("Documents/DailySalesLedger/sales.csv");
    std::string error;
    LoadReport report;

    {
        LedgerService service;
        CHECK(service.open(path, report));           // missing file is fine
        CHECK(!report.fileExisted);
        CHECK(service.sales().empty());
        CHECK(!FileIO::fileExists(path));            // not created until the first change

        CHECK(service.addSale(makeSale(1, "2025-11-01", "Tea", 10, 8000, PaymentMethod::Cash), error));
        CHECK(service.addSale(makeSale(2, "2025-11-02", "Coffee", 2, 35000, PaymentMethod::Card), error));
        CHECK(service.addSale(makeSale(3, "2025-11-03", "Cake", 1, 30000, PaymentMethod::Other), error));
        CHECK(FileIO::fileExists(path));

        // duplicate ID: refused, file unchanged
        const std::string before = readText(path);
        CHECK(!service.addSale(makeSale(2, "2025-11-05", "Other", 1, 100, PaymentMethod::Cash), error));
        CHECK(error.find("already exists") != std::string::npos);
        CHECK_EQ(readText(path), before);

        // invalid data: refused
        CHECK(!service.addSale(makeSale(9, "2025-13-01", "Bad", 1, 100, PaymentMethod::Cash), error));
        CHECK_EQ(service.sales().size(), std::size_t(3));
    }
    {
        LedgerService restarted;                     // a new program run
        CHECK(restarted.open(path, report));
        CHECK(report.fileExisted);
        CHECK_EQ(report.loadedCount, 3);
        CHECK(report.issues.empty());

        Sale changed = *restarted.ledger().findSale(2);
        changed.quantity = 5;
        changed.item = "Coffee, large";
        CHECK(restarted.updateSale(changed, error));
        CHECK(restarted.removeSale(3, error));
        CHECK(!restarted.removeSale(3, error));      // already deleted
        CHECK(!restarted.updateSale(makeSale(77, "2025-11-01", "X", 1, 1, PaymentMethod::Cash), error));
    }
    {
        LedgerService third;
        CHECK(third.open(path, report));
        CHECK_EQ(third.sales().size(), std::size_t(2));
        const Sale* coffee = third.ledger().findSale(2);
        CHECK(coffee != nullptr);
        if (coffee) {
            CHECK_EQ(coffee->quantity, 5);
            CHECK_EQ(coffee->item, std::string("Coffee, large"));
            CHECK_EQ(coffee->totalCents(), 175000);
        }
        CHECK(third.ledger().findSale(3) == nullptr);
        CHECK(FileIO::fileExists(path + ".bak"));     // previous version kept
    }
}

static void testFailedSaveIsUndone()
{
    std::cout << "Failed save is undone (memory matches disk)\n";
    TempFolder temp;
    std::string error;
    LoadReport report;

    // A folder sits where the data file should be, so every save fails
    const std::string blocked = temp.file("blocked.csv");
    std::filesystem::create_directories(std::filesystem::u8path(blocked));
    LedgerService service;
    CHECK(service.open(blocked, report));
    CHECK(!service.addSale(makeSale(1, "2025-11-01", "Tea", 1, 8000, PaymentMethod::Cash), error));
    CHECK(error.find("not saved") != std::string::npos);
    CHECK(service.sales().empty());                  // the add was undone

    // Read-only folder (like a file locked by Excel): existing data untouched
    const std::string folder = temp.file("readonly");
    const std::string path = folder + "/sales.csv";
    LedgerService ok;
    CHECK(ok.open(path, report));
    CHECK(ok.addSale(makeSale(1, "2025-11-01", "Tea", 1, 8000, PaymentMethod::Cash), error));
    const std::string before = readText(path);
    std::filesystem::permissions(std::filesystem::u8path(folder),
                                 std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec,
                                 std::filesystem::perm_options::replace);
    if (runningAsAdmin()) {
        std::cout << "  (read-only folder test skipped: running as administrator/root)\n";
    } else {
        CHECK(!ok.addSale(makeSale(2, "2025-11-02", "Coffee", 1, 100, PaymentMethod::Cash), error));
        CHECK_EQ(ok.sales().size(), std::size_t(1));
        Sale edited = ok.sales()[0];
        edited.quantity = 50;
        CHECK(!ok.updateSale(edited, error));
        CHECK_EQ(ok.sales()[0].quantity, 1);         // update undone
        CHECK(!ok.removeSale(1, error));
        CHECK_EQ(ok.sales().size(), std::size_t(1)); // delete undone
        CHECK_EQ(readText(path), before);            // file untouched
    }
    std::filesystem::permissions(std::filesystem::u8path(folder), std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace);
}

static void testDamagedDataFileIsProtected()
{
    std::cout << "Damaged data file: nothing is lost\n";
    TempFolder temp;
    const std::string path = temp.file("sales.csv");
    const std::string damaged = "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod,TotalAmount\n"
                                "1,2025-11-01,Tea,10,80.00,Cash,800.00\n"
                                "2,not-a-date,Coffee,2,350.00,Card,700.00\n"
                                "3,2025-11-02,Samosa,12,60.00,Cash,720.00\n";
    writeText(path, damaged);

    LedgerService service;
    LoadReport report;
    std::string error;
    CHECK(service.open(path, report));
    CHECK_EQ(report.loadedCount, 2);
    CHECK_EQ(report.issues.size(), std::size_t(1));
    CHECK_EQ(report.issues[0].lineNumber, 3);
    CHECK(!report.safetyCopyPath.empty());
    CHECK_EQ(readText(report.safetyCopyPath), damaged);   // exact copy, bad row included

    // Saving now drops the bad row from sales.csv, but the copy still has it
    CHECK(service.addSale(makeSale(4, "2025-11-03", "Cake", 1, 30000, PaymentMethod::Card), error));
    CHECK(readText(report.safetyCopyPath).find("not-a-date") != std::string::npos);

    // A file that cannot be read at all is never overwritten
    const std::string unreadable = temp.file("unreadable.csv");
    writeText(unreadable, "SalesID\n1,2025-11-01,Tea,1,80,Cash\n");
    std::filesystem::permissions(std::filesystem::u8path(unreadable), std::filesystem::perms::none,
                                 std::filesystem::perm_options::replace);
    if (!runningAsAdmin()) {
        LedgerService blocked;
        CHECK(!blocked.open(unreadable, report));
        CHECK(!report.error.empty());
        CHECK(!blocked.canSave());
        CHECK(!blocked.addSale(makeSale(5, "2025-11-03", "Cake", 1, 1, PaymentMethod::Card), error));
    }
    std::filesystem::permissions(std::filesystem::u8path(unreadable), std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace);
    CHECK_EQ(readText(unreadable), std::string("SalesID\n1,2025-11-01,Tea,1,80,Cash\n"));
}

static void testImport()
{
    std::cout << "Import\n";
    TempFolder temp;
    const std::string path = temp.file("sales.csv");
    std::string error;
    LoadReport report;
    LedgerService service;
    CHECK(service.open(path, report));
    CHECK(service.addSale(makeSale(1, "2025-10-01", "Existing", 1, 100, PaymentMethod::Cash), error));

    // Missing import file
    ImportPlan plan;
    CHECK(!service.prepareImport(temp.file("nope.csv"), DateOrder::YearMonthDay, plan, error));
    CHECK(!error.empty());

    writeText(temp.file("excel.csv"),
              "SalesID,SalesDate,ItemName,Quantity,UnitPrice,PaymentMethod\n"
              "1,2025-11-01,Would overwrite,99,1,Cash\n"     // ID 1 already exists -> skipped
              "2,2025-11-01,Tea,10,80,Cash\n"
              "3,bad date,Tea,1,80,Cash\n"                    // invalid -> reported
              "4,2025-11-02,\"Rice, 5kg\",1,1250.50,Card\n");
    CHECK(service.prepareImport(temp.file("excel.csv"), DateOrder::YearMonthDay, plan, error));
    CHECK_EQ(plan.rowsRead, 4);
    CHECK_EQ(plan.newSales.size(), std::size_t(2));
    CHECK_EQ(plan.duplicateIds.size(), std::size_t(1));
    CHECK_EQ(plan.issues.size(), std::size_t(1));
    CHECK_EQ(service.sales().size(), std::size_t(1));   // preparing changes nothing

    int added = 0;
    CHECK(service.commitImport(plan, added, error));
    CHECK_EQ(added, 2);
    CHECK_EQ(service.sales().size(), std::size_t(3));
    CHECK_EQ(service.ledger().findSale(1)->item, std::string("Existing"));   // not overwritten

    // Persisted
    LedgerService restarted;
    CHECK(restarted.open(path, report));
    CHECK_EQ(restarted.sales().size(), std::size_t(3));
    CHECK_EQ(restarted.ledger().findSale(4)->unitPriceCents, 125050);

    // Importing the same file again adds nothing
    CHECK(restarted.prepareImport(temp.file("excel.csv"), DateOrder::YearMonthDay, plan, error));
    CHECK(plan.newSales.empty());
    CHECK(restarted.commitImport(plan, added, error));
    CHECK_EQ(added, 0);

    // An import whose save fails leaves the ledger exactly as it was
    const std::string blocked = temp.file("blocked.csv");
    std::filesystem::create_directories(std::filesystem::u8path(blocked));
    LedgerService failing;
    CHECK(failing.open(blocked, report));
    CHECK(failing.prepareImport(kTestData + "/parity_sales.csv", DateOrder::YearMonthDay, plan, error));
    CHECK_EQ(plan.newSales.size(), std::size_t(10));
    CHECK(!failing.commitImport(plan, added, error));
    CHECK_EQ(added, 0);
    CHECK(failing.sales().empty());
}

static void testExportBackupAndLocation()
{
    std::cout << "Export, backup, clear, relocate\n";
    TempFolder temp;
    const std::string path = temp.file("data/sales.csv");
    std::string error;
    LoadReport report;
    LedgerService service;
    CHECK(service.open(path, report));
    std::string backup;
    CHECK(!service.createBackup(backup, error));     // nothing to back up yet

    ImportPlan plan;
    int added = 0;
    CHECK(service.prepareImport(kTestData + "/parity_sales.csv", DateOrder::YearMonthDay, plan, error));
    CHECK(service.commitImport(plan, added, error));
    CHECK_EQ(added, 10);

    // Export everything, and a filtered list
    CHECK(service.exportSales(temp.file("export/all.csv"), service.sales(), error));
    const std::vector<Sale> december = ReportService::filterByDateRange(service.sales(), "2025-12-01", "2025-12-31");
    CHECK(service.exportSales(temp.file("export/december.csv"), december, error));
    LedgerService reader;
    CHECK(reader.open(temp.file("export/december.csv"), report));
    CHECK_EQ(reader.sales().size(), std::size_t(5));

    // Exporting over the live data file is refused
    CHECK(!service.exportSales(path, service.sales(), error));
    // A failed export does not touch an existing file
    writeText(temp.file("export/keep.csv"), "keep me");
    std::filesystem::create_directories(std::filesystem::u8path(temp.file("export/keep.csv.tmp")));   // blocks the temp file
    CHECK(!service.exportSales(temp.file("export/keep.csv"), service.sales(), error));
    CHECK_EQ(readText(temp.file("export/keep.csv")), std::string("keep me"));

    // Backup
    CHECK(service.createBackup(backup, error));
    CHECK_EQ(readText(backup), readText(path));
    CHECK(backup.find("backups") != std::string::npos);
    std::string backup2;
    CHECK(service.createBackup(backup2, error));
    CHECK(backup2 != backup);                         // never overwrites an older backup

    // Remove all: a backup is made first
    const int backupsBefore = countFilesIn(service.backupFolder());
    std::string clearBackup;
    CHECK(service.removeAllSales(clearBackup, error));
    CHECK(service.sales().empty());
    CHECK_EQ(countFilesIn(service.backupFolder()), backupsBefore + 1);
    LedgerService checkEmpty;
    CHECK(checkEmpty.open(path, report));
    CHECK(checkEmpty.sales().empty());
    CHECK(checkEmpty.open(clearBackup, report));
    CHECK_EQ(checkEmpty.sales().size(), std::size_t(10));   // the records are safe in the backup

    // Relocate: records move to a new file, the old file stays
    CHECK(service.open(clearBackup, report));
    const std::string newPath = temp.file("new place/my sales.csv");
    CHECK(service.relocateDataFile(newPath, error));
    CHECK_EQ(service.dataFilePath(), newPath);
    CHECK(FileIO::fileExists(clearBackup));
    LedgerService atNewPlace;
    CHECK(atNewPlace.open(newPath, report));
    CHECK_EQ(atNewPlace.sales().size(), std::size_t(10));
    CHECK(!service.relocateDataFile(path, error));    // existing file: refused
}

static void testMultiDeleteRestoreAndSample()
{
    std::cout << "Delete several, restore from backup, import from text\n";
    TempFolder temp;
    const std::string path = temp.file("sales.csv");
    std::string error;
    LoadReport report;
    LedgerService service;
    service.open(path, report);

    ImportPlan plan;
    service.prepareImportFromText(readText(kTestData + "/parity_sales.csv"), "sample", DateOrder::YearMonthDay, plan);
    CHECK_EQ(plan.newSales.size(), std::size_t(10));
    int added = 0;
    CHECK(service.commitImport(plan, added, error));

    std::string backup;
    CHECK(service.createBackup(backup, error));

    CHECK(service.removeSales({2, 4, 6}, error));
    CHECK_EQ(service.sales().size(), std::size_t(7));
    CHECK(!service.removeSales({1, 999}, error));          // one ID missing: nothing removed
    CHECK_EQ(service.sales().size(), std::size_t(7));

    std::string safety;
    CHECK(service.restoreFromBackup(backup, safety, error));
    CHECK_EQ(service.sales().size(), std::size_t(10));
    CHECK(!safety.empty());
    LedgerService check;
    CHECK(check.open(safety, report));
    CHECK_EQ(check.sales().size(), std::size_t(7));          // the state before restoring was kept

    writeText(temp.file("broken_backup.csv"), "SalesID\n1,bad,Tea,1,1,Cash\n");
    CHECK(!service.restoreFromBackup(temp.file("broken_backup.csv"), safety, error));
    CHECK_EQ(service.sales().size(), std::size_t(10));       // unchanged

    // lastSaveFailed flag
    CHECK(!service.lastSaveFailed());
    const std::string blocked = temp.file("blocked.csv");
    std::filesystem::create_directories(std::filesystem::u8path(blocked));
    LedgerService failing;
    failing.open(blocked, report);
    CHECK(!failing.addSale(makeSale(1, "2025-11-01", "Tea", 1, 1, PaymentMethod::Cash), error));
    CHECK(failing.lastSaveFailed());
}

static void testLargeLedger()
{
    std::cout << "Large ledger (beyond the old 500-record limit)\n";
    TempFolder temp;
    const std::string path = temp.file("big.csv");
    std::string error;
    LoadReport report;
    LedgerService service;
    service.open(path, report);

    ImportPlan plan;
    for (int id = 1; id <= 5000; ++id) {
        plan.newSales.push_back(makeSale(id, "2025-11-01", "Item " + std::to_string(id % 37), 1 + id % 5,
                                         100 + id, PaymentMethod::Cash));
    }
    int added = 0;
    CHECK(service.commitImport(plan, added, error));
    CHECK_EQ(added, 5000);
    LedgerService restarted;
    CHECK(restarted.open(path, report));
    CHECK_EQ(report.loadedCount, 5000);
    CHECK_EQ(ReportService::summarize(restarted.sales()).totalRevenueCents,
             ReportService::summarize(service.sales()).totalRevenueCents);
}

int main()
{
    std::cout << "Running service tests...\n";
    testPersistenceAcrossRestarts();
    testFailedSaveIsUndone();
    testDamagedDataFileIsProtected();
    testImport();
    testExportBackupAndLocation();
    testMultiDeleteRestoreAndSample();
    testLargeLedger();
    return finishTests();
}
