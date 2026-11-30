#include "SQLiteAccountRepository.h"

int SQLiteAccountRepository::add(const Account& account)
{
    return static_cast<int>(storage_.insert(account));
}

std::optional<Account> SQLiteAccountRepository::find(int id)
{
    return storage_.get_optional<Account>(id);
}

std::vector<Account> SQLiteAccountRepository::findAll()
{
    return storage_.get_all<Account>(sqlite_orm::order_by(&Account::id));
}

bool SQLiteAccountRepository::update(const Account& account)
{
    if (!find(account.id)) return false;
    storage_.update(account);
    return true;
}

bool SQLiteAccountRepository::remove(int id)
{
    if (!find(id)) return false;
    storage_.remove<Account>(id);
    return true;
}
