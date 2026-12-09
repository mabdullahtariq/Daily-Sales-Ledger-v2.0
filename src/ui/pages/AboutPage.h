#pragma once

// About: project name, version, description, technologies, architecture,
// developer and academic information, licences and keyboard shortcuts.

#include <QWidget>

class AboutPage : public QWidget {
    Q_OBJECT

public:
    explicit AboutPage(QWidget* parent = nullptr);
};
