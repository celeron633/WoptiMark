#include "core/check.h"
#include "core/score.h"
#include "core/results.h"
#include "benchmarks/cpu.h"
#include "benchmarks/disk.h"
#include "graphics/display.h"
#include "ui/gui.h"
#include "ui/machines.h"
#include "tests/self_test.h"
#include <windows.h>
#include <cstdio>
#include <string>

using namespace std;

int main(int argc, char** argv) {
    try {
        string mode = argc > 1 ? argv[1] : "gui";
        if (mode == "gui" || mode == "gui-test")
            return shellui::run(mode == "gui-test");
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            FILE* sink;
            if (_fileno(stdout) < 0)
                freopen_s(&sink, "CONOUT$", "w", stdout);
            if (_fileno(stderr) < 0)
                freopen_s(&sink, "CONOUT$", "w", stderr);
        }
        SetConsoleOutputCP(CP_UTF8);
        if (mode == "reference" || mode == "reference-test") {
            machines::show(mode == "reference-test");
            return 0;
        }
        if (mode == "test")
            test();
        else if (mode == "io-test")
            runDisk(1);
        else if (mode == "graphics-test")
            runDisplay(-1, false, false, false, argc > 2 && string(argv[2]) == "--frames");
        else if (mode == "caps")
            printf("D3D8 estimated bonus %d\n", d3dBonus());
        else if (mode == "demo" || mode == "cpu" || mode == "disk" || mode == "display" ||
                 mode == "all") {
            if (mode != "demo") {
                events::onScore = [scores = results::Scores{}](events::Metric metric,
                                                               int value) mutable {
                    if (!scores.record(metric, value))
                        fprintf(stderr, "无法保存成绩，请检查本地应用数据目录。\n");
                };
            }
            double cpu = 0, disk = 0;
            int display = 0;
            if (mode == "cpu" || mode == "all")
                cpu = runCpu();
            if (mode == "disk" || mode == "all")
                disk = runDisk();
            if (mode == "display" || mode == "all" || mode == "demo") {
                int bonus = -1;
                bool desktop = true;
                for (int i = 2; i < argc; i++) {
                    if (string(argv[i]) == "--desktop")
                        desktop = true;
                    else if (string(argv[i]) == "--pattern")
                        desktop = false;
                    else {
                        bonus = stoi(argv[i]);
                        check(bonus == 0 || bonus == 5 || bonus == 10 || bonus == 15 || bonus == 20,
                              "Invalid bonus");
                    }
                }
                display = runDisplay(bonus, true, desktop, mode == "demo");
            }
            events::onScore = {};
            if (mode == "all") {
                double total = score::total(cpu, disk, display);
                printf("综合评分  %.1f   原始 %.3f\n", min(500., total), total);
            }
        } else
            throw runtime_error("cpu | disk | display [bonus] | all [bonus] | demo | reference | test | "
                                "caps | --pattern");

    } catch (const exception& e) {
        if (argc == 1)
            MessageBoxA(nullptr, e.what(), "WoptiMark", MB_ICONERROR);
        fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
