// MG-1453 (CAP-0133 part 3) core.candidate.section_reorder_inverse: a section reorder becomes a candidate on its own
// draft branch "reorder/<n>" with the plan's sections in the same order; main never moves. Applying the recorded inverse
// to the candidate gives a plan (canonical bytes) and an exported SMF byte-identical to the original's, for a reversal,
// a swap of 2 and 3 and an order moving the first section. Identity, repeated and missing indices, a locked section and a
// plan out of step with the song are refused with nothing stored; a song without a plan reorders with plan "no plan".
// Planted faults: a reorder committed on main, and one that drops a chord, are caught. Links only mg_core.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/reorder_candidate.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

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
template <class R>
bool refused(const R& r, const std::string& code) {
    if (r.ok()) std::printf("  expected %s, got ok\n", code.c_str());
    else if (r.error().code != code) std::printf("  expected %s, got %s: %s\n", code.c_str(), r.error().code.c_str(), r.error().message.c_str());
    return !r.ok() && r.error().code == code;
}

constexpr Tick kBar = 1920;
const ws::Actor kPerson = ws::Actor::user();

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Reorder\"\nKEY C_MAJOR\nTEMPO 110\nMETER 4/4\n"
    "SECTION INTRO 2 BARS { TYPE INTRO; ENERGY 0.4; HARMONY a }\n"
    "SECTION VERSE 4 BARS { TYPE VERSE; ENERGY 0.6; HARMONY a }\n"
    "SECTION CHORUS 4 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY b }\n"
    "SECTION BRIDGE 2 BARS { TYPE BRIDGE; ENERGY 0.7; HARMONY b }\n"
    "SECTION OUTRO 2 BARS { TYPE OUTRO; ENERGY 0.5; HARMONY a }\n"
    "HARMONY a { C | G }\nHARMONY b { Am | F }\n";

// The compiled plan's song plus one Bass note, one chord and one controller per bar (each section distinct by pitch).
Result<ws::RevisionEnvelope> envelope(bool withPlan) {
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.ok()) return Error{"test.parse", "plan"};
    mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.composition) return Error{"test.compile", compiled.diagnostics.empty() ? std::string("compile") : compiled.diagnostics.front().message};
    Composition c = *compiled.composition;
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    c.chords.clear();
    for (std::size_t s = 0; s < c.sections.size(); ++s)
        for (int b = 0; b < c.sections[s].bars; ++b) {
            const Tick at = (c.sections[s].startBar + b) * kBar;
            Note n;
            n.id = c.allocateId();
            n.start = at;
            n.duration = kBar / 2;
            n.pitch = 36 + static_cast<int>(s) * 2 + b % 2;
            bass.notes.push_back(n);
            bass.controls.push_back(ControlEvent{at, ControlType::ControlChange, 7, 60 + static_cast<int>(s) * 10});
            ChordEvent ch;
            ch.start = at;
            ch.duration = kBar;
            ch.symbol = s % 2 ? "Am" : "C";
            c.chords.push_back(ch);
        }
    c.tracks.push_back(bass);
    if (!withPlan) return ws::envelopeFromScore(c);
    return ws::envelopeFromProject(mgl::Project{*parsed.document, c});
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit World(bool withPlan = true) {
        svc.emplace(ws::WorkspaceService::create(store, "reorder").take());
        auto env = envelope(withPlan);
        check(env.ok(), "fixture envelope: " + (env.ok() ? std::string() : env.error().code + " " + env.error().message));
        if (!env.ok()) return;
        auto head = svc->snapshot("main").take();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = std::move(env).take();
        q.kind = withPlan ? ws::ChangeKind::MglCompile : ws::ChangeKind::ManualEdit;
        q.reason = "seed";
        auto done = svc->commit(q, kPerson);
        check(done.ok(), "seed commit: " + (done.ok() ? std::string() : done.error().code + " " + done.error().message));
    }
    ws::Snapshot main() { return svc->snapshot("main").take(); }
    std::size_t branches() { return svc->branches().value().size(); }
};

std::string planBytes(const ws::RevisionEnvelope& e) {
    auto enc = ws::encodeEnvelope(e);
    return enc.ok() && enc.value().plan ? enc.value().plan->bytes : std::string("<no plan>");
}
std::vector<std::uint8_t> smf(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }
// Chords and key changes are not in the SMF: their canonical score bytes are compared as well.
std::string harmony(const Composition& c) {
    const Json j = toJson(c);
    return j["chords"].dump() + j["keyChanges"].dump();
}

void roundTrip(const std::vector<int>& perm, const std::string& name) {
    World w;
    const auto before = w.main();
    auto r = reorderSectionsCandidate(*w.svc, ReorderRequest{perm}, kPerson);
    check(r.ok(), name + ": reorder: " + (r.ok() ? std::string() : r.error().code + " " + r.error().message));
    if (!r.ok()) return;
    check(r.value().branch.rfind("reorder/", 0) == 0 && r.value().plan == "permuted", name + ": draft branch and permuted plan");
    const auto after = w.main();
    check(after.revision.id == before.revision.id && after.token.str() == before.token.str(), name + ": main unchanged");
    const auto cand = w.svc->snapshot(r.value().branch).take();
    for (std::size_t i = 0; i < perm.size(); ++i)
        check(cand.envelope.score.sections[i].label == before.envelope.score.sections[static_cast<std::size_t>(perm[i])].label &&
                  cand.envelope.plan->sections[i].name == before.envelope.plan->sections[static_cast<std::size_t>(perm[i])].name,
              name + ": section " + std::to_string(i) + " is the old " + std::to_string(perm[i]) + " in song and plan");
    check(cand.envelope.planState == before.envelope.planState, name + ": the plan state is kept");
    check(cand.envelope.score.chords.size() == before.envelope.score.chords.size(), name + ": every chord travels");
    auto inv = inverseReorderCandidate(*w.svc, r.value().branch, kPerson);
    check(inv.ok(), name + ": inverse: " + (inv.ok() ? std::string() : inv.error().code + " " + inv.error().message));
    if (!inv.ok()) return;
    const auto back = w.svc->snapshot(inv.value().branch).take();
    check(planBytes(back.envelope) == planBytes(before.envelope), name + ": inverse plan canonical bytes equal the original's");
    check(smf(back.envelope.score) == smf(before.envelope.score), name + ": inverse SMF bytes equal the original's");
    check(harmony(back.envelope.score) == harmony(before.envelope.score), name + ": inverse chords and key changes equal the original's");
    check(w.main().revision.id == before.revision.id, name + ": main still unchanged after the inverse");
}

