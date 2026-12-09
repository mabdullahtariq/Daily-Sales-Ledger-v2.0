#include "ui/pages/TransactionsPage.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QTableView>
#include <QVBoxLayout>

#include "core/ReportService.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/Theme.h"
#include "ui/dialogs/TransactionDialog.h"
#include "ui/models/SalesFilterProxyModel.h"
#include "ui/models/SalesTableModel.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/DateRangeBar.h"
#include "ui/widgets/MethodPillDelegate.h"
#include "ui/widgets/Toast.h"

TransactionsPage::TransactionsPage(LedgerController* controller, QWidget* parent)
    : QWidget(parent), m_controller(controller)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(16);

    // ---- Toolbar: filters on the left, actions on the right ----
    auto* toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search item or Sales ID...");
    m_search->addAction(Icons::get("search", Theme::kMuted), QLineEdit::LeadingPosition);
    m_search->setClearButtonEnabled(true);
    m_search->setMinimumWidth(230);
    m_search->setToolTip("Type part of an item name, or a Sales ID (Ctrl+F)");
    toolbar->addWidget(m_search, 1);

    m_method = new QComboBox;
    m_method->addItems({"All payment methods", "Cash", "Card", "Other"});
    m_method->setToolTip("Show only one payment method");
    toolbar->addWidget(m_method);

    m_range = new DateRangeBar;
    toolbar->addWidget(m_range);

    m_clearFilters = new QPushButton("Clear");
    m_clearFilters->setProperty("variant", "ghost");
    m_clearFilters->setIcon(Icons::get("close", QColor("#AAB4C6")));
    m_clearFilters->setToolTip("Remove all filters");
    toolbar->addWidget(m_clearFilters);
    layout->addLayout(toolbar);

    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    actions->addStretch(1);
    auto* refreshButton = new QPushButton("Reload");
    refreshButton->setIcon(Icons::get("refresh", QColor("#DCE2EC")));
    refreshButton->setToolTip("Read sales.csv again, e.g. after editing it in Excel (F5)");
    auto* exportButton = new QPushButton("Export view");
    exportButton->setIcon(Icons::get("export", QColor("#DCE2EC")));
    exportButton->setToolTip("Save the rows currently shown as a CSV file for Excel");
    m_editButton = new QPushButton("Edit");
    m_editButton->setIcon(Icons::get("edit", QColor("#DCE2EC")));
    m_editButton->setToolTip("Edit the selected transaction (Enter or double-click)");
    m_deleteButton = new QPushButton("Delete");
    m_deleteButton->setProperty("variant", "danger");
    m_deleteButton->setIcon(Icons::get("trash", Theme::kDanger));
    m_deleteButton->setToolTip("Delete the selected transaction(s) (Delete key)");
    auto* addButton = new QPushButton("Add transaction");
    addButton->setProperty("variant", "primary");
    addButton->setIcon(Icons::get("plus", Qt::white));
    addButton->setToolTip("Record a new sale (Ctrl+N)");
    for (QPushButton* b : {refreshButton, exportButton, m_editButton, m_deleteButton, addButton}) actions->addWidget(b);
    layout->addLayout(actions);

    // ---- Table (or an empty-state message) ----
    auto* tableCard = new QFrame;
    tableCard->setObjectName("Card");
    auto* cardLayout = new QVBoxLayout(tableCard);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    m_tableStack = new QStackedWidget;
    cardLayout->addWidget(m_tableStack);

    m_model = new SalesTableModel(this);
    m_proxy = new SalesFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    m_table = new QTableView;
    m_table->setModel(m_proxy);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(SalesTableModel::DateColumn, Qt::DescendingOrder);   // newest first
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(42);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(SalesTableModel::ItemColumn, QHeaderView::Stretch);
    m_table->setColumnWidth(SalesTableModel::IdColumn, 90);
    m_table->setColumnWidth(SalesTableModel::DateColumn, 130);
    m_table->setColumnWidth(SalesTableModel::QuantityColumn, 80);
    m_table->setColumnWidth(SalesTableModel::PriceColumn, 150);
    m_table->setColumnWidth(SalesTableModel::MethodColumn, 120);
    m_table->setColumnWidth(SalesTableModel::TotalColumn, 150);
    m_table->setItemDelegateForColumn(SalesTableModel::MethodColumn, new MethodPillDelegate(m_table));
    m_tableStack->addWidget(m_table);

    auto* empty = new QWidget;
    auto* emptyLayout = new QVBoxLayout(empty);
    emptyLayout->addStretch();
    auto* emptyIcon = new QLabel;
    emptyIcon->setPixmap(Icons::pixmap("transactions", Theme::kFaint, 44));
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyIcon);
    m_emptyTitle = makeLabel(QString(), "emptyTitle");
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(m_emptyTitle);
    m_emptyText = makeLabel(QString(), "muted");
    m_emptyText->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(m_emptyText);
    m_emptyAction = new QPushButton;
    auto* emptyButtonRow = new QHBoxLayout;
    emptyButtonRow->addStretch();
    emptyButtonRow->addWidget(m_emptyAction);
    emptyButtonRow->addStretch();
    emptyLayout->addLayout(emptyButtonRow);
    emptyLayout->addStretch();
    m_tableStack->addWidget(empty);
    layout->addWidget(tableCard, 1);
    m_summary = makeLabel(QString(), "muted");
    m_summary->setToolTip("Totals of the transactions currently shown");
    layout->addWidget(m_summary);

    // ---- Connections ----
    connect(m_search, &QLineEdit::textChanged, this, &TransactionsPage::updateFilters);
    connect(m_method, qOverload<int>(&QComboBox::currentIndexChanged), this, &TransactionsPage::updateFilters);
    connect(m_range, &DateRangeBar::rangeChanged, this, &TransactionsPage::updateFilters);
    connect(m_clearFilters, &QPushButton::clicked, this, &TransactionsPage::clearFilters);
    connect(addButton, &QPushButton::clicked, this, &TransactionsPage::addTransaction);
    connect(m_editButton, &QPushButton::clicked, this, &TransactionsPage::editSelected);
    connect(m_deleteButton, &QPushButton::clicked, this, &TransactionsPage::deleteSelected);
    connect(refreshButton, &QPushButton::clicked, this, &TransactionsPage::reloadFromDisk);
    connect(exportButton, &QPushButton::clicked, this, &TransactionsPage::exportView);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionsPage::editSelected);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, &TransactionsPage::updateButtons);
    connect(m_emptyAction, &QPushButton::clicked, this, [this]() {
        if (m_proxy->hasActiveFilters()) clearFilters();
        else addTransaction();
    });
    connect(controller, &LedgerController::dataChanged, this, &TransactionsPage::refresh);

    // Keyboard shortcuts that work while this page is shown
    auto shortcut = [this](const QKeySequence& keys, void (TransactionsPage::*slot)()) {
        auto* sc = new QShortcut(keys, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, this, slot);
    };
    shortcut(QKeySequence::Delete, &TransactionsPage::deleteSelected);
    shortcut(QKeySequence(Qt::Key_Return), &TransactionsPage::editSelected);
    shortcut(QKeySequence(Qt::Key_Enter), &TransactionsPage::editSelected);
    shortcut(QKeySequence::Find, &TransactionsPage::focusSearch);

    refresh();
}

