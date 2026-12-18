#include "tests/self_test.h"
#include "core/check.h"
#include "core/results.h"
#include <fstream>
#include "core/score.h"
#include "core/reference.h"
#include "graphics/display.h"
#include "benchmarks/cpu.h"
#include <cstdio>

using namespace std;

static void testSavedScores() {
    auto dir =
        filesystem::temp_directory_path() /
        (L"WoptiMark-test-" + to_wstring(GetCurrentProcessId()) + L"-" + to_wstring(GetTickCount64()));
    check(filesystem::create_directory(dir), "Isolated score directory");
    results::Scores first(dir);
    check(first.load() && isnan(first.values[events::Disk]), "Empty scores");
    first.record(events::Read, 0);
    first.record(events::Write, 34130);
    check(first.record(events::Disk, 17065), "Save raw disk score");
    first.record(events::Read, 123);
    first.discardPartial();
    check(first.values[events::Read] == 0, "Restore after partial test");
    first.record(events::Lens, 50125);
    first.record(events::Light, 92575);
    check(first.record(events::Gpu, 23200), "Save graphics");
    results::Scores second(dir);
    check(second.load() && second.values[events::Read] == 0 && second.values[events::Disk] == 170.65 &&
              second.values[events::Light] == 925.75 && isnan(second.values[events::Cpu]),
          "Restore independent groups");
    ofstream(dir / "display.txt") << "WoptiMark-1 display.txt\n100\n";
    check(!second.load() && isnan(second.values[events::Lens]) && second.values[events::Disk] == 170.65,
          "Ignore damaged group");
    check(second.clear() && first.load() && isnan(first.values[events::Disk]), "Clear scores");
    check(filesystem::remove(dir), "Remove isolated score directory");
}

void test() {
    testSavedScores();
    check(directPoints(true, true, false, true, false) == 15 &&
              directPoints(false, true, true, true, true) == 5,
          "D3D");
    auto a = piSample(true), b = piSample(false);
    check(a == b && a.substr(0, 20) == "31415926535897932384", "Pi");
    check(score::pi(1000) == 300 && score::pi(4000) == 250 && score::pi(16000) == 62, "Pi scale");
    check(score::rate(0) == 0 && score::rate(100) == 102399 && score::disk(10239900) == 102.4, "disk");
    check(score::display(200, 500, 160, 15) == 223 && score::display(200, 500, 160, 0) == 138,
          "display");
    check(abs(score::total(100, 50, 0) - 123.9) < .0001, "total fallback");
    int n = 0;
    for (const auto& row : machines::load()) {
        double cpu = score::cpu(stoi(row[10]), stoi(row[11]), stoi(row[12]), stoi(row[13]));
        double disk = (stod(row[8]) + stod(row[9])) / 2;
        double total = score::total(cpu, disk, stoi(row[5]));
        check(abs(cpu - stod(row[3])) <= (n == 4 ? .5 : 0.0), "CPU reference");
        check(abs(disk - stod(row[7])) <= (n == 1 ? .201 : .051), "Disk reference");
        check(abs(total - stod(row[1])) <= (n == 4 ? .18 : .071), "Total reference");
        printf("%2d   CPU %6.1f / %s   Disk %5.2f / %s   Total %7.3f / %s\n", ++n, cpu, row[3].c_str(),
               disk, row[7].c_str(), total, row[1].c_str());
    }
    check(n == 9, "data/reference.csv unavailable");
    puts("PASS");
}
