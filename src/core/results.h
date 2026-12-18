#pragma once
#include "core/events.h"
#include <array>
#include <filesystem>

namespace results {
using Values = std::array<double, events::Count>;
std::filesystem::path userDirectory();

// Each group is committed by its final score event. In-progress values stay in memory.
class Scores {
    std::filesystem::path directory;
    Values completed;

  public:
    explicit Scores(std::filesystem::path path = userDirectory());
    Values values;
    bool load();
    bool record(events::Metric metric, int hundredths);
    void discardPartial() { values = completed; }
    bool clear();
};
} // namespace results
