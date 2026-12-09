#include "ui/dialogs/TransactionDialog.h"

#include <QComboBox>
#include <QCompleter>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QStyle>
#include <QVBoxLayout>

#include "core/Validation.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/LedgerController.h"
#include "ui/widgets/Card.h"
#include "ui/widgets/DateRangeBar.h"

namespace {
// Re-applies the stylesheet after the "invalid" property changed
void setInvalid(QWidget* widget, bool invalid)
{
    widget->setProperty("invalid", invalid);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}
} // namespace

TransactionDialog::TransactionDialog(LedgerController* controller, QWidget* parent)
    : QDialog(parent), m_controller(controller)
{
    buildForm();
    setWindowTitle("New transaction");
    m_id->setText(QString::number(controller->nextAvailableId()));
    m_date->setDate(DateRangeBar::referenceDate());
    m_item->setFocus();
    updateTotal();
}

TransactionDialog::TransactionDialog(LedgerController* controller, const Sale& existing, QWidget* parent)
    : QDialog(parent), m_controller(controller), m_editMode(true)
{
    buildForm();
    setWindowTitle(QString("Edit transaction #%1").arg(existing.id));
    m_id->setText(QString::number(existing.id));
    m_id->setEnabled(false);
    m_id->setToolTip("The Sales ID identifies the record and cannot be changed");
    m_date->setDate(Format::toQDate(existing.date));
    m_item->setText(Format::qs(existing.item));
    m_quantity->setValue(existing.quantity);
    m_price->setText(Format::qs(formatAmount(existing.unitPriceCents)));
    m_method->setCurrentIndex(paymentMethodIndex(existing.method));
    m_item->setFocus();
    m_item->selectAll();
    updateTotal();
}

void TransactionDialog::buildForm()
{
    setObjectName("FormDialog");
    setModal(true);
    setMinimumWidth(460);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(16);

    auto* heading = new QHBoxLayout;
    auto* icon = new QLabel;
    icon->setPixmap(Icons::pixmap(m_editMode ? "edit" : "plus", QColor("#4F8CFF"), 22));
    heading->addWidget(icon);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    titles->addWidget(makeLabel(m_editMode ? "Edit transaction" : "New transaction", "sectionTitle"));
    titles->addWidget(makeLabel(m_editMode ? "Change any field; the total is recalculated automatically."
                                           : "Record a sale. All fields are required.",
                                "muted"));
    heading->addLayout(titles, 1);
    layout->addLayout(heading);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(12);

    m_id = new QLineEdit;
    m_id->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{1,9}"), m_id));
    m_id->setToolTip("A unique whole number from 1 to 999999999");
    form->addRow("Sales ID", m_id);

    m_date = new QDateEdit;
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd MMM yyyy");
    m_date->setLocale(QLocale(QLocale::English));
    m_date->setMinimumDate(QDate(1900, 1, 1));
    m_date->setToolTip("The day of the sale");
    form->addRow("Date", m_date);

    m_item = new QLineEdit;
    m_item->setPlaceholderText("e.g. Chicken Biryani");
    m_item->setMaxLength(120);
    auto* completer = new QCompleter(m_controller->itemNames(), m_item);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);
    m_item->setCompleter(completer);
    m_item->setToolTip("Start typing to pick an item you sold before");
    form->addRow("Item name", m_item);

    m_quantity = new QSpinBox;
    m_quantity->setRange(1, kMaxQuantity);
    m_quantity->setGroupSeparatorShown(true);
    m_quantity->setToolTip("Units sold: 1 to 999,999");
    form->addRow("Quantity", m_quantity);

    m_price = new QLineEdit;
    m_price->setPlaceholderText("0.00");
    // Digits with at most one dot and two decimals; the backend checks it again
    m_price->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,10}(\\.[0-9]{0,2})?"), m_price));
    m_price->setToolTip("Price of one unit in PKR, at most 2 decimal places");
    auto* priceRow = new QHBoxLayout;
    priceRow->setSpacing(8);
    priceRow->addWidget(makeLabel("PKR", "muted"));
    priceRow->addWidget(m_price, 1);
    form->addRow("Unit price", priceRow);

    m_method = new QComboBox;
    m_method->addItems({"Cash", "Card", "Other"});
    m_method->setToolTip("Other = bank transfer, JazzCash, Easypaisa, etc.");
    form->addRow("Payment method", m_method);
    layout->addLayout(form);

    // Live total
    auto* totalCard = new QFrame;
    totalCard->setObjectName("Card");
    auto* totalLayout = new QHBoxLayout(totalCard);
    totalLayout->setContentsMargins(16, 12, 16, 12);
    totalLayout->addWidget(makeLabel("Total amount", "muted"));
    totalLayout->addStretch();
    m_total = makeLabel("PKR 0.00", "statValue");
    totalLayout->addWidget(m_total);
    layout->addWidget(totalCard);

    m_error = makeLabel(QString(), "error");
    m_error->setWordWrap(true);
    m_error->hide();
    layout->addWidget(m_error);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* cancel = new QPushButton("Cancel");
    cancel->setToolTip("Close without saving (Esc)");
    m_saveButton = new QPushButton(m_editMode ? "Save changes" : "Add transaction");
    m_saveButton->setProperty("variant", "primary");
    m_saveButton->setDefault(true);
    m_saveButton->setIcon(Icons::get("check", Qt::white));
    m_saveButton->setToolTip("Save (Enter)");
    buttons->addWidget(cancel);
    buttons->addWidget(m_saveButton);
    layout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_saveButton, &QPushButton::clicked, this, &TransactionDialog::save);
    connect(m_quantity, qOverload<int>(&QSpinBox::valueChanged), this, &TransactionDialog::updateTotal);
    connect(m_price, &QLineEdit::textChanged, this, &TransactionDialog::updateTotal);
    for (QLineEdit* edit : {m_id, m_item, m_price}) {
        connect(edit, &QLineEdit::textEdited, this, [edit]() { setInvalid(edit, false); });
    }
}

