#pragma once

#include "Models.h"

#include <optional>
#include <vector>

class IAccountRepository {
public:
    virtual ~IAccountRepository() = default;
    virtual int add(const Account& account) = 0;
    virtual std::optional<Account> find(int id) = 0;
    virtual std::vector<Account> findAll() = 0;
    virtual bool update(const Account& account) = 0;
    virtual bool remove(int id) = 0;
};
