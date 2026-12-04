#include "mainwindow.h"
#include "contactdialog.h"
#include "filestorage.h"
#include "postgresstorage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QSettings>
#include <QCoreApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    setWindowTitle("Телефонный справочник (ООП: Qt + PostgreSQL / File)");
    resize(1050, 600);

    // Читаем режим работы из config.ini (если файла нет — создаем с настройками по умолчанию)
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);

    if (!settings.contains("General/storage")) {
        settings.setValue("General/storage", "postgres"); // "postgres" или "file"
        settings.setValue("Database/host", "localhost");
        settings.setValue("Database/port", 5432);
        settings.setValue("Database/name", "phonebook_db");
        settings.setValue("Database/user", "postgres");
        settings.setValue("Database/password", "1234"); // Твой пароль от PostgreSQL
        settings.sync();
    }

    QString mode = settings.value("General/storage", "postgres").toString();
    comboStorageMode->blockSignals(true);
    comboStorageMode->setCurrentIndex(mode == "postgres" ? 0 : 1);
    comboStorageMode->blockSignals(false);

    initStorage(mode);
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUi()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    // 1. Верхняя панель управления (кнопки CRUD + выбор хранилища)
    QHBoxLayout *topBar = new QHBoxLayout();

    QPushButton *btnAdd = new QPushButton("Добавить контакт", this);
    QPushButton *btnEdit = new QPushButton("Редактировать", this);
    QPushButton *btnDelete = new QPushButton("Удалить", this);

    comboStorageMode = new QComboBox(this);
    comboStorageMode->addItems({"Хранилище: PostgreSQL", "Хранилище: Текстовый файл"});

    topBar->addWidget(btnAdd);
    topBar->addWidget(btnEdit);
    topBar->addWidget(btnDelete);
    topBar->addStretch();
    topBar->addWidget(comboStorageMode);
    mainLayout->addLayout(topBar);

    // 2. Панель поиска и сортировки
    QHBoxLayout *filterBar = new QHBoxLayout();

    editSearch = new QLineEdit(this);
    editSearch->setPlaceholderText("Поиск по ФИО, телефону, email или адресу...");

    comboSortField = new QComboBox(this);
    comboSortField->addItems({"Сортировка: По ID", "По Фамилии", "По Имени", "По Дате рождения", "По Email"});

    comboSortOrder = new QComboBox(this);
    comboSortOrder->addItems({"По возрастанию", "По убыванию"});

    filterBar->addWidget(editSearch, 2);
    filterBar->addWidget(comboSortField, 1);
    filterBar->addWidget(comboSortOrder, 1);
    mainLayout->addLayout(filterBar);

    // 3. Таблица контактов
    tableContacts = new QTableWidget(0, 7, this);
    tableContacts->setHorizontalHeaderLabels({
        "ID", "Фамилия", "Имя", "Отчество", "Дата рожд.", "Email", "Телефоны"
    });
    tableContacts->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableContacts->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tableContacts->verticalHeader()->setVisible(false);
    tableContacts->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableContacts->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(tableContacts);

    // 4. Строка состояния внизу
    lblStatus = new QLabel("Готово", this);
    mainLayout->addWidget(lblStatus);

    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &MainWindow::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(editSearch, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    connect(comboSortField, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSortChanged);
    connect(comboSortOrder, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSortChanged);
    connect(comboStorageMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onStorageModeChanged);
}

