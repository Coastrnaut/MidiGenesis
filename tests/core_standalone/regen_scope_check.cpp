// Qt-free scoped regeneration check (MG-1059, the refactor plan F14-a): links only mg_core.
// AC01: regenerating bars 5-8 of Lead, Bass and Drums keeps every note outside the scope, every note-locked note, every
// note under a notes-kind region lock and every note of a locked section exactly; unselected tracks, chords and metadata
// stay byte-identical; a planted one-tick change outside the scope and a planted change of a locked note are refused
// with the MG-1054 location text. A locked track and an unreadable region-lock value are refused before any change.
// AC02: the collision and clip rule against a hand-written table (retained notes never change; a fresh note is
// shortened when >= 30 ticks remain, else left out; fresh-fresh the later onset yields; clip at the scope end).
// AC03: a proposal made before another commit is refused as stale (head unchanged, message offers regenerating), a
// proposal on the current head is accepted, and a result changing a note outside the scope is refused by the
// workspace's declared-scope check with nothing stored.
// AC05: equal inputs give equal results and event hashes; a different seed gives a diversity count (no ranking); an
// unknown recorded engine is refused (named), an empty engine resolves to the role default, an explicit unknown keeps
// regen.unknown_strategy, and a failing later track leaves the input unchanged (atomic).
// With "--write DIR" it also writes base.mid, result.mid and planted.mid for the oracle driver (RegenScopeOracle.cmake).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/scoped_accept.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::midi;
constexpr Tick kBar = 1920;
constexpr Tick kA = 4 * kBar, kB = 8 * kBar;  // scope bars 5-8 (0-based 4..8)

Note mk(Composition& c, Tick start, Tick dur, int pitch, int vel, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    n.locked = locked;
    return n;
}

// The fixture of boundary_golden.txt.
Composition fixture() {
    Composition c;
    c.title = "regen scope";
    c.sections = {{"intro", "intro", 0, 4, 0.5, 0.5, false}, {"verse", "verse", 4, 2, 0.5, 0.5, false},
                  {"bridge", "bridge", 6, 1, 0.5, 0.5, true}, {"chorus", "chorus", 7, 5, 0.5, 0.5, false}};
    for (int b = 0; b < 12; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        if (b == 5) { ch.symbol = "G"; ch.roman = "V"; ch.root = 7; ch.pitchClasses = {7, 11, 2}; ch.locked = true; }
        else { ch.symbol = "C"; ch.roman = "I"; ch.root = 0; ch.pitchClasses = {0, 4, 7}; }
        c.chords.push_back(ch);
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 73;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.program = 33; bass.engine = "bass_root_fifth";
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = 9; drums.engine = "drums_rock";
    Track pad; pad.id = c.allocateId(); pad.name = "Pad"; pad.role = TrackRole::Pad; pad.channel = 2; pad.program = 89;
    for (int b = 0; b < 4; ++b) lead.notes.push_back(mk(c, b * kBar, 480, 60 + b, 90));
    lead.notes.push_back(mk(c, 7440, 960, 67, 90));          // crossing into the scope
    lead.notes.push_back(mk(c, 7680, 480, 69, 90));          // in scope, replaced
    lead.notes.push_back(mk(c, 8640, 480, 74, 90, true));    // note-locked
    lead.notes.push_back(mk(c, 9600, 480, 76, 90));          // region lock rl1
    lead.notes.push_back(mk(c, 10560, 960, 77, 90));         // region lock rl1
    lead.notes.push_back(mk(c, 12480, 480, 79, 90));         // locked section bridge
    lead.notes.push_back(mk(c, 13440, 480, 71, 90));         // in scope, replaced
    lead.notes.push_back(mk(c, 15360, 480, 72, 90));         // at the scope end
    lead.notes.push_back(mk(c, 17280, 480, 72, 90));
    for (int b = 0; b < 12; ++b) bass.notes.push_back(mk(c, b * kBar, 960, b == 8 ? 43 : 40, 100, b == 4));
    for (int b = 0; b < 12; ++b)
        for (int q = 0; q < 4; ++q) drums.notes.push_back(mk(c, b * kBar + q * 480, 120, 36, 100));
    for (int b = 0; b < 12; ++b)
        for (int p : {60, 64, 67}) pad.notes.push_back(mk(c, b * kBar, kBar, p, 70));
    c.tracks = {lead, bass, drums, pad};
    RegionLock rl;
    rl.id = "rl1"; rl.start = 5 * kBar; rl.end = 6 * kBar; rl.tracks = {c.tracks[0].id}; rl.kinds = kRegionNotes;
    rl.reason = "approved melody";
    if (!setRegionLocks(c, {rl})) std::fprintf(stderr, "region lock not set\n");
    return c;
}

edit::RegenSpec spec(const Composition& c, std::uint64_t seed) {
    edit::RegenSpec s;
    s.tracks = {c.tracks[0].id, c.tracks[1].id, c.tracks[2].id};
    s.startBar = 4;
    s.endBar = 8;
    s.seed = seed;
    return s;
}

bool sameNote(const Note& a, const Note& b) { return a == b; }
bool hasNote(const Track& t, const Note& n) {
    return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& x) { return sameNote(x, n); });
}

