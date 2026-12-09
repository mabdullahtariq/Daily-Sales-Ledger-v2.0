#pragma once

// The form for adding a new transaction or editing an existing one.
// It has one field for every value of the original Sale structure.
//
// Each field is checked with the SAME functions the backend uses
// (core/Validation.h), and problems are shown under the form. The dialog
// only closes when the controller has actually saved the record.

#include <QDialog>

#include "core/Sale.h"

class LedgerController;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

class TransactionDialog : public QDialog {
    Q_OBJECT

public:
    // Add mode: a new record (the Sales ID is suggested)
    TransactionDialog(LedgerController* controller, QWidget* parent = nullptr);
    // Edit mode: change an existing record (the Sales ID cannot change)
    TransactionDialog(LedgerController* controller, const Sale& existing, QWidget* parent = nullptr);

    // The record that was saved (valid after the dialog was accepted)
    const Sale& savedSale() const { return m_saved; }

private:
    void buildForm();
    void updateTotal();
    // Reads and checks all fields. Returns false and shows the problem.
    bool collect(Sale& sale);
    void save();
    void showError(const QString& message, QWidget* field);

    LedgerController* m_controller;
    bool m_editMode = false;
    Sale m_saved;

    QLineEdit* m_id = nullptr;
    QDateEdit* m_date = nullptr;
    QLineEdit* m_item = nullptr;
    QSpinBox* m_quantity = nullptr;
    QLineEdit* m_price = nullptr;
    QComboBox* m_method = nullptr;
    QLabel* m_total = nullptr;
    QLabel* m_error = nullptr;
    QPushButton* m_saveButton = nullptr;
};
