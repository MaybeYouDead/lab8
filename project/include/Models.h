#pragma once

#include <string>

struct Account {
    int id = 0;
    std::string name;
    std::string email;
    std::string plan;

    bool operator==(const Account&) const = default;
};

struct DownloadRequest {
    int id = 0;
    int accountId = 0;
    std::string fileName;
    int sizeMb = 0;
    std::string status;
    std::string requestedOn;
};
