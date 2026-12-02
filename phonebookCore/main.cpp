#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include "contact.h"
#include "validator.h"
#include "filestorage.h"

#ifdef _WIN32
#include <windows.h>
#endif

// Безопасный ввод строки с проверкой через валидатор
std::string inputValidated(const std::string& prompt,
                           bool (*validatorFunc)(const std::string&, bool),
                           bool allowEmpty,
                           const std::string& errorMsg) {
    std::string input;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, input);
        if (validatorFunc(input, allowEmpty)) {
            return Validator::trim(input);
        }
        std::cout << "  [Ошибка]: " << errorMsg << "\n";
    }
}

void printContacts(const std::vector<Contact>& contacts) {
    if (contacts.empty()) {
        std::cout << "\n--- Список контактов пуст ---\n";
        return;
    }
    std::cout << "\n================ ТЕЛЕФОННЫЙ СПРАВОЧНИК ================\n";
    for (const Contact& c : contacts) {
        std::cout << "ID: " << c.getId()
                  << " | ФИО: " << c.getLastName() << " " << c.getFirstName()
                  << (c.getPatronymic().empty() ? "" : " " + c.getPatronymic()) << "\n";
        std::cout << "   Email: " << c.getEmail()
                  << " | Дата рожд.: " << (c.getBirthDate().empty() ? "-" : c.getBirthDate())
                  << " | Адрес: " << (c.getAddress().empty() ? "-" : c.getAddress()) << "\n";
        std::cout << "   Телефоны: ";
        const auto& phones = c.getPhones();
        for (size_t i = 0; i < phones.size(); ++i) {
            std::cout << "[" << phones[i].type << ": " << phones[i].number << "]";
            if (i + 1 < phones.size()) std::cout << ", ";
        }
        std::cout << "\n-------------------------------------------------------\n";
    }
}

std::vector<PhoneNumber> inputPhones() {
    std::vector<PhoneNumber> phones;
    while (true) {
        std::cout << "Выберите тип номера (1 - Рабочий, 2 - Домашний, 3 - Служебный): ";
        std::string typeChoice;
        std::getline(std::cin, typeChoice);
        std::string type = "Рабочий";
        if (typeChoice == "2") type = "Домашний";
        else if (typeChoice == "3") type = "Служебный";

        std::string num;
        while (true) {
            std::cout << "Введите номер телефона: ";
            std::getline(std::cin, num);
            if (Validator::isValidPhone(num)) {
                num = Validator::trim(num);
                break;
            }
            std::cout << "  [Ошибка]: Неверный формат телефона! Примеры: +78121234567, 8(812)123-45-67\n";
        }

        phones.push_back({type, num});

        std::cout << "Добавить еще один номер? (y/n): ";
        std::string more;
        std::getline(std::cin, more);
        if (more != "y" && more != "Y" && more != "д" && more != "Д") {
            break;
        }
    }
    return phones;
}

void handleAdd(IContactStorage& storage) {
    std::cout << "\n--- Добавление нового контакта ---\n";
    std::string lastName = inputValidated("Фамилия (обяз.): ", Validator::isValidName, false,
                                          "Только буквы, цифры, дефис/пробел. Начинается с буквы, не оканчивается на дефис.");
    std::string firstName = inputValidated("Имя (обяз.): ", Validator::isValidName, false,
                                           "Только буквы, цифры, дефис/пробел. Начинается с буквы, не оканчивается на дефис.");
    std::string patronymic = inputValidated("Отчество (Enter чтобы пропустить): ", Validator::isValidName, true,
                                            "Некорректное отчество.");

    std::cout << "Адрес (Enter чтобы пропустить): ";
    std::string address;
    std::getline(std::cin, address);
    address = Validator::trim(address);

    std::string birthDate = inputValidated("Дата рождения ДД.ММ.ГГГГ (Enter чтобы пропустить): ",
                                           Validator::isValidBirthDate, true,
                                           "Некорректная дата или дата больше текущей!");

    std::string email;
    while (true) {
        std::cout << "Email (обяз.): ";
        std::getline(std::cin, email);
        if (Validator::isValidEmail(email)) {
            email = Validator::cleanEmail(email);
            break;
        }
        std::cout << "  [Ошибка]: Email должен содержать латинские буквы/цифры и символ @.\n";
    }

    std::vector<PhoneNumber> phones = inputPhones();

    Contact newContact(0, firstName, lastName, patronymic, address, birthDate, email, phones);
    if (storage.addContact(newContact)) {
        std::cout << "Контакт успешно добавлен (ID = " << newContact.getId() << ")!\n";
    }
}