void TransactionsPage::refresh()
{
    const std::vector<int> keepSelected = selectedIds();
    m_model->setSales(m_controller->sales());
    for (int id : keepSelected) selectSale(id);
    updateSummary();
    updateButtons();
}

void TransactionsPage::updateFilters()
{
    m_proxy->setSearchText(m_search->text());
    m_proxy->setMethodFilter(m_method->currentIndex() == 0
                                 ? std::nullopt
                                 : std::optional<PaymentMethod>(paymentMethodFromIndex(m_method->currentIndex() - 1)));
    m_proxy->setDateRange(m_range->from(), m_range->to());
    updateSummary();
    updateButtons();
}

void TransactionsPage::clearFilters()
{
    m_search->clear();
    m_method->setCurrentIndex(0);
    m_range->setPreset(DateRangeBar::AllTime);
    updateFilters();
}

void TransactionsPage::updateSummary()
{
    const std::vector<Sale> visible = m_proxy->visibleSales();
    const SalesSummary summary = ReportService::summarize(visible);
    const int total = static_cast<int>(m_controller->sales().size());
    m_summary->setText(QString("Showing %1 of %2 transactions  ·  Revenue %3  ·  %4 units  ·  Average %5")
                           .arg(Format::number(summary.transactionCount), Format::number(total),
                                Format::pkr(summary.totalRevenueCents), Format::number(summary.totalUnits),
                                Format::pkr(summary.averageTransactionCents)));
    m_clearFilters->setVisible(m_proxy->hasActiveFilters());

    // Empty states
    if (total == 0) {
        m_emptyTitle->setText("No transactions yet");
        m_emptyText->setText("Add your first sale, or import a CSV file from Settings.");
        m_emptyAction->setText("Add transaction");
        m_emptyAction->setProperty("variant", "primary");
        m_tableStack->setCurrentIndex(1);
    } else if (visible.empty()) {
        m_emptyTitle->setText("No matching transactions");
        m_emptyText->setText("Nothing matches the current search and filters.");
        m_emptyAction->setText("Clear filters");
        m_emptyAction->setProperty("variant", "");
        m_tableStack->setCurrentIndex(1);
    } else {
        m_tableStack->setCurrentIndex(0);
    }
    m_emptyAction->style()->unpolish(m_emptyAction);
    m_emptyAction->style()->polish(m_emptyAction);
}

void TransactionsPage::updateButtons()
{
    const std::size_t count = selectedIds().size();
    const bool writable = m_controller->canSave();
    m_editButton->setEnabled(count == 1 && writable);
    m_deleteButton->setEnabled(count >= 1 && writable);
    m_deleteButton->setText(count > 1 ? QString("Delete (%1)").arg(count) : QString("Delete"));
}

