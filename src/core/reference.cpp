#include "core/reference.h"
#include "core/check.h"
#include <windows.h>
#include <fstream>
#include <sstream>
#include <utility>

using namespace std;

namespace machines {
vector<Row> load() {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    auto path = wstring(exe);
    path.resize(path.find_last_of(L"\\") + 1);
    ifstream f((path + L"data\\reference.csv").c_str());
    string line;
    check(bool(getline(f, line)), "data/reference.csv unavailable");
    vector<Row> rows;
    while (getline(f, line)) {
        if (line.empty())
            continue;
        istringstream s(line);
        string cell;
        Row row;
        while (getline(s, cell, ','))
            row.push_back(cell);
        check(row.size() == 15, "reference format");
        double value = stod(row[1]);
        check(value >= 0 && value <= 500, "reference score");
        rows.push_back(move(row));
    }
    check(rows.size() == 9, "Expected nine original machines");
    return rows;
}
wstring wide(const string& text) {
    int len = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    wstring w(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), w.data(), len);
    return w;
}
} // namespace machines