void handleEdit(IContactStorage& storage) {
    std::cout << "\nВведите ID контакта для редактирования: ";
    std::string idStr;
    std::getline(std::cin, idStr);
    int id = 0;
    try { id = std::stoi(idStr); } catch (...) { std::cout << "Неверный ID.\n"; return; }

    auto all = storage.getAllContacts();
    for (Contact& c : all) {
        if (c.getId() == id) {
            std::cout << "Редактируем: " << c.getLastName() << " " << c.getFirstName() << "\n";
            std::cout << "(Оставьте поле пустым и нажмите Enter, чтобы оставить старое значение)\n";

            std::string val;
            std::cout << "Новая Фамилия [" << c.getLastName() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) {
                if (Validator::isValidName(val, false)) c.setLastName(Validator::trim(val));
                else std::cout << "  [Ошибка валидации, оставлено старое значение]\n";
            }

            std::cout << "Новое Имя [" << c.getFirstName() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) {
                if (Validator::isValidName(val, false)) c.setFirstName(Validator::trim(val));
                else std::cout << "  [Ошибка валидации, оставлено старое значение]\n";
            }

            std::cout << "Новое Отчество [" << c.getPatronymic() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) {
                if (Validator::isValidName(val, true)) c.setPatronymic(Validator::trim(val));
                else std::cout << "  [Ошибка валидации, оставлено старое значение]\n";
            }

            std::cout << "Новый Адрес [" << c.getAddress() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) c.setAddress(Validator::trim(val));

            std::cout << "Новая Дата рождения [" << c.getBirthDate() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) {
                if (Validator::isValidBirthDate(val, true)) c.setBirthDate(Validator::trim(val));
                else std::cout << "  [Ошибка валидации, оставлено старое значение]\n";
            }

            std::cout << "Новый Email [" << c.getEmail() << "]: ";
            std::getline(std::cin, val);
            if (!Validator::trim(val).empty()) {
                if (Validator::isValidEmail(val)) c.setEmail(Validator::cleanEmail(val));
                else std::cout << "  [Ошибка валидации, оставлено старое значение]\n";
            }

            std::cout << "Перезаписать телефоны? (y/n): ";
            std::getline(std::cin, val);
            if (val == "y" || val == "Y" || val == "д" || val == "Д") {
                c.setPhones(inputPhones());
            }

            if (storage.updateContact(c)) {
                std::cout << "Контакт обновлен!\n";
            }
            return;
        }
    }
    std::cout << "Контакт с ID " << id << " не найден.\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    // Используем полиморфизм: работаем через интерфейс IContactStorage
    std::unique_ptr<IContactStorage> storage = std::make_unique<FileStorage>("contacts.txt");

    while (true) {
        std::cout << "\n=== МЕНЮ (Задача 1: Консоль + Файл) ===\n"
                  << "1. Показать все контакты\n"
                  << "2. Добавить контакт\n"
                  << "3. Редактировать контакт\n"
                  << "4. Удалить контакт\n"
                  << "5. Поиск контактов\n"
                  << "6. Сортировка контактов\n"
                  << "0. Выход\n"
                  << "Выберите действие: ";

        std::string choice;
        std::getline(std::cin, choice);

        if (choice == "1") {
            printContacts(storage->getAllContacts());
        } else if (choice == "2") {
            handleAdd(*storage);
        } else if (choice == "3") {
            handleEdit(*storage);
        } else if (choice == "4") {
            std::cout << "Введите ID для удаления: ";
            std::string idStr;
            std::getline(std::cin, idStr);
            try {
                int id = std::stoi(idStr);
                if (storage->deleteContact(id)) std::cout << "Контакт удален.\n";
                else std::cout << "Контакт не найден.\n";
            } catch (...) { std::cout << "Некорректный ID.\n"; }
        } else if (choice == "5") {
            std::cout << "Введите строку для поиска (ФИО, email, адрес или телефон): ";
            std::string q;
            std::getline(std::cin, q);
            printContacts(storage->searchContacts(q));
        } else if (choice == "6") {
            std::cout << "Сортировать по: 1-Фамилии, 2-Имени, 3-Дате рождения, 4-Email: ";
            std::string f;
            std::getline(std::cin, f);
            SortField field = SortField::LastName;
            if (f == "2") field = SortField::FirstName;
            else if (f == "3") field = SortField::BirthDate;
            else if (f == "4") field = SortField::Email;
            printContacts(storage->getSortedContacts(field, true));
        } else if (choice == "0") {
            break;
        }
    }
return 0;
}
