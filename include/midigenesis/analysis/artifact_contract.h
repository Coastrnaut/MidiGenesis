#pragma once
// MG-2034 (evaluation: form and tension, system: present): how each artifact kind repeats, and how a value is printed
// beside its threshold.
// Repeatability: every artifact kind the reproduction checks compare declares one contract. byte_identical compares the
// bytes; canonical_notes (song MIDI) compares what is heard: per track in file order the notes sorted by (start, pitch,
// duration, velocity, channel), plus tempo, meter and key changes; names, text events and the order of events at one
// tick are not compared. A kind not in the list has no contract and is refused, never compared silently.
// Threshold text: a value is printed at the caller's decimals unless it rounds onto its threshold while differing from
// it; then decimals are added one at a time (at most 6) until the two print differently, so 0.0496 against 0.05 is
// never shown as 0.05. Contract: specs/2034-mg-2034-evaluation-form-and-tension-system-present/contracts/section-present.md.
#include <cstdint>
#include <string>
#include <vector>

namespace mg::analysis {

struct ArtifactContract {
    std::string kind;      // file extension without the dot: mid, json, mgl, csv, txt
    std::string contract;  // canonical_notes | byte_identical
    std::string compares;  // what is compared, in words
};
const std::vector<ArtifactContract>& artifactContracts();

struct ArtifactComparison {
    bool repeatable = false;
    std::string contract;    // empty when the kind has none
    std::string difference;  // first difference; empty when repeatable
};
ArtifactComparison compareArtifacts(const std::string& kind, const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b);

struct ThresholdText {
    std::string text;      // "<value> (threshold <threshold>, below|at|above)"
    int decimals = 0;      // decimals used for the value
    std::string relation;  // below | at | above
};
ThresholdText thresholdText(double value, double threshold, int decimals);

}  // namespace mg::analysis
