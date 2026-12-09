#pragma once

// LedgerService is the single entry point that both front ends use
// (the console app and the desktop app). It joins the business logic
// (SalesLedger) with the storage layer (SalesCsv):
//
//   front end  ->  LedgerService  ->  SalesLedger (rules)  +  SalesCsv (file)
//
// Golden rule: memory and disk never disagree. Every change is applied,
// then saved. If saving fails (file open in Excel, no permission, disk
// full) the change is undone in memory and an error is returned, so the
// user can simply try again.
//
// Data-safety rules:
//   - every save keeps the previous file as sales.csv.bak
//   - if some rows of sales.csv cannot be read, a full copy of the file is
//     kept in the backups folder BEFORE anything is saved, so nothing is lost
//   - if sales.csv exists but cannot be read at all, saving is blocked,
//     so an unreadable file is never overwritten by an empty ledger
//   - imports never overwrite existing records (same ID = skipped and reported)

#include <string>
#include <vector>

#include "core/DateUtils.h"
#include "core/SalesLedger.h"
#include "storage/SalesCsv.h"

// What happened when the data file was opened
struct LoadReport {
    bool fileExisted = false;
    int loadedCount = 0;
    std::vector<RowIssue> issues;     // rows that could not be loaded
    std::string safetyCopyPath;       // copy of the original file (only when rows were rejected)
    std::string error;                // set when the file exists but could not be read
};

// The result of checking an import file, before anything is changed
struct ImportPlan {
    std::string sourcePath;
    std::vector<Sale> newSales;       // rows that will be added
    std::vector<RowIssue> issues;     // rows rejected because of invalid data
    std::vector<int> duplicateIds;    // rows skipped because the Sales ID already exists
    int rowsRead = 0;
};

class LedgerService {
public:
    // Opens a data file. A missing file is fine (empty ledger; the file is
    // created on the first save). Returns false only if the file exists
    // but cannot be read; then the ledger is empty and read-only.
    bool open(const std::string& dataFilePath, LoadReport& report);

    // Reads the current data file again (e.g. after editing it in Excel)
    bool reload(LoadReport& report);

    const std::string& dataFilePath() const { return m_dataFilePath; }
    const SalesLedger& ledger() const { return m_ledger; }
    const std::vector<Sale>& sales() const { return m_ledger.sales(); }

    // False after a failed load: changes are refused to protect the file
    bool canSave() const { return m_canSave; }

    // ---- changes (each one is saved immediately) ----
    bool addSale(const Sale& sale, std::string& error);
    bool updateSale(const Sale& sale, std::string& error);
    bool removeSale(int id, std::string& error);
    // Removes several records with a single save (all or nothing)
    bool removeSales(const std::vector<int>& ids, std::string& error);
    // Removes every record. A backup copy is made first (path in backupPath).
    bool removeAllSales(std::string& backupPath, std::string& error);

    // ---- import: step 1 checks the file, step 2 adds the rows ----
    bool prepareImport(const std::string& path, DateOrder dateOrder, ImportPlan& plan, std::string& error) const;
    // Same, but the CSV text is already in memory (e.g. the built-in sample data)
    void prepareImportFromText(const std::string& csvText, const std::string& sourceName, DateOrder dateOrder,
                               ImportPlan& plan) const;
    // Adds plan.newSales (skipping any ID added meanwhile). addedCount = rows added.
    bool commitImport(const ImportPlan& plan, int& addedCount, std::string& error);

    // ---- export, backup and file location ----
    // Writes 'sales' to another CSV file (never the ledger's own data file)
    bool exportSales(const std::string& path, const std::vector<Sale>& sales, std::string& error) const;
    // Copies the data file to backups\sales_YYYYMMDD-HHMMSS.csv
    bool createBackup(std::string& backupPath, std::string& error) const;
    // Saves the current records to a NEW file and from now on uses that file.
    // The old file is left where it was. Fails if 'newPath' already exists.
    bool relocateDataFile(const std::string& newPath, std::string& error);
    // Replaces ALL current records with the records in a backup file.
    // The current file is backed up first (path in safetyBackupPath).
    bool restoreFromBackup(const std::string& backupFile, std::string& safetyBackupPath, std::string& error);

    // True if the most recent change could not be saved (and was undone)
    bool lastSaveFailed() const { return m_lastSaveFailed; }

    std::string backupFolder() const;

private:
    // Saves; on failure restores 'previous' into the ledger
    bool saveOrUndo(const SalesLedger& previous, std::string& error);

    SalesLedger m_ledger;
    std::string m_dataFilePath;
    bool m_canSave = true;
    bool m_lastSaveFailed = false;
};

// "20251108-143005" (local time), used in backup file names
std::string currentTimestampForFileName();

// True if both paths point to the same file
bool isSameFile(const std::string& a, const std::string& b);
