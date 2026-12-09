#include "ui/dialogs/ImportDialog.h"

#include <QApplication>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QStyle>
#include <QTableView>
#include <QTableWidget>
#include <QVBoxLayout>

#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/models/SalesTableModel.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/MethodPillDelegate.h"

ImportDialog::ImportDialog(LedgerController* controller, const QString& initialPath, QWidget* parent)
    : QDialog(parent), m_controller(controller)
{
    setObjectName("FormDialog");
    setWindowTitle("Import CSV");
    setModal(true);
    resize(900, 780);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(14);
    layout->addWidget(makeLabel("Import transactions from a CSV file", "sectionTitle"));
    QLabel* help = makeLabel(
        "In Excel choose File › Save As › CSV UTF-8. Columns: SalesID, SalesDate, ItemName, Quantity, "
        "UnitPrice, PaymentMethod (TotalAmount is optional and recalculated). Records whose Sales ID "
        "already exists are skipped, never overwritten.",
        "muted");
    help->setWordWrap(true);
    layout->addWidget(help);

    auto* fileRow = new QHBoxLayout;
    m_path = new QLineEdit(initialPath);
    m_path->setPlaceholderText("Choose a .csv file...");
    m_path->setReadOnly(true);
    auto* browseButton = new QPushButton("Browse...");
    browseButton->setIcon(Icons::get("folder", QColor("#DCE2EC")));
    fileRow->addWidget(m_path, 1);
    fileRow->addWidget(browseButton);
    layout->addLayout(fileRow);

    auto* optionsRow = new QHBoxLayout;
    optionsRow->addWidget(makeLabel("Dates in the file are written as", "muted"));
    m_dateOrder = new QComboBox;
    m_dateOrder->addItems({"YYYY-MM-DD  (2025-11-08)", "DD/MM/YYYY  (08/11/2025)", "MM/DD/YYYY  (11/08/2025)"});
    m_dateOrder->setToolTip("Excel often saves dates in your Windows format. Pick the one your file uses.");
    optionsRow->addWidget(m_dateOrder);
    optionsRow->addStretch();
    layout->addLayout(optionsRow);

    m_summary = makeLabel("Choose a file to check it before importing.", "info");
    m_summary->setWordWrap(true);
    layout->addWidget(m_summary);

    m_issuesTitle = makeLabel("Rows that will be skipped", "cardTitle");
    layout->addWidget(m_issuesTitle);
    m_issues = new QTableWidget(0, 2);
    m_issues->setHorizontalHeaderLabels({"Line", "Problem"});
    m_issues->horizontalHeader()->setStretchLastSection(true);
    m_issues->verticalHeader()->hide();
    m_issues->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_issues->setSelectionMode(QAbstractItemView::NoSelection);
    m_issues->setColumnWidth(0, 70);
    m_issues->setMaximumHeight(160);
    m_issues->setWordWrap(false);
    m_issues->verticalHeader()->setDefaultSectionSize(32);
    m_issues->horizontalHeaderItem(1)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_issues);

    m_previewTitle = makeLabel("Preview of new records", "cardTitle");
    layout->addWidget(m_previewTitle);
    m_previewModel = new SalesTableModel(this);
    m_preview = new QTableView;
    m_preview->setModel(m_previewModel);
    m_preview->verticalHeader()->hide();
    m_preview->verticalHeader()->setDefaultSectionSize(36);
    m_preview->setWordWrap(false);
    m_preview->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_preview->horizontalHeader()->setSectionResizeMode(SalesTableModel::ItemColumn, QHeaderView::Stretch);
    m_preview->setItemDelegateForColumn(SalesTableModel::MethodColumn, new MethodPillDelegate(m_preview));
    m_preview->setSelectionMode(QAbstractItemView::NoSelection);
    m_preview->setAlternatingRowColors(true);
    m_preview->setShowGrid(false);
    layout->addWidget(m_preview, 1);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* cancel = new QPushButton("Cancel");
    m_importButton = new QPushButton("Import");
    m_importButton->setProperty("variant", "primary");
    m_importButton->setIcon(Icons::get("import", Qt::white));
    m_importButton->setEnabled(false);
    buttons->addWidget(cancel);
    buttons->addWidget(m_importButton);
    layout->addLayout(buttons);

    for (QWidget* w : {static_cast<QWidget*>(m_issuesTitle), static_cast<QWidget*>(m_issues),
                       static_cast<QWidget*>(m_previewTitle), static_cast<QWidget*>(m_preview)}) {
        w->hide();
    }

    connect(browseButton, &QPushButton::clicked, this, &ImportDialog::browse);
    connect(m_dateOrder, qOverload<int>(&QComboBox::currentIndexChanged), this, &ImportDialog::checkFile);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_importButton, &QPushButton::clicked, this, &ImportDialog::import);

    if (!initialPath.isEmpty()) checkFile();
}

