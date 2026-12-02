#include "filestorage.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

FileStorage::FileStorage(const std::string& filename)
    : m_filename(filename)
{
    loadFromFile();
}

std::vector<std::string> FileStorage::split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string FileStorage::toLowerAscii(const std::string& s) {
    std::string res = s;
    for (char& c : res) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return res;
}

void FileStorage::loadFromFile() const {
    m_contacts.clear();
    m_nextId = 1;

    std::ifstream file(m_filename);
    if (!file.is_open()) {
        return; // Файл еще не создан — это нормально при первом запуске
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        // Формат строки: id|firstName|lastName|patronymic|address|birthDate|email|type1:num1;type2:num2
        std::vector<std::string> parts = split(line, '|');
        if (parts.size() < 7) continue;

        int id = std::stoi(parts[0]);
        if (id >= m_nextId) {
            m_nextId = id + 1;
        }

        std::vector<PhoneNumber> phones;
        if (parts.size() >= 8 && !parts[7].empty()) {
            std::vector<std::string> phoneTokens = split(parts[7], ';');
            for (const std::string& pt : phoneTokens) {
                size_t colonPos = pt.find(':');
                if (colonPos != std::string::npos) {
                    PhoneNumber pn;
                    pn.type = pt.substr(0, colonPos);
                    pn.number = pt.substr(colonPos + 1);
                    phones.push_back(pn);
                }
            }
        }

        m_contacts.emplace_back(id, parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], phones);
    }
}

bool FileStorage::saveToFile() const {
    std::ofstream file(m_filename, std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    for (const Contact& c : m_contacts) {
        file << c.getId() << "|"
             << c.getFirstName() << "|"
             << c.getLastName() << "|"
             << c.getPatronymic() << "|"
             << c.getAddress() << "|"
             << c.getBirthDate() << "|"
             << c.getEmail() << "|";

        const auto& phones = c.getPhones();
        for (size_t i = 0; i < phones.size(); ++i) {
            file << phones[i].type << ":" << phones[i].number;
            if (i + 1 < phones.size()) file << ";";
        }
        file << "\n";
    }
    return true;
}

bool FileStorage::addContact(Contact& contact) {
    contact.setId(m_nextId++);
    m_contacts.push_back(contact);
    return saveToFile();
}

bool FileStorage::updateContact(const Contact& contact) {
    for (Contact& c : m_contacts) {
        if (c.getId() == contact.getId()) {
            c = contact;
            return saveToFile();
        }
    }
    return false;
}

bool FileStorage::deleteContact(int id) {
    auto it = std::remove_if(m_contacts.begin(), m_contacts.end(),
                             [id](const Contact& c) { return c.getId() == id; });
    if (it != m_contacts.end()) {
        m_contacts.erase(it, m_contacts.end());
        return saveToFile();
    }
    return false;
}

std::vector<Contact> FileStorage::getAllContacts() const {
    return m_contacts;
}

std::vector<Contact> FileStorage::searchContacts(const std::string& query) const {
    if (query.empty()) return m_contacts;

    std::string q = toLowerAscii(query);
    std::vector<Contact> results;

    for (const Contact& c : m_contacts) {
        bool match = false;
        if (toLowerAscii(c.getFirstName()).find(q) != std::string::npos ||
            toLowerAscii(c.getLastName()).find(q) != std::string::npos ||
            toLowerAscii(c.getPatronymic()).find(q) != std::string::npos ||
            toLowerAscii(c.getEmail()).find(q) != std::string::npos ||
            toLowerAscii(c.getAddress()).find(q) != std::string::npos) {
            match = true;
        }

        if (!match) {
            for (const auto& p : c.getPhones()) {
                if (p.number.find(query) != std::string::npos) {
                    match = true;
                    break;
                }
            }
        }

        if (match) {
            results.push_back(c);
        }
    }
    return results;
}

std::vector<Contact> FileStorage::getSortedContacts(SortField field, bool ascending) const {
    std::vector<Contact> sorted = m_contacts;
    std::sort(sorted.begin(), sorted.end(), [field, ascending](const Contact& a, const Contact& b) {
        bool less = false;
        switch (field) {
            case SortField::ID:        less = a.getId() < b.getId(); break;
            case SortField::FirstName: less = a.getFirstName() < b.getFirstName(); break;
            case SortField::LastName:  less = a.getLastName() < b.getLastName(); break;
            case SortField::BirthDate: less = a.getBirthDate() < b.getBirthDate(); break;
            case SortField::Email:     less = a.getEmail() < b.getEmail(); break;
        }
        return ascending ? less : !less;
    });
    return sorted;
}
