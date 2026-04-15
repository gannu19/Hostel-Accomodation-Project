#pragma once

#include <string>
#include <map>

std::string hashPassword(const std::string &input);
std::map<std::string, std::string> loadConfig(const std::string &filePath);
std::string trim(const std::string &value);
