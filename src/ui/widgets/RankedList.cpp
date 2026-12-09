#include "ui/widgets/RankedList.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>

#include "ui/widgets/Card.h"

RankedList::RankedList(const QString& accent, QWidget* parent) : QWidget(parent), m_accent(accent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(12);
}

void RankedList::setRows(const std::vector<Row>& rows, const QString& emptyText)
{
    // Remove the old rows
    while (QLayoutItem* item = m_layout->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }

    if (rows.empty()) {
        QLabel* empty = makeLabel(emptyText, "muted");
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(80);
        m_layout->addWidget(empty);
        return;
    }

    const double top = rows.front().value > 0 ? rows.front().value : 1;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto* rowWidget = new QWidget;
        auto* rowLayout = new QVBoxLayout(rowWidget);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(6);

        auto* line = new QHBoxLayout;
        line->setSpacing(10);
        QLabel* rank = makeLabel(QString::number(i + 1), "faint");
        rank->setFixedWidth(14);
        line->addWidget(rank);
        QLabel* name = new QLabel(rows[i].name);
        name->setToolTip(rows[i].name);
        line->addWidget(name, 1);
        QLabel* value = makeLabel(rows[i].valueText, "muted");
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        line->addWidget(value);
        rowLayout->addLayout(line);

        auto* bar = new QProgressBar;
        bar->setTextVisible(false);
        bar->setRange(0, 1000);
        bar->setValue(static_cast<int>(1000 * rows[i].value / top));
        bar->setProperty("accent", m_accent);
        auto* barLine = new QHBoxLayout;
        barLine->setContentsMargins(24, 0, 0, 0);
        barLine->addWidget(bar);
        rowLayout->addLayout(barLine);

        m_layout->addWidget(rowWidget);
    }
    m_layout->addStretch();
}
