#pragma once
// MG-3329 (DRAFT-02a): the read-back of a brief before any notes exist. It runs the offline reading the CLI prompt route
// uses (compilePrompt, applyTempoWords, planFromConstraints, then the edits as `generate` applies its flags) and reports
// tempo, key, metre, length, sections and instruments, each with the value generation will use and where it came from:
// stated (the brief's words, quoted), inferred (a word that implied it, or a length that counts the sections), default
// (the preset's value, preset named) or edited (a flag). It takes no provider, writes nothing and sends nothing.
// Contract: specs/3329-mg-3329-full-review-group-draft-02a/contracts/read-back-cli.md. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

inline constexpr const char* kBriefReadBackSchema = "mg.brief_readback/1";

// One field. stated implies a non-empty span; default implies a non-empty preset; edited has the flag as its span.
struct ReadBackField {
    std::string field;   // tempo | key | metre | length | sections | instruments
    std::string value;   // "90 BPM", "D minor", "4/4", "64 bars", "intro 8, verse 16", "lead, pad, bass, drums"
    std::string source;  // stated | inferred | default | edited
    std::string span;    // the brief's words (stated, inferred) or the flag (edited); "" for default
    std::string preset;  // the preset id (default, and a tempo word); "" otherwise
    double rangeLow = 0, rangeHigh = 0;  // MG-4284: the fixed range of a tempo word; 0 for a moderate word and otherwise; not in the JSON
};

// The edits: the `generate` flags --tempo, --key, --meter and --bars. Absent = no edit.
struct ReadBackEdits {
    std::optional<double> tempo;
    std::optional<KeySignature> key;
    std::optional<std::pair<int, int>> meter;
    std::optional<int> bars;
};

struct BriefReadBack {
    std::string prompt;
    std::string preset;                // the plan's preset id
    std::vector<ReadBackField> fields; // exactly six, in the order above
    std::vector<std::string> unresolved;  // the brief's unsupported words (MG-2207), tempo words removed, prompt order
    // MG-4134: the reading's refusal and correction lines ("tempo 120 corrected to 126"), text order; the JSON key `notes`
    // and the text lines "read-back note: ..." appear only when there is one, so other read-backs keep their bytes.
    std::vector<std::string> notes;
};

Result<BriefReadBack> briefReadBack(const std::string& prompt, const ReadBackEdits& edits = {}, std::uint64_t seed = 1);
Json readBackJson(const BriefReadBack& r);       // schema mg.brief_readback/1
std::string readBackText(const BriefReadBack& r);  // "read-back <field>: <value> (<source text>)" lines, then unresolved

}  // namespace mg::ai
