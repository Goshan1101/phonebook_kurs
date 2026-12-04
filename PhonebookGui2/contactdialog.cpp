#include "contactdialog.h"
#include "validator.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

ContactDialog::ContactDialog(QWidget *parent) : QDialog(parent)
{
    setupUi();
    setWindowTitle("Карточка контакта");
    resize(500, 520);
}

void ContactDialog::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 1. Форма основных полей
    QFormLayout *formLayout = new QFormLayout();

    editLastName = new QLineEdit(this);
    editFirstName = new QLineEdit(this);
    editPatronymic = new QLineEdit(this);
    editAddress = new QLineEdit(this);
    editEmail = new QLineEdit(this);

    // Дата рождения: по ТЗ поле необязательное, поэтому делаем чекбокс + календарь QDateEdit
    QHBoxLayout *dateLayout = new QHBoxLayout();
    checkBirthDate = new QCheckBox("Указать дату", this);
    dateBirth = new QDateEdit(QDate(2000, 1, 1), this);
    dateBirth->setDisplayFormat("dd.MM.yyyy");
    dateBirth->setCalendarPopup(true);
    dateBirth->setMaximumDate(QDate::currentDate().addDays(-1)); // Строго меньше текущей даты
    dateBirth->setEnabled(false);

    connect(checkBirthDate, &QCheckBox::toggled, dateBirth, &QDateEdit::setEnabled);

    dateLayout->addWidget(checkBirthDate);
    dateLayout->addWidget(dateBirth);

    formLayout->addRow("Фамилия *:", editLastName);
    formLayout->addRow("Имя *:", editFirstName);
    formLayout->addRow("Отчество:", editPatronymic);
    formLayout->addRow("Адрес:", editAddress);
    formLayout->addRow("Дата рождения:", dateLayout);
    formLayout->addRow("Email *:", editEmail);

    mainLayout->addLayout(formLayout);

    // 2. Блок управления телефонами (может быть несколько разных типов)
    mainLayout->addWidget(new QLabel("<b>Телефоны (минимум 1) *:</b>", this));

    QHBoxLayout *phoneInputLayout = new QHBoxLayout();
    comboPhoneType = new QComboBox(this);
    comboPhoneType->addItems({"Рабочий", "Домашний", "Служебный"});

    editPhoneNumber = new QLineEdit(this);
    editPhoneNumber->setPlaceholderText("+7(812)123-45-67 или 88121234567");

    QPushButton *btnAddPhone = new QPushButton("Добавить", this);
    QPushButton *btnRemovePhone = new QPushButton("Удалить номер", this);

    phoneInputLayout->addWidget(comboPhoneType);
    phoneInputLayout->addWidget(editPhoneNumber, 1);
    phoneInputLayout->addWidget(btnAddPhone);
    phoneInputLayout->addWidget(btnRemovePhone);
    mainLayout->addLayout(phoneInputLayout);

    tablePhones = new QTableWidget(0, 2, this);
    tablePhones->setHorizontalHeaderLabels({"Тип", "Номер телефона"});
    tablePhones->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablePhones->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablePhones->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(tablePhones);

    // 3. Кнопки Сохранить / Отмена
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *btnSave = new QPushButton("Сохранить", this);
    QPushButton *btnCancel = new QPushButton("Отмена", this);
    btnLayout->addStretch();
    btnLayout->addWidget(btnSave);
    btnLayout->addWidget(btnCancel);
    mainLayout->addLayout(btnLayout);

    connect(btnAddPhone, &QPushButton::clicked, this, &ContactDialog::onAddPhoneClicked);
    connect(btnRemovePhone, &QPushButton::clicked, this, &ContactDialog::onRemovePhoneClicked);
    connect(btnSave, &QPushButton::clicked, this, &ContactDialog::onSaveClicked);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void ContactDialog::setContact(const Contact& contact)
{
    m_contactId = contact.getId();
    editLastName->setText(QString::fromStdString(contact.getLastName()));
    editFirstName->setText(QString::fromStdString(contact.getFirstName()));
    editPatronymic->setText(QString::fromStdString(contact.getPatronymic()));
    editAddress->setText(QString::fromStdString(contact.getAddress()));
    editEmail->setText(QString::fromStdString(contact.getEmail()));

    if (!contact.getBirthDate().empty()) {
        QDate d = QDate::fromString(QString::fromStdString(contact.getBirthDate()), "dd.MM.yyyy");
        if (d.isValid()) {
            checkBirthDate->setChecked(true);
            dateBirth->setDate(d);
        }
    }

    tablePhones->setRowCount(0);
    for (const PhoneNumber& pn : contact.getPhones()) {
        int row = tablePhones->rowCount();
        tablePhones->insertRow(row);
        tablePhones->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(pn.type)));
        tablePhones->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(pn.number)));
    }
}