std::vector<int> TransactionsPage::selectedIds() const
{
    std::vector<int> ids;
    if (!m_table->selectionModel()) return ids;
    for (const QModelIndex& index : m_table->selectionModel()->selectedRows()) {
        ids.push_back(index.data(SalesTableModel::SaleIdRole).toInt());
    }
    return ids;
}

void TransactionsPage::selectSale(int id)
{
    const int sourceRow = m_model->rowOfId(id);
    if (sourceRow < 0) return;
    const QModelIndex index = m_proxy->mapFromSource(m_model->index(sourceRow, 0));
    if (!index.isValid()) return;
    m_table->selectionModel()->select(index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    m_table->scrollTo(index);
}

void TransactionsPage::addTransaction()
{
    if (!m_controller->canSave()) {
        Toast::show(window(), "The data file could not be loaded, so changes are disabled.", Toast::Error);
        return;
    }
    TransactionDialog dialog(m_controller, this);
    if (dialog.exec() != QDialog::Accepted) return;
    m_table->clearSelection();
    selectSale(dialog.savedSale().id);
    Toast::show(window(), QString("Transaction #%1 added  ·  %2")
                              .arg(dialog.savedSale().id)
                              .arg(Format::pkr(dialog.savedSale().totalCents())));
}

void TransactionsPage::editSelected()
{
    const std::vector<int> ids = selectedIds();
    if (ids.size() != 1 || !m_controller->canSave()) return;
    const Sale* sale = m_controller->ledger().findSale(ids.front());
    if (!sale) return;
    TransactionDialog dialog(m_controller, *sale, this);
    if (dialog.exec() == QDialog::Accepted) {
        Toast::show(window(), QString("Transaction #%1 updated").arg(dialog.savedSale().id));
    }
}

void TransactionsPage::deleteSelected()
{
    const std::vector<int> ids = selectedIds();
    if (ids.empty() || !m_controller->canSave()) return;

    QString question;
    if (ids.size() == 1) {
        const Sale* s = m_controller->ledger().findSale(ids.front());
        if (!s) return;
        question = QString("Delete transaction #%1?\n\n%2  ·  %3 × %4 = %5  ·  %6")
                       .arg(s->id)
                       .arg(Format::displayDate(s->date), Format::qs(s->item))
                       .arg(s->quantity)
                       .arg(Format::pkr(s->unitPriceCents), Format::pkr(s->totalCents()),
                            Format::qs(paymentMethodToString(s->method)));
    } else {
        question = QString("Delete the %1 selected transactions?").arg(ids.size());
    }
    question += "\n\nThis cannot be undone from the app (the previous version of the file is kept as sales.csv.bak).";

    QMessageBox box(QMessageBox::Warning, "Delete transaction", question, QMessageBox::NoButton, this);
    QPushButton* deleteButton = box.addButton("Delete", QMessageBox::DestructiveRole);
    QPushButton* cancelButton = box.addButton("Cancel", QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);   // Cancel is the safe default
    deleteButton->setProperty("variant", "danger");
    deleteButton->style()->unpolish(deleteButton);   // apply the red "danger" style
    deleteButton->style()->polish(deleteButton);
    box.exec();
    if (box.clickedButton() != deleteButton) return;

    QString error;
    if (!m_controller->removeSales(ids, error)) {
        QMessageBox::critical(this, "Could not delete", error);
        return;
    }
    Toast::show(window(), ids.size() == 1 ? QString("Transaction #%1 deleted").arg(ids.front())
                                          : QString("%1 transactions deleted").arg(ids.size()));
}

void TransactionsPage::reloadFromDisk()
{
    LoadReport report;
    if (!m_controller->reload(report)) {
        QMessageBox::critical(this, "Could not reload", Format::qs(report.error));
        return;
    }
    QString message = QString("Reloaded %1 record(s) from disk").arg(report.loadedCount);
    if (!report.issues.empty()) message += QString(" · %1 row(s) could not be read").arg(report.issues.size());
    Toast::show(window(), message, report.issues.empty() ? Toast::Success : Toast::Info);
}

void TransactionsPage::exportView()
{
    const std::vector<Sale> rows = m_proxy->visibleSales();
    if (rows.empty()) {
        Toast::show(window(), "There are no rows to export.", Toast::Info);
        return;
    }
    const QString suggested =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/sales_export.csv";
    const QString path = QFileDialog::getSaveFileName(this, "Export transactions", suggested, "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QString error;
    if (!m_controller->exportSales(path, rows, error)) {
        QMessageBox::critical(this, "Export failed", error);
        return;
    }
    Toast::show(window(), QString("Exported %1 transaction(s) to %2").arg(rows.size()).arg(QFileInfo(path).fileName()));
}

void TransactionsPage::focusSearch()
{
    m_search->setFocus();
    m_search->selectAll();
}
