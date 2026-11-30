#include "Demo.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    try {
        if (argc > 2) throw std::invalid_argument("Запуск: DownloadsORM [новий файл .db]");
        const std::string filename = argc == 2 ? argv[1] : "";
        if (!filename.empty() && std::filesystem::exists(filename)) {
            throw std::runtime_error("Файл БД уже існує. Виберіть нове ім'я.");
        }
        runDemo(filename);
        if (!filename.empty()) std::cout << "Базу даних збережено у файл.\n";
    } catch (const std::exception& error) {
        std::cerr << "Помилка: " << error.what() << '\n';
        return 1;
    }
}
