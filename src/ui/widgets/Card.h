#pragma once

// A rounded panel with an optional title, subtitle and header buttons.
// Almost every block on every page is a Card, which keeps spacing consistent.

#include <QFrame>
#include <QStringList>
#include <vector>

class QHBoxLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;

class Card : public QFrame {
    Q_OBJECT

public:
    explicit Card(const QString& title = QString(), const QString& subtitle = QString(), QWidget* parent = nullptr);

    QVBoxLayout* body() const { return m_body; }
    // Widgets added here appear on the right of the title
    QHBoxLayout* headerActions() const { return m_actions; }
    void setSubtitle(const QString& subtitle);

private:
    QVBoxLayout* m_body = nullptr;
    QHBoxLayout* m_actions = nullptr;
    QLabel* m_subtitle = nullptr;
};

// Helper: a QLabel with a stylesheet role (see dark.qss)
QLabel* makeLabel(const QString& text, const char* role, QWidget* parent = nullptr);

// Helper: buttons that behave like a switch, e.g. [Daily | Monthly].
// The created buttons are returned in 'buttons'; the first one is selected.
QFrame* makeSegmented(const QStringList& labels, std::vector<QPushButton*>& buttons, QObject* owner);
