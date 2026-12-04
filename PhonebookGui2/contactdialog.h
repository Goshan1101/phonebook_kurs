#ifndef CONTACTDIALOG_H
#define CONTACTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QDateEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QTableWidget>
#include <QPushButton>
#include "contact.h"

class ContactDialog : public QDialog {
    Q_OBJECT
public:
    explicit ContactDialog(QWidget *parent = nullptr);
    // Если передан существующий контакт — заполняем поля для редактирования
    void setContact(const Contact& contact);
    Contact getContact() const;

private slots:
    void onAddPhoneClicked();
    void onRemovePhoneClicked();
    void onSaveClicked();

private:
    int m_contactId = 0;

    QLineEdit *editLastName;
    QLineEdit *editFirstName;
    QLineEdit *editPatronymic;
    QLineEdit *editAddress;
    QCheckBox *checkBirthDate;
    QDateEdit *dateBirth;
    QLineEdit *editEmail;

    // Элементы для добавления телефонов
    QComboBox *comboPhoneType;
    QLineEdit *editPhoneNumber;
    QTableWidget *tablePhones;

    void setupUi();
};

#endif // CONTACTDIALOG_H
