#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>

class Validator {
public:
    // Удаление пробелов в начале и конце строки
    static std::string trim(const std::string& str);

    // Очистка пробелов в Email (включая пробелы до и после '@')
    static std::string cleanEmail(const std::string& email);

    // Проверки полей
    static bool isValidName(const std::string& rawName, bool allowEmpty = false);
    static bool isValidPhone(const std::string& rawPhone);
    static bool isValidEmail(const std::string& rawEmail);
    static bool isValidBirthDate(const std::string& rawDate, bool allowEmpty = true);

private:
    static bool isLeapYear(int year);
    static std::wstring utf8ToWstring(const std::string& str);
};

#endif // VALIDATOR_H
