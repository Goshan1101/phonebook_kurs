#ifndef POSTGRESSTORAGE_H
#define POSTGRESSTORAGE_H

#include "IContactStorage.h"
#include <QSqlDatabase>
#include <QString>
#include <vector>

class PostgresStorage : public IContactStorage {
public:
    PostgresStorage(const QString& host,
                    int port,
                    const QString& dbName,
                    const QString& user,
                    const QString& password);
    ~PostgresStorage() override;

    bool isConnected() const { return m_connected; }
    QString lastError() const { return m_lastError; }

    bool addContact(Contact& contact) override;
    bool updateContact(const Contact& contact) override;
    bool deleteContact(int id) override;
    std::vector<Contact> getAllContacts() const override;

    std::vector<Contact> searchContacts(const std::string& query) const override;
    std::vector<Contact> getSortedContacts(SortField field, bool ascending = true) const override;

private:
    QSqlDatabase m_db;
    bool m_connected = false;
    QString m_lastError;

    bool initTables();
    std::vector<PhoneNumber> loadPhonesForContact(int contactId) const;
    bool savePhonesForContact(int contactId, const std::vector<PhoneNumber>& phones);
};

#endif // POSTGRESSTORAGE_H
