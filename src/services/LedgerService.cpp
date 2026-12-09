#include "services/LedgerService.h"

#include <ctime>
#include <cwctype>
#include <set>
#include <system_error>

#include "storage/FileIO.h"

namespace fs = std::filesystem;

std::string currentTimestampForFileName()
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y%m%d-%H%M%S", &local);
    return buffer;
}

bool isSameFile(const std::string& a, const std::string& b)
{
    std::error_code ec1, ec2;
    const fs::path pa = fs::weakly_canonical(FileIO::toPath(a), ec1);
    const fs::path pb = fs::weakly_canonical(FileIO::toPath(b), ec2);
    if (ec1 || ec2) return a == b;
#ifdef _WIN32
    // Windows file names ignore capital letters
    std::wstring wa = pa.wstring(), wb = pb.wstring();
    for (auto& c : wa) c = static_cast<wchar_t>(towlower(c));
    for (auto& c : wb) c = static_cast<wchar_t>(towlower(c));
    return wa == wb;
#else
    return pa == pb;
#endif
}

namespace {
// A file name in the backups folder that is not used yet
std::string uniqueBackupPath(const std::string& folder, const std::string& baseName)
{
    std::string candidate = FileIO::toUtf8(FileIO::toPath(folder) / FileIO::toPath(baseName + ".csv"));
    for (int n = 2; FileIO::fileExists(candidate); ++n) {
        candidate = FileIO::toUtf8(FileIO::toPath(folder)
                                   / FileIO::toPath(baseName + "-" + std::to_string(n) + ".csv"));
    }
    return candidate;
}
} // namespace

bool LedgerService::open(const std::string& dataFilePath, LoadReport& report)
{
    report = LoadReport();
    m_dataFilePath = dataFilePath;
    m_ledger.clear();
    m_canSave = true;
    m_lastSaveFailed = false;

    report.fileExisted = FileIO::fileExists(dataFilePath);
    if (!report.fileExisted) return true;   // a new, empty ledger

    SalesCsvContent content;
    if (!SalesCsv::readFile(dataFilePath, DateOrder::YearMonthDay, content, report.error)) {
        m_canSave = false;                   // never overwrite a file we could not read
        return false;
    }

    std::string error;
    for (const Sale& sale : content.sales) m_ledger.addSale(sale, error);   // duplicates were removed by parse()
    report.loadedCount = m_ledger.count();
    report.issues = content.issues;

    // Some rows could not be read. The next save would leave them out, so
    // keep a complete copy of the original file first.
    if (!report.issues.empty()) {
        const std::string copyPath = uniqueBackupPath(backupFolder(), "sales_before-cleanup_" + currentTimestampForFileName());
        if (FileIO::copyFile(dataFilePath, copyPath, error)) {
            report.safetyCopyPath = copyPath;
        } else {
            // Without a safety copy, saving could lose those rows: block it
            m_canSave = false;
            report.error = "Some rows could not be read and a safety copy could not be made ("
                           + error + "). Changes are disabled to protect the file.";
            return false;
        }
    }
    return true;
}

bool LedgerService::reload(LoadReport& report)
{
    return open(m_dataFilePath, report);
}

bool LedgerService::saveOrUndo(const SalesLedger& previous, std::string& error)
{
    if (SalesCsv::writeFile(m_dataFilePath, m_ledger.sales(), true, error)) {
        m_lastSaveFailed = false;
        return true;
    }
    m_lastSaveFailed = true;
    m_ledger = previous;   // undo, so memory matches the file again
    error = "The change was not saved and has been undone. " + error;
    return false;
}

bool LedgerService::addSale(const Sale& sale, std::string& error)
{
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled. Fix the file and choose Reload.";
        return false;
    }
    const SalesLedger previous = m_ledger;
    if (!m_ledger.addSale(sale, error)) return false;   // nothing changed
    return saveOrUndo(previous, error);
}

bool LedgerService::updateSale(const Sale& sale, std::string& error)
{
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled. Fix the file and choose Reload.";
        return false;
    }
    const SalesLedger previous = m_ledger;
    if (!m_ledger.updateSale(sale, error)) return false;
    return saveOrUndo(previous, error);
}

bool LedgerService::removeSale(int id, std::string& error)
{
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled. Fix the file and choose Reload.";
        return false;
    }
    const SalesLedger previous = m_ledger;
    if (!m_ledger.removeSale(id)) {
        error = "No record found with Sales ID " + std::to_string(id) + ".";
        return false;
    }
    return saveOrUndo(previous, error);
}

bool LedgerService::removeSales(const std::vector<int>& ids, std::string& error)
{
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled. Fix the file and choose Reload.";
        return false;
    }
    const SalesLedger previous = m_ledger;
    for (int id : ids) {
        if (!m_ledger.removeSale(id)) {
            m_ledger = previous;   // all or nothing
            error = "No record found with Sales ID " + std::to_string(id) + ".";
            return false;
        }
    }
    return saveOrUndo(previous, error);
}

