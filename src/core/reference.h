#pragma once
#include <string>
#include <vector>
namespace machines {
using Row = std::vector<std::string>;
std::vector<Row> load();
std::wstring wide(const std::string& text);
} // namespace machines
