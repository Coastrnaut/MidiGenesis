#pragma once
// MGL compile guard (MG-464). Contract: specs/464-mg-464-mgl-advanced-panel/contracts/mgl-compile-guard.md.
// The rule the MGL panel applies before a compile commits (autocreator.md section 5: never silently recompile and discard
// edits). A compile replaces the score with the plan's output, so it needs a current dry run, and - when the song holds
// music that did not come from the current plan (the plan is detached after hand edits, or there is no accepted plan but
// the song has notes) - an explicit second confirmation bound to exactly what was dry-run (confirmationKey). An attached
// plan (the score is its own output) or an empty song compiles in one step. MG-4123: words fitted to the melody do not
// detach the plan and are lost by any compile, so a song that has some always asks first, naming them.
// Pure function: no Qt, no I/O, no network.
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

enum class CompileGuardOutcome { Allowed, NeedsConfirmation, Refused };
std::string_view compileGuardOutcomeName(CompileGuardOutcome o);  // allowed | needs_confirmation | refused

struct CompileGuardInput {
    PlanState planState = PlanState::None;
    bool songHasNotes = false;
    bool planValid = false;
    bool dryRunCurrent = false;
    bool confirmed = false;  // an armed confirmation equals the current confirmation key
    std::string fittedWords = {};  // midi::fittedWordsText of the song: the words this compile drops; empty: none
};

struct CompileGuardDecision {
    CompileGuardOutcome outcome = CompileGuardOutcome::Refused;
    std::string code;     // mgl.panel.invalid | mgl.panel.dry_run_needed | mgl.panel.confirm_replace | ""
    std::string message;  // fixed text, with the fitted words in it
};

CompileGuardDecision compileGuard(const CompileGuardInput& in);

// Opaque transient key binding a confirmation to the dry-run revision (source and score), the song version and the seed.
std::string confirmationKey(std::string_view dryRunRevision, std::string_view versionToken, std::uint64_t seed);

}  // namespace mg::ws
