#include "ui/widgets/Card.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>

QLabel* makeLabel(const QString& text, const char* role, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setProperty("role", role);
    return label;
}

Card::Card(const QString& title, const QString& subtitle, QWidget* parent) : QFrame(parent)
{
    setObjectName("Card");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(14);

    m_actions = new QHBoxLayout;
    m_actions->setSpacing(8);

    if (!title.isEmpty()) {
        auto* header = new QHBoxLayout;
        header->setSpacing(12);
        auto* titles = new QVBoxLayout;
        titles->setSpacing(2);
        titles->addWidget(makeLabel(title, "cardTitle"));
        m_subtitle = makeLabel(subtitle, "cardSubtitle");
        m_subtitle->setVisible(!subtitle.isEmpty());
        titles->addWidget(m_subtitle);
        header->addLayout(titles, 1);
        header->addLayout(m_actions);
        layout->addLayout(header);
    }

    m_body = new QVBoxLayout;
    m_body->setSpacing(10);
    layout->addLayout(m_body, 1);
}

void Card::setSubtitle(const QString& subtitle)
{
    if (!m_subtitle) return;
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
}

QFrame* makeSegmented(const QStringList& labels, std::vector<QPushButton*>& buttons, QObject* owner)
{
    auto* frame = new QFrame;
    frame->setObjectName("Segmented");
    auto* layout = new QHBoxLayout(frame);
    layout->setContentsMargins(3, 3, 3, 3);
    layout->setSpacing(2);
    auto* group = new QButtonGroup(owner);
    group->setExclusive(true);
    for (const QString& label : labels) {
        auto* button = new QPushButton(label);
        button->setCheckable(true);
        button->setProperty("variant", "segment");
        button->setCursor(Qt::PointingHandCursor);
        group->addButton(button);
        layout->addWidget(button);
        buttons.push_back(button);
    }
    buttons.front()->setChecked(true);
    return frame;
}
