#include "ui/dialogs/FirstRunDialog.h"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "services/LedgerService.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/widgets/Card.h"

QStringList FirstRunDialog::findExistingSalesFiles(const QString& excludePath)
{
    // The original program kept sales.csv in the folder it was started from,
    // so look there, next to the app, and in common user folders.
    QStringList folders = {QDir::currentPath(), QCoreApplication::applicationDirPath(),
                           QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                           QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
                           QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)};
    QDir parent(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 3 && parent.cdUp(); ++i) folders << parent.absolutePath();

    QStringList found;
    for (const QString& folder : folders) {
        const QFileInfo file(QDir(folder).filePath("sales.csv"));
        const QString path = file.absoluteFilePath();
        if (file.isFile() && !found.contains(path) && !isSameFile(Format::toStd(path), Format::toStd(excludePath))) {
            found << path;
        }
    }
    return found;
}

FirstRunDialog::FirstRunDialog(LedgerController* controller, QWidget* parent) : QDialog(parent)
{
    setObjectName("FormDialog");
    setWindowTitle("Welcome to Daily Sales Ledger");
    setModal(true);
    setMinimumWidth(600);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 28, 30, 24);
    layout->setSpacing(14);

    auto* heading = new QHBoxLayout;
    heading->setSpacing(14);
    auto* logo = new QLabel;
    logo->setPixmap(Icons::logo(48));
    heading->addWidget(logo);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    titles->addWidget(makeLabel("Welcome to Daily Sales Ledger", "sectionTitle"));
    titles->addWidget(makeLabel("Let's set up where your sales records are kept.", "muted"));
    heading->addLayout(titles, 1);
    layout->addLayout(heading);

    layout->addWidget(makeLabel("Your records are saved automatically to:", "muted"));
    QLabel* path = makeLabel(controller->dataFilePath(), "code");
    path->setWordWrap(true);
    path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(path);
    QLabel* changeHint = makeLabel("You can change this location at any time in Settings.", "faint");
    layout->addWidget(changeHint);
    layout->addSpacing(4);

    const int existing = static_cast<int>(controller->sales().size());
    const QStringList candidates = findExistingSalesFiles(controller->dataFilePath());

    m_keep = new QRadioButton(existing > 0
                                  ? QString("Continue with the %1 record(s) already in this file").arg(existing)
                                  : QString("Start with an empty ledger"));
    m_import = new QRadioButton("Import records from an existing sales.csv");
    m_sample = new QRadioButton("Load the sample dataset (1,159 demo transactions) to explore the app");
    auto* group = new QButtonGroup(this);
    group->addButton(m_keep);
    group->addButton(m_import);
    group->addButton(m_sample);
    layout->addWidget(m_keep);
    layout->addWidget(m_import);

    auto* importRow = new QHBoxLayout;
    importRow->setContentsMargins(26, 0, 0, 0);
    m_path = new QLineEdit(candidates.isEmpty() ? QString() : candidates.first());
    m_path->setPlaceholderText("Path to your existing sales.csv");
    auto* browse = new QPushButton("Browse...");
    importRow->addWidget(m_path, 1);
    importRow->addWidget(browse);
    layout->addLayout(importRow);
    if (!candidates.isEmpty()) {
        QLabel* foundNote = makeLabel(QString("Found an existing sales.csv from the original program: %1")
                                          .arg(QDir::toNativeSeparators(candidates.first())),
                                      "info");
        foundNote->setWordWrap(true);
        layout->addWidget(foundNote);
    }
    layout->addWidget(m_sample);

    QLabel* safety = makeLabel("Importing only adds records. Records with a Sales ID that already exists are "
                               "skipped and listed, so nothing is ever overwritten.",
                               "faint");
    safety->setWordWrap(true);
    layout->addWidget(safety);

    // Sensible default: import a file we found, otherwise keep what is there
    if (!candidates.isEmpty()) m_import->setChecked(true);
    else m_keep->setChecked(true);

    auto updateEnabled = [this, browse]() {
        m_path->setEnabled(m_import->isChecked());
        browse->setEnabled(m_import->isChecked());
    };
    connect(m_import, &QRadioButton::toggled, this, updateEnabled);
    updateEnabled();

    connect(browse, &QPushButton::clicked, this, [this]() {
        const QString file = QFileDialog::getOpenFileName(this, "Choose your existing sales.csv", m_path->text(),
                                                          "CSV files (*.csv);;All files (*)");
        if (!file.isEmpty()) m_path->setText(file);
    });

    layout->addSpacing(6);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* start = new QPushButton("Get started");
    start->setProperty("variant", "primary");
    start->setDefault(true);
    buttons->addWidget(start);
    layout->addLayout(buttons);
    connect(start, &QPushButton::clicked, this, &QDialog::accept);
}

FirstRunDialog::Choice FirstRunDialog::choice() const
{
    if (m_import->isChecked() && !m_path->text().trimmed().isEmpty()) return ImportFile;
    if (m_sample->isChecked()) return LoadSample;
    return KeepCurrent;
}

QString FirstRunDialog::importPath() const
{
    return m_path->text().trimmed();
}
