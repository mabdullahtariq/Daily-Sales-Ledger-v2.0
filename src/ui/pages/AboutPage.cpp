#include "ui/pages/AboutPage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ui/AppInfo.h"
#include "ui/Icons.h"
#include "ui/widgets/Card.h"

namespace {
QLabel* paragraph(const QString& text)
{
    QLabel* label = makeLabel(text, "muted");
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}
} // namespace

AboutPage::AboutPage(QWidget* parent) : QWidget(parent)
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

    // ---- Hero ----
    auto* hero = new Card;
    auto* heroRow = new QHBoxLayout;
    heroRow->setSpacing(20);
    auto* logo = new QLabel;
    logo->setPixmap(Icons::logo(76));
    logo->setAlignment(Qt::AlignTop);
    heroRow->addWidget(logo);
    auto* heroText = new QVBoxLayout;
    heroText->setSpacing(6);
    QLabel* name = makeLabel(AppInfo::kFullName, "sectionTitle");
    name->setStyleSheet("font-size: 16pt;");
    heroText->addWidget(name);
    heroText->addWidget(makeLabel(QString("Version %1").arg(AppInfo::kVersion), "chip"), 0, Qt::AlignLeft);
    heroText->addWidget(paragraph(
        "A desktop application for small businesses to record daily sales and turn them into business insight: "
        "revenue, best-selling products, payment trends and daily or monthly reports. It started as a "
        "menu-driven C++ console program and was re-engineered into a layered application with a shared "
        "C++ backend, a Qt desktop interface and a console interface."));
    auto* chips = new QHBoxLayout;
    chips->setSpacing(6);
    for (const char* tech : {"C++17", "Qt 6 Widgets", "Qt Charts", "CMake", "CSV storage", "Automated tests"}) {
        chips->addWidget(makeLabel(tech, "chip"));
    }
    chips->addStretch();
    heroText->addLayout(chips);
    heroRow->addLayout(heroText, 1);
    hero->body()->addLayout(heroRow);
    layout->addWidget(hero);

    // ---- Architecture + developer ----
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    auto* architecture = new Card("Architecture", "Three layers, one shared backend");
    architecture->body()->addWidget(paragraph(
        "<b style='color:#E6EAF2'>Business logic (core)</b> - sales ledger, validation, reporting and payment / "
        "product analysis. Plain C++17 with no user-interface code.<br><br>"
        "<b style='color:#E6EAF2'>Storage</b> - CSV reading and writing (Excel-compatible, UTF-8), crash-safe "
        "saving with automatic .bak copies, backups and settings.<br><br>"
        "<b style='color:#E6EAF2'>Presentation</b> - this Qt desktop app and a console app. Both call the same "
        "LedgerService, so the rules and the numbers are identical in both."));
    row->addWidget(architecture, 1);

    auto* developer = new Card("Developer", "Project information");
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(10);
    auto addInfo = [grid](int r, const QString& label, const QString& value) {
        grid->addWidget(makeLabel(label, "muted"), r, 0, Qt::AlignTop);
        auto* v = new QLabel(value);
        v->setWordWrap(true);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(v, r, 1);
    };
    addInfo(0, "Developed by", AppInfo::kDeveloper);
    addInfo(1, "Academic project", AppInfo::kAcademicInfo);
    addInfo(2, "Focus", "Software engineering, business operations and business analytics");
    addInfo(3, "Licence", "MIT License (see LICENSE)");
    grid->setColumnStretch(1, 1);
    developer->body()->addLayout(grid);
    developer->body()->addStretch();
    row->addWidget(developer, 1);
    layout->addLayout(row);

    // ---- Shortcuts + third-party ----
    auto* row2 = new QHBoxLayout;
    row2->setSpacing(16);
    auto* shortcuts = new Card("Keyboard shortcuts");
    auto* keys = new QGridLayout;
    keys->setHorizontalSpacing(20);
    keys->setVerticalSpacing(8);
    const QList<QPair<QString, QString>> list = {
        {"Ctrl+1 ... Ctrl+5", "Switch page"},
        {"Ctrl+N", "New transaction"},
        {"Ctrl+F", "Search transactions"},
        {"Enter / double-click", "Edit selected transaction"},
        {"Delete", "Delete selected transaction(s)"},
        {"F5", "Reload data from disk"},
        {"Ctrl+I / Ctrl+E", "Import CSV / Export all"}};
    for (int i = 0; i < list.size(); ++i) {
        keys->addWidget(makeLabel(list[i].first, "chip"), i, 0, Qt::AlignLeft);
        keys->addWidget(makeLabel(list[i].second, "muted"), i, 1);
    }
    keys->setColumnStretch(1, 1);
    shortcuts->body()->addLayout(keys);
    row2->addWidget(shortcuts, 1);

    auto* licences = new Card("Third-party software");
    licences->body()->addWidget(paragraph(
        "Built with the Qt framework (qt.io). Qt Core, Gui, Widgets and Svg are used under the GNU LGPL v3; "
        "Qt Charts is used under the GNU GPL v3. The source code of this application is public (MIT), and the "
        "release package contains the Qt licence texts. See THIRD_PARTY_NOTICES.md for details."));
    licences->body()->addStretch();
    row2->addWidget(licences, 1);
    layout->addLayout(row2);
    layout->addStretch();
}