DateOrder ImportDialog::selectedDateOrder() const
{
    switch (m_dateOrder->currentIndex()) {
    case 1: return DateOrder::DayMonthYear;
    case 2: return DateOrder::MonthDayYear;
    default: return DateOrder::YearMonthDay;
    }
}

void ImportDialog::browse()
{
    const QString start = m_path->text().isEmpty()
                              ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                              : m_path->text();
    const QString file = QFileDialog::getOpenFileName(this, "Choose a CSV file to import", start,
                                                      "CSV files (*.csv);;Text files (*.txt);;All files (*)");
    if (file.isEmpty()) return;
    m_path->setText(file);
    checkFile();
}

void ImportDialog::checkFile()
{
    m_planReady = false;
    m_importButton->setEnabled(false);
    if (m_path->text().isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);   // a large file can take a moment
    QString error;
    const bool ok = m_controller->prepareImport(m_path->text(), selectedDateOrder(), m_plan, error);
    QApplication::restoreOverrideCursor();

    if (!ok) {
        m_summary->setProperty("role", "error");
        m_summary->setText(error);
        m_summary->style()->unpolish(m_summary);
        m_summary->style()->polish(m_summary);
        for (QWidget* w : {static_cast<QWidget*>(m_issuesTitle), static_cast<QWidget*>(m_issues),
                           static_cast<QWidget*>(m_previewTitle), static_cast<QWidget*>(m_preview)}) {
            w->hide();
        }
        return;
    }

    m_summary->setProperty("role", "info");
    m_summary->style()->unpolish(m_summary);
    m_summary->style()->polish(m_summary);
    QString text = QString("%1 data row(s) read  ·  %2 new record(s) will be added")
                       .arg(m_plan.rowsRead)
                       .arg(m_plan.newSales.size());
    if (!m_plan.duplicateIds.empty()) {
        text += QString("  ·  %1 skipped because the Sales ID already exists").arg(m_plan.duplicateIds.size());
    }
    if (!m_plan.issues.empty()) text += QString("  ·  %1 invalid row(s) skipped").arg(m_plan.issues.size());
    if (m_plan.rowsRead == 0) text = "The file has no data rows.";
    m_summary->setText(text);

    // Invalid rows, and duplicate IDs, with the reason
    m_issues->setRowCount(0);
    auto addIssue = [this](const QString& line, const QString& reason) {
        const int row = m_issues->rowCount();
        m_issues->insertRow(row);
        m_issues->setItem(row, 0, new QTableWidgetItem(line));
        m_issues->setItem(row, 1, new QTableWidgetItem(reason));
    };
    for (const RowIssue& issue : m_plan.issues) addIssue(QString::number(issue.lineNumber), Format::qs(issue.reason));
    for (int id : m_plan.duplicateIds) {
        addIssue("-", QString("Sales ID %1 already exists in your ledger (existing record kept).").arg(id));
    }
    const bool hasIssues = m_issues->rowCount() > 0;
    m_issuesTitle->setVisible(hasIssues);
    m_issues->setVisible(hasIssues);

    // Preview of the first rows that will be added
    std::vector<Sale> preview(m_plan.newSales.begin(),
                              m_plan.newSales.begin() + std::min<std::size_t>(m_plan.newSales.size(), 200));
    m_previewModel->setSales(preview);
    m_previewTitle->setText(m_plan.newSales.size() > preview.size()
                                ? QString("Preview of new records (first %1 of %2)").arg(preview.size()).arg(m_plan.newSales.size())
                                : QString("Preview of new records"));
    m_previewTitle->setVisible(!preview.empty());
    m_preview->setVisible(!preview.empty());

    m_planReady = true;
    m_importButton->setEnabled(!m_plan.newSales.empty());
    m_importButton->setText(QString("Import %1 record(s)").arg(m_plan.newSales.size()));
}

void ImportDialog::import()
{
    if (!m_planReady) return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    const bool ok = m_controller->commitImport(m_plan, m_added, error);
    QApplication::restoreOverrideCursor();
    if (!ok) {
        m_summary->setProperty("role", "error");
        m_summary->style()->unpolish(m_summary);
        m_summary->style()->polish(m_summary);
        m_summary->setText(error + "\nNo records were imported; your ledger is unchanged.");
        return;
    }
    accept();
}
