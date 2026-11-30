cmake_minimum_required(VERSION 3.21)
project(DownloadsORM LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SqliteOrm CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

add_executable(DownloadsORM
    src/main.cpp
    src/RawComparison.cpp
    src/Repository.cpp
    src/DownloadData.cpp
    src/Demo.cpp
)
target_include_directories(DownloadsORM PRIVATE include)
target_link_libraries(DownloadsORM PRIVATE sqlite_orm::sqlite_orm unofficial::sqlite3::sqlite3)

if(MSVC)
    target_compile_options(DownloadsORM PRIVATE /W4 /utf-8)
else()
    target_compile_options(DownloadsORM PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(MINGW)
    target_link_options(DownloadsORM PRIVATE -static)
endif()
