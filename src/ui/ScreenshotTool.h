#pragma once

// Developer tool: renders every page of the real application, filled with
// the sample dataset, into PNG files (the screenshots in the README).
// It works in a temporary folder, so your own data and settings are never touched.
//
//   DailySalesLedger --screenshots docs/screenshots

#include <QString>

namespace ScreenshotTool {
int run(const QString& outputFolder);
}
