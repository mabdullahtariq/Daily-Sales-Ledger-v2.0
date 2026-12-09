#include "ui/widgets/Toast.h"

#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QTimer>

#include "ui/Icons.h"
#include "ui/Theme.h"

void Toast::show(QWidget* window, const QString& message, Kind kind)
{
    if (!window) return;
    // Only one toast at a time: remove any that is still showing
    for (Toast* old : window->findChildren<Toast*>(QString(), Qt::FindDirectChildrenOnly)) old->deleteLater();
    auto* toast = new Toast(window, message, kind);
    toast->QFrame::show();
    toast->raise();
}

Toast::Toast(QWidget* window, const QString& message, Kind kind) : QFrame(window)
{
    setObjectName("Toast");
    setProperty("kind", kind == Success ? "success" : kind == Error ? "error" : "info");
    setAttribute(Qt::WA_TransparentForMouseEvents, false);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 12, 16, 12);
    layout->setSpacing(10);
    auto* icon = new QLabel;
    const QString iconName = kind == Success ? "check" : kind == Error ? "alert" : "about";
    const QColor color = kind == Success ? Theme::kSuccess : kind == Error ? Theme::kDanger : Theme::kAccent;
    icon->setPixmap(Icons::pixmap(iconName, color, 18));
    layout->addWidget(icon);
    auto* text = new QLabel(message);
    text->setObjectName("ToastText");
    text->setWordWrap(true);
    text->setMaximumWidth(380);
    layout->addWidget(text);
    adjustSize();
    place();

    // Fade out after a few seconds (errors stay a little longer)
    auto* effect = new QGraphicsOpacityEffect(this);
    effect->setOpacity(1.0);
    setGraphicsEffect(effect);
    QTimer::singleShot(kind == Error ? 6000 : 3500, this, [this, effect]() {
        auto* fade = new QPropertyAnimation(effect, "opacity", this);
        fade->setDuration(400);
        fade->setStartValue(1.0);
        fade->setEndValue(0.0);
        connect(fade, &QPropertyAnimation::finished, this, &QObject::deleteLater);
        fade->start();
    });
}

void Toast::place()
{
    QWidget* window = parentWidget();
    move(window->width() - width() - 28, window->height() - height() - 28);
}
