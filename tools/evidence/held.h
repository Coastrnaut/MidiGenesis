#pragma once
// Research's held files (<root>/tests/governance/held/held-paths.tsv): mg_evidence never writes one. A root without the
// list (a planted root) holds nothing. The refusal is stable: "held.write_refused: <path> is a held file (...)".
#include <filesystem>
#include <fstream>
#include <string>

#include "cli.h"

namespace mgevidence {

inline bool isHeld(const std::filesystem::path& root, const std::string& rel) {
    std::ifstream in(root / "tests" / "governance" / "held" / "held-paths.tsv", std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        if (line.substr(0, line.find('\t')) == rel) return true;
    }
    return false;
}

inline void refuseHeld(const std::filesystem::path& root, const std::string& rel) {
    if (isHeld(root, rel))
        throw EvidenceError(kExitIo, "held.write_refused",
                            "held.write_refused: " + rel + " is a held file (tests/governance/held/held-paths.tsv)");
}

}  // namespace mgevidence
