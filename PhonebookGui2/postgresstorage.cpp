#include "postgresstorage.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

PostgresStorage::PostgresStorage(const QString& host,
                                 int port,
                                 const QString& dbName,
                                 const QString& user,
                                 const QString& password)
{
    // Используем драйвер PostgreSQL (QPSQL)
    if (QSqlDatabase::contains("pg_connection")) {
        m_db = QSqlDatabase::database("pg_connection");
    } else {
        m_db = QSqlDatabase::addDatabase("QPSQL", "pg_connection");
    }

    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(dbName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qDebug() << "Ошибка подключения к PostgreSQL:" << m_lastError;
        m_connected = false;
        return;
    }

    m_connected = initTables();
}

PostgresStorage::~PostgresStorage()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool PostgresStorage::initTables()
{
    QSqlQuery query(m_db);

    // 1. Таблица контактов
    QString createContacts = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id SERIAL PRIMARY KEY,
            first_name VARCHAR(100) NOT NULL,
            last_name VARCHAR(100) NOT NULL,
            patronymic VARCHAR(100),
            address TEXT,
            birth_date VARCHAR(20),
            email VARCHAR(150) NOT NULL
        )
    )";

    if (!query.exec(createContacts)) {
        m_lastError = query.lastError().text();
        return false;
    }

    // 2. Таблица телефонов (связь один-ко-многим с каскадным удалением)
    QString createPhones = R"(
        CREATE TABLE IF NOT EXISTS phones (
            id SERIAL PRIMARY KEY,
            contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,
            phone_type VARCHAR(50) NOT NULL,
            phone_number VARCHAR(50) NOT NULL
        )
    )";

    if (!query.exec(createPhones)) {
        m_lastError = query.lastError().text();
        return false;
    }

    return true;
}

std::vector<PhoneNumber> PostgresStorage::loadPhonesForContact(int contactId) const
{
    std::vector<PhoneNumber> phones;
    QSqlQuery query(m_db);
    query.prepare("SELECT phone_type, phone_number FROM phones WHERE contact_id = :cid ORDER BY id");
    query.bindValue(":cid", contactId);

    if (query.exec()) {
        while (query.next()) {
            PhoneNumber pn;
            pn.type = query.value(0).toString().toStdString();
            pn.number = query.value(1).toString().toStdString();
            phones.push_back(pn);
        }
    }
    return phones;
}

bool PostgresStorage::savePhonesForContact(int contactId, const std::vector<PhoneNumber>& phones)
{
    // Сначала удаляем старые номера этого контакта (удобно при редактировании)
    QSqlQuery delQuery(m_db);
    delQuery.prepare("DELETE FROM phones WHERE contact_id = :cid");
    delQuery.bindValue(":cid", contactId);
    if (!delQuery.exec()) {
        m_lastError = delQuery.lastError().text();
        return false;
    }

    // Вставляем актуальный список номеров
    for (const PhoneNumber& pn : phones) {
        QSqlQuery insQuery(m_db);
        insQuery.prepare("INSERT INTO phones (contact_id, phone_type, phone_number) VALUES (:cid, :type, :num)");
        insQuery.bindValue(":cid", contactId);
        insQuery.bindValue(":type", QString::fromStdString(pn.type));
        insQuery.bindValue(":num", QString::fromStdString(pn.number));
        if (!insQuery.exec()) {
            m_lastError = insQuery.lastError().text();
            return false;
        }
    }
    return true;
}

bool PostgresStorage::addContact(Contact& contact)
{
    if (!m_connected) return false;

    // В PostgreSQL удобно использовать RETURNING id, чтобы сразу получить сгенерированный SERIAL ID
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO contacts (first_name, last_name, patronymic, address, birth_date, email)
        VALUES (:fn, :ln, :pat, :addr, :bd, :email)
        RETURNING id
    )");
    query.bindValue(":fn", QString::fromStdString(contact.getFirstName()));
    query.bindValue(":ln", QString::fromStdString(contact.getLastName()));
    query.bindValue(":pat", QString::fromStdString(contact.getPatronymic()));
    query.bindValue(":addr", QString::fromStdString(contact.getAddress()));
    query.bindValue(":bd", QString::fromStdString(contact.getBirthDate()));
    query.bindValue(":email", QString::fromStdString(contact.getEmail()));

    if (!query.exec() || !query.next()) {
        m_lastError = query.lastError().text();
        return false;
    }

    int newId = query.value(0).toInt();
    contact.setId(newId);

    return savePhonesForContact(newId, contact.getPhones());
}