int ac01(const Composition& base, Composition& result) {
    result = base;
    auto rep = edit::regenerateRegion(result, spec(base, 7));
    if (!rep) std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str());
    CHECK(rep.ok());
    const auto& r = rep.value();
    CHECK(r.scope.begin == kA && r.scope.end == kB);
    CHECK(r.notesAdded > 0 && r.notesRemoved > 0);
    CHECK(r.leftOutProtected > 0);  // fresh Lead notes under rl1 and fresh notes in the locked section
    // Amendment 001 (CX014-0085): the report lists the kept crossing note (Lead, onset 7440, sounding into bar 5) by id;
    // the in-scope Lead note at 7680 and the Bass and Drums tracks (nothing crosses bar 5) list none.
    {
        StableId crossing = 0, inScope = 0;
        for (const auto& n : base.tracks[0].notes) {
            if (n.start == 7440) crossing = n.id;
            if (n.start == 7680) inScope = n.id;
        }
        CHECK(r.tracks.size() == 3 && r.tracks[0].crossingKept == std::vector<StableId>{crossing} && crossing != 0);
        CHECK(std::find(r.tracks[0].crossingKept.begin(), r.tracks[0].crossingKept.end(), inScope) == r.tracks[0].crossingKept.end());
        CHECK(r.tracks[1].crossingKept.empty() && r.tracks[2].crossingKept.empty());
        CHECK(hasNote(result.tracks[0], base.tracks[0].notes[4]) && base.tracks[0].notes[4].id == crossing);
    }
    // Every protected or outside note is present unchanged.
    for (std::size_t i = 0; i < 3; ++i) {
        const Track& bt = base.tracks[i];
        const Track& at = result.tracks[i];
        for (const auto& n : bt.notes) {
            bool outside = n.start < kA || n.start >= kB;
            bool sectionLocked = n.start < 13440 && n.start + n.duration > 11520;
            bool region = i == 0 && n.start < 11520 && n.start + n.duration > 9600;
            if (outside || n.locked || sectionLocked || region) CHECK(hasNote(at, n));
        }
        // New notes start inside the scope and end by its end; none sounds in rl1 (Lead) or the bridge section.
        for (const auto& n : at.notes) {
            if (hasNote(bt, n)) continue;
            CHECK(n.start >= kA && n.start < kB && n.start + n.duration <= kB);
            CHECK(!(n.start < 13440 && n.start + std::max<Tick>(n.duration, 1) > 11520));
            if (i == 0) CHECK(!(n.start < 11520 && n.start + std::max<Tick>(n.duration, 1) > 9600));
        }
        // No two same-pitch notes overlap on one track.
        std::vector<Note> ns = at.notes;
        std::sort(ns.begin(), ns.end(), [](const Note& x, const Note& y) { return x.pitch != y.pitch ? x.pitch < y.pitch : x.start < y.start; });
        for (std::size_t k = 1; k < ns.size(); ++k)
            if (ns[k].pitch == ns[k - 1].pitch) CHECK(ns[k].start >= ns[k - 1].start + ns[k - 1].duration);
    }
    // Unselected track, chords, sections and metadata byte-identical.
    CHECK(result.tracks[3] == base.tracks[3]);
    CHECK(result.chords == base.chords);
    CHECK(result.sections == base.sections);
    CHECK(result.metadata == base.metadata);
    CHECK(edit::checkScopedResult(base, result, r.scope).ok());
    // Planted one-tick change of an outside note: refused with the location text of that note (track 0, bar 1).
    {
        Composition planted = result;
        planted.tracks[0].notes[0].start += 1;
        auto st = edit::checkScopedResult(base, planted, r.scope);
        CHECK(CODE(st, "regen.outside_scope"));
        CHECK(st.error().message.find("T0:1.1.0 [0,480)") != std::string::npos);
        CHECK(CODE(edit::makeScopedProposal(base, "tok", planted, r.scope), "regen.outside_scope"));
        // Planted change of an unselected track.
        Composition pad = result;
        pad.tracks[3].notes[0].velocity = 71;
        CHECK(CODE(edit::checkScopedResult(base, pad, r.scope), "regen.outside_scope"));
    }
    // Planted change of the note-locked Lead note (inside the scope): lock violation with its location.
    {
        Composition planted = result;
        for (auto& n : planted.tracks[0].notes)
            if (n.locked) n.velocity = 91;
        auto st = edit::checkScopedResult(base, planted, r.scope);
        CHECK(CODE(st, "regen.lock_violation"));
        CHECK(st.error().message.find("T0:") != std::string::npos && st.error().message.find("[8640,9120)") != std::string::npos);
        // A new note sounding under rl1.
        Composition added = result;
        Note n; n.id = added.allocateId(); n.start = 9700; n.duration = 100; n.pitch = 50; n.velocity = 80;
        added.tracks[0].notes.push_back(n);
        CHECK(CODE(edit::checkScopedResult(base, added, r.scope), "regen.lock_violation"));
        // An extra-protected note (by id): the base Bass note at bar 6 was replaced by the regeneration.
        StableId keep = 0;
        for (const auto& x : base.tracks[1].notes)
            if (x.start == 5 * kBar) keep = x.id;
        CHECK(keep != 0);
        CHECK(CODE(edit::checkScopedResult(base, result, r.scope, {keep}), "regen.lock_violation"));
        CHECK(CODE(edit::makeScopedProposal(base, "tok", result, r.scope, {keep}), "regen.lock_violation"));
    }
    std::printf("ac01: added %d removed %d leftOutProtected %d leftOutCollision %d shortened %d clipped %d\n", r.notesAdded,
                r.notesRemoved, r.leftOutProtected, r.leftOutForCollision, r.shortenedForCollision, r.clippedAtEnd);
    return 0;
}

