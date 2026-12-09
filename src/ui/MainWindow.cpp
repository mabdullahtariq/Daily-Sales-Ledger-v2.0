#include "ui/MainWindow.h"

#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "ui/AppInfo.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/Theme.h"
#include "ui/dialogs/FirstRunDialog.h"
#include "ui/dialogs/ImportDialog.h"
#include "ui/pages/AboutPage.h"
#include "ui/pages/DashboardPage.h"
#include "ui/pages/ReportsPage.h"
#include "ui/pages/SettingsPage.h"
#include "ui/pages/TransactionsPage.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/Toast.h"

namespace {
struct PageInfo {
    const char* name;
    const char* icon;
    const char* subtitle;
};
const PageInfo kPages[] = {
    {"Dashboard", "dashboard", "Overview of your sales performance"},
    {"Transactions", "transactions", "Add, search, edit and delete sales records"},
    {"Reports", "reports", "Daily and monthly reports, trends and product performance"},
    {"Settings", "settings", "Data file, import & export, backups"},
    {"About", "about", "Project information"},
};
} // namespace

MainWindow::MainWindow(LedgerController* controller, QWidget* parent) : QMainWindow(parent), m_controller(controller)
{
    setWindowTitle(AppInfo::kName);
    setWindowIcon(Icons::appIcon());
    setMinimumSize(1180, 740);
    resize(1440, 900);

    auto* root = new QWidget;
    root->setObjectName("AppRoot");
    auto* rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(buildSidebar());

    auto* main = new QWidget;
    auto* mainLayout = new QVBoxLayout(main);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(buildHeader());

    m_stack = new QStackedWidget;
    m_dashboard = new DashboardPage(controller);
    m_transactions = new TransactionsPage(controller);
    m_reports = new ReportsPage(controller);
    m_settings = new SettingsPage(controller);
    m_about = new AboutPage;
    for (QWidget* page : {static_cast<QWidget*>(m_dashboard), static_cast<QWidget*>(m_transactions),
                          static_cast<QWidget*>(m_reports), static_cast<QWidget*>(m_settings),
                          static_cast<QWidget*>(m_about)}) {
        m_stack->addWidget(page);
    }
    mainLayout->addWidget(m_stack, 1);
    rootLayout->addWidget(main, 1);
    setCentralWidget(root);

    // Dashboard buttons lead to the other pages
    connect(m_dashboard, &DashboardPage::addTransactionRequested, this, &MainWindow::newTransaction);
    connect(m_dashboard, &DashboardPage::importRequested, m_settings, &SettingsPage::importCsv);
    connect(m_dashboard, &DashboardPage::showTransactionsRequested, this, [this]() { showPage(Transactions); });
    connect(controller, &LedgerController::storageStatusChanged, this, &MainWindow::updateStatus);
    connect(controller, &LedgerController::dataChanged, this, &MainWindow::updateStatus);

    // Keyboard shortcuts for the whole window
    for (int i = 0; i < 5; ++i) {
        auto* sc = new QShortcut(QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_1 + i)), this);
        connect(sc, &QShortcut::activated, this, [this, i]() { showPage(static_cast<Page>(i)); });
    }
    connect(new QShortcut(QKeySequence::New, this), &QShortcut::activated, this, &MainWindow::newTransaction);
    connect(new QShortcut(QKeySequence(Qt::Key_F5), this), &QShortcut::activated, m_transactions,
            &TransactionsPage::reloadFromDisk);
    connect(new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_I), this), &QShortcut::activated, m_settings,
            &SettingsPage::importCsv);
    connect(new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_E), this), &QShortcut::activated, m_settings,
            &SettingsPage::exportAll);
    connect(new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), this), &QShortcut::activated, this, [this]() {
        showPage(Transactions);
        m_transactions->focusSearch();
    });

    showPage(Dashboard);
    updateStatus();
}

