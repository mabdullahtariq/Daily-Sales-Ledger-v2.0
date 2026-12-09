#pragma once

// A key-figure tile on the dashboard: icon, label, big value and a note,
// e.g.  [icon] Total Revenue / PKR 1,028,580.00 / "1,159 transactions"

#include <QColor>
#include <QFrame>

class QLabel;

class KpiCard : public QFrame {
    Q_OBJECT

public:
    KpiCard(const QString& iconName, const QString& label, const QColor& accent, QWidget* parent = nullptr);

    void setValue(const QString& value);
    void setNote(const QString& note);
    QString value() const;

private:
    QLabel* m_value = nullptr;
    QLabel* m_note = nullptr;
};