bool LedgerService::removeAllSales(std::string& backupPath, std::string& error)
{
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled.";
        return false;
    }
    backupPath.clear();
    if (FileIO::fileExists(m_dataFilePath) && !createBackup(backupPath, error)) {
        error = "No records were removed because a backup could not be made first. " + error;
        return false;
    }
    const SalesLedger previous = m_ledger;
    m_ledger.clear();
    return saveOrUndo(previous, error);
}

bool LedgerService::prepareImport(const std::string& path, DateOrder dateOrder, ImportPlan& plan,
                                  std::string& error) const
{
    plan = ImportPlan();
    plan.sourcePath = path;

    SalesCsvContent content;
    if (!SalesCsv::readFile(path, dateOrder, content, error)) return false;

    plan.rowsRead = content.rowsRead;
    plan.issues = content.issues;
    for (const Sale& sale : content.sales) {
        if (m_ledger.findSale(sale.id)) plan.duplicateIds.push_back(sale.id);
        else plan.newSales.push_back(sale);
    }
    return true;
}

void LedgerService::prepareImportFromText(const std::string& csvText, const std::string& sourceName,
                                          DateOrder dateOrder, ImportPlan& plan) const
{
    plan = ImportPlan();
    plan.sourcePath = sourceName;
    const SalesCsvContent content = SalesCsv::parse(csvText, dateOrder);
    plan.rowsRead = content.rowsRead;
    plan.issues = content.issues;
    for (const Sale& sale : content.sales) {
        if (m_ledger.findSale(sale.id)) plan.duplicateIds.push_back(sale.id);
        else plan.newSales.push_back(sale);
    }
}

bool LedgerService::commitImport(const ImportPlan& plan, int& addedCount, std::string& error)
{
    addedCount = 0;
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled.";
        return false;
    }
    if (plan.newSales.empty()) return true;   // nothing to add, nothing to save

    const SalesLedger previous = m_ledger;
    std::string ignored;
    for (const Sale& sale : plan.newSales) {
        if (m_ledger.addSale(sale, ignored)) ++addedCount;   // an ID added meanwhile is skipped
    }
    if (!saveOrUndo(previous, error)) {
        addedCount = 0;
        return false;
    }
    return true;
}

bool LedgerService::exportSales(const std::string& path, const std::vector<Sale>& sales, std::string& error) const
{
    if (isSameFile(path, m_dataFilePath)) {
        error = "That is the ledger's own data file. Please choose a different file name for the export.";
        return false;
    }
    // keepBackup = false: an export simply replaces the old export,
    // but only after the new file was written completely.
    return SalesCsv::writeFile(path, sales, false, error);
}

bool LedgerService::createBackup(std::string& backupPath, std::string& error) const
{
    if (!FileIO::fileExists(m_dataFilePath)) {
        error = "There is no data file to back up yet (add a record first).";
        return false;
    }
    backupPath = uniqueBackupPath(backupFolder(), "sales_" + currentTimestampForFileName());
    return FileIO::copyFile(m_dataFilePath, backupPath, error);
}

bool LedgerService::relocateDataFile(const std::string& newPath, std::string& error)
{
    if (isSameFile(newPath, m_dataFilePath)) {
        error = "That is already the current data file.";
        return false;
    }
    if (FileIO::fileExists(newPath)) {
        error = "A file already exists at that location. Open it instead, or choose another name.";
        return false;
    }
    if (!m_canSave) {
        error = "The current data file could not be loaded, so its records cannot be moved.";
        return false;
    }
    if (!SalesCsv::writeFile(newPath, m_ledger.sales(), false, error)) return false;
    m_dataFilePath = newPath;
    return true;
}

bool LedgerService::restoreFromBackup(const std::string& backupFile, std::string& safetyBackupPath,
                                      std::string& error)
{
    safetyBackupPath.clear();
    if (!m_canSave) {
        error = "The data file could not be loaded, so changes are disabled.";
        return false;
    }
    SalesCsvContent content;
    if (!SalesCsv::readFile(backupFile, DateOrder::YearMonthDay, content, error)) return false;
    if (!content.issues.empty()) {
        error = "The backup has " + std::to_string(content.issues.size())
                + " row(s) that cannot be read (first problem on line " + std::to_string(content.issues[0].lineNumber)
                + ": " + content.issues[0].reason + "). Nothing was restored.";
        return false;
    }
    if (FileIO::fileExists(m_dataFilePath) && !createBackup(safetyBackupPath, error)) {
        error = "Nothing was restored because the current file could not be backed up first. " + error;
        return false;
    }

    const SalesLedger previous = m_ledger;
    m_ledger.clear();
    std::string ignored;
    for (const Sale& sale : content.sales) m_ledger.addSale(sale, ignored);
    return saveOrUndo(previous, error);
}

std::string LedgerService::backupFolder() const
{
    std::string folder = FileIO::parentFolder(m_dataFilePath);
    if (folder.empty()) folder = ".";
    return FileIO::toUtf8(FileIO::toPath(folder) / "backups");
}
