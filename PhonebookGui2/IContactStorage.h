#ifndef ICONTACTSTORAGE_H
#define ICONTACTSTORAGE_H

#include "contact.h"
#include <vector>
#include <string>

// Поля, по которым можно сортировать контакты
enum class SortField {
    ID,
    FirstName,
    LastName,
    BirthDate,
    Email
};

// Абстрактный интерфейс хранилища (паттерн Repository)
// В Задаче 1 его реализует FileStorage, а в Задаче 2 добавится PostgresStorage
class IContactStorage {
public:
    virtual ~IContactStorage() = default;

    virtual bool addContact(Contact& contact) = 0;
    virtual bool updateContact(const Contact& contact) = 0;
    virtual bool deleteContact(int id) = 0;
    virtual std::vector<Contact> getAllContacts() const = 0;

    // Поиск по нескольким полям (ФИО, email, адрес, телефон)
    virtual std::vector<Contact> searchContacts(const std::string& query) const = 0;

    // Сортировка по выбранному полю
    virtual std::vector<Contact> getSortedContacts(SortField field, bool ascending = true) const = 0;
};

#endif // ICONTACTSTORAGE_H
