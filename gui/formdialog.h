#ifndef FORMDIALOG_H
#define FORMDIALOG_H

#include <QDialog>
#include <functional>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QSpinBox;

// A small pop-up form: add the fields you need, then call exec().
// Every text field is required. OK keeps the dialog open until the input is valid.
class FormDialog : public QDialog
{
public:
    FormDialog(const QString &title, QWidget *parent);

    QLineEdit *addText(const QString &label, const QString &value = QString());
    QLineEdit *addPassword(const QString &label);
    QComboBox *addChoice(const QString &label, const QStringList &options, const QString &value = QString());
    QSpinBox *addNumber(const QString &label, int minimum, int maximum, int value);
    QDoubleSpinBox *addMoney(const QString &label, double value);
    QCheckBox *addCheck(const QString &label, bool checked);

    // Extra rule checked on OK. Return an error message, or an empty string if the input is fine.
    void setCheck(std::function<QString()> check);

    void accept() override;

private:
    struct TextField {
        QString label;
        QLineEdit *edit;
    };

    QFormLayout *form;
    QLabel *errorLabel;
    QList<TextField> textFields;
    std::function<QString()> extraCheck;
};

#endif // FORMDIALOG_H
