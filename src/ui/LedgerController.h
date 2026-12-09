#pragma once

// LedgerController connects the Qt screens to the shared backend.
//
// It owns the LedgerService (business logic + storage) and the AppSettings,
// converts between Qt types and the backend types, and emits a signal
// whenever the data changes. Every page listens to dataChanged() and
// redraws itself, which is how the dashboard, tables and charts always show
// the current records.
//
//   Page  --(addSale)-->  LedgerController  -->  LedgerService  -->  sales.csv
//   Page  <--(dataChanged)--  LedgerController

#include <QObject>
#include <QString>
#include <QStringList>
#include <vector>

#include "core/ReportService.h"
#include "services/LedgerService.h"
#include "storage/AppSettings.h"

class LedgerController : public QObject {
    Q_OBJECT

public:
    explicit LedgerController(AppSettings settings, QObject* parent = nullptr);

    // ---- data file ----
    // Opens the file chosen in the settings (called once at start-up)
    bool openConfiguredFile(LoadReport& report);
    // Switches to another existing data file and remembers it in the settings
    bool openDataFile(const QString& path, LoadReport& report);
    // Moves the current records to a new file and remembers it
    bool relocateDataFile(const QString& path, QString& error);
    bool reload(LoadReport& report);

    QString dataFilePath() const;
    QString backupFolder() const;
    QString settingsFilePath() const;
    bool canSave() const { return m_service.canSave(); }
    bool lastSaveFailed() const { return m_service.lastSaveFailed(); }
    bool dataFileExists() const;

    // ---- records ----
    const std::vector<Sale>& sales() const { return m_service.sales(); }
    const SalesLedger& ledger() const { return m_service.ledger(); }
    int nextAvailableId() const { return m_service.ledger().nextAvailableId(); }
    QStringList itemNames() const;   // distinct item names, for auto-complete

    bool addSale(const Sale& sale, QString& error);
    bool updateSale(const Sale& sale, QString& error);
    bool removeSales(const std::vector<int>& ids, QString& error);
    bool removeAllSales(QString& backupPath, QString& error);

    // ---- import / export / backup ----
    bool prepareImport(const QString& path, DateOrder order, ImportPlan& plan, QString& error) const;
    ImportPlan prepareSampleImport() const;   // the sample dataset built into the app
    bool commitImport(const ImportPlan& plan, int& added, QString& error);
    bool exportSales(const QString& path, const std::vector<Sale>& sales, QString& error) const;
    bool exportReport(const QString& path, const std::vector<Sale>& sales, const QString& from,
                      const QString& to, TrendGrouping grouping, QString& error) const;
    bool createBackup(QString& backupPath, QString& error) const;
    bool restoreFromBackup(const QString& backupFile, QString& safetyBackup, QString& error);

    // ---- settings ----
    bool firstRunCompleted() const { return m_settings.firstRunCompleted(); }
    void markFirstRunCompleted();

signals:
    // Records were added, changed, removed, imported or reloaded
    void dataChanged();
    // The data file location changed (or its saved/read-only state changed)
    void storageStatusChanged();

private:
    void saveSettings();

    AppSettings m_settings;
    LedgerService m_service;
};
