// MG-1311a (backlog.cap_0025.ac01_mark_retained_new_part_offline_conti): after the person chooses "Continue offline"
// for a task, each candidate of the task is marked Kept (with the provider profile and model it came from) or New
// (offline). A task never continued offline shows no mark; a mock candidate says "(mock)"; switching back to the provider
// keeps marking provider parts as Kept. Planted faults: PF-1 marks without the switch, PF-2 every part marked Kept.
// Qt-free, in-memory workspace, scripted fixtures; no provider call.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "session_mode_fixture.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/continuation_marks.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/task_assignment.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const std::string kProfile = "pp_0123456789abcdef";

Result<StoredCandidate> produce(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& sid, const std::string& key, int pitch,
                                CandidateProvenance prov) {
    auto v = sessions.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    if (!t) return Error{"test.missing", key};
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    const int from = t->region.song ? 1 : t->region.fromBar;
    const int to = t->region.song ? 20 : t->region.toBar;
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, (from - 1) * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 96}};
    auto r = checkNotePatch(base.value().envelope.score, IngestScope::bars(t->record.role, from, to, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", key};
    prov.role = t->record.role;
    return storeIngestedCandidate(song, ws::processIdGenerator(), t->record.id, prov, base.value(), r, ws::UtcTime{1700000000000});
}

// The oracle the planted faults are checked against: no mark without the switch; offline = New, other = Kept.
bool marksHold(const std::vector<ContinuationMark>& marks, bool switched, const std::vector<std::string>& profiles) {
    if (!switched) return marks.empty();
    if (marks.size() != profiles.size()) return false;
    for (std::size_t i = 0; i < marks.size(); ++i)
        if (marks[i].origin != (profiles[i] == "offline" ? PartOrigin::New : PartOrigin::Kept)) return false;
    return true;
}

void run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "marks", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    check(person.edit(mgtest::modeSong(), "seed").ok(), "seed");
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto task = mgtest::taskId(sessions, sid, "bass@s01");
    const auto other = mgtest::taskId(sessions, sid, "bass@s02");
    AssignmentService assignments(store, ids, mgtest::StepClock{});
    auto toProvider = [&](const ws::TaskId& t) {
        auto cur = assignments.current(t);
        if (!cur.ok()) return false;
        TaskAssignment next = cur.value().assignment;
        next.providerProfile = kProfile;
        return assignments.reassign(t, cur.value().version, next, TaskActor::user(), "use the provider").ok();
    };
    check(toProvider(task) && toProvider(other), "both tasks assigned to the provider");
    check(produce(song, sessions, sid, "bass@s01", 43, CandidateProvenance{"", kProfile, "model-x", false}).ok(), "provider candidate stored");
    check(produce(song, sessions, sid, "bass@s02", 44, CandidateProvenance{"", kProfile, "model-x", true}).ok(), "mock candidate on the other task");
    // Before the switch: no marks.
    {
        auto m = continuationMarks(song, task);
        check(m.ok() && m.value().empty(), "before Continue offline: no marks");
    }
    ResumeRouter router(store, ids, mgtest::StepClock{});
    auto sw = router.switchProvider(task, kOfflineProfile, false, ws::Actor::user());
    check(sw.ok(), "Continue offline: " + (sw.ok() ? std::string() : sw.error().code + " " + sw.error().message));
    check(produce(song, sessions, sid, "bass@s01", 45, CandidateProvenance{"", "offline", "", false}).ok(), "offline candidate stored");
    auto marks = continuationMarks(song, task);
    check(marks.ok() && marks.value().size() == 2, "two marks");
    if (marks.ok() && marks.value().size() == 2) {
        check(marks.value()[0].origin == PartOrigin::Kept && marks.value()[0].label == kProfile + " - model-x",
              "the provider part is Kept: '" + marks.value()[0].label + "'");
        check(marks.value()[1].origin == PartOrigin::New && marks.value()[1].label == "offline", "the offline part is New");
        check(marksHold(marks.value(), true, {kProfile, "offline"}), "the marks hold");
        // PF-1: marks shown without the switch are caught.
        check(!marksHold(marks.value(), false, {kProfile, "offline"}), "PF-1 caught: marks without Continue offline");
        // PF-2: every part marked Kept is caught.
        auto allKept = marks.value();
        for (auto& m : allKept) m.origin = PartOrigin::Kept;
        check(!marksHold(allKept, true, {kProfile, "offline"}), "PF-2 caught: the offline part marked Kept");
    }
    // The registry's label is used when the profile is known.
    {
        ai::ProviderProfileRegistry reg;
        ai::ProviderProfile p;
        p.id = kProfile;
        p.kind = ai::ProviderKind::Claude;
        p.origin = "https://api.anthropic.com";
        p.model = "model-x";
        p.label = "Claude work";
        (void)reg.add(p);
        auto named = continuationMarks(song, task, &reg);
        if (named.ok() && !named.value().empty() && reg.find(kProfile))
            check(named.value()[0].label == "Claude work - model-x", "the registry label is shown: '" + named.value()[0].label + "'");
    }
    // A task never continued offline: no marks, even with a mock provider candidate.
    {
        auto m = continuationMarks(song, other);
        check(m.ok() && m.value().empty(), "the other task: no marks");
    }
    // The mock part: continued offline, its label says (mock).
    {
        auto sw2 = router.switchProvider(other, kOfflineProfile, false, ws::Actor::user());
        check(sw2.ok(), "other task continued offline");
        auto m = continuationMarks(song, other);
        check(m.ok() && m.value().size() == 1 && m.value()[0].label.find("(mock)") != std::string::npos, "a mock candidate says (mock)");
    }
    // Switch back to the provider: a third, provider candidate is Kept again.
    {
        auto back = router.switchProvider(task, kProfile, true, ws::Actor::user());
        check(back.ok(), "back to the provider: " + (back.ok() ? std::string() : back.error().code));
        check(produce(song, sessions, sid, "bass@s01", 46, CandidateProvenance{"", kProfile, "model-x", false}).ok(), "third candidate");
        auto m = continuationMarks(song, task);
        check(m.ok() && m.value().size() == 3 && m.value()[2].origin == PartOrigin::Kept, "after switching back: the provider part is Kept");
    }
}
}  // namespace

MG_TEST_MAIN(mg1311_continuation_marks_check) {
    run();
    if (failures) {
        std::printf("mg1311_continuation_marks_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg1311_continuation_marks_check: OK\n");
    return 0;
}
