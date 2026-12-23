// MGL compile guard (MG-464). See include/midigenesis/workspace/mgl_compile_guard.h.
#include "midigenesis/workspace/mgl_compile_guard.h"

namespace mg::ws {

std::string_view compileGuardOutcomeName(CompileGuardOutcome o) {
    switch (o) {
        case CompileGuardOutcome::Allowed: return "allowed";
        case CompileGuardOutcome::NeedsConfirmation: return "needs_confirmation";
        case CompileGuardOutcome::Refused: return "refused";
    }
    return "refused";
}

CompileGuardDecision compileGuard(const CompileGuardInput& in) {
    if (!in.planValid)
        return {CompileGuardOutcome::Refused, "mgl.panel.invalid", "The plan has errors; fix the listed diagnostics. Nothing was compiled."};
    if (!in.dryRunCurrent)
        return {CompileGuardOutcome::Refused, "mgl.panel.dry_run_needed",
                "Run a dry run of this plan against the current song first; nothing was compiled."};
    const bool replacesForeignMusic =
        in.planState == PlanState::Detached || (in.planState == PlanState::None && in.songHasNotes);
    const bool dropsWords = !in.fittedWords.empty();  // MG-4123
    if ((replacesForeignMusic || dropsWords) && !in.confirmed) {
        std::string what;
        if (replacesForeignMusic)
            what = in.planState == PlanState::Detached ? "Compiling replaces the notes you edited by hand since the plan was last compiled"
                                                       : "Compiling replaces the music in the song, which was not made by this plan";
        if (dropsWords) what += (what.empty() ? "Compiling drops" : ", and drops") + (" the words fitted to the melody (" + in.fittedWords + ")");
        return {CompileGuardOutcome::NeedsConfirmation, "mgl.panel.confirm_replace",
                what + ". The current version stays in the history" + (dropsWords ? " with these words" : "") +
                    " (Undo returns to it). Press Apply again to compile."};
    }
    return {CompileGuardOutcome::Allowed, {}, {}};
}

std::string confirmationKey(std::string_view dryRunRevision, std::string_view versionToken, std::uint64_t seed) {
    std::string k;
    k.reserve(dryRunRevision.size() + versionToken.size() + 24);
    k.append(dryRunRevision).append("|").append(versionToken).append("|").append(std::to_string(seed));
    return k;
}

}  // namespace mg::ws
