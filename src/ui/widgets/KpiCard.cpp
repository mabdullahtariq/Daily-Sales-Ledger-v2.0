#include "ui/widgets/KpiCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "ui/Icons.h"
#include "ui/widgets/Card.h"

KpiCard::KpiCard(const QString& iconName, const QString& label, const QColor& accent, QWidget* parent)
    : QFrame(parent)
{
    setObjectName("Card");
    setMinimumHeight(118);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(6);

    auto* top = new QHBoxLayout;
    top->setSpacing(10);
    // Coloured icon badge: the accent colour at low opacity behind the icon
    auto* badge = new QLabel;
    badge->setFixedSize(34, 34);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(Icons::pixmap(iconName, accent, 18));
    QColor background = accent;
    background.setAlpha(36);
    badge->setStyleSheet(QString("background: rgba(%1,%2,%3,%4); border-radius: 10px;")
                             .arg(background.red())
                             .arg(background.green())
                             .arg(background.blue())
                             .arg(background.alpha()));
    top->addWidget(badge);
    top->addWidget(makeLabel(label, "kpiLabel"), 1);
    layout->addLayout(top);
    layout->addSpacing(4);

    m_value = makeLabel("-", "kpiValue");
    m_value->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_value);
    m_note = makeLabel(QString(), "kpiNote");
    m_note->setWordWrap(true);
    layout->addWidget(m_note);
    layout->addStretch();
}

void KpiCard::setValue(const QString& value)
{
    m_value->setText(value);
}

void KpiCard::setNote(const QString& note)
{
    m_note->setText(note);
}

QString KpiCard::value() const
{
    return m_value->text();
}
