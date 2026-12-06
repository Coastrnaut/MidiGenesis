// MG-758 (R6-091) core.r6_auto_loop_recheck: the full re-check guards every staged revision (C06-R2). A candidate
// that breaks the satisfied brief tempo is refused with orch.recheck.broken naming brief.tempo and nothing is staged;
// a candidate that breaks a satisfied located constraint is refused naming located.01; a regressing candidate (worse on
// the lexicographic objective, no satisfied check broken) is not selected (not_better); a candidate over the declared
// recurrence ceiling is refused with orch.auto.loop.recurrence; in an ordinary run every staged revision keeps every
// hard check its predecessor satisfied.
//   mg_core_tests r6_auto_loop_recheck_check ROOT
// mg_core only (Qt-free), offline.
#include "mg_test_main.h"

#include <map>

#include "auto_loop_common.h"

using namespace autoloop;

namespace {

// Repair steps that produced a candidate (a refused transaction produces none).
int candidates(const LoopRun& r) {
    int n = 0;
    for (const auto& s : r.steps)
        if (s.kind == "repair" && s.code.empty()) ++n;
    return n;
}

int countSteps(const LoopRun& r, const std::string& kind, const std::string& code) {
    int n = 0;
    for (const auto& s : r.steps)
        if (s.kind == kind && s.code == code) ++n;
    return n;
}

std::optional<std::pair<Tick, Tick>> ticks(const mgl::Document& plan, int from, int to) {
    auto tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return std::nullopt;
    auto a = tl.timeline->barStart(from), b = tl.timeline->barStart(to + 1);
    if (!a.ok() || !b.ok()) return std::nullopt;
    return std::make_pair(a.value(), b.value());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_loop_recheck_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_loop_recheck_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    const LocatedCase& c = cases.front();
    const LocatedConstraint& lc = c.constraint;

    {  // a candidate that moves the satisfied tempo is refused; the draft keeps the iteration-0 revision
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.maxIterations = 3;
        o.candidateHook = [](mgl::Project& p, int) { p.score.timeMap.setTempo(0, p.score.timeMap.bpmAt(0) + 30.0); };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(candidates(r) >= 1 && countSteps(r, "recheck", kRecheckBrokenCode) == candidates(r));
        for (const auto& s : r.steps)
            if (s.kind == "recheck") CHECK(s.reason.find("brief.tempo") != std::string::npos);
        CHECK(r.staged.size() == 1 && w.draftRevision() == r.staged.front());
        CHECK(r.outcome == "max_iterations");
        std::printf("tempo-breaking candidates: %d refused by the re-check, draft kept\n", countSteps(r, "recheck", kRecheckBrokenCode));
    }
    {  // a candidate that breaks a satisfied located constraint is refused
        auto parsed = mgl::parseText(c.song.text);
        CHECK(parsed.ok());
        auto r1 = mgl::compile(*parsed.document, mgl::CompileOptions{});
        CHECK(r1.ok());
        auto span = ticks(*parsed.document, lc.fromBar, lc.toBar);
        CHECK(span.has_value());
        std::string other;
        int count = 0;
        for (const auto& t : r1.composition->tracks) {
            if (t.name == lc.track || !other.empty()) continue;
            int n = 0;
            for (const auto& note : t.notes)
                if (note.start >= span->first && note.start < span->second) ++n;
            if (n > 0) {
                other = t.name;
                count = n;
            }
        }
        CHECK(!other.empty());
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located.push_back(LocatedConstraint{other, lc.fromBar, lc.toBar, "note_count", 127, count, count});
        o.maxIterations = 2;
        o.candidateHook = [&](mgl::Project& p, int) {
            for (auto& t : p.score.tracks) {
                if (t.name != other) continue;
                for (auto it = t.notes.begin(); it != t.notes.end(); ++it)
                    if (it->start >= span->first && it->start < span->second) {
                        t.notes.erase(it);
                        break;
                    }
            }
        };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(candidates(r) >= 1 && countSteps(r, "recheck", kRecheckBrokenCode) == candidates(r));
        for (const auto& s : r.steps)
            if (s.kind == "recheck") CHECK(s.reason.find("located.01") != std::string::npos);
        CHECK(r.staged.size() == 1);
    }
    {  // a regressing candidate (located track an octave up in the span: same pitch classes, more notes over the bound)
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.maxIterations = 2;
        auto parsed = mgl::parseText(c.song.text);
        auto span = ticks(*parsed.document, lc.fromBar, lc.toBar);
        o.candidateHook = [&](mgl::Project& p, int) {
            for (auto& t : p.score.tracks)
                if (t.name == lc.track)
                    for (auto& n : t.notes)
                        if (n.start >= span->first && n.start < span->second) n.pitch = std::min(127, n.pitch + 12);
        };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(candidates(r) >= 1 && countSteps(r, "select", "not_better") == candidates(r));
        CHECK(r.staged.size() == 1 && r.outcome == "max_iterations");
    }
    {  // recurrence ceiling 0: the starting point is staged with the finding recorded; flagged candidates are refused
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.recurrenceCeiling = 0.0;
        o.maxIterations = 3;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(r.final.recurrenceKnown && r.final.recurrence > 0.0);
        CHECK(r.steps[2].kind == "check" && r.steps[2].code == kLoopRecurrenceCode);
        CHECK(countSteps(r, "recheck", kLoopRecurrenceCode) >= 1);
        CHECK(r.staged.size() == 1);
    }
    {  // an ordinary run: every staged revision keeps every hard check its predecessor satisfied
        World w;
        CHECK(w.ok);
        auto run = w.loop->run(w.session, frozenOptions(c));
        CHECK(run.ok());
        const LoopRun& r = run.value();
        std::map<std::string, Json> evals;
        for (const auto& s : r.steps)
            if (s.kind == "check") evals[s.revisionIn] = s.evaluation;
        for (std::size_t k = 1; k < r.staged.size(); ++k) {
            const Json& before = evals[r.staged[k - 1]];
            const Json& after = evals[r.staged[k]];
            for (const auto& cb : before["checks"].asArray()) {
                if (!cb["satisfied"].asBool()) continue;
                bool kept = false;
                for (const auto& ca : after["checks"].asArray())
                    if (ca["id"].asString() == cb["id"].asString()) kept = ca["satisfied"].asBool();
                CHECK(kept);
            }
        }
        std::printf("ordinary run: %zu staged revisions, every satisfied check kept\n", r.staged.size());
    }
    std::printf("r6_auto_loop_recheck_check: OK\n");
    return 0;
}
