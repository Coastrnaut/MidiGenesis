// MG-4144: JSON for standard output that line-based tools can read: one line while it has at most 4096 bytes with its
// line end, else indented. Files written with --out keep one line.
#pragma once

#include <cstddef>
#include <string>

#include "midigenesis/core/json.h"

namespace mg::cli {

inline constexpr std::size_t kLongestJsonLine = 4096;

inline std::string jsonLines(const Json& j) {
    const std::string line = j.dump() + "\n";
    return line.size() <= kLongestJsonLine ? line : j.dump(1) + "\n";
}

}  // namespace mg::cli
