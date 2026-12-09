#include "ui/LedgerController.h"

#include <QFile>
#include <set>

#include "services/ReportExporter.h"
#include "storage/FileIO.h"
#include "ui/Format.h"

using Format::qs;
using Format::toStd;

LedgerController::LedgerController(AppSettings settings, QObject* parent)
    : QObject(parent), m_settings(std::move(settings))
{
}

bool LedgerController::openConfiguredFile(LoadReport& report)
{
    const bool ok = m_service.open(m_settings.dataFilePath(), report);
    emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::openDataFile(const QString& path, LoadReport& report)
{
    const bool ok = m_service.open(toStd(path), report);
    m_settings.setDataFilePath(toStd(path));
    saveSettings();
    emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::relocateDataFile(const QString& path, QString& error)
{
    std::string err;
    if (!m_service.relocateDataFile(toStd(path), err)) {
        error = qs(err);
        return false;
    }
    m_settings.setDataFilePath(toStd(path));
    saveSettings();
    emit storageStatusChanged();
    return true;
}

bool LedgerController::reload(LoadReport& report)
{
    const bool ok = m_service.reload(report);
    emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

QString LedgerController::dataFilePath() const
{
    return qs(m_service.dataFilePath());
}

QString LedgerController::backupFolder() const
{
    return qs(m_service.backupFolder());
}

QString LedgerController::settingsFilePath() const
{
    return qs(m_settings.settingsFilePath());
}

bool LedgerController::dataFileExists() const
{
    return FileIO::fileExists(m_service.dataFilePath());
}

QStringList LedgerController::itemNames() const
{
    std::set<std::string> names;   // a set keeps each name once, sorted
    for (const Sale& sale : sales()) names.insert(sale.item);
    QStringList list;
    for (const std::string& name : names) list << qs(name);
    return list;
}

bool LedgerController::addSale(const Sale& sale, QString& error)
{
    std::string err;
    const bool ok = m_service.addSale(sale, err);
    if (!ok) error = qs(err);
    else emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::updateSale(const Sale& sale, QString& error)
{
    std::string err;
    const bool ok = m_service.updateSale(sale, err);
    if (!ok) error = qs(err);
    else emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::removeSales(const std::vector<int>& ids, QString& error)
{
    std::string err;
    const bool ok = m_service.removeSales(ids, err);
    if (!ok) error = qs(err);
    else emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::removeAllSales(QString& backupPath, QString& error)
{
    std::string err, backup;
    const bool ok = m_service.removeAllSales(backup, err);
    backupPath = qs(backup);
    if (!ok) error = qs(err);
    else emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::prepareImport(const QString& path, DateOrder order, ImportPlan& plan, QString& error) const
{
    std::string err;
    if (!m_service.prepareImport(toStd(path), order, plan, err)) {
        error = qs(err);
        return false;
    }
    return true;
}

ImportPlan LedgerController::prepareSampleImport() const
{
    QFile file(":/data/sample_sales.csv");
    ImportPlan plan;
    if (file.open(QIODevice::ReadOnly)) {
        m_service.prepareImportFromText(file.readAll().toStdString(), "Sample dataset", DateOrder::YearMonthDay, plan);
    }
    return plan;
}

bool LedgerController::commitImport(const ImportPlan& plan, int& added, QString& error)
{
    std::string err;
    const bool ok = m_service.commitImport(plan, added, err);
    if (!ok) error = qs(err);
    if (ok && added > 0) emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

bool LedgerController::exportSales(const QString& path, const std::vector<Sale>& salesToExport, QString& error) const
{
    std::string err;
    if (!m_service.exportSales(toStd(path), salesToExport, err)) {
        error = qs(err);
        return false;
    }
    return true;
}

bool LedgerController::exportReport(const QString& path, const std::vector<Sale>& reportSales, const QString& from,
                                    const QString& to, TrendGrouping grouping, QString& error) const
{
    std::string err;
    if (!ReportExporter::writeReportCsv(toStd(path), reportSales, toStd(from), toStd(to), grouping, err)) {
        error = qs(err);
        return false;
    }
    return true;
}

bool LedgerController::createBackup(QString& backupPath, QString& error) const
{
    std::string err, path;
    if (!m_service.createBackup(path, err)) {
        error = qs(err);
        return false;
    }
    backupPath = qs(path);
    return true;
}

bool LedgerController::restoreFromBackup(const QString& backupFile, QString& safetyBackup, QString& error)
{
    std::string err, safety;
    const bool ok = m_service.restoreFromBackup(toStd(backupFile), safety, err);
    safetyBackup = qs(safety);
    if (!ok) error = qs(err);
    else emit dataChanged();
    emit storageStatusChanged();
    return ok;
}

void LedgerController::markFirstRunCompleted()
{
    m_settings.setFirstRunCompleted(true);
    m_settings.setDataFilePath(m_service.dataFilePath());
    saveSettings();
}

void LedgerController::saveSettings()
{
    std::string error;
    m_settings.save(error);   // if this fails, the default location is simply used next time
}
