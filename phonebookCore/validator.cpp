#include "validator.h"
#include <regex>
#include <ctime>
#include <cstdio>

std::string Validator::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string Validator::cleanEmail(const std::string& email) {
    std::string trimmed = trim(email);
    // Удаляем любые пробелы непосредственно перед и после '@'
    return std::regex_replace(trimmed, std::regex("\\s*@\\s*"), "@");
}

std::wstring Validator::utf8ToWstring(const std::string& str) {
    std::wstring res;
    size_t i = 0;
    while (i < str.size()) {
        unsigned char c = static_cast<unsigned char>(str[i]);
        if (c < 0x80) {
            res.push_back(static_cast<wchar_t>(c));
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < str.size()) {
            wchar_t wc = ((c & 0x1F) << 6) | (static_cast<unsigned char>(str[i + 1]) & 0x3F);
            res.push_back(wc);
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < str.size()) {
            wchar_t wc = ((c & 0x0F) << 12) |
                         ((static_cast<unsigned char>(str[i + 1]) & 0x3F) << 6) |
                         (static_cast<unsigned char>(str[i + 2]) & 0x3F);
            res.push_back(wc);
            i += 3;
        } else {
            i += 1;
        }
    }
    return res;
}

bool Validator::isValidName(const std::string& rawName, bool allowEmpty) {
    std::string name = trim(rawName);
    if (name.empty()) {
        return allowEmpty;
    }

    std::wstring wname = utf8ToWstring(name);
    // Начинается ТОЛЬКО с буквы (латиница или кириллица \u0410-\u044F, Ё \u0401, ё \u0451).
    // Далее могут идти буквы, цифры, дефис или пробел.
    // Заканчиваться должно на букву или цифру (не на дефис и не на пробел).
    std::wregex pattern(
        L"^[a-zA-Z\u0410-\u044F\u0401\u0451]([a-zA-Z0-9\u0410-\u044F\u0401\u0451 -]*[a-zA-Z0-9\u0410-\u044F\u0401\u0451])?$"
    );
    return std::regex_match(wname, pattern);
}

bool Validator::isValidPhone(const std::string& rawPhone) {
    std::string phone = trim(rawPhone);
    // Покрывает все 6 форматов из задания:
    // +78121234567, 88121234567, +7(812)1234567, 8(812)1234567, +7(812)123-45-67, 8(812)123-45-67
    std::regex pattern(R"(^(\+7|8)(\(\d{3}\)|\d{3})(\d{7}|\d{3}-\d{2}-\d{2})$)");
    return std::regex_match(phone, pattern);
}

bool Validator::isValidEmail(const std::string& rawEmail) {
    std::string email = cleanEmail(rawEmail);
    // Имя пользователя: латинские буквы и цифры.
    // Разделитель: @
    // Домен: латинские буквы и цифры (поддерживаем как domain, так и domain.ru)
    std::regex pattern(R"(^[a-zA-Z0-9]+@[a-zA-Z0-9]+(\.[a-zA-Z0-9]+)*$)");
    return std::regex_match(email, pattern);
}

bool Validator::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

bool Validator::isValidBirthDate(const std::string& rawDate, bool allowEmpty) {
    std::string date = trim(rawDate);
    if (date.empty()) {
        return allowEmpty;
    }

    // Проверяем формат ДД.ММ.ГГГГ
    std::regex pattern(R"(^\d{2}\.\d{2}\.\d{4}$)");
    if (!std::regex_match(date, pattern)) {
        return false;
    }

    int day = 0, month = 0, year = 0;
    if (std::sscanf(date.c_str(), "%d.%d.%d", &day, &month, &year) != 3) {
        return false;
    }

    if (year < 1900 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    int daysInMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (isLeapYear(year)) {
        daysInMonth[2] = 29;
    }

    if (day > daysInMonth[month]) {
        return false;
    }

    // Сравниваем с текущей системной датой (дата рождения должна быть меньше текущей)
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    int curYear = now->tm_year + 1900;
    int curMonth = now->tm_mon + 1;
    int curDay = now->tm_mday;

    if (year > curYear) return false;
    if (year == curYear && month > curMonth) return false;
    if (year == curYear && month == curMonth && day >= curDay) return false;

    return true;
}
