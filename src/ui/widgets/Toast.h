#pragma once

// A small notification that slides in at the bottom-right of the window and
// disappears by itself, e.g. "Transaction #1205 added".
// Usage:  Toast::show(window, "Saved", Toast::Success);

#include <QFrame>

class Toast : public QFrame {
    Q_OBJECT

public:
    enum Kind { Success, Error, Info };

    static void show(QWidget* window, const QString& message, Kind kind = Success);

private:
    Toast(QWidget* window, const QString& message, Kind kind);
    void place();
};
