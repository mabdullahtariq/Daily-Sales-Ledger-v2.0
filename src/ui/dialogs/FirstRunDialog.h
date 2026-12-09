#pragma once

// Shown the first time the desktop app starts. It explains where the data
// is kept and lets the user choose how to begin:
//   - keep the current data (or start empty)
//   - import an existing sales.csv (e.g. from the original console program)
//   - load the built-in sample dataset to explore the app
// Importing never overwrites existing records.

#include <QDialog>

class LedgerController;
class QLineEdit;
class QRadioButton;

class FirstRunDialog : public QDialog {
    Q_OBJECT

public:
    enum Choice { KeepCurrent, ImportFile, LoadSample };

    explicit FirstRunDialog(LedgerController* controller, QWidget* parent = nullptr);

    Choice choice() const;
    QString importPath() const;

    // Looks for sales.csv files from the original program in the usual places
    static QStringList findExistingSalesFiles(const QString& excludePath);

private:
    QRadioButton* m_keep = nullptr;
    QRadioButton* m_import = nullptr;
    QRadioButton* m_sample = nullptr;
    QLineEdit* m_path = nullptr;
};
