#pragma once
// Frozen files (<root>/tests/governance/frozen/frozen-paths.tsv): mg_evidence never writes one. A root without the
// list (a planted root) holds nothing. The refusal is stable: "frozen.write_refused: <path> is a frozen file (...)".
#include <filesystem>
#include <fstream>
#include <string>

#include "cli.h"

namespace mgevidence {

inline bool isFrozen(const std::filesystem::path& root, const std::string& rel) {
    std::ifstream in(root / "tests" / "governance" / "frozen" / "frozen-paths.tsv", std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        if (line.substr(0, line.find('\t')) == rel) return true;
    }
    return false;
}

inline void refuseFrozen(const std::filesystem::path& root, const std::string& rel) {
    if (isFrozen(root, rel))
        throw EvidenceError(kExitIo, "frozen.write_refused",
                            "frozen.write_refused: " + rel + " is a frozen file (tests/governance/frozen/frozen-paths.tsv)");
}

}  // namespace mgevidence
