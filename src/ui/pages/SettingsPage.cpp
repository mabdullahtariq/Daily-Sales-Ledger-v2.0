#include "ui/pages/SettingsPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStandardPaths>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

#include "ui/AppInfo.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/Theme.h"
#include "ui/dialogs/ImportDialog.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/Toast.h"

namespace {

QPushButton* makeButton(const QString& text, const QString& icon, const QString& tip, const char* variant = nullptr)
{
    auto* button = new QPushButton(text);
    const bool primary = variant && QString(variant) == "primary";
    const bool danger = variant && QString(variant) == "danger";
    button->setIcon(Icons::get(icon, primary ? QColor(Qt::white) : danger ? Theme::kDanger : QColor("#DCE2EC")));
    button->setToolTip(tip);
    if (variant) button->setProperty("variant", variant);
    return button;
}

QString humanSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 bytes").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

} // namespace

SettingsPage::SettingsPage(LedgerController* controller, QWidget* parent) : QWidget(parent), m_controller(controller)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);
    auto* content = new QWidget;
    scroll->setWidget(content);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 22, 28, 28);
    layout->setSpacing(18);

    // ---- Data file ----
    auto* dataCard = new Card("Data file", "Every change is saved here immediately");
    m_path = makeLabel(QString(), "code");
    m_path->setWordWrap(true);
    m_path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dataCard->body()->addWidget(m_path);
    m_fileInfo = makeLabel(QString(), "muted");
    dataCard->body()->addWidget(m_fileInfo);
    m_status = makeLabel(QString(), "info");
    m_status->setWordWrap(true);
    dataCard->body()->addWidget(m_status);
    auto* dataButtons = new QHBoxLayout;
    auto* openFolder = makeButton("Open folder", "folder", "Show the data file in File Explorer");
    auto* change = makeButton("Change location...", "file", "Move your records to another file, or open another ledger file");
    auto* reloadButton = makeButton("Reload from disk", "refresh", "Read the data file again (e.g. after editing it in Excel)");
    for (QPushButton* b : {openFolder, change, reloadButton}) dataButtons->addWidget(b);
    dataButtons->addStretch();
    dataCard->body()->addLayout(dataButtons);
    layout->addWidget(dataCard);

    // ---- Import & export ----
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    auto* ioCard = new Card("Import & export", "Exchange data with Microsoft Excel");
    QLabel* ioHelp = makeLabel("Import adds records from a CSV file (you see a preview first; existing Sales IDs are "
                               "never overwritten). Export saves all records as a CSV file that opens in Excel.",
                               "muted");
    ioHelp->setWordWrap(true);
    ioCard->body()->addWidget(ioHelp);
    auto* ioButtons = new QHBoxLayout;
    auto* importButton = makeButton("Import CSV...", "import", "Add records from a CSV file", "primary");
    auto* exportButton = makeButton("Export all...", "export", "Save every record as a CSV file");
    auto* sampleButton = makeButton("Load sample data", "box", "Add the 1,159 demo transactions (existing IDs are skipped)");
    for (QPushButton* b : {importButton, exportButton, sampleButton}) ioButtons->addWidget(b);
    ioButtons->addStretch();
    ioCard->body()->addLayout(ioButtons);
    ioCard->body()->addStretch();
    row->addWidget(ioCard, 1);

    // ---- Backups ----
    auto* backupCard = new Card("Backups & data management", "Protect your records");
    m_backupInfo = makeLabel(QString(), "muted");
    m_backupInfo->setWordWrap(true);
    backupCard->body()->addWidget(m_backupInfo);
    auto* backupButtons = new QGridLayout;
    backupButtons->setSpacing(8);
    auto* backupNow = makeButton("Create backup now", "backup", "Save a dated copy of the data file");
    auto* openBackups = makeButton("Open backups folder", "folder", "Show all backups in File Explorer");
    auto* restore = makeButton("Restore from backup...", "restore", "Replace the current records with a backup (the current file is backed up first)");
    auto* deleteAllButton = makeButton("Delete all records...", "trash", "Remove every record (a backup is made first)", "danger");
    backupButtons->addWidget(backupNow, 0, 0);
    backupButtons->addWidget(openBackups, 0, 1);
    backupButtons->addWidget(restore, 1, 0);
    backupButtons->addWidget(deleteAllButton, 1, 1);
    backupCard->body()->addLayout(backupButtons);
    row->addWidget(backupCard, 1);
    layout->addLayout(row);

    // ---- Application ----
    auto* appCard = new Card("Application", "Version and technical details");
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(8);
    auto addInfo = [grid](int r, const QString& name, const QString& value) {
        grid->addWidget(makeLabel(name, "muted"), r, 0);
        QLabel* v = new QLabel(value);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        v->setWordWrap(true);
        grid->addWidget(v, r, 1);
    };
    addInfo(0, "Version", QString("%1 %2").arg(AppInfo::kName, AppInfo::kVersion));
    addInfo(1, "Qt", QString("Built with Qt %1, running on Qt %2").arg(QT_VERSION_STR, qVersion()));
    addInfo(2, "Settings file", QDir::toNativeSeparators(controller->settingsFilePath()));
    addInfo(3, "File format", "CSV (UTF-8): SalesID, SalesDate, ItemName, Quantity, UnitPrice, PaymentMethod, TotalAmount");
    addInfo(4, "Currency", "Pakistani Rupee (PKR), stored as whole paisa so totals are always exact");
    grid->setColumnStretch(1, 1);
    appCard->body()->addLayout(grid);
    layout->addWidget(appCard);
    layout->addStretch();

    m_writeButtons = {change, importButton, sampleButton, restore, deleteAllButton};

    connect(openFolder, &QPushButton::clicked, this, &SettingsPage::openDataFolder);
    connect(change, &QPushButton::clicked, this, &SettingsPage::changeLocation);
    connect(reloadButton, &QPushButton::clicked, this, &SettingsPage::reload);
    connect(importButton, &QPushButton::clicked, this, &SettingsPage::importCsv);
    connect(exportButton, &QPushButton::clicked, this, &SettingsPage::exportAll);
    connect(sampleButton, &QPushButton::clicked, this, &SettingsPage::loadSampleData);
    connect(backupNow, &QPushButton::clicked, this, &SettingsPage::createBackup);
    connect(openBackups, &QPushButton::clicked, this, &SettingsPage::openBackupsFolder);
    connect(restore, &QPushButton::clicked, this, &SettingsPage::restoreBackup);
    connect(deleteAllButton, &QPushButton::clicked, this, &SettingsPage::deleteAll);
    connect(controller, &LedgerController::dataChanged, this, &SettingsPage::refresh);
    connect(controller, &LedgerController::storageStatusChanged, this, &SettingsPage::refresh);
    refresh();
}

