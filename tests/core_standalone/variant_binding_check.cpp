// MG-1458 (CAP-0137 AC-1): what bound two near-identical variants. A table of 14 planted cases, each from one small
// offline song (Lead, 8 bars of 4 notes; the job's scope is Lead in bars 5-8): 10 constrained near-identical pairs
// (4 lock, 3 range, 3 plan field), 2 unconstrained near-identical pairs and 2 clearly different pairs. At least 9 of
// the 10 must name the planted kind first; unconstrained pairs give the information text with nothing bound; different
// pairs give no entry. One case runs through VariantJobService::binding on a real job of stored variants. Nothing is
// stored by the check; no provider. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/variant_binding.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
constexpr Tick kBar = 1920;

Composition leadSong() {
    Composition c;
    c.title = "Binding";
    c.sections = {{"intro", "intro", 0, 4, 0.4, 0.4, false}, {"verse", "verse", 4, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int b = 0; b < 8; ++b)
        for (int q = 0; q < 4; ++q) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar + q * 480;
            n.duration = 480;
            n.pitch = 60 + (q + b) % 5;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    return c;
}

// Changes `count` notes of the scope (bars 5-8) by one semitone.
Composition varied(const Composition& base, int count) {
    Composition c = base;
    int done = 0;
    for (auto& n : c.tracks[0].notes)
        if (n.start >= 4 * kBar && done < count) {
            n.pitch += 1;
            ++done;
        }
    return c;
}

struct Case {
    std::string name;
    std::string planted;  // lock | range | plan_field | none | different
    std::function<void(BindingInput&)> plant;
};

BindingInput input() {
    BindingInput in;
    in.base = leadSong();
    in.scope = BindingScope{{"Lead"}, 5, 8};
    in.variants = {{1, varied(in.base, 0)}, {2, varied(in.base, 1)}};  // 1 of 16 notes differ: nearly identical
    return in;
}

IntentConstraint range(const std::string& value) {
    IntentConstraint c;
    c.id = "r1";
    c.kind = ConstraintKind::Range;
    c.value = value;
    return c;
}

mgl::TrackStmt planTrack() {
    mgl::TrackStmt t;
    t.name = "Lead";
    return t;
}

std::vector<Case> cases() {
    std::vector<Case> cs;
    cs.push_back({"lock: locked notes", "lock", [](BindingInput& in) {
                      int n = 0;
                      for (auto& note : in.base.tracks[0].notes)
                          if (note.start >= 4 * kBar && n++ < 14) note.locked = true;
                  }});
    cs.push_back({"lock: locked track", "lock", [](BindingInput& in) { in.base.tracks[0].locked = true; }});
    cs.push_back({"lock: region lock", "lock", [](BindingInput& in) {
                      RegionLock l;
                      l.id = "rl1";
                      l.start = 4 * kBar;
                      l.end = 8 * kBar;
                      l.tracks = {in.base.tracks[0].id};
                      l.kinds = kRegionNotes;
                      l.reason = "keep the verse";
                      (void)setRegionLocks(in.base, {l});
                  }});
    cs.push_back({"lock: locked section", "lock", [](BindingInput& in) { in.base.sections[1].locked = true; }});
    cs.push_back({"range: constraint C4-E4", "range", [](BindingInput& in) { in.constraints = {range("Lead C4-E4")}; }});
    cs.push_back({"range: plan register C4-G4", "range", [](BindingInput& in) {
                      mgl::Document d;
                      auto t = planTrack();
                      t.registerLow = "C4";
                      t.registerHigh = "G4";
                      d.tracks.push_back(t);
                      in.plan = d;
                  }});
    cs.push_back({"range: constraint D4-A4", "range", [](BindingInput& in) { in.constraints = {range("Lead D4-A4")}; }});
    cs.push_back({"plan: theme in verse", "plan_field", [](BindingInput& in) {
                      mgl::Document d;
                      auto t = planTrack();
                      mgl::SectionOverride o;
                      o.section = "verse";
                      o.theme = "A";
                      t.overrides.push_back(o);
                      d.tracks.push_back(t);
                      in.plan = d;
                  }});
    cs.push_back({"plan: anchors in verse", "plan_field", [](BindingInput& in) {
                      mgl::Document d;
                      auto t = planTrack();
                      mgl::SectionOverride o;
                      o.section = "verse";
                      o.anchors.push_back(mgl::AnchorStmt{});
                      o.anchors.back().pitch = "E4";
                      t.overrides.push_back(o);
                      d.tracks.push_back(t);
                      in.plan = d;
                  }});
    cs.push_back({"plan: variation 0", "plan_field", [](BindingInput& in) {
                      mgl::Document d;
                      auto t = planTrack();
                      mgl::SectionOverride o;
                      o.section = "verse";
                      o.variation = 0.0;
                      t.overrides.push_back(o);
                      d.tracks.push_back(t);
                      in.plan = d;
                  }});
    cs.push_back({"none: nothing set", "none", [](BindingInput&) {}});
    cs.push_back({"none: wide range, intro theme, few locks", "none", [](BindingInput& in) {
                      in.constraints = {range("Lead C3-C5"), range("Bass C2-D2")};  // wide, and another track
                      mgl::Document d;
                      auto t = planTrack();
                      mgl::SectionOverride o;
                      o.section = "intro";  // outside the scope
                      o.theme = "A";
                      t.overrides.push_back(o);
                      d.tracks.push_back(t);
                      in.plan = d;
                      int n = 0;
                      for (auto& note : in.base.tracks[0].notes)
                          if (note.start >= 4 * kBar && n++ < 7) note.locked = true;  // 7 of 16: below half
                  }});
    cs.push_back({"different: 4 notes", "different", [](BindingInput& in) {
                      in.base.tracks[0].locked = true;
                      in.variants[1].second = varied(in.base, 4);
                  }});
    cs.push_back({"different: half", "different", [](BindingInput& in) {
                      in.constraints = {range("Lead C4-E4")};
                      in.variants[1].second = varied(in.base, 8);
                  }});
    return cs;
}

int tableCheck() {
    int constrained = 0, namedFirst = 0;
    for (const auto& c : cases()) {
        BindingInput in = input();
        c.plant(in);
        const auto pairs = variantBinding(in);
        std::printf("%-40s %s\n", c.name.c_str(), pairs.empty() ? "(not nearly identical)" : pairs[0].text().c_str());
        if (c.planted == "different") {
            CHECK(pairs.empty());
            continue;
        }
        CHECK(pairs.size() == 1 && pairs[0].a == 1 && pairs[0].b == 2 && pairs[0].share <= kNearShare);
        if (c.planted == "none") {
            CHECK(pairs[0].bound.empty());
            CHECK(pairs[0].text().find("no lock, plan field or range explains it") != std::string::npos);
            continue;
        }
        ++constrained;
        if (!pairs[0].bound.empty() && pairs[0].bound[0].kind == c.planted) ++namedFirst;
        CHECK(pairs[0].text().find("bound by " + (c.planted == "plan_field" ? std::string("plan field") : c.planted) + " (") != std::string::npos);
    }
    CHECK(constrained == 10);
    std::printf("named the planted kind first: %d of %d\n", namedFirst, constrained);
    CHECK(namedFirst >= 9);
    // The JSON view of one pair.
    BindingInput in = input();
    in.base.tracks[0].locked = true;
    const Json j = nearPairsJson(variantBinding(in));
    CHECK(j.asArray().size() == 1);
    const Json& p0 = j.asArray()[0];
    CHECK(p0["a"].asInt() == 1 && p0["b"].asInt() == 2 && p0["bound"].asArray().size() == 1);
    const Json& b0 = p0["bound"].asArray()[0];
    CHECK(b0["kind"].asString() == "lock" && b0["fromBar"].asInt() == 5 && b0["toBar"].asInt() == 8);
    CHECK(b0["detail"].asString() == "16 of 16 notes in bars 5-8 are locked");
    // Several found: strongest first (lock, plan field, range).
    BindingInput all = input();
    all.base.tracks[0].locked = true;
    all.constraints = {range("Lead C4-E4")};
    mgl::Document d;
    auto t = planTrack();
    t.variation = 0.0;
    d.tracks.push_back(t);
    all.plan = d;
    const auto ap = variantBinding(all);
    CHECK(ap.size() == 1 && ap[0].bound.size() == 3);
    CHECK(ap[0].bound[0].kind == "lock" && ap[0].bound[1].kind == "plan_field" && ap[0].bound[2].kind == "range");
    // The same candidate counts as identical even when the songs given differ.
    BindingInput same = input();
    same.variants[1].second = varied(same.base, 8);
    same.candidates = {{1, "c1"}, {2, "c1"}};
    const auto sp = variantBinding(same);
    CHECK(sp.size() == 1 && sp[0].share == 0.0);
    return 0;
}

// Bars 5-12 task: index 0 adds A then B, index 1 adds B then A, index 2 adds A and C.
VariantGenerator planted() {
    return [](const VariantWork& w) -> Result<VariantProduct> {
        const Tick bar5 = 4 * mgtest::kModeBar;
        const NoteAdd a{"Bass", 41, bar5 + 240, 240, 90}, b{"Bass", 45, bar5 + 240, 240, 90}, c{"Bass", 47, bar5 + mgtest::kModeBar + 480, 240, 90};
        NotePatch p;
        if (w.index == 0) p.add = {a, b};
        else if (w.index == 1) p.add = {b, a};
        else p.add = {a, c};
        VariantProduct out;
        out.roleResult = roleResultDocument("planted", {}, p);
        out.tokens = 0;
        return out;
    };
}

// Not in the table: what must not count, and what must.
int edgeCheck() {
    // The same music under other ids (an extra note at the start moves every id) is nearly identical.
    BindingInput ids = input();
    for (auto& n : ids.variants[1].second.tracks[0].notes) n.id += 1;
    CHECK(variantBinding(ids).size() == 1 && variantBinding(ids)[0].share == 1.0 / 16);
    // One of three equal tracks is narrow and has a theme: it does not hold the whole scope together. Two of three do.
    BindingInput many = input();
    many.scope.tracks.clear();
    for (const char* name : {"Pad High", "Bass"}) {
        Track t = many.base.tracks[0];
        t.id = many.base.allocateId();
        t.name = name;
        many.base.tracks.push_back(t);
    }
    many.variants = {{0, many.base}, {1, varied(many.base, 1)}};
    many.constraints = {range("Lead C4-E4")};
    mgl::Document d;
    d.tracks.push_back(planTrack());
    d.tracks.back().theme = "A";
    many.plan = d;
    CHECK(variantBinding(many).size() == 1 && variantBinding(many)[0].bound.empty());
    many.constraints.push_back(range("Pad High C-1-G-1"));  // a name with a space, a pitch below C0
    d.tracks.push_back(planTrack());
    d.tracks.back().name = "Bass";
    d.tracks.back().theme = "B";
    many.plan = d;
    const auto both = variantBinding(many);
    CHECK(both.size() == 1 && both[0].bound.size() == 2 && both[0].bound[0].kind == "plan_field" && both[0].bound[1].kind == "range");
    // The second section with the same name counts too.
    BindingInput again = input();
    again.base.sections[0].label = "verse";
    mgl::Document v;
    v.tracks.push_back(planTrack());
    mgl::SectionOverride o;
    o.section = "verse";
    o.theme = "A";
    v.tracks.back().overrides.push_back(o);
    again.plan = v;
    CHECK(variantBinding(again)[0].bound.size() == 1 && variantBinding(again)[0].bound[0].fromBar == 5);
    // A small difference is not called none.
    NearPair p;
    p.b = 1;
    p.share = 0.002;
    CHECK(p.text().find("less than 1% of notes differ") != std::string::npos);
    return 0;
}

int storedCheck() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "binding", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    VariantJobService jobs(song, sessions, ids, mgtest::StepClock{});
    VariantJobSpec spec;
    spec.task = mgtest::taskId(sessions, sid, "bass@s02");
    spec.count = 3;
    spec.baseSeed = 21;
    spec.tracks = {"Bass"};
    auto job = jobs.request(spec, TaskActor::user());
    CHECK(job.ok());
    CHECK(jobs.run(job.value().id, planted(), TaskActor::user()).ok());
    const std::size_t events = store.read().value()->events(100000).value().size();
    auto bound = jobs.binding(job.value().id);
    CHECK(bound.ok());
    CHECK(store.read().value()->events(100000).value().size() == events);  // stores nothing
    // Index 0 and 1 hold the same music with the note ids swapped; index 2 has one other note of 10 in bars 5-12.
    const auto& bp = bound.value();
    CHECK(bp.size() == 3 && bp[0].a == 0 && bp[0].b == 1 && bp[1].b == 2 && bp[2].a == 1 && bp[2].b == 2);
    CHECK(bp[0].share == 0.0 && bp[1].share == 0.1 && bp[2].share == 0.1 && bp[0].bound.empty());
    CHECK(bp[0].text() == "variants 1 and 2 are nearly identical (0% of notes differ); no lock, plan field or range explains it");  // as the window counts
    std::printf("stored job: %s\n", bp[1].text().c_str());
    return 0;
}
}  // namespace

MG_TEST_MAIN(variant_binding_check) {
    if (tableCheck() || edgeCheck() || storedCheck()) return 1;
    std::printf("variant_binding_check: OK\n");
    return 0;
}
