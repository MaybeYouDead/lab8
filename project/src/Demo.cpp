#include "Demo.h"
#include "DownloadData.h"
#include "RawComparison.h"
#include "SQLiteAccountRepository.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>

namespace {
using Counts = std::pair<int, int>;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

Counts counts(Storage& storage)
{
    return {storage.count<Account>(), storage.count<DownloadRequest>()};
}

void printCounts(const char* label, Counts value)
{
    std::cout << label << ": " << value.first << " облікових записів, "
              << value.second << " запитів\n";
}

void printAccount(const char* label, const Account& account)
{
    std::cout << label << ": id=" << account.id << ", " << account.name
              << ", " << account.email << ", " << account.plan << '\n';
}

void compareAccess()
{
    std::cout << "\n1. SQLite C API та ORM\n";
    const Account account{0, "Probe", "probe@example.test", "plus"};
    const auto raw = runRawComparison(account);

    auto storage = createStorage("");
    storage.sync_schema();
    const auto id = storage.insert(account);
    const auto orm = storage.get_optional<Account>(id);

    require(raw && orm && *raw == *orm, "SQLite C API та ORM дали різні результати");
    printAccount("SQLite C API", *raw);
    printAccount("sqlite_orm", *orm);
    std::cout << "Дані збігаються.\n";
}

void demonstrateCrud(IAccountRepository& repository)
{
    std::cout << "\n3. CRUD через Repository\n";
    Account record{0, "Preview", "preview@example.test", "free"};
    record.id = repository.add(record);
    const auto found = repository.find(record.id);
    require(found && *found == record, "Додавання або пошук не вдалися");
    printAccount("Додано та знайдено", *found);
    std::cout << "Усі облікові записи після додавання: " << repository.findAll().size() << '\n';

    record.plan = "plus";
    require(repository.update(record) && repository.find(record.id) == record, "Оновлення не вдалося");
    printAccount("Оновлено", record);
    require(repository.remove(record.id) && !repository.find(record.id), "Видалення не вдалося");
    std::cout << "Після видалення: запис відсутній, у списку " << repository.findAll().size() << '\n';

    require(!repository.update(record) && !repository.remove(record.id), "Обробка відсутнього запису не вдалася");
    std::cout << "Повторне оновлення та видалення: false.\n";
}

void demonstrateQueries(Storage& storage)
{
    using namespace sqlite_orm;
    std::cout << "\n4. Запити ORM\n";

    const auto queued = storage.get_all<DownloadRequest>(
        where(c(&DownloadRequest::status) == std::string("queued")), order_by(&DownloadRequest::id));
    std::cout << "Фільтр queued: " << queued.size() << " записів\n";
    for (const auto& request : queued) std::cout << "  " << request.fileName << '\n';

    const auto largest = storage.get_all<DownloadRequest>(order_by(&DownloadRequest::sizeMb).desc(), limit(3));
    std::cout << "Три найбільші файли:\n";
    for (const auto& request : largest) std::cout << "  " << request.fileName << ": " << request.sizeMb << " МБ\n";

    const auto total = storage.sum(&DownloadRequest::sizeMb);
    const auto average = storage.avg(&DownloadRequest::sizeMb);
    std::cout << "COUNT: " << storage.count<DownloadRequest>() << ", SUM: " << (total ? *total : 0)
              << " МБ, AVG: " << std::fixed << std::setprecision(2) << average << " МБ\n";

    const auto groups = storage.select(columns(&DownloadRequest::accountId, count<DownloadRequest>()),
        group_by(&DownloadRequest::accountId), order_by(&DownloadRequest::accountId));
    std::cout << "GROUP BY account_id:\n";
    for (const auto& [accountId, count] : groups) std::cout << "  " << accountId << ": " << count << '\n';

    const auto joined = storage.select(columns(&Account::name, &DownloadRequest::fileName, &DownloadRequest::status),
        from<DownloadRequest>(), inner_join<Account>(on(c(&DownloadRequest::accountId) == &Account::id)),
        order_by(&DownloadRequest::id), limit(5));
    std::cout << "INNER JOIN, перші 5 рядків:\n";
    for (const auto& [name, file, status] : joined) std::cout << "  " << name << " | " << file << " | " << status << '\n';
}

void showForeignKeyError(const std::system_error& error)
{
    require(std::string_view(error.what()).find("FOREIGN KEY") != std::string_view::npos,
            "Очікувалося порушення зовнішнього ключа");
    std::cout << "SQLite відхилила друге додавання: FOREIGN KEY constraint failed.\n";
}

void demonstrateTransactions(Storage& storage, IAccountRepository& repository)
{
    std::cout << "\n5. Транзакції\n";
    const Counts beforeCommit = counts(storage);
    printCounts("COMMIT до", beforeCommit);
    int added = 0;
    int requestId = 0;
    const bool committed = storage.transaction([&] {
        added = repository.add(Account{0, "Polaris", "polaris@example.test", "plus"});
        requestId = addRequest(storage, {0, added, "welcome.pdf", 8, "queued", "2026-11-07"});
        return true;
    });
    const Counts afterCommit = counts(storage);
    const auto saved = storage.get_optional<DownloadRequest>(requestId);
    require(committed && afterCommit == Counts{beforeCommit.first + 1, beforeCommit.second + 1} &&
                repository.find(added) && saved && saved->accountId == added,
            "COMMIT не зберіг обидва записи");
    printCounts("COMMIT після", afterCommit);
    std::cout << "Збережено Polaris і welcome.pdf.\n";

    const Counts beforeRollback = counts(storage);
    printCounts("ROLLBACK до", beforeRollback);
    int rolledId = 0;
    bool rejected = false;
    try {
        storage.transaction([&] {
            rolledId = repository.add(Account{0, "Rollback", "rollback@example.test", "free"});
            std::cout << "Перше додавання виконано, id=" << rolledId << '\n';
            addRequest(storage, {0, -1, "rollback.zip", 9, "queued", "2026-11-07"});
            return true;
        });
    } catch (const std::system_error& error) {
        showForeignKeyError(error);
        rejected = true;
    }
    const Counts afterRollback = counts(storage);
    require(rejected && rolledId > 0 && afterRollback == beforeRollback && !repository.find(rolledId),
            "ROLLBACK не скасував перше додавання");
    printCounts("ROLLBACK після", afterRollback);
    std::cout << "Перший запис після відкату відсутній.\n";

    auto separate = createStorage("");
    seedData(separate);
    SQLiteAccountRepository noTransaction(separate);
    const Counts beforeSeparate = counts(separate);
    printCounts("Без транзакції до", beforeSeparate);
    const int persistent = noTransaction.add(Account{0, "Separate", "separate@example.test", "free"});
    rejected = false;
    try {
        addRequest(separate, {0, -1, "separate.zip", 9, "queued", "2026-11-07"});
    } catch (const std::system_error& error) {
        showForeignKeyError(error);
        rejected = true;
    }
    const Counts afterSeparate = counts(separate);
    require(rejected && afterSeparate == Counts{beforeSeparate.first + 1, beforeSeparate.second} &&
                noTransaction.find(persistent), "Результат без транзакції не підтвердив часткове збереження");
    printCounts("Без транзакції після", afterSeparate);
    std::cout << "Без транзакції перший запис збережено.\n";
}
}

void runDemo(const std::string& filename)
{
    std::cout << "Система керування завантаженням файлів\n";
    compareAccess();

    std::cout << "\n2. Схема та початкові дані\n";
    auto storage = createStorage(filename);
    seedData(storage);
    require(counts(storage) == Counts{5, 15}, "Початкові дані не відповідають умові");
    printCounts("Початковий стан", counts(storage));
    std::cout << "accounts.id 1:N download_requests.account_id\n";

    SQLiteAccountRepository repository(storage);
    demonstrateCrud(repository);
    demonstrateQueries(storage);
    demonstrateTransactions(storage, repository);
}
