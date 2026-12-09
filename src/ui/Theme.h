#pragma once

// The colour palette and fonts of the desktop app, in one place.
// Widgets are styled by resources/styles/dark.qss; charts cannot use a
// stylesheet, so ChartFactory reads its colours from here.

#include <QColor>
#include <QString>

class QApplication;
enum class PaymentMethod;

namespace Theme {

const QColor kWindow("#0B1120");
const QColor kCard("#121B2E");
const QColor kBorder("#1E2A42");
const QColor kGrid("#1B2640");
const QColor kText("#E6EAF2");
const QColor kMuted("#8B95AA");
const QColor kFaint("#5D6880");
const QColor kAccent("#4F8CFF");
const QColor kTeal("#2DD4BF");
const QColor kViolet("#A78BFA");
const QColor kAmber("#FBBF24");
const QColor kSuccess("#34D399");
const QColor kDanger("#F87171");

// Cash = teal, Card = blue, Other = violet (same everywhere in the app)
QColor paymentColor(PaymentMethod method);

// Fusion style + dark palette + fonts + the stylesheet
void apply(QApplication& app);

} // namespace Theme
