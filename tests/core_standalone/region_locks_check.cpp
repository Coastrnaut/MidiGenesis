// Qt-free region locks check (MG-443): links only mg_core and runs in every preset incl. core-only.
// Model round-trip, validation and limits; the exact-bound matrix (half-open ranges; notes by sounding interval,
// controller events by tick, chords by interval; track scoping; kinds); overlapping locks; removal and change
// exemption; malformed data fails closed; lock summaries without region locks are byte-identical; workspace: agent
// patches touching protected material are refused and those one tick outside are accepted, agents cannot change the
// lock list, the person's lock changes are lock_change versions, workbench candidates are refused, locks survive a
// reopen of the store and restore with versions; .mgproj round-trip; MG-442 adaptation reports region violations.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/arrange/templates.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;  // 4/4, 480 ppq

Composition song() {
    Composition c;
    c.title = "region lock fixture";
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = i == 2 ? "chorus" : "part" + std::to_string(i);
        s.type = i == 2 ? "chorus" : "verse";
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        tr.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        tr.channel = t;
        for (int bar = 0; bar < 16; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = 960;
            n.pitch = (t == 0 ? 60 : 36) + bar;
            tr.notes.push_back(n);
        }
        tr.controls.push_back({4 * B, ControlType::ControlChange, 1, 10});
        c.tracks.push_back(tr);
    }
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * B;
        ch.duration = 4 * B;
        ch.symbol = "C";
        c.chords.push_back(ch);
    }
    return c;
}

RegionLock lock(const char* id, Tick s, Tick e, std::vector<StableId> tracks = {}, std::uint8_t kinds = kRegionAllKinds) {
    RegionLock l;
    l.id = id;
    l.start = s;
    l.end = e;
    l.tracks = std::move(tracks);
    l.kinds = kinds;
    l.reason = "keep this";
    return l;
}

Note* noteAt(Composition& c, std::size_t track, Tick start) {
    for (auto& n : c.tracks[track].notes)
        if (n.start == start) return &n;
    return nullptr;
}

bool violates(const Composition& a, const Composition& b) { return !orch::lockViolations(a, b).empty(); }

}  // namespace

