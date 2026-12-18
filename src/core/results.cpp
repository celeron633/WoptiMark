#include "core/results.h"
#include <fstream>
#include <utility>
#include <string>

namespace results {
namespace fs = std::filesystem;
namespace {
struct Group {
    const char* file;
    events::Metric first, last;
};
constexpr Group groups[] = {{"cpu.txt", events::Normal, events::Cpu},
                            {"disk.txt", events::Read, events::Disk},
                            {"display.txt", events::Lens, events::Gpu}};
constexpr char version[] = "WoptiMark-1";

bool readGroup(const fs::path& path, const Group& group, Values& target) {
    std::error_code ec;
    if (!fs::exists(path, ec))
        return !ec;
    if (fs::file_size(path, ec) > 512 || ec)
        return false;
    std::ifstream in(path);
    std::string header, name;
    if (!(in >> header >> name) || header != version || name != group.file)
        return false;
    Values parsed = target;
    for (int i = group.first; i <= group.last; ++i) {
        int value;
        if (!(in >> value) || (value < 0 && i != events::Gpu))
            return false;
        parsed[i] = value / 100.;
    }
    if (!(in >> std::ws).eof() || in.bad())
        return false;
    target = parsed;
    return true;
}

bool writeGroup(const fs::path& path, const Group& group, const Values& values) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec)
        return false;
    auto temp = path;
    temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    std::ofstream out(temp, std::ios::trunc);
    if (!out)
        return false;
    out << version << ' ' << group.file << '\n';
    for (int i = group.first; i <= group.last; ++i)
        out << std::lround(values[i] * 100) << '\n';
    out.close();
    if (out &&
        MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    fs::remove(temp, ec);
    return false;
}
} // namespace

fs::path userDirectory() {
    wchar_t base[32768];
    DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", base, _countof(base));
    if (!size || size >= _countof(base) || !fs::path(base).is_absolute())
        return {};
    return fs::path(base) / L"WoptiMark";
}

Scores::Scores(fs::path path) : directory(std::move(path)) {
    values.fill(NAN);
    completed = values;
}

bool Scores::load() {
    if (directory.empty())
        return false;
    completed.fill(NAN);
    bool ok = true;
    for (auto& group : groups)
        if (!readGroup(directory / group.file, group, completed))
            ok = false;
    discardPartial();
    return ok;
}

bool Scores::record(events::Metric metric, int hundredths) {
    values[metric] = hundredths / 100.;
    for (auto& group : groups) {
        if (group.last != metric)
            continue;
        for (int i = group.first; i <= group.last; ++i)
            if (!std::isfinite(values[i]))
                return false;
        for (int i = group.first; i <= group.last; ++i)
            completed[i] = values[i];
        return !directory.empty() && writeGroup(directory / group.file, group, completed);
    }
    return true;
}

bool Scores::clear() {
    if (directory.empty())
        return false;
    bool ok = true;
    for (auto& group : groups) {
        auto path = directory / group.file;
        if (!DeleteFileW(path.c_str())) {
            DWORD error = GetLastError();
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) {
                ok = false;
                continue;
            }
        }
        for (int i = group.first; i <= group.last; ++i)
            completed[i] = NAN;
    }
    discardPartial();
    return ok;
}
} // namespace results
