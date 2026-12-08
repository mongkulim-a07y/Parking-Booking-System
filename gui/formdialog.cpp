#include "formdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

FormDialog::FormDialog(const QString &title, QWidget *parent)
    : QDialog(parent)
    , form(new QFormLayout)
    , errorLabel(new QLabel)
{
    setWindowTitle(title);
    setMinimumWidth(320);

    errorLabel->setStyleSheet("color: #c0392b;");
    errorLabel->hide();

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &FormDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &FormDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(errorLabel);
    layout->addWidget(buttons);
}

QLineEdit *FormDialog::addText(const QString &label, const QString &value)
{
    auto *edit = new QLineEdit(value);
    form->addRow(label, edit);
    textFields.append({label, edit});
    return edit;
}

QLineEdit *FormDialog::addPassword(const QString &label)
{
    QLineEdit *edit = addText(label);
    edit->setEchoMode(QLineEdit::Password);
    return edit;
}

QComboBox *FormDialog::addChoice(const QString &label, const QStringList &options, const QString &value)
{
    auto *combo = new QComboBox;
    combo->addItems(options);
    if (!value.isEmpty())
        combo->setCurrentText(value);
    form->addRow(label, combo);
    return combo;
}

QSpinBox *FormDialog::addNumber(const QString &label, int minimum, int maximum, int value)
{
    auto *spin = new QSpinBox;
    spin->setRange(minimum, maximum);
    spin->setValue(value);
    form->addRow(label, spin);
    return spin;
}

QDoubleSpinBox *FormDialog::addMoney(const QString &label, double value)
{
    auto *spin = new QDoubleSpinBox;
    spin->setRange(0.01, 100000.0);   // rates must be positive
    spin->setPrefix("$");
    spin->setValue(value);
    form->addRow(label, spin);
    return spin;
}

QCheckBox *FormDialog::addCheck(const QString &label, bool checked)
{
    auto *check = new QCheckBox;
    check->setChecked(checked);
    form->addRow(label, check);
    return check;
}

void FormDialog::setCheck(std::function<QString()> check)
{
    extraCheck = std::move(check);
}

void FormDialog::accept()
{
    QString error;
    for (const TextField &field : textFields) {
        if (field.edit->text().trimmed().isEmpty())
            error = field.label + " is required.";
        // commas would break the CSV files (passwords are stored hashed, so they are fine)
        else if (field.edit->echoMode() != QLineEdit::Password && field.edit->text().contains(','))
            error = field.label + " cannot contain a comma.";

        if (!error.isEmpty())
            break;
    }

    if (error.isEmpty() && extraCheck)
        error = extraCheck();

    if (error.isEmpty()) {
        QDialog::accept();
        return;
    }

    errorLabel->setText(error);
    errorLabel->show();
}