MG_TEST_MAIN(region_locks_check) {
    // ---------------- model ----------------
    {
        Composition c = song();
        const std::string before = toJson(c).dump();
        CHECK(regionLocksOf(c).value().empty());
        CHECK(orch::lockSummaryToJson(orch::lockSummaryOf(c)).dump().find("regions") == std::string::npos);
        CHECK(setRegionLocks(c, {}).ok() && toJson(c).dump() == before);  // no key written when empty
        RegionLock bad = lock("rl1", 10, 10);
        CHECK(validateRegionLock(bad).error().code == "region.bad_range");
        bad = lock("x1", 0, 10);
        CHECK(validateRegionLock(bad).error().code == "region.bad_id");
        bad = lock("rl1", 0, 10, {}, 0);
        CHECK(validateRegionLock(bad).error().code == "region.bad_kinds");
        bad = lock("rl1", 0, 10);
        bad.reason = "";
        CHECK(validateRegionLock(bad).error().code == "region.bad_reason");
        bad.reason = std::string(201, 'a');
        CHECK(validateRegionLock(bad).error().code == "region.bad_reason");
        bad.reason = "tab\there";
        CHECK(validateRegionLock(bad).error().code == "region.bad_reason");
        bad = lock("rl1", 0, kMaxRegionLockTick + 1);
        CHECK(validateRegionLock(bad).error().code == "region.bad_range");
        bad = lock("rl1", 0, 10, {3, 2});
        CHECK(validateRegionLock(bad).error().code == "region.bad_tracks");
        CHECK(setRegionLocks(c, {lock("rl2", 0, 10), lock("rl2", 5, 9)}).error().code == "region.duplicate");
        std::vector<RegionLock> many;
        for (int i = 1; i <= 257; ++i) many.push_back(lock(("rl" + std::to_string(i)).c_str(), 0, 10));
        CHECK(setRegionLocks(c, many).error().code == "region.too_many");
        CHECK(toJson(c).dump() == before);
        CHECK(setRegionLocks(c, {lock("rl10", 0, 10), lock("rl2", 5, 9, {2}, kRegionChords)}).ok());
        auto back = regionLocksOf(c).value();
        CHECK(back.size() == 2 && back[0].id == "rl2" && back[1].id == "rl10" && back[0].tracks == std::vector<StableId>{2} &&
              back[0].kinds == kRegionChords);
        CHECK(nextRegionLockId(back) == "rl11");
        CHECK(orch::lockSummaryOf(c).regions.size() == 2);
        CHECK(orch::lockSummaryToJson(orch::lockSummaryOf(c)).dump().find("regions") != std::string::npos);
        // .mgproj round-trip
        const auto dir = std::filesystem::temp_directory_path() / ("mg443_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const mgtest::TempGuard tempGuard(dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
        std::filesystem::create_directories(dir);
        const std::string p = (dir / "s.mgproj").string();
        CHECK(saveProject(p, c).ok());
        CHECK(regionLocksOf(loadProject(p).value()).value() == back);
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }

    // ---------------- exact bounds (SC-001) ----------------
    {
        Composition base = song();
        const StableId lead = base.tracks[0].id;
        // Lead, bars 5..8 (ticks [4B, 8B)), notes only.
        CHECK(setRegionLocks(base, {lock("rl1", 4 * B, 8 * B, {lead}, kRegionNotes)}).ok());
        auto edit = [&](auto fn) { Composition x = base; fn(x); return x; };
        // note starting inside: protected
        CHECK(violates(base, edit([&](Composition& x) { noteAt(x, 0, 5 * B)->pitch += 1; })));
        // first tick of the range
        CHECK(violates(base, edit([&](Composition& x) { noteAt(x, 0, 4 * B)->velocity = 1; })));
        // note at bar 4 ends at 3B+960 < 4B: free
        CHECK(!violates(base, edit([&](Composition& x) { noteAt(x, 0, 3 * B)->pitch += 1; })));
        // note ending exactly at start: free; one tick longer: protected (sounds into the range)
        CHECK(!violates(base, edit([&](Composition& x) { noteAt(x, 0, 3 * B)->duration = B; })));
        CHECK(violates(base, edit([&](Composition& x) { noteAt(x, 0, 3 * B)->duration = B + 1; })));
        // note starting exactly at end: free; at end - 1: protected
        CHECK(!violates(base, edit([&](Composition& x) { noteAt(x, 0, 8 * B)->pitch += 1; })));
        CHECK(violates(base, edit([&](Composition& x) {
            Note n;
            n.id = x.allocateId();
            n.start = 8 * B - 1;
            n.duration = 1;
            x.tracks[0].notes.push_back(n);
        })));
        // adding a note inside, removing one inside, moving one out
        CHECK(violates(base, edit([&](Composition& x) {
            Note n;
            n.id = x.allocateId();
            n.start = 6 * B + 3;
            n.duration = 10;
            x.tracks[0].notes.push_back(n);
        })));
        CHECK(violates(base, edit([&](Composition& x) { x.tracks[0].notes.erase(x.tracks[0].notes.begin() + 6); })));
        CHECK(violates(base, edit([&](Composition& x) { noteAt(x, 0, 6 * B)->start = 9 * B; })));
        // other track and other kinds: free (notes-only lock on the lead)
        CHECK(!violates(base, edit([&](Composition& x) { noteAt(x, 1, 5 * B)->pitch += 1; })));
        CHECK(!violates(base, edit([&](Composition& x) { x.chords[1].symbol = "Dm"; })));
        CHECK(!violates(base, edit([&](Composition& x) { x.tracks[0].controls[0].b = 99; })));
        // locking a single note inside is not a material change
        CHECK(orch::lockViolations(base, edit([&](Composition& x) { noteAt(x, 0, 5 * B)->locked = true; })).empty());
        // removing the track that holds protected material
        CHECK(violates(base, edit([&](Composition& x) { x.tracks.erase(x.tracks.begin()); })));
        // the violation names the lock and the explanation carries the reason
        auto v = orch::lockViolations(base, edit([&](Composition& x) { noteAt(x, 0, 5 * B)->pitch += 1; }));
        CHECK(v.size() == 1 && v[0] == "region:rl1");
        CHECK(explainViolations(base, v).find("keep this") != std::string::npos);
        CHECK(explainViolations(base, v).find("bars 5.1-8.4") != std::string::npos);
    }
    {
        // controls by tick, chords by interval, all tracks
        Composition base = song();
        CHECK(setRegionLocks(base, {lock("rl1", 4 * B, 8 * B, {}, kRegionControls), lock("rl2", 8 * B, 8 * B + 1, {}, kRegionChords)}).ok());
        auto edit = [&](auto fn) { Composition x = base; fn(x); return x; };
        CHECK(violates(base, edit([&](Composition& x) { x.tracks[1].controls[0].b = 1; })));  // tick == start
        CHECK(!violates(base, edit([&](Composition& x) { x.tracks[1].controls.push_back({8 * B, ControlType::ControlChange, 7, 1}); })));  // tick == end
        CHECK(violates(base, edit([&](Composition& x) { x.tracks[1].controls.push_back({8 * B - 1, ControlType::ControlChange, 7, 1}); })));
        CHECK(violates(base, edit([&](Composition& x) { x.chords[2].symbol = "F"; })));   // chord 2 starts at 8B
        CHECK(!violates(base, edit([&](Composition& x) { x.chords[1].symbol = "F"; })));  // chord 1 ends at 8B
        CHECK(!violates(base, edit([&](Composition& x) { noteAt(x, 0, 5 * B)->pitch += 1; })));  // notes not protected
        // overlapping locks: both reported
        Composition o = base;
        CHECK(setRegionLocks(o, {lock("rl1", 0, 16 * B), lock("rl2", 4 * B, 8 * B, {}, kRegionNotes)}).ok());
        auto vv = orch::lockViolations(o, [&] { Composition x = o; noteAt(x, 0, 5 * B)->pitch += 1; return x; }());
        CHECK(vv.size() == 2);
    }
    {
        // exemption: removing or changing a lock in the same version (the person's lock change)
        Composition base = song();
        CHECK(setRegionLocks(base, {lock("rl1", 4 * B, 8 * B)}).ok());
        Composition after = base;
        CHECK(removeRegionLock(after, "rl1").ok());
        noteAt(after, 0, 5 * B)->pitch += 1;
        const auto bk = orch::lockSummaryOf(base).regions;
        CHECK(bk.size() == 1);
        CHECK(orch::lockViolations(base, after, {"region:" + bk[0]}).empty());
        CHECK(!orch::lockViolations(base, after).empty());
        CHECK(removeRegionLock(after, "rl1").error().code == "region.unknown");
    }
    {
        // malformed stored value: fail closed; repair accepted
        Composition base = song();
        base.metadata[kRegionLocksKey] = "[{\"id\":\"rl1\"";
        CHECK(regionLocksOf(base).error().code == "region.malformed");
        Composition x = base;
        x.tracks[0].notes[0].pitch += 1;
        CHECK(orch::lockViolations(base, x) == std::vector<std::string>{"region:malformed"});
        Composition repaired = base;
        CHECK(removeRegionLock(repaired, "malformed").ok());
        CHECK(orch::lockViolations(base, repaired).empty());
        CHECK(orch::lockSummaryOf(base).regions.size() == 1 && orch::lockSummaryOf(base).regions[0].rfind("malformed#", 0) == 0);
    }

    // ---------------- person operations (US1) ----------------
    {
        Composition c = song();
        RegionLockRequest r;
        r.scope = RegionScope::Section;
        r.section = 2;
        r.reason = "final chorus";
        CHECK(addRegionLock(c, r).ok());
        auto l = regionLocksOf(c).value();
        CHECK(l.size() == 1 && l[0].id == "rl1" && l[0].start == 8 * B && l[0].end == 12 * B && l[0].tracks.empty() && l[0].kinds == kRegionAllKinds &&
              l[0].scope == "section");
        r.scope = RegionScope::Note;
        r.startBar = 0;
        r.endBar = 2;
        r.tracks = {c.tracks[1].id};
        r.reason = "bass intro";
        CHECK(addRegionLock(c, r).ok());
        r.tracks.clear();
        CHECK(addRegionLock(c, r).error().code == "region.bad_tracks");
        r.scope = RegionScope::Chord;
        r.reason = "";
        CHECK(addRegionLock(c, r).error().code == "region.bad_reason");
        r.reason = "harmony";
        CHECK(addRegionLock(c, r).ok());
        r.scope = RegionScope::Range;
        r.startBar = 3;
        r.endBar = 3;
        CHECK(addRegionLock(c, r).error().code == "region.bad_range");
        l = regionLocksOf(c).value();
        CHECK(l.size() == 3 && l[1].kinds == kRegionNotes && l[2].kinds == kRegionChords && l[2].id == "rl3");
        CHECK(regionLockText(c, l[1]).find("tracks bass") != std::string::npos);
        // locks never change music
        Composition plain = song();
        Composition withLocks = c;
        withLocks.metadata.erase(kRegionLocksKey);
        CHECK(toJson(withLocks).dump() == toJson(plain).dump());
    }

    // ---------------- workspace: AI bounds, person-only, durable (US2, US3) ----------------
    {
        ws::MemoryWorkspaceStore store;
        std::optional<ws::WorkspaceService> svc;
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        auto person = ws::DocumentBridge::attach(*svc).take();
        CHECK(person.edit(song(), "seed").ok());
        Composition locked = person.score();
        RegionLockRequest r;
        r.scope = RegionScope::Track;
        r.startBar = 4;
        r.endBar = 8;
        r.tracks = {locked.tracks[0].id};
        r.reason = "approved melody";
        CHECK(addRegionLock(locked, r).ok());
        auto c1 = person.edit(locked, "lock bars 5-8 of the lead");
        CHECK(c1.ok());
        auto head = svc->snapshot("main").take();
        CHECK(head.envelope.locks.regions.size() == 1);
        // an agent proposal on a draft branch
        auto agent = ws::Actor::agent("melody");
        auto branch = svc->createBranch("draft/melody", ws::BranchKind::Draft, head.revision.id.str(), agent).take();
        auto propose = [&](Composition score) {
            ws::ChangeRequest req;
            req.branch = branch.name;
            req.baseToken = svc->snapshot(branch.name).value().token.str();
            req.proposed = ws::envelopeWithScore(svc->snapshot(branch.name).value().envelope, std::move(score), "agent").take();
            req.kind = ws::ChangeKind::AgentPatch;
            req.reason = "agent proposal";
            return svc->commit(req, agent);
        };
        Composition inside = head.envelope.score;
        noteAt(inside, 0, 6 * B)->pitch += 2;
        auto ri = propose(inside);
        CHECK(!ri.ok() && ri.error().code == "ws.service.locked" && ri.error().message.find("region:rl1") != std::string::npos);
        CHECK(ri.error().message.find("region:rl1 (reason: approved melody)") != std::string::npos);  // T012
        Composition edgeOut = head.envelope.score;
        noteAt(edgeOut, 0, 3 * B)->duration = B;  // ends exactly at the region start
        noteAt(edgeOut, 0, 8 * B)->pitch += 2;    // starts exactly at the region end
        noteAt(edgeOut, 1, 6 * B)->pitch += 2;    // other track
        auto ro = propose(edgeOut);
        if (!ro.ok()) { std::fprintf(stderr, "%s %s\n", ro.error().code.c_str(), ro.error().message.c_str()); return 1; }
        Composition sneaky = svc->snapshot(branch.name).value().envelope.score;
        CHECK(removeRegionLock(sneaky, "rl1").ok());
        auto rs = propose(sneaky);
        CHECK(!rs.ok() && rs.error().code == "ws.service.not_permitted");
        // workbench / composer / assistant path: saveCandidate refuses before creating a branch
        const std::size_t nb = svc->branches().value().size();
        auto cand = ws::envelopeWithScore(head.envelope, inside, "candidate").take();
        auto sc = ws::saveCandidate(*svc, head, "workbench/test", cand, "workbench", "test");
        CHECK(!sc.ok() && sc.error().code == "ws.service.locked");
        CHECK(svc->branches().value().size() == nb);
        // MG-442 arrangement adaptation sees the region lock
        auto ad = adaptToTemplate(head.envelope.score, gen::arrangementTemplates().front()).take();
        bool regionSeen = false;
        for (const auto& x : ad.lockViolations) regionSeen = regionSeen || x == "region:rl1";
        CHECK(regionSeen);
        // the person cannot edit protected material without unlocking (attached rule)
        CHECK(!person.edit(inside, "edit inside").ok());
        // durability: a new service on the same store sees the lock; restore of the pre-lock version removes it
        svc.reset();
        svc.emplace(ws::WorkspaceService::open(store).take());
        auto reopened = svc->snapshot("main").take();
        CHECK(regionLocksOf(reopened.envelope.score).value().size() == 1);
        CHECK(regionLocksOf(reopened.envelope.score).value()[0].reason == "approved melody");
        auto hist2 = svc->history("main", 10).take();
        CHECK(hist2.size() >= 2);
        const auto preLock = hist2[1];  // the seed version
        auto rr = svc->restore("main", reopened.token.str(), preLock.record.id.str(), ws::ChangeKind::Restore, "restore", ws::Actor::user());
        CHECK(rr.ok());
        CHECK(regionLocksOf(svc->snapshot("main").value().envelope.score).value().empty());
        // agents cannot restore lock changes either
        auto ra = svc->restore("main", svc->snapshot("main").value().token.str(), reopened.revision.id.str(), ws::ChangeKind::Restore, "x", agent);
        CHECK(!ra.ok());
    }

    std::printf("region_locks_check: OK\n");
    return 0;
}
