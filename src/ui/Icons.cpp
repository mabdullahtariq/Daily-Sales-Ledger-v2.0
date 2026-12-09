#include "ui/Icons.h"

#include <QFile>
#include <QGuiApplication>
#include <QPainter>
#include <QSvgRenderer>

namespace Icons {

namespace {

QPixmap render(const QByteArray& svg, int size)
{
    // Draw at the screen's pixel density so icons stay sharp on 4K displays
    const qreal ratio = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
    QPixmap pix(QSize(size, size) * ratio);
    pix.fill(Qt::transparent);
    QSvgRenderer renderer(svg);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter);
    painter.end();
    pix.setDevicePixelRatio(ratio);
    return pix;
}

QByteArray loadSvg(const QString& name, const QColor& color)
{
    QFile file(":/icons/" + name + ".svg");
    if (!file.open(QIODevice::ReadOnly)) return {};
    QByteArray svg = file.readAll();
    svg.replace("currentColor", color.name().toUtf8());
    return svg;
}

} // namespace

QPixmap pixmap(const QString& name, const QColor& color, int size)
{
    return render(loadSvg(name, color), size);
}

QIcon get(const QString& name, const QColor& color)
{
    QIcon icon;
    for (int size : {16, 20, 24, 32}) icon.addPixmap(pixmap(name, color, size));
    return icon;
}

QIcon twoTone(const QString& name, const QColor& normal, const QColor& active)
{
    QIcon icon;
    for (int size : {16, 20, 24}) {
        icon.addPixmap(pixmap(name, normal, size), QIcon::Normal, QIcon::Off);
        icon.addPixmap(pixmap(name, active, size), QIcon::Normal, QIcon::On);
        icon.addPixmap(pixmap(name, active, size), QIcon::Active, QIcon::Off);
    }
    return icon;
}

QPixmap logo(int size)
{
    QFile file(":/icons/logo.svg");
    if (!file.open(QIODevice::ReadOnly)) return {};
    return render(file.readAll(), size);
}

QIcon appIcon()
{
    QIcon icon;
    for (int size : {16, 24, 32, 48, 64, 128, 256}) {
        QFile file(":/icons/logo.svg");
        if (!file.open(QIODevice::ReadOnly)) break;
        QPixmap pix(size, size);
        pix.fill(Qt::transparent);
        QSvgRenderer renderer(file.readAll());
        QPainter painter(&pix);
        painter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&painter);
        painter.end();
        icon.addPixmap(pix);
    }
    return icon;
}

} // namespace Icons