QWidget* MainWindow::buildSidebar()
{
    auto* sidebar = new QWidget;
    sidebar->setObjectName("Sidebar");
    sidebar->setAttribute(Qt::WA_StyledBackground, true);
    sidebar->setFixedWidth(244);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(16, 22, 16, 18);
    layout->setSpacing(4);

    auto* brand = new QHBoxLayout;
    brand->setSpacing(12);
    auto* logo = new QLabel;
    logo->setPixmap(Icons::logo(38));
    brand->addWidget(logo);
    auto* names = new QVBoxLayout;
    names->setSpacing(0);
    auto* appName = new QLabel("Sales Ledger");
    appName->setObjectName("AppName");
    auto* tagline = new QLabel("Business Reporting System");
    tagline->setObjectName("AppTagline");
    names->addWidget(appName);
    names->addWidget(tagline);
    brand->addLayout(names, 1);
    layout->addLayout(brand);
    layout->addSpacing(26);

    auto* section = new QLabel("MENU");
    section->setObjectName("NavSection");
    layout->addWidget(section);
    layout->addSpacing(6);

    for (int i = 0; i < 5; ++i) {
        if (i == 3) {   // a small gap before Settings / About
            layout->addSpacing(14);
            auto* general = new QLabel("GENERAL");
            general->setObjectName("NavSection");
            layout->addWidget(general);
            layout->addSpacing(6);
        }
        auto* button = new QPushButton(kPages[i].name);
        button->setObjectName("NavButton");
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setIcon(Icons::twoTone(kPages[i].icon, QColor("#8B95AA"), QColor("#FFFFFF")));
        button->setIconSize(QSize(19, 19));
        button->setToolTip(QString("%1 (Ctrl+%2)").arg(kPages[i].name).arg(i + 1));
        connect(button, &QPushButton::clicked, this, [this, i]() { showPage(static_cast<Page>(i)); });
        layout->addWidget(button);
        m_navButtons << button;
    }
    layout->addStretch();

    // Data status card at the bottom of the sidebar
    auto* status = new QFrame;
    status->setObjectName("SidebarStatus");
    auto* statusLayout = new QVBoxLayout(status);
    statusLayout->setContentsMargins(14, 12, 14, 12);
    statusLayout->setSpacing(4);
    auto* top = new QHBoxLayout;
    top->setSpacing(8);
    m_sidebarStatusDot = new QLabel;
    m_sidebarStatusDot->setFixedSize(9, 9);
    top->addWidget(m_sidebarStatusDot);
    m_sidebarStatusText = new QLabel;
    m_sidebarStatusText->setStyleSheet("font-weight: 600;");
    top->addWidget(m_sidebarStatusText, 1);
    statusLayout->addLayout(top);
    m_sidebarStatusDetail = makeLabel(QString(), "faint");
    m_sidebarStatusDetail->setWordWrap(true);
    statusLayout->addWidget(m_sidebarStatusDetail);
    layout->addWidget(status);
    layout->addSpacing(6);
    layout->addWidget(makeLabel(QString("Version %1").arg(AppInfo::kVersion), "faint"));
    return sidebar;
}

QWidget* MainWindow::buildHeader()
{
    auto* header = new QWidget;
    header->setObjectName("Header");
    header->setAttribute(Qt::WA_StyledBackground, true);
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(28, 18, 28, 16);
    layout->setSpacing(12);

    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    m_title = new QLabel;
    m_title->setObjectName("PageTitle");
    m_subtitle = new QLabel;
    m_subtitle->setObjectName("PageSubtitle");
    titles->addWidget(m_title);
    titles->addWidget(m_subtitle);
    layout->addLayout(titles, 1);

    m_statusPill = new QLabel;
    m_statusPill->setObjectName("StatusPill");
    m_statusPill->setTextFormat(Qt::RichText);
    layout->addWidget(m_statusPill);

    auto* addButton = new QPushButton("New transaction");
    addButton->setProperty("variant", "primary");
    addButton->setIcon(Icons::get("plus", Qt::white));
    addButton->setToolTip("Record a new sale (Ctrl+N)");
    connect(addButton, &QPushButton::clicked, this, &MainWindow::newTransaction);
    layout->addWidget(addButton);
    return header;
}

