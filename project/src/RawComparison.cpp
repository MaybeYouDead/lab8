#include "RawComparison.h"

#include <sqlite3.h>

#include <memory>
#include <stdexcept>

namespace {
using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

void check(sqlite3* db, int code, int expected = SQLITE_OK)
{
    if (code != expected) throw std::runtime_error(db ? sqlite3_errmsg(db) : sqlite3_errstr(code));
}

Statement prepare(sqlite3* db, const char* sql)
{
    sqlite3_stmt* stmt = nullptr;
    check(db, sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr));
    return Statement(stmt, sqlite3_finalize);
}

std::string readText(sqlite3_stmt* stmt, int column)
{
    const auto* text = sqlite3_column_text(stmt, column);
    return text ? reinterpret_cast<const char*>(text) : "";
}
}

std::optional<Account> runRawComparison(const Account& account)
{
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(":memory:", &raw);
    Connection db(raw, sqlite3_close);
    check(db.get(), opened);
    check(db.get(), sqlite3_exec(db.get(),
        "CREATE TABLE accounts (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, "
        "email TEXT NOT NULL, plan TEXT NOT NULL)", nullptr, nullptr, nullptr));

    const auto insert = prepare(db.get(), "INSERT INTO accounts(name, email, plan) VALUES (?1, ?2, ?3)");
    check(db.get(), sqlite3_bind_text(insert.get(), 1, account.name.c_str(), -1, SQLITE_TRANSIENT));
    check(db.get(), sqlite3_bind_text(insert.get(), 2, account.email.c_str(), -1, SQLITE_TRANSIENT));
    check(db.get(), sqlite3_bind_text(insert.get(), 3, account.plan.c_str(), -1, SQLITE_TRANSIENT));
    check(db.get(), sqlite3_step(insert.get()), SQLITE_DONE);
    const int id = static_cast<int>(sqlite3_last_insert_rowid(db.get()));

    const auto select = prepare(db.get(), "SELECT id, name, email, plan FROM accounts WHERE id = ?1");
    check(db.get(), sqlite3_bind_int(select.get(), 1, id));
    const int step = sqlite3_step(select.get());
    if (step == SQLITE_DONE) return std::nullopt;
    check(db.get(), step, SQLITE_ROW);
    return Account{sqlite3_column_int(select.get(), 0), readText(select.get(), 1),
                   readText(select.get(), 2), readText(select.get(), 3)};
}
