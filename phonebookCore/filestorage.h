#ifndef FILESTORAGE_H
#define FILESTORAGE_H

#include "IContactStorage.h"
#include <string>
#include <vector>

class FileStorage : public IContactStorage {
public:
    explicit FileStorage(const std::string& filename = "contacts.txt");

    bool addContact(Contact& contact) override;
    bool updateContact(const Contact& contact) override;
    bool deleteContact(int id) override;
    std::vector<Contact> getAllContacts() const override;

    std::vector<Contact> searchContacts(const std::string& query) const override;
    std::vector<Contact> getSortedContacts(SortField field, bool ascending = true) const override;

private:
    std::string m_filename;
    mutable std::vector<Contact> m_contacts;
    mutable int m_nextId = 1;

    void loadFromFile() const;
    bool saveToFile() const;
    static std::vector<std::string> split(const std::string& s, char delimiter);
    static std::string toLowerAscii(const std::string& s);
};

#endif // FILESTORAGE_H
