#include "ui/Theme.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

#include "core/PaymentMethod.h"

namespace Theme {

QColor paymentColor(PaymentMethod method)
{
    switch (method) {
    case PaymentMethod::Cash: return kTeal;
    case PaymentMethod::Card: return kAccent;
    case PaymentMethod::Other: return kViolet;
    }
    return kAccent;
}

void apply(QApplication& app)
{
    // "Fusion" draws every control itself, so the stylesheet looks the same
    // on every Windows version (the native Windows 11 style ignores parts of it).
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, kWindow);
    palette.setColor(QPalette::WindowText, kText);
    palette.setColor(QPalette::Base, kCard);
    palette.setColor(QPalette::AlternateBase, QColor("#141F34"));
    palette.setColor(QPalette::Text, kText);
    palette.setColor(QPalette::Button, QColor("#18233A"));
    palette.setColor(QPalette::ButtonText, kText);
    palette.setColor(QPalette::Highlight, QColor("#2B4C8C"));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::ToolTipBase, QColor("#1A2540"));
    palette.setColor(QPalette::ToolTipText, kText);
    palette.setColor(QPalette::PlaceholderText, kFaint);
    palette.setColor(QPalette::Disabled, QPalette::Text, kFaint);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, kFaint);
    app.setPalette(palette);

    // Windows 11 font first; Inter / DejaVu on other systems
    QFont font = app.font();
    font.setFamilies({"Segoe UI Variable Text", "Segoe UI", "Inter", "DejaVu Sans"});
    font.setPointSizeF(10);
    font.setHintingPreference(QFont::PreferNoHinting);
    app.setFont(font);

    QFile styleFile(":/styles/dark.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }
}

} // namespace Theme
