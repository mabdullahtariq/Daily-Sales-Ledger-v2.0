#pragma once

// Settings: where the data lives and how to manage it.
//   Data file        - location, size, record count; open folder, change location, reload
//   Import & export  - import a CSV (with preview), export all records, load sample data
//   Backups          - create a dated backup, open the backups folder, restore, delete all
//   Application      - version, Qt version, settings file

#include <QWidget>

class LedgerController;
class QLabel;
class QPushButton;

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(LedgerController* controller, QWidget* parent = nullptr);

public slots:
    void refresh();
    void importCsv();
    void exportAll();
    void loadSampleData();
    void changeLocation();
    void openDataFolder();
    void reload();
    void createBackup();
    void openBackupsFolder();
    void restoreBackup();
    void deleteAll();

private:
    LedgerController* m_controller;
    QLabel* m_path = nullptr;
    QLabel* m_fileInfo = nullptr;
    QLabel* m_status = nullptr;
    QLabel* m_backupInfo = nullptr;
    QList<QPushButton*> m_writeButtons;   // disabled when the file is read-only
};