void MainWindow::showPage(Page page)
{
    m_stack->setCurrentIndex(page);
    for (int i = 0; i < m_navButtons.size(); ++i) m_navButtons[i]->setChecked(i == page);
    m_title->setText(kPages[page].name);
    m_subtitle->setText(kPages[page].subtitle);
}

void MainWindow::newTransaction()
{
    showPage(Transactions);
    m_transactions->addTransaction();
}

void MainWindow::updateStatus()
{
    QString color, text, detail;
    const long long count = static_cast<long long>(m_controller->sales().size());
    if (!m_controller->canSave()) {
        color = "#F87171";
        text = "Read-only";
        detail = "The data file could not be loaded. See Settings.";
    } else if (m_controller->lastSaveFailed()) {
        color = "#FBBF24";
        text = "Last save failed";
        detail = "The change was undone. Is the file open in Excel?";
    } else if (!m_controller->dataFileExists()) {
        color = "#4F8CFF";
        text = "Ready";
        detail = "Your data file will be created on the first save.";
    } else {
        color = "#34D399";
        text = "All changes saved";
        detail = QString("%1 records in %2").arg(Format::number(count), QFileInfo(m_controller->dataFilePath()).fileName());
    }
    const QString dotStyle = QString("background: %1; border-radius: 4px;").arg(color);
    m_sidebarStatusDot->setStyleSheet(dotStyle);
    m_sidebarStatusText->setText(text);
    m_sidebarStatusDetail->setText(detail);
    m_statusPill->setText(QString("<span style='color:%1'>&#9679;</span>&nbsp; %2  ·  %3 records")
                              .arg(color, text, Format::number(count)));
    m_statusPill->setToolTip(QDir::toNativeSeparators(m_controller->dataFilePath()));
    setWindowTitle(QString("%1 - %2").arg(AppInfo::kName, QFileInfo(m_controller->dataFilePath()).fileName()));
}

void MainWindow::reportStartupLoad(const LoadReport& report, bool loadedOk)
{
    if (!loadedOk) {
        QMessageBox::critical(this, "Could not load your data",
                              Format::qs(report.error)
                                  + "\n\nYour file has NOT been changed. The app is read-only until the problem is "
                                    "fixed (for example, close the file in Excel) and you click Reload in Settings.");
        return;
    }
    if (!report.issues.empty()) {
        QString details;
        for (std::size_t i = 0; i < report.issues.size() && i < 8; ++i) {
            details += QString("Line %1: %2\n").arg(report.issues[i].lineNumber).arg(Format::qs(report.issues[i].reason));
        }
        if (report.issues.size() > 8) details += QString("... and %1 more\n").arg(report.issues.size() - 8);
        QMessageBox::warning(this, "Some rows could not be loaded",
                             QString("%1 record(s) were loaded, but %2 row(s) of your data file contain invalid data "
                                     "and were skipped:\n\n%3\nA complete copy of the original file was saved first, "
                                     "so nothing is lost:\n%4")
                                 .arg(report.loadedCount)
                                 .arg(report.issues.size())
                                 .arg(details, QDir::toNativeSeparators(Format::qs(report.safetyCopyPath))));
    }
}

void MainWindow::runFirstRunIfNeeded()
{
    if (m_controller->firstRunCompleted()) return;

    FirstRunDialog dialog(m_controller, this);
    dialog.exec();   // closing the dialog counts as "keep current data"

    switch (dialog.choice()) {
    case FirstRunDialog::ImportFile: {
        ImportDialog import(m_controller, dialog.importPath(), this);
        if (import.exec() == QDialog::Accepted) {
            Toast::show(this, QString("Imported %1 record(s). Welcome!").arg(import.addedCount()));
        }
        break;
    }
    case FirstRunDialog::LoadSample: {
        int added = 0;
        QString error;
        if (m_controller->commitImport(m_controller->prepareSampleImport(), added, error)) {
            Toast::show(this, QString("Loaded %1 sample transactions. Welcome!").arg(added));
        } else {
            QMessageBox::warning(this, "Could not load sample data", error);
        }
        break;
    }
    case FirstRunDialog::KeepCurrent:
        break;
    }
    m_controller->markFirstRunCompleted();
}
