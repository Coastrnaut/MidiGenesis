// MG-464 MGL compile guard (Qt-free): the full decision table (plan state x song has notes x plan valid x dry run current
// x confirmed) against an independently written expectation, and the confirmation key changing with each of its inputs.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/workspace/mgl_compile_guard.h"

using namespace mg::ws;

#define GC_CHECK(x) do { if (!(x)) { std::printf("mgl_compile_guard_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(mgl_compile_guard_check) {
    int rows = 0, confirmations = 0, refusals = 0, allowed = 0;
    for (PlanState s : {PlanState::None, PlanState::Attached, PlanState::Detached})
        for (bool notes : {false, true})
            for (bool valid : {false, true})
                for (bool current : {false, true})
                    for (bool confirmed : {false, true}) {
                        ++rows;
                        const auto d = compileGuard({s, notes, valid, current, confirmed});
                        // Expectation written from data-model.md, independently of the implementation.
                        std::string expectCode;
                        CompileGuardOutcome expect = CompileGuardOutcome::Allowed;
                        if (!valid) {
                            expect = CompileGuardOutcome::Refused;
                            expectCode = "mgl.panel.invalid";
                        } else if (!current) {
                            expect = CompileGuardOutcome::Refused;
                            expectCode = "mgl.panel.dry_run_needed";
                        } else if ((s == PlanState::Detached || (s == PlanState::None && notes)) && !confirmed) {
                            expect = CompileGuardOutcome::NeedsConfirmation;
                            expectCode = "mgl.panel.confirm_replace";
                        }
                        GC_CHECK(d.outcome == expect);
                        GC_CHECK(d.code == expectCode);
                        GC_CHECK(d.outcome == CompileGuardOutcome::Allowed ? d.message.empty() : !d.message.empty());
                        if (d.outcome == CompileGuardOutcome::NeedsConfirmation) {
                            ++confirmations;
                            GC_CHECK(d.message.find("Apply again") != std::string::npos && d.message.find("Undo") != std::string::npos);
                            if (s == PlanState::Detached) GC_CHECK(d.message.find("by hand") != std::string::npos);
                        }
                        if (d.outcome == CompileGuardOutcome::Refused) ++refusals;
                        if (d.outcome == CompileGuardOutcome::Allowed) ++allowed;
                    }
    GC_CHECK(rows == 48);
    GC_CHECK(confirmations == 3);  // valid, current, unconfirmed: detached (with or without notes) and none with notes
    // An attached plan never asks; a detached plan never compiles unconfirmed.
    GC_CHECK(compileGuard({PlanState::Attached, true, true, true, false}).outcome == CompileGuardOutcome::Allowed);
    GC_CHECK(compileGuard({PlanState::Detached, true, true, true, false}).outcome == CompileGuardOutcome::NeedsConfirmation);
    GC_CHECK(compileGuard({PlanState::None, false, true, true, false}).outcome == CompileGuardOutcome::Allowed);
    // Confirmation never overrides invalid plans or stale dry runs.
    GC_CHECK(compileGuard({PlanState::Detached, true, false, true, true}).outcome == CompileGuardOutcome::Refused);
    GC_CHECK(compileGuard({PlanState::Detached, true, true, false, true}).outcome == CompileGuardOutcome::Refused);
    GC_CHECK(compileGuardOutcomeName(CompileGuardOutcome::NeedsConfirmation) == "needs_confirmation");

    // MG-4123 FR-007: words fitted to the melody are lost by any compile, so every plan state asks, names them and says
    // where they stay. Planted: a guard that does not look at the words lets the attached plan through.
    const std::string words = "Lead: \"'la-la\"";
    const auto attached = compileGuard({PlanState::Attached, true, true, true, false, words});
    GC_CHECK(attached.outcome == CompileGuardOutcome::NeedsConfirmation && attached.code == "mgl.panel.confirm_replace");
    GC_CHECK(attached.message == "Compiling drops the words fitted to the melody (Lead: \"'la-la\"). The current version stays in the history with "
                                 "these words (Undo returns to it). Press Apply again to compile.");
    const auto both = compileGuard({PlanState::Detached, true, true, true, false, words});
    GC_CHECK(both.outcome == CompileGuardOutcome::NeedsConfirmation);
    GC_CHECK(both.message == "Compiling replaces the notes you edited by hand since the plan was last compiled, and drops the words fitted to the "
                             "melody (Lead: \"'la-la\"). The current version stays in the history with these words (Undo returns to it). Press Apply "
                             "again to compile.");
    GC_CHECK(compileGuard({PlanState::Attached, true, true, true, true, words}).outcome == CompileGuardOutcome::Allowed);
    GC_CHECK(compileGuard({PlanState::Attached, true, false, true, true, words}).outcome == CompileGuardOutcome::Refused);
    GC_CHECK(compileGuard({PlanState::Attached, true, true, false, true, words}).outcome == CompileGuardOutcome::Refused);
    // Without words the texts are the ones of before.
    GC_CHECK(compileGuard({PlanState::Detached, true, true, true, false}).message ==
             "Compiling replaces the notes you edited by hand since the plan was last compiled. The current version stays in the history (Undo returns "
             "to it). Press Apply again to compile.");

    // Keys: each input changes the key.
    std::set<std::string> keys{confirmationKey("rev-a", "tok-1", 1), confirmationKey("rev-b", "tok-1", 1), confirmationKey("rev-a", "tok-2", 1),
                               confirmationKey("rev-a", "tok-1", 2)};
    GC_CHECK(keys.size() == 4);
    GC_CHECK(confirmationKey("rev-a", "tok-1", 1) == confirmationKey("rev-a", "tok-1", 1));
    GC_CHECK(!confirmationKey("", "", 0).empty());

    std::printf("mgl_compile_guard_check: OK (48 rows: %d allowed, %d confirmations, %d refusals; keys 4/4 distinct)\n", allowed, confirmations,
                refusals);
    return 0;
}
