// DisplayFollow prototype. Prefer a remembered display; ties require a user selection.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline uint32_t chooseDisplay(const std::vector<uint32_t>& eligible,
                              uint32_t remembered, uint32_t selected) {
    for (auto preferred : {remembered, selected}) {
        if (std::find(eligible.begin(), eligible.end(), preferred) != eligible.end()) {
            return preferred;
        }
    }
    return eligible.size() == 1 ? eligible.front() : 0;
}