void SettingsPage::refresh()
{
    const QString path = m_controller->dataFilePath();
    m_path->setText(QDir::toNativeSeparators(path));
    const QFileInfo info(path);
    if (info.exists()) {
        m_fileInfo->setText(QString("%1 record(s)  ·  %2  ·  last saved %3")
                                .arg(Format::number(static_cast<long long>(m_controller->sales().size())),
                                     humanSize(info.size()),
                                     QLocale(QLocale::English).toString(info.lastModified(), "dd MMM yyyy, HH:mm")));
    } else {
        m_fileInfo->setText("The file will be created when you add or import the first record.");
    }

    if (!m_controller->canSave()) {
        m_status->setProperty("role", "error");
        m_status->setText("The data file could not be loaded, so changes are disabled to protect it. "
                          "Close any program that has it open (e.g. Excel), then click Reload.");
    } else if (m_controller->lastSaveFailed()) {
        m_status->setProperty("role", "error");
        m_status->setText("The last change could not be saved and was undone. Check that the file is not open "
                          "in Excel and that the folder is writable.");
    } else {
        m_status->setProperty("role", "info");
        m_status->setText("All changes are saved. The previous version is always kept as sales.csv.bak.");
    }
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);

    QDir backups(m_controller->backupFolder());
    const int count = backups.exists() ? static_cast<int>(backups.entryList({"*.csv"}, QDir::Files).size()) : 0;
    m_backupInfo->setText(QString("Each save keeps the previous file as sales.csv.bak. Dated backups are kept in:\n%1\n"
                                  "(%2 backup file(s) so far)")
                              .arg(QDir::toNativeSeparators(m_controller->backupFolder()))
                              .arg(count));

    for (QPushButton* b : m_writeButtons) b->setEnabled(m_controller->canSave());
}

void SettingsPage::importCsv()
{
    ImportDialog dialog(m_controller, QString(), this);
    if (dialog.exec() == QDialog::Accepted) {
        Toast::show(window(), QString("Imported %1 record(s)").arg(dialog.addedCount()));
    }
}

