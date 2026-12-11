#pragma once
// MG-1056 (Round 8 G3, POP-01): up to three short hook candidates from existing engines, each checked on its actual
// notes with MG-1054 findings. Slot engines in order motif_repetition, motif_sequence_up, phrase_contrasting_period
// (built-in registry, chord snap at its default off); seed(slot, attempt) = request seed + 1000 * slot + attempt, at
// most 3 extra attempts per slot. Hard checks (hook.length, hook.too_few, hook.bounds, hook.identical) decide validity;
// advisory checks (hook.phrase, hook.rhythm, hook.contour, hook.repetition, hook.strong_beat_chord_tones) report
// measured values only. No catchiness, quality or combined score; the declared range is not a singability guarantee.
// Deterministic, offline, Qt-free. Contract: specs/1056-mg-1056-hook-checks-actual-notes/contracts/hook-checks.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/generators.h"

namespace mg::analysis {

inline constexpr const char* kHooksSchema = "midigenesis.hooks/1";
inline constexpr int kHookDefaultLow = 60;
inline constexpr int kHookDefaultHigh = 78;
inline constexpr int kHookExtraAttempts = 3;

struct HookRequest {
    int count = 3;            // 1..3
    int bars = 2;             // 2..4
    int startBar = 0;         // 0-based, >= 0
    gen::Context ctx;         // key, chords, time map
    std::uint64_t seed = 1;
    std::optional<int> low;   // declared range; default 60..78, span 12..36 inside 0..127
    std::optional<int> high;
};

struct HookCandidate {
    int index = -1;           // position among the valid candidates; -1 when rejected
    int slot = 0;
    int attempt = 0;
    std::string engine;
    std::uint64_t seed = 0;
    std::vector<Note> notes;  // sorted by start, then pitch; ids 1..n when the engine left them 0
    std::vector<Finding> findings;
    bool valid = false;
    std::string rejectionCode;  // first hard finding code, or the engine's error code
    std::string rejection;      // its message
    int identicalTo = -1;       // index of the earlier identical candidate
};

struct HookSet {
    int requested = 0;
    int produced = 0;
    int rejected = 0;
    int low = kHookDefaultLow;
    int high = kHookDefaultHigh;
    std::vector<HookCandidate> candidates;          // valid, in slot order
    std::vector<HookCandidate> rejectedCandidates;  // in attempt order
    std::optional<int> kept;                         // the person's choice; -1 = none kept
};

// Errors: hooks.count (outside 1..3), hooks.bars (outside 2..4), hooks.start (negative), hooks.range (outside 0..127,
// low > high or span outside 12..36).
Result<HookSet> generateHooks(const HookRequest& request);
// Checks one candidate's notes against the request and the earlier valid candidates (identity names the earlier index).
// The range is the request's declared range (defaults applied).
HookCandidate checkHook(std::vector<Note> notes, const HookRequest& request, const std::vector<HookCandidate>& earlier);
// Records the keep decision: a candidate index, or -1 for none. Error hooks.keep (index outside the candidates).
Status keepHook(HookSet& set, int index);
Json toJson(const HookSet& set);

}  // namespace mg::analysis
