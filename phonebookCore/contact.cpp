#include "contact.h"

Contact::Contact(int id,
                 const std::string& firstName,
                 const std::string& lastName,
                 const std::string& patronymic,
                 const std::string& address,
                 const std::string& birthDate,
                 const std::string& email,
                 const std::vector<PhoneNumber>& phones)
    : m_id(id),
      m_firstName(firstName),
      m_lastName(lastName),
      m_patronymic(patronymic),
      m_address(address),
      m_birthDate(birthDate),
      m_email(email),
      m_phones(phones)
{
}
