#pragma once

#include "Database.h"
#include "IAccountRepository.h"

class SQLiteAccountRepository final : public IAccountRepository {
public:
    explicit SQLiteAccountRepository(Storage& storage) : storage_(storage) {}

    int add(const Account& account) override;
    std::optional<Account> find(int id) override;
    std::vector<Account> findAll() override;
    bool update(const Account& account) override;
    bool remove(int id) override;

private:
    Storage& storage_;
};
