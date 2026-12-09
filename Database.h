#pragma once
#define NOMINMAX
#include <string>
#include <mysql.h>

// Koneksi & Keamanan Query
MYSQL* connectDatabase();
std::string escapeString(MYSQL* conn, const std::string& input);
// Hash Password
std::string sha256(const std::string& input);

void clearInputBuffer();
int inputAngka(const std::string& prompt);
std::string inputPassword();