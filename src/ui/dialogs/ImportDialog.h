#pragma once

// Import a CSV file in two safe steps:
//   1. Check: the file is read and every row is checked. The dialog shows
//      how many rows will be added, which Sales IDs already exist (they are
//      skipped, never overwritten) and every invalid row with its line number.
//   2. Import: only after the user clicks "Import" are the rows added and saved.
// Nothing in the ledger changes until step 2.

#include <QDialog>

#include "services/LedgerService.h"

class LedgerController;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;
class QTableWidget;
class SalesTableModel;

class ImportDialog : public QDialog {
    Q_OBJECT

public:
    explicit ImportDialog(LedgerController* controller, const QString& initialPath = QString(),
                          QWidget* parent = nullptr);

    int addedCount() const { return m_added; }

private:
    void browse();
    void checkFile();
    void import();
    DateOrder selectedDateOrder() const;

    LedgerController* m_controller;
    ImportPlan m_plan;
    bool m_planReady = false;
    int m_added = 0;

    QLineEdit* m_path = nullptr;
    QComboBox* m_dateOrder = nullptr;
    QLabel* m_summary = nullptr;
    QLabel* m_issuesTitle = nullptr;
    QTableWidget* m_issues = nullptr;
    QLabel* m_previewTitle = nullptr;
    QTableView* m_preview = nullptr;
    SalesTableModel* m_previewModel = nullptr;
    QPushButton* m_importButton = nullptr;
};
