#ifndef CONTACT_H
#define CONTACT_H

#include <string>
#include <vector>

// Структура для хранения одного номера телефона и его типа
struct PhoneNumber {
    std::string type;   // Рабочий, Домашний или Служебный
    std::string number; // Сам номер телефона
};

class Contact {
public:
    Contact() = default;
    Contact(int id,
            const std::string& firstName,
            const std::string& lastName,
            const std::string& patronymic,
            const std::string& address,
            const std::string& birthDate,
            const std::string& email,
            const std::vector<PhoneNumber>& phones);

    // Геттеры (получение данных)
    int getId() const { return m_id; }
    std::string getFirstName() const { return m_firstName; }
    std::string getLastName() const { return m_lastName; }
    std::string getPatronymic() const { return m_patronymic; }
    std::string getAddress() const { return m_address; }
    std::string getBirthDate() const { return m_birthDate; }
    std::string getEmail() const { return m_email; }
    const std::vector<PhoneNumber>& getPhones() const { return m_phones; }

    // Сеттеры (изменение данных для редактирования)
    void setId(int id) { m_id = id; }
    void setFirstName(const std::string& val) { m_firstName = val; }
    void setLastName(const std::string& val) { m_lastName = val; }
    void setPatronymic(const std::string& val) { m_patronymic = val; }
    void setAddress(const std::string& val) { m_address = val; }
    void setBirthDate(const std::string& val) { m_birthDate = val; }
    void setEmail(const std::string& val) { m_email = val; }
    void setPhones(const std::vector<PhoneNumber>& val) { m_phones = val; }
    void addPhone(const PhoneNumber& phone) { m_phones.push_back(phone); }

private:
    int m_id = 0;
    std::string m_firstName;
    std::string m_lastName;
    std::string m_patronymic;
    std::string m_address;
    std::string m_birthDate;
    std::string m_email;
    std::vector<PhoneNumber> m_phones;
};

#endif //CONTACT_H