bool PostgresStorage::updateContact(const Contact& contact)
{
    if (!m_connected) return false;

    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE contacts
        SET first_name = :fn, last_name = :ln, patronymic = :pat,
            address = :addr, birth_date = :bd, email = :email
        WHERE id = :id
    )");
    query.bindValue(":fn", QString::fromStdString(contact.getFirstName()));
    query.bindValue(":ln", QString::fromStdString(contact.getLastName()));
    query.bindValue(":pat", QString::fromStdString(contact.getPatronymic()));
    query.bindValue(":addr", QString::fromStdString(contact.getAddress()));
    query.bindValue(":bd", QString::fromStdString(contact.getBirthDate()));
    query.bindValue(":email", QString::fromStdString(contact.getEmail()));
    query.bindValue(":id", contact.getId());

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    return savePhonesForContact(contact.getId(), contact.getPhones());
}

bool PostgresStorage::deleteContact(int id)
{
    if (!m_connected) return false;

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

std::vector<Contact> PostgresStorage::getAllContacts() const
{
    std::vector<Contact> list;
    if (!m_connected) return list;

    QSqlQuery query(m_db);
    if (query.exec("SELECT id, first_name, last_name, patronymic, address, birth_date, email FROM contacts ORDER BY id")) {
        while (query.next()) {
            int id = query.value(0).toInt();
            auto phones = loadPhonesForContact(id);
            list.emplace_back(
                id,
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString(),
                query.value(4).toString().toStdString(),
                query.value(5).toString().toStdString(),
                query.value(6).toString().toStdString(),
                phones
            );
        }
    }
    return list;
}

std::vector<Contact> PostgresStorage::searchContacts(const std::string& queryStr) const
{
    if (queryStr.empty()) return getAllContacts();

    std::vector<Contact> list;
    if (!m_connected) return list;

    // Поиск по всем полям контакта + по таблице телефонов через LEFT JOIN (ILIKE — регистронезависимый поиск в PostgreSQL)
    QSqlQuery query(m_db);
    query.prepare(R"(
        SELECT DISTINCT c.id, c.first_name, c.last_name, c.patronymic, c.address, c.birth_date, c.email
        FROM contacts c
        LEFT JOIN phones p ON c.id = p.contact_id
        WHERE c.first_name ILIKE :q
           OR c.last_name ILIKE :q
           OR c.patronymic ILIKE :q
           OR c.address ILIKE :q
           OR c.email ILIKE :q
           OR p.phone_number ILIKE :q
        ORDER BY c.id
    )");
    query.bindValue(":q", "%" + QString::fromStdString(queryStr) + "%");

    if (query.exec()) {
        while (query.next()) {
            int id = query.value(0).toInt();
            auto phones = loadPhonesForContact(id);
            list.emplace_back(
                id,
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString(),
                query.value(4).toString().toStdString(),
                query.value(5).toString().toStdString(),
                query.value(6).toString().toStdString(),
                phones
            );
        }
    }
    return list;
}

std::vector<Contact> PostgresStorage::getSortedContacts(SortField field, bool ascending) const
{
    std::vector<Contact> list;
    if (!m_connected) return list;

    QString column = "id";
    switch (field) {
        case SortField::ID:        column = "id"; break;
        case SortField::FirstName: column = "first_name"; break;
        case SortField::LastName:  column = "last_name"; break;
        case SortField::BirthDate: column = "birth_date"; break;
        case SortField::Email:     column = "email"; break;
    }

    QString dir = ascending ? "ASC" : "DESC";
    QString sql = QString("SELECT id, first_name, last_name, patronymic, address, birth_date, email FROM contacts ORDER BY %1 %2")
                      .arg(column, dir);

    QSqlQuery query(m_db);
    if (query.exec(sql)) {
        while (query.next()) {
            int id = query.value(0).toInt();
            auto phones = loadPhonesForContact(id);
            list.emplace_back(
                id,
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString(),
                query.value(4).toString().toStdString(),
                query.value(5).toString().toStdString(),
                query.value(6).toString().toStdString(),
                phones
            );
        }
    }
    return list;
}
