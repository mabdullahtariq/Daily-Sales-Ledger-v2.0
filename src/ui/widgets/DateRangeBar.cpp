#include "ui/widgets/DateRangeBar.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>

#include "ui/Format.h"
#include "ui/widgets/Card.h"

namespace {
QDate g_referenceDate;   // invalid = use the real current date
}

void DateRangeBar::setReferenceDate(const QDate& date)
{
    g_referenceDate = date;
}

QDate DateRangeBar::referenceDate()
{
    return g_referenceDate.isValid() ? g_referenceDate : QDate::currentDate();
}

DateRangeBar::DateRangeBar(QWidget* parent) : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    m_preset = new QComboBox;
    m_preset->addItems({"All time", "Today", "Last 7 days", "Last 30 days", "This month", "Last month",
                        "Last 90 days", "This year", "Custom range"});
    m_preset->setToolTip("Choose which dates to include");
    m_preset->setMinimumWidth(140);
    layout->addWidget(m_preset);

    auto makeDateEdit = [](const QString& tip) {
        auto* edit = new QDateEdit;
        edit->setCalendarPopup(true);
        edit->setDisplayFormat("dd MMM yyyy");
        edit->setLocale(QLocale(QLocale::English));
        edit->setToolTip(tip);
        edit->setMinimumWidth(142);
        return edit;
    };
    m_from = makeDateEdit("First day to include");
    m_to = makeDateEdit("Last day to include");
    layout->addWidget(m_from);
    m_toLabel = makeLabel("to", "muted");
    layout->addWidget(m_toLabel);
    layout->addWidget(m_to);

    connect(m_preset, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() { applyPreset(); });
    // Editing a date by hand switches to "Custom range"
    auto dateEdited = [this]() {
        if (m_updating) return;
        m_updating = true;
        if (m_to->date() < m_from->date()) m_to->setDate(m_from->date());
        m_preset->setCurrentIndex(Custom);
        m_updating = false;
        emit rangeChanged();
    };
    connect(m_from, &QDateEdit::dateChanged, this, dateEdited);
    connect(m_to, &QDateEdit::dateChanged, this, dateEdited);

    applyPreset();
}

void DateRangeBar::setPreset(Preset preset)
{
    if (m_preset->currentIndex() == preset) applyPreset();
    else m_preset->setCurrentIndex(preset);
}

void DateRangeBar::setCustomRange(const QDate& from, const QDate& to)
{
    m_updating = true;
    m_preset->setCurrentIndex(Custom);
    m_from->setDate(from);
    m_to->setDate(to);
    m_from->setVisible(true);
    m_to->setVisible(true);
    m_toLabel->setVisible(true);
    m_updating = false;
    emit rangeChanged();
}

void DateRangeBar::applyPreset()
{
    const QDate today = referenceDate();
    QDate from = today, to = today;
    switch (static_cast<Preset>(m_preset->currentIndex())) {
    case AllTime: from = QDate(2000, 1, 1); break;
    case Today: break;
    case Last7Days: from = today.addDays(-6); break;
    case Last30Days: from = today.addDays(-29); break;
    case ThisMonth: from = QDate(today.year(), today.month(), 1); break;
    case LastMonth:
        from = QDate(today.year(), today.month(), 1).addMonths(-1);
        to = QDate(today.year(), today.month(), 1).addDays(-1);
        break;
    case Last90Days: from = today.addDays(-89); break;
    case ThisYear: from = QDate(today.year(), 1, 1); break;
    case Custom:
        m_from->setVisible(true);
        m_to->setVisible(true);
        m_toLabel->setVisible(true);
        emit rangeChanged();
        return;
    }
    m_updating = true;
    m_from->setDate(from);
    m_to->setDate(to);
    // "All time" needs no dates, so the date boxes are hidden
    const bool allTime = m_preset->currentIndex() == AllTime;
    m_from->setVisible(!allTime);
    m_to->setVisible(!allTime);
    m_toLabel->setVisible(!allTime);
    m_updating = false;
    emit rangeChanged();
}

std::string DateRangeBar::from() const
{
    if (m_preset->currentIndex() == AllTime) return "";
    return Format::toIso(m_from->date());
}

std::string DateRangeBar::to() const
{
    if (m_preset->currentIndex() == AllTime) return "";
    return Format::toIso(m_to->date());
}

QString DateRangeBar::description() const
{
    if (m_preset->currentIndex() == AllTime) return "All time";
    if (m_from->date() == m_to->date()) return Format::displayDate(from());
    return Format::displayDate(from()) + " - " + Format::displayDate(to());
}