void TransactionDialog::updateTotal()
{
    Cents price = 0;
    std::string ignored;
    if (parseUnitPrice(Format::toStd(m_price->text()), price, ignored)) {
        m_total->setText(Format::pkr(price * m_quantity->value()));
    } else {
        m_total->setText("PKR -");
    }
}

void TransactionDialog::showError(const QString& message, QWidget* field)
{
    m_error->setText(message);
    m_error->show();
    if (field) {
        setInvalid(field, true);
        field->setFocus();
    }
}

bool TransactionDialog::collect(Sale& sale)
{
    std::string error;
    if (!parseSalesId(Format::toStd(m_id->text()), sale.id, error)) {
        showError(Format::qs(error), m_id);
        return false;
    }
    if (!m_editMode && m_controller->ledger().findSale(sale.id)) {
        showError(QString("Sales ID %1 is already used. The next free ID is %2.")
                      .arg(sale.id)
                      .arg(m_controller->nextAvailableId()),
                  m_id);
        return false;
    }
    sale.date = Format::toIso(m_date->date());
    if (!validateDate(sale.date, error)) {
        showError(Format::qs(error), m_date);
        return false;
    }
    sale.item = Format::toStd(m_item->text().trimmed());
    if (!validateItemName(sale.item, error)) {
        showError(Format::qs(error), m_item);
        return false;
    }
    sale.quantity = m_quantity->value();
    if (!parseUnitPrice(Format::toStd(m_price->text()), sale.unitPriceCents, error)) {
        showError(Format::qs(error), m_price);
        return false;
    }
    sale.method = paymentMethodFromIndex(m_method->currentIndex());
    return true;
}

void TransactionDialog::save()
{
    m_error->hide();
    Sale sale;
    if (!collect(sale)) return;

    QString error;
    const bool ok = m_editMode ? m_controller->updateSale(sale, error) : m_controller->addSale(sale, error);
    if (!ok) {
        showError(error, nullptr);   // e.g. the file is open in Excel: the dialog stays open
        return;
    }
    m_saved = sale;
    accept();
}
