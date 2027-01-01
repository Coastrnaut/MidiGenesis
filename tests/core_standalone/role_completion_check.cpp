// MG-3013 (specs/3013-mg-3013-cap-provenance-audit-proposal-screen-eng): Qt-free check of the role completion rule and
// its words. Planted inputs: a role skipped by the step budget (PF-1), a cut-off last answer (PF-4), a cancelled run,
// a role that proposed nothing, a fallback, an empty run order, and the role cell text of an empty role.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/coordinator.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::orch;

const std::vector<std::string> kOrder{"form_architect", "bass_specialist", "drum_specialist"};

SessionUsage allStarted() {
    SessionUsage u;
    u.startedRoles = kOrder;
    return u;
}
RoleOutcome outcome(const std::string& role, int truncated, bool fallback = false) {
    RoleOutcome o;
    o.role = role;
    o.stage = "specialists";
    o.source = fallback ? "offline" : "model";
    o.truncatedResponses = truncated;
    o.fallback = fallback;
    return o;
}
const RoleCompletion* find(const std::vector<RoleCompletion>& v, const std::string& role) {
    for (const auto& c : v)
        if (c.role == role) return &c;
    return nullptr;
}

int checkAllFinished() {
    const auto c = roleCompletions(kOrder, allStarted(), {outcome("form_architect", 0), outcome("bass_specialist", 0)},
                                   SessionStatus::Completed);
    CHECK(c.size() == 3);
    for (const auto& r : c) CHECK(r.finished && r.reason.empty());  // drum_specialist proposed nothing: finished
    CHECK(roleCompletionText(c) == "All roles finished.");
    return 0;
}

int checkBudgetSkip() {  // PF-1: a budget-skipped role is never finished
    SessionUsage u;
    u.startedRoles = {"form_architect", "bass_specialist"};
    u.skippedRoles = {"drum_specialist"};
    const auto c = roleCompletions(kOrder, u, {}, SessionStatus::BudgetExhausted);
    const RoleCompletion* d = find(c, "drum_specialist");
    CHECK(d && !d->finished && d->reason == "step_budget");
    CHECK(roleCompletionText(c) == "Not finished: drum_specialist (skipped: the step budget ran out).");
    return 0;
}

int checkCancelled() {
    SessionUsage u;
    u.startedRoles = {"form_architect"};
    const auto c = roleCompletions(kOrder, u, {outcome("form_architect", 0)}, SessionStatus::Cancelled);
    CHECK(c[0].finished);
    CHECK(!c[1].finished && c[1].reason == "not_started" && !c[2].finished && c[2].reason == "not_started");
    CHECK(roleCompletionText(c) == "Not finished: bass_specialist (not started), drum_specialist (not started).");
    // cancelled during the last role: its turn came, but it gave no answer
    SessionUsage last = allStarted();
    last.stoppedRole = "drum_specialist";
    CHECK(roleCompletionText(roleCompletions(kOrder, last, {}, SessionStatus::Cancelled)) ==
          "Not finished: drum_specialist (stopped before it finished).");
    // the same roles in a completed session are not "not started" (their turn may have come with nothing to do)
    const auto done = roleCompletions(kOrder, u, {}, SessionStatus::Completed);
    CHECK(done[1].finished && done[2].finished);
    return 0;
}

int checkCutOff() {  // PF-4: a cut-off last answer is not finished; an earlier cut answer replaced by a full one is
    const auto cut = roleCompletions(kOrder, allStarted(), {outcome("bass_specialist", 0), outcome("bass_specialist", 1)},
                                     SessionStatus::Completed);
    CHECK(!cut[1].finished && cut[1].reason == "answer_cut_off");
    CHECK(roleCompletionText(cut) == "Not finished: bass_specialist (answer cut off).");
    const auto replaced = roleCompletions(kOrder, allStarted(), {outcome("bass_specialist", 1), outcome("bass_specialist", 0)},
                                          SessionStatus::Completed);
    CHECK(replaced[1].finished);
    // One step asks two reviewers: the full answer of the second does not replace the cut one of the first, and it is the
    // step's role that is named, not a reviewer that is a role of the session too.
    RoleOutcome first = outcome("bass_specialist", 1), second = outcome("drum_specialist", 0);
    first.step = second.step = "form_architect";
    const auto two = roleCompletions(kOrder, allStarted(), {first, second, outcome("bass_specialist", 0)}, SessionStatus::Completed);
    CHECK(!two[0].finished && two[0].reason == "answer_cut_off" && two[1].finished && two[2].finished);
    return 0;
}

int checkFallbackAndEmpty() {
    const auto c = roleCompletions(kOrder, allStarted(), {outcome("drum_specialist", 0, true)}, SessionStatus::Completed);
    CHECK(c[2].finished);  // fell back offline: finished offline
    CHECK(roleCompletions({}, SessionUsage{}, {}, SessionStatus::Completed).empty());
    CHECK(roleCompletionText({}).empty());  // a plan-only session shows no roles line
    CHECK(roleCellText("", true) == "person");
    CHECK(roleCellText("", false) == "role not recorded");
    CHECK(roleCellText("bass_specialist", false) == "bass_specialist");
    return 0;
}

}  // namespace

MG_TEST_MAIN(role_completion_core_check) {
    int fails = checkAllFinished() + checkBudgetSkip() + checkCancelled() + checkCutOff() + checkFallbackAndEmpty();
    if (fails) {
        std::fprintf(stderr, "role_completion_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("role_completion_check: OK\n");
    return 0;
}
