#pragma once

// Loads the SVG icons from resources/icons and colours them.
// Every icon file draws with "currentColor", which is replaced here, so one
// file serves every colour (e.g. grey in the sidebar, white when selected).

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

namespace Icons {

// An icon in one colour, e.g. Icons::get("plus", Qt::white)
QIcon get(const QString& name, const QColor& color);

// An icon with a different colour when the button is checked/active
QIcon twoTone(const QString& name, const QColor& normal, const QColor& active);

// A rendered picture of an icon (for labels)
QPixmap pixmap(const QString& name, const QColor& color, int size);

// The full-colour application logo
QPixmap logo(int size);
QIcon appIcon();

} // namespace Icons
