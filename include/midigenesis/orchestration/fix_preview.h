#pragma once
// MG-2708: what an offered fix of an MGL plan would do, before anybody applies it.
// Contract: specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen/contracts/commands.md.
// The fix is applied to a copy of the text. Locks are judged by the check that guards saving (lock_check.h). Part of mg_core:
// no Qt, no files, no network; the same plan, song and seed give the same report.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::orch {

inline constexpr const char* kFixPreviewSchema = "mg.mgl.fix_preview/1";
inline constexpr std::size_t kMaxPreviewNotes = 200;  // listed notes; the total is always given

struct FixPreviewOptions {
    const Composition* base = nullptr;  // the song the plan will be compiled over; never modified
    std::uint64_t seed = 1;
    int firstBar = 0, lastBar = 0;      // counted from 1; 0 and 0 = the whole song
};

struct PreviewChange {
    int line = 0;  // first changed line of the plan, from 1; 0 for a plan in JSON form
    std::vector<std::string> before, after;
    std::string pointer;  // JSON form only; `before` and `after` then hold the one value
};

struct PreviewNote {
    std::string track;
    int bar = 1;
    double beat = 1.0;    // from 1
    int pitch = 60;
    double length = 0.0;  // in quarter notes
    int velocity = 90;
};

struct PreviewNotes {
    bool available = false;
    std::string source;  // "song" or "plan"; when not available the reason
    std::size_t total = 0;
    std::vector<PreviewNote> notes;  // those that start in the passage, by time, track and pitch; at most kMaxPreviewNotes
};

struct PreviewReason {
    std::string code;  // mgl.fix.problem_remains, mgl.fix.new_error, mgl.fix.metre_changed, mgl.fix.locked_changed
    std::string text;
};

struct FixPreview {
    std::size_t number = 0;  // of the problem, from 1; 0 = not given
    mgl::Diagnostic problem;
    std::string rationale;
    std::string corrected;   // the whole corrected plan
    std::vector<PreviewChange> changes;
    std::vector<mgl::Diagnostic> left;  // errors and warnings of the corrected plan
    std::string metreBefore, metreAfter;  // "bar 1: 4/4, bar 9: 3/4"; empty = not known
    std::string metreState;  // equal, changed, not_known
    std::string lockState;   // none, kept, changed, not_known
    int firstBar = 0, lastBar = 0;  // as asked
    PreviewNotes before, after;
    bool compared = false;   // false: before or after is not available, and the four counts are 0
    std::size_t added = 0, removed = 0, addedOutside = 0, removedOutside = 0;
    std::vector<PreviewReason> reasons;  // against applying the fix
    std::optional<std::vector<gen::EngineSwap>> engineSwaps;  // MG-4278: in the corrected plan; not set when it cannot be played
    bool safe() const { return reasons.empty(); }
};

// The fix of problem `number`, counted from 1 as `mgl validate` lists them; 0 = the first problem that offers a fix.
// Errors: mgl.fix.no_such_problem, mgl.fix.none, mgl.fix.bad_passage.
Result<FixPreview> previewFix(std::string_view plan, std::size_t number, const FixPreviewOptions& options = {});
// The same for a problem and a fix the caller holds. Errors: those of mgl::applyFix, and mgl.fix.bad_passage.
Result<FixPreview> previewFixOf(std::string_view plan, const mgl::Diagnostic& problem, const mgl::Fix& fix, const FixPreviewOptions& options = {});

std::string fixPreviewText(const FixPreview& p);
Json fixPreviewJson(const FixPreview& p);

}  // namespace mg::orch