void SettingsPage::exportAll()
{
    if (m_controller->sales().empty()) {
        Toast::show(window(), "There are no records to export yet.", Toast::Info);
        return;
    }
    const QString suggested = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/sales_export.csv";
    const QString path = QFileDialog::getSaveFileName(this, "Export all records", suggested, "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QString error;
    if (!m_controller->exportSales(path, m_controller->sales(), error)) {
        QMessageBox::critical(this, "Export failed", error);
        return;
    }
    Toast::show(window(), QString("Exported %1 record(s) to %2").arg(m_controller->sales().size()).arg(QFileInfo(path).fileName()));
}

void SettingsPage::loadSampleData()
{
    const ImportPlan plan = m_controller->prepareSampleImport();
    if (plan.newSales.empty()) {
        Toast::show(window(), "The sample records are already in your ledger.", Toast::Info);
        return;
    }
    const auto answer = QMessageBox::question(
        this, "Load sample data",
        QString("Add %1 demo transactions to your ledger?\n\n%2 existing Sales ID(s) will be skipped; "
                "nothing is overwritten.")
            .arg(plan.newSales.size())
            .arg(plan.duplicateIds.size()));
    if (answer != QMessageBox::Yes) return;
    int added = 0;
    QString error;
    if (!m_controller->commitImport(plan, added, error)) {
        QMessageBox::critical(this, "Could not load sample data", error);
        return;
    }
    Toast::show(window(), QString("Added %1 sample transactions").arg(added));
}

void SettingsPage::changeLocation()
{
    const QString current = m_controller->dataFilePath();
    const QString path = QFileDialog::getSaveFileName(this, "Choose where to keep your ledger", current,
                                                      "CSV files (*.csv)", nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty() || QFileInfo(path) == QFileInfo(current)) return;

    if (QFileInfo::exists(path)) {
        // An existing file: switch to it (the current file stays where it is)
        const auto answer = QMessageBox::question(
            this, "Open existing ledger",
            QString("'%1' already exists.\n\nOpen it and use its records from now on? Your current file is not "
                    "changed and stays at:\n%2")
                .arg(QFileInfo(path).fileName(), QDir::toNativeSeparators(current)));
        if (answer != QMessageBox::Yes) return;
        LoadReport report;
        if (!m_controller->openDataFile(path, report)) {
            QMessageBox::warning(this, "Could not open the file", Format::qs(report.error));
            return;
        }
        QString message = QString("Opened %1 record(s) from %2").arg(report.loadedCount).arg(QFileInfo(path).fileName());
        if (!report.issues.empty()) {
            message += QString(" · %1 row(s) could not be read (a safety copy was kept)").arg(report.issues.size());
        }
        Toast::show(window(), message, report.issues.empty() ? Toast::Success : Toast::Info);
        return;
    }

    // A new file: move the records there
    const auto answer = QMessageBox::question(
        this, "Move ledger",
        QString("Save your %1 record(s) to the new location and use it from now on?\n\n%2\n\nThe old file is "
                "kept unchanged as a copy.")
            .arg(m_controller->sales().size())
            .arg(QDir::toNativeSeparators(path)));
    if (answer != QMessageBox::Yes) return;
    QString error;
    if (!m_controller->relocateDataFile(path, error)) {
        QMessageBox::critical(this, "Could not move the ledger", error);
        return;
    }
    Toast::show(window(), "Ledger moved to the new location");
}

void SettingsPage::openDataFolder()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_controller->dataFilePath()).absolutePath()));
}

void SettingsPage::reload()
{
    LoadReport report;
    if (!m_controller->reload(report)) {
        QMessageBox::critical(this, "Could not reload", Format::qs(report.error));
        return;
    }
    Toast::show(window(), QString("Reloaded %1 record(s)").arg(report.loadedCount));
}

void SettingsPage::createBackup()
{
    QString path, error;
    if (!m_controller->createBackup(path, error)) {
        QMessageBox::warning(this, "Backup not created", error);
        return;
    }
    refresh();
    Toast::show(window(), QString("Backup saved as %1").arg(QFileInfo(path).fileName()));
}

void SettingsPage::openBackupsFolder()
{
    QDir().mkpath(m_controller->backupFolder());
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_controller->backupFolder()));
}

void SettingsPage::restoreBackup()
{
    const QString file = QFileDialog::getOpenFileName(this, "Choose a backup to restore", m_controller->backupFolder(),
                                                      "CSV files (*.csv *.bak);;All files (*)");
    if (file.isEmpty()) return;
    const auto answer = QMessageBox::warning(
        this, "Restore backup",
        QString("Replace ALL current records with the records in\n%1 ?\n\nA backup of the current file is made first, "
                "so you can undo this by restoring that backup.")
            .arg(QFileInfo(file).fileName()),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) return;
    QString safety, error;
    if (!m_controller->restoreFromBackup(file, safety, error)) {
        QMessageBox::critical(this, "Restore failed", error);
        return;
    }
    Toast::show(window(), QString("Restored %1 record(s). Previous data saved as %2")
                              .arg(m_controller->sales().size())
                              .arg(QFileInfo(safety).fileName()));
}

void SettingsPage::deleteAll()
{
    if (m_controller->sales().empty()) {
        Toast::show(window(), "The ledger is already empty.", Toast::Info);
        return;
    }
    // Two steps, because this removes everything: a warning, then typing DELETE
    bool ok = false;
    const QString typed = QInputDialog::getText(
        this, "Delete all records",
        QString("This removes all %1 record(s) from the ledger.\nA backup is created first.\n\nType DELETE to confirm:")
            .arg(m_controller->sales().size()),
        QLineEdit::Normal, QString(), &ok);
    if (!ok) return;
    if (typed.trimmed() != "DELETE") {
        Toast::show(window(), "Nothing was deleted (the confirmation word did not match).", Toast::Info);
        return;
    }
    QString backup, error;
    if (!m_controller->removeAllSales(backup, error)) {
        QMessageBox::critical(this, "Could not delete", error);
        return;
    }
    Toast::show(window(), QString("All records deleted. Backup: %1").arg(QFileInfo(backup).fileName()));
}
