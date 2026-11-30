#pragma once

#include "Models.h"

#include <sqlite_orm/sqlite_orm.h>

inline auto createStorage(const std::string& filename)
{
    using namespace sqlite_orm;
    return make_storage(filename,
        make_table("accounts",
            make_column("id", &Account::id, primary_key().autoincrement()),
            make_column("name", &Account::name),
            make_column("email", &Account::email),
            make_column("plan", &Account::plan)),
        make_table("download_requests",
            make_column("id", &DownloadRequest::id, primary_key().autoincrement()),
            make_column("account_id", &DownloadRequest::accountId),
            make_column("file_name", &DownloadRequest::fileName),
            make_column("size_mb", &DownloadRequest::sizeMb),
            make_column("status", &DownloadRequest::status),
            make_column("requested_on", &DownloadRequest::requestedOn),
            foreign_key(&DownloadRequest::accountId).references(&Account::id)));
}

using Storage = decltype(createStorage(""));