int refusals(const Composition& base) {
    // Locked track: refused, input unchanged.
    {
        Composition c = base;
        c.tracks[1].locked = true;
        const std::string before = projectText(c);
        CHECK(CODE(edit::regenerateRegion(c, spec(c, 7)), "regen.locked"));
        CHECK(projectText(c) == before);
    }
    // Unreadable region-lock value: fail closed.
    {
        Composition c = base;
        c.metadata[kRegionLocksKey] = "[{not json";
        const std::string before = projectText(c);
        CHECK(CODE(edit::regenerateRegion(c, spec(c, 7)), "regen.locked"));
        CHECK(projectText(c) == before);
    }
    // Bad region, no tracks, unknown track.
    {
        Composition c = base;
        auto s = spec(c, 7);
        s.startBar = 8; s.endBar = 4;
        CHECK(CODE(edit::regenerateRegion(c, s), "regen.bad_region"));
        s = spec(c, 7); s.tracks.clear();
        CHECK(CODE(edit::regenerateRegion(c, s), "regen.no_tracks"));
        s = spec(c, 7); s.tracks.push_back(99999);
        CHECK(CODE(edit::regenerateRegion(c, s), "regen.no_track"));
    }
    std::printf("refusals: ok\n");
    return 0;
}

int ac02() {
    // Hand-written table (written before the code): scope [800, 2000), one retained note R (60 @1000 for 200).
    std::vector<Note> retained;
    { Note r; r.id = 1; r.start = 1000; r.duration = 200; r.pitch = 60; retained.push_back(r); }
    auto f = [](StableId id, Tick s, Tick d, int p) { Note n; n.id = id; n.start = s; n.duration = d; n.pitch = p; return n; };
    std::vector<Note> fresh = {
        f(11, 900, 400, 60),   // overlaps R, starts 100 before it: shortened to 100
        f(12, 980, 100, 60),   // overlaps R, only 20 before it: left out
        f(13, 1900, 500, 62),  // clipped to 100 at the scope end
        f(14, 1100, 200, 64),  // kept
        f(15, 1200, 100, 64),  // overlaps fresh 14 (later onset yields): left out
        f(16, 1150, 100, 60),  // inside R: left out
        f(17, 2100, 100, 65),  // onset at/after the scope end: dropped, not counted
        f(18, 700, 100, 66),   // onset before the scope: dropped, not counted
    };
    edit::RegenReport rep;
    auto kept = edit::resolveFreshNotes(retained, fresh, 800, 2000, rep);
    CHECK(kept.size() == 3);
    std::sort(kept.begin(), kept.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    CHECK(kept[0].id == 11 && kept[0].start == 900 && kept[0].duration == 100);
    CHECK(kept[1].id == 14 && kept[1].start == 1100 && kept[1].duration == 200);
    CHECK(kept[2].id == 13 && kept[2].start == 1900 && kept[2].duration == 100);
    CHECK(rep.shortenedForCollision == 1 && rep.leftOutForCollision == 3 && rep.clippedAtEnd == 1);
    CHECK(retained[0].start == 1000 && retained[0].duration == 200);
    std::printf("ac02: collision table ok\n");
    return 0;
}

int ac03(const Composition& base) {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Regen");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(base, "seed").ok());
    auto head0 = s.snapshot("main");
    CHECK(head0.ok());
    const std::string t0 = head0.value().token.str();
    const Composition& b0 = head0.value().envelope.score;
    auto p1 = edit::proposeRegeneration(b0, t0, spec(b0, 7));
    CHECK(p1.ok());
    // Another edit moves the head (outside the scope).
    {
        Composition e = person.score();
        e.tracks[3].notes[0].velocity = 72;
        CHECK(person.edit(e, "pad edit").ok());
    }
    const std::string t1 = s.snapshot("main").value().token.str();
    CHECK(t1 != t0);
    auto stale = ws::acceptScopedProposal(s, p1.value(), "main", ws::Actor::user());
    CHECK(CODE(stale, "ws.service.stale"));
    CHECK(stale.error().message.find("regenerate on the current version") != std::string::npos);
    CHECK(s.snapshot("main").value().token.str() == t1);
    // Out-of-scope result on the current head: refused by the workspace's declared-scope check, nothing stored.
    {
        auto h = s.snapshot("main").value();
        edit::ScopedProposal bad;
        bad.baseToken = h.token.str();
        bad.base = h.envelope.score;
        bad.result = h.envelope.score;
        bad.scope = p1.value().scope;
        bad.result.tracks[1].notes[0].velocity = 99;  // bar 1: outside [begin, end)
        CHECK(CODE(ws::acceptScopedProposal(s, bad, "main", ws::Actor::user()), "ws.service.out_of_scope"));
        CHECK(s.snapshot("main").value().token.str() == t1);
    }
    // Regenerate on the current version: accepted, the head holds the result.
    auto h1 = s.snapshot("main").value();
    auto p2 = edit::proposeRegeneration(h1.envelope.score, h1.token.str(), spec(h1.envelope.score, 7));
    CHECK(p2.ok());
    auto ok = ws::acceptScopedProposal(s, p2.value(), "main", ws::Actor::user());
    if (!ok) std::fprintf(stderr, "%s: %s\n", ok.error().code.c_str(), ok.error().message.c_str());
    CHECK(ok.ok());
    auto h2 = s.snapshot("main").value();
    CHECK(edit::canonicalEventHash(h2.envelope.score) == edit::canonicalEventHash(p2.value().result));
    std::printf("ac03: stale refused, out-of-scope refused, accepted on current version\n");
    return 0;
}

int ac05(const Composition& base) {
    Composition c1 = base, c2 = base, c3 = base;
    auto r1 = edit::regenerateRegion(c1, spec(base, 7));
    auto r2 = edit::regenerateRegion(c2, spec(base, 7));
    CHECK(r1.ok() && r2.ok());
    CHECK(r1.value().eventHash == r2.value().eventHash && !r1.value().eventHash.empty());
    CHECK(projectText(c1) == projectText(c2));
    CHECK(c1.tracks[3] == base.tracks[3]);
    auto p7 = edit::proposeRegeneration(base, "t", spec(base, 7));
    auto p8 = edit::proposeRegeneration(base, "t", spec(base, 8));
    CHECK(p7.ok() && p8.ok());
    const std::size_t diversity = edit::inScopeDifference(p7.value(), p8.value());
    CHECK(edit::inScopeDifference(p7.value(), p7.value()) == 0);
    std::printf("ac05: event hash %s; seed 7 vs 8 diversity %zu (count only)\n", r1.value().eventHash.c_str(), diversity);
    // Strategy resolution.
    CHECK(r1.value().strategies.size() == 3);
    CHECK(r1.value().strategies[0].second.origin == edit::StrategyOrigin::RoleDefault);
    CHECK(r1.value().strategies[1].second.origin == edit::StrategyOrigin::Recorded);
    CHECK(r1.value().log[0].find("role default (no recorded engine)") != std::string::npos);
    {
        Composition c = base;
        c.tracks[2].engine = "no_such_engine";  // the third selected track: nothing may change (atomic)
        const std::string before = projectText(c);
        auto r = edit::regenerateRegion(c, spec(c, 7));
        CHECK(CODE(r, "regen.unknown_stored_strategy"));
        CHECK(r.error().message.find("no_such_engine") != std::string::npos);
        // Amendment 001 (RR22-0002): the refusal offers choices for the track's role, the role default first.
        CHECK(r.error().message.find("; choices for drums: drums_rock (role default)") != std::string::npos);
        CHECK(projectText(c) == before);
        // Research rulings 2026-12-10 section 21 (FR-009a): the "import" and "pipeline" engine sentinels are track
        // origins, not engine ids: they resolve to the role default, announced with the origin, never refused.
        for (const char* sentinel : {"import", "pipeline"}) {
            Composition cs = base;
            for (auto& t : cs.tracks) t.engine = sentinel;
            auto rs = edit::regenerateRegion(cs, spec(cs, 7));
            CHECK(rs.ok());
            if (rs.ok()) {
                for (const auto& st : rs.value().strategies) {
                    CHECK(st.second.origin == edit::StrategyOrigin::RoleDefault);
                    CHECK(st.second.trackOrigin == sentinel);
                }
                CHECK(rs.value().log[0].find(std::string("role default (track origin: ") + sentinel + ")") != std::string::npos);
                Composition ce = base;  // the same notes as a track with no recorded engine (main's behaviour)
                for (auto& t : ce.tracks) t.engine.clear();
                auto re = edit::regenerateRegion(ce, spec(ce, 7));
                CHECK(re.ok() && re.value().eventHash == rs.value().eventHash);
            }
            CHECK(edit::isEngineSentinel(sentinel));
        }
        CHECK(!edit::isEngineSentinel("no_such_engine") && !edit::isEngineSentinel(""));
        auto s = spec(c3, 7);
        s.strategy = "no_such_strategy";
        auto ru = edit::regenerateRegion(c3, s);
        CHECK(CODE(ru, "regen.unknown_strategy"));
        CHECK(ru.error().message.find("unknown strategy 'no_such_strategy'; choices for lead: contour_arch (role default)") != std::string::npos);
        CHECK(std::count(ru.error().message.begin(), ru.error().message.end(), ',') <= 5);
        CHECK(projectText(c3) == projectText(base));
    }
    return 0;
}

int writeFiles(const Composition& base, const Composition& result, const std::string& dir) {
    Composition planted = result;
    planted.tracks[0].notes[0].start += 1;  // one tick outside the scope
    for (auto [name, comp] : {std::pair<const char*, const Composition*>{"base.mid", &base}, {"result.mid", &result}, {"planted.mid", &planted}}) {
        auto st = writeFileAtomic(dir + "/" + name, writeSmf(compositionToSmf(*comp)));
        if (!st) { std::fprintf(stderr, "write %s: %s\n", name, st.error().message.c_str()); return 1; }
    }
    std::printf("wrote base.mid result.mid planted.mid\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(regen_scope_core_check, int argc, char** argv) {
    const Composition base = fixture();
    Composition result;
    if (int rc = ac01(base, result)) return rc;
    if (argc >= 3 && std::string(argv[1]) == "--write") return writeFiles(base, result, argv[2]);
    if (int rc = refusals(base)) return rc;
    if (int rc = ac02()) return rc;
    if (int rc = ac03(base)) return rc;
    if (int rc = ac05(base)) return rc;
    std::printf("regen_scope_check: OK\n");
    return 0;
}
