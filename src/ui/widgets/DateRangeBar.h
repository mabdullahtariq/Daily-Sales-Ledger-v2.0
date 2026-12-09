#pragma once

// A date-range picker: a list of quick choices ("This month", "Last 30 days",
// "All time" ...) plus From/To date boxes for a custom range.
// Emits rangeChanged() with ISO dates; an empty string means "no limit".

#include <QWidget>
#include <string>

class QComboBox;
class QDateEdit;

class DateRangeBar : public QWidget {
    Q_OBJECT

public:
    enum Preset { AllTime, Today, Last7Days, Last30Days, ThisMonth, LastMonth, Last90Days, ThisYear, Custom };

    explicit DateRangeBar(QWidget* parent = nullptr);

    void setPreset(Preset preset);
    void setCustomRange(const QDate& from, const QDate& to);
    std::string from() const;   // "" when there is no lower limit
    std::string to() const;     // "" when there is no upper limit
    QString description() const;   // e.g. "1 Nov 2025 - 30 Nov 2025" or "All time"

    // Dates like "today" are relative to this day (default: the real date)
    static void setReferenceDate(const QDate& date);
    static QDate referenceDate();

signals:
    void rangeChanged();

private:
    void applyPreset();

    QComboBox* m_preset = nullptr;
    QDateEdit* m_from = nullptr;
    QDateEdit* m_to = nullptr;
    QWidget* m_toLabel = nullptr;
    bool m_updating = false;
};