void MainWindow::initStorage(const QString& mode)
{
    QString dir = QCoreApplication::applicationDirPath();
    QSettings settings(dir + "/config.ini", QSettings::IniFormat);

    if (mode == "postgres") {
        QString host = settings.value("Database/host", "localhost").toString();
        int port = settings.value("Database/port", 5432).toInt();
        QString dbName = settings.value("Database/name", "phonebook_db").toString();
        QString user = settings.value("Database/user", "postgres").toString();
        QString pass = settings.value("Database/password", "1234").toString();

        auto pg = std::unique_ptr<PostgresStorage>(new PostgresStorage(host, port, dbName, user, pass));
        if (pg->isConnected()) {
            m_storage = std::move(pg);
            lblStatus->setText("Активное хранилище: PostgreSQL (" + dbName + ")");
        } else {
            QMessageBox::warning(this, "Ошибка PostgreSQL",
                                 "Не удалось подключиться к PostgreSQL:\n" + pg->lastError() +
                                 "\n\nПереключаемся на локальный файл contacts.txt.");
            m_storage.reset(new FileStorage((dir + "/contacts.txt").toStdString()));
            comboStorageMode->blockSignals(true);
            comboStorageMode->setCurrentIndex(1);
            comboStorageMode->blockSignals(false);
            lblStatus->setText("Активное хранилище: Текстовый файл (contacts.txt)");
        }
    } else {
        m_storage.reset(new FileStorage((dir + "/contacts.txt").toStdString()));
        lblStatus->setText("Активное хранилище: Текстовый файл (contacts.txt)");
    }

    refreshTable(m_storage->getAllContacts());
}

void MainWindow::refreshTable(const std::vector<Contact>& contacts)
{
    tableContacts->setRowCount(0);
    for (const Contact& c : contacts) {
        int row = tableContacts->rowCount();
        tableContacts->insertRow(row);

        tableContacts->setItem(row, 0, new QTableWidgetItem(QString::number(c.getId())));
        tableContacts->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(c.getLastName())));
        tableContacts->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(c.getFirstName())));
        tableContacts->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(c.getPatronymic())));
        tableContacts->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(c.getBirthDate())));
        tableContacts->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(c.getEmail())));

        // Собираем все телефоны контакта в одну красивую строку
        QStringList phoneStrings;
        for (const PhoneNumber& pn : c.getPhones()) {
            phoneStrings << QString("%1: %2").arg(QString::fromStdString(pn.type),
                                                  QString::fromStdString(pn.number));
        }
        tableContacts->setItem(row, 6, new QTableWidgetItem(phoneStrings.join("; ")));
    }
}

void MainWindow::onAddClicked()
{
    ContactDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        Contact newContact = dialog.getContact();
        if (m_storage->addContact(newContact)) {
            refreshTable(m_storage->getAllContacts());
        }
    }
}

void MainWindow::onEditClicked()
{
    int row = tableContacts->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Внимание", "Выберите контакт в таблице для редактирования.");
        return;
    }

    int id = tableContacts->item(row, 0)->text().toInt();
    for (const Contact& c : m_storage->getAllContacts()) {
        if (c.getId() == id) {
            ContactDialog dialog(this);
            dialog.setContact(c);
            if (dialog.exec() == QDialog::Accepted) {
                if (m_storage->updateContact(dialog.getContact())) {
                    refreshTable(m_storage->getAllContacts());
                }
            }
            return;
        }
    }
}

void MainWindow::onDeleteClicked()
{
    int row = tableContacts->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Внимание", "Выберите контакт в таблице для удаления.");
        return;
    }

    int id = tableContacts->item(row, 0)->text().toInt();
    if (m_storage->deleteContact(id)) {
        refreshTable(m_storage->getAllContacts());
    }
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    refreshTable(m_storage->searchContacts(text.toStdString()));
}

void MainWindow::onSortChanged()
{
    SortField field = SortField::ID;
    switch (comboSortField->currentIndex()) {
        case 1: field = SortField::LastName; break;
        case 2: field = SortField::FirstName; break;
        case 3: field = SortField::BirthDate; break;
        case 4: field = SortField::Email; break;
    }
    bool asc = (comboSortOrder->currentIndex() == 0);
    refreshTable(m_storage->getSortedContacts(field, asc));
}

void MainWindow::onStorageModeChanged(int index)
{
    QString mode = (index == 0) ? "postgres" : "file";
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    settings.setValue("General/storage", mode);
    settings.sync();

    initStorage(mode);
}
