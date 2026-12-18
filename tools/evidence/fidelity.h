// MG-3713: the translation fidelity comparator (specs/3713-mg-3713-translation-fidelity-set, research.md R1-R8).
// Pure functions on file bytes; no process is started and nothing is written here.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence::fidelity {

// research-fidelity.md v1 + amendment 1, the frozen definition this runner implements.
inline constexpr const char* kDefinitionSha256 = "ef73b4f74b57ed93f3b4579e46250dc71f87b94b906f548559fddfc8caa5e288";
inline constexpr int kCategories = 16;

// Category codes 1..16 in the frozen order (definition section 3).
enum Category : int {
    kParse = 1, kRefusal, kNoteDropped, kNoteAdded, kMergedSplit, kPitch, kOnset, kDuration, kVelocity,
    kPart, kTempo, kTimeSig, kKeySig, kPerformance, kText, kOther
};
const char* categoryName(int category);

struct Diff {
    std::array<std::int64_t, kCategories + 1> count{};  // index 1..16
    std::vector<std::string> examples;                  // first three items: "cNN@tick:numbers", positions and numbers only
    void add(int category, std::int64_t n, const std::string& example);
    bool noteOk() const;   // categories 3-9 are zero
    bool trackOk() const;  // category 10 is zero
    bool metaOk() const;   // categories 11-12 are zero
    bool lossless() const; // categories 1-12 are zero (R5)
};

// Compares MIDI `source` with `target` at the source PPQ (R1-R4). A file that does not parse gives category 1.
Diff compareSmf(const std::string& source, const std::string& target);

// The 95% Wilson score lower bound of k successes in n (0 when n is 0), z = 1.959963984540054 (R6).
double wilsonLower(std::int64_t k, std::int64_t n);
std::string fixed6(double v);

// sha256("fidelity-v1:" + lowercase file sha256): the set B draw key (R8).
std::string drawKey(const std::string& fileSha256);

}  // namespace mgevidence::fidelity