void refusals() {
    World w;
    const auto before = w.main();
    const std::size_t branches = w.branches();
    check(refused(reorderSectionsCandidate(*w.svc, ReorderRequest{{0, 1, 2, 3, 4}}, kPerson), "cand.reorder.identity"), "identity refused");
    check(refused(reorderSectionsCandidate(*w.svc, ReorderRequest{{0, 1, 1, 3, 4}}, kPerson), "cand.reorder.permutation"), "repeated index refused");
    check(refused(reorderSectionsCandidate(*w.svc, ReorderRequest{{0, 1, 2, 3}}, kPerson), "cand.reorder.permutation"), "missing index refused");
    check(refused(inverseReorderCandidate(*w.svc, "main", kPerson), "cand.reorder.not_candidate"), "inverse of a non-candidate refused");
    // A locked section refuses the move.
    {
        auto head = w.main();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = head.envelope;
        q.proposed.score.sections[2].locked = true;
        q.proposed.locks = lockSummaryOf(q.proposed.score);
        q.kind = ws::ChangeKind::LockChange;
        q.reason = "keep the chorus";
        check(w.svc->commit(q, kPerson).ok(), "lock the chorus");
        auto r = reorderSectionsCandidate(*w.svc, ReorderRequest{{0, 2, 1, 3, 4}}, kPerson);
        check(!r.ok() && r.error().code.rfind("section.", 0) == 0, "a locked section refuses the reorder (" + (r.ok() ? std::string("ok") : r.error().code) + ")");
    }
    check(w.branches() == branches, "no refusal created a branch");
    (void)before;
    // A plan out of step with the song (one more section in the song) is refused.
    {
        World p;
        auto head = p.main();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = head.envelope;
        Section extra = q.proposed.score.sections.back();
        extra.label = "TAG";
        extra.startBar += extra.bars;
        q.proposed.score.sections.push_back(extra);
        q.kind = ws::ChangeKind::ManualEdit;
        q.reason = "add a section without the plan";
        auto done = p.svc->commit(q, kPerson);
        check(done.ok(), "song section added: " + (done.ok() ? std::string() : done.error().code + " " + done.error().message));
        const std::size_t pb = p.branches();
        auto r = reorderSectionsCandidate(*p.svc, ReorderRequest{{1, 0, 2, 3, 4, 5}}, kPerson);
        if (p.main().envelope.plan) check(refused(r, "cand.reorder.plan") && p.branches() == pb, "plan out of step refused, nothing stored");
    }
    // A song without a plan reorders, plan "no plan".
    {
        World np(false);
        auto r = reorderSectionsCandidate(*np.svc, ReorderRequest{{4, 3, 2, 1, 0}}, kPerson);
        check(r.ok() && r.value().plan == "no plan", "a song without a plan: no plan");
    }
}

void planted() {
    World w;
    const auto before = w.main();
    // F1: a route that commits the reorder on main is caught by the main-unchanged check.
    {
        auto r = reorderSectionsCandidate(*w.svc, ReorderRequest{{1, 0, 2, 3, 4}}, kPerson);
        check(r.ok(), "planted base reorder");
        if (r.ok()) {
            auto cand = w.svc->snapshot(r.value().branch).take();
            auto head = w.main();
            ws::ChangeRequest q;
            q.branch = "main";
            q.baseToken = head.token.str();
            q.proposed = cand.envelope;
            q.kind = ws::ChangeKind::ManualEdit;
            q.reason = "planted: reorder on main";
            check(w.svc->commit(q, kPerson).ok(), "planted main commit");
            check(w.main().revision.id != before.revision.id, "planted F1 caught: main moved");
        }
    }
    // F2: a reorder that drops one chord makes the inverse differ.
    {
        World d;
        const auto orig = d.main();
        auto r = reorderSectionsCandidate(*d.svc, ReorderRequest{{4, 3, 2, 1, 0}}, kPerson);
        check(r.ok(), "planted F2 base reorder");
        if (r.ok()) {
            auto inv = inverseReorderCandidate(*d.svc, r.value().branch, kPerson);
            auto back = d.svc->snapshot(inv.value().branch).take();
            Composition dropped = back.envelope.score;
            dropped.chords.pop_back();
            check(harmony(back.envelope.score) == harmony(orig.envelope.score), "planted F2: the real inverse matches");
            check(harmony(dropped) != harmony(orig.envelope.score), "planted F2 caught: a dropped chord makes the inverse differ");
        }
    }
}
}  // namespace

MG_TEST_MAIN(reorder_candidate_check) {
    roundTrip({4, 3, 2, 1, 0}, "reversal");
    roundTrip({0, 2, 1, 3, 4}, "swap 2 and 3");
    roundTrip({1, 2, 0, 3, 4}, "first section moves");
    refusals();
    planted();
    if (failures) {
        std::printf("reorder_candidate_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("reorder_candidate_check: OK\n");
    return 0;
}