void ContactDialog::onAddPhoneClicked()
{
    std::string rawNum = editPhoneNumber->text().toStdString();
    // Используем наш готовый Validator из Задачи 1!
    if (!Validator::isValidPhone(rawNum)) {
        QMessageBox::warning(this, "Ошибка формата",
                             "Неверный формат телефона!\nДопустимые форматы:\n+78121234567, 88121234567,\n+7(812)1234567, 8(812)1234567,\n+7(812)123-45-67, 8(812)123-45-67");
        return;
    }

    int row = tablePhones->rowCount();
    tablePhones->insertRow(row);
    tablePhones->setItem(row, 0, new QTableWidgetItem(comboPhoneType->currentText()));
    tablePhones->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(Validator::trim(rawNum))));
    editPhoneNumber->clear();
}

void ContactDialog::onRemovePhoneClicked()
{
    int row = tablePhones->currentRow();
    if (row >= 0) {
        tablePhones->removeRow(row);
    }
}

void ContactDialog::onSaveClicked()
{
    std::string lastName = editLastName->text().toStdString();
    std::string firstName = editFirstName->text().toStdString();
    std::string patronymic = editPatronymic->text().toStdString();
    std::string email = editEmail->text().toStdString();

    if (!Validator::isValidName(lastName, false)) {
        QMessageBox::warning(this, "Ошибка", "Некорректная фамилия! Должна начинаться с буквы и не заканчиваться дефисом.");
        return;
    }
    if (!Validator::isValidName(firstName, false)) {
        QMessageBox::warning(this, "Ошибка", "Некорректное имя! Должно начинаться с буквы и не заканчиваться дефисом.");
        return;
    }
    if (!Validator::isValidName(patronymic, true)) {
        QMessageBox::warning(this, "Ошибка", "Некорректное отчество!");
        return;
    }
    if (!Validator::isValidEmail(email)) {
        QMessageBox::warning(this, "Ошибка", "Некорректный Email! Разрешены латинские буквы, цифры и символ @.");
        return;
    }
    if (tablePhones->rowCount() == 0) {
        QMessageBox::warning(this, "Ошибка", "Добавьте хотя бы один номер телефона!");
        return;
    }

    accept(); // Закрываем диалог с результатом QDialog::Accepted
}

Contact ContactDialog::getContact() const
{
    std::vector<PhoneNumber> phones;
    for (int i = 0; i < tablePhones->rowCount(); ++i) {
        PhoneNumber pn;
        pn.type = tablePhones->item(i, 0)->text().toStdString();
        pn.number = tablePhones->item(i, 1)->text().toStdString();
        phones.push_back(pn);
    }

    std::string bDate = checkBirthDate->isChecked()
                            ? dateBirth->date().toString("dd.MM.yyyy").toStdString()
                            : "";

    return Contact(
        m_contactId,
        Validator::trim(editFirstName->text().toStdString()),
        Validator::trim(editLastName->text().toStdString()),
        Validator::trim(editPatronymic->text().toStdString()),
        Validator::trim(editAddress->text().toStdString()),
        bDate,
        Validator::cleanEmail(editEmail->text().toStdString()),
        phones
    );
}
