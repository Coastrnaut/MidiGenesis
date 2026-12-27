// MG-1640 (backlog.cap_0229.ac05_revert_older_edit_keeps_later): reverting an older version of a workspace song keeps every
// later edit that does not overlap it. Qt-free, in memory, no provider call. A song with Bass, Melody and Drums; one version
// edits the bass, the next the melody, the next the drums: reverting the bass version puts the bass back as it was before it,
// keeps the melody and drums of the newest version, and adds exactly one version by the person ("Revert version N", naming
// the reverted version). Same track, other bars: kept. Refusals, each adding no version and leaving every stored version's
// hash as it was: a later edit of the same note (ws.revert.conflict, overlap listed), a tempo change (and one that also
// touched notes), an added track, a lock-only version (ws.revert.unsupported_part), the first, an unknown and a merge
// version (ws.revert.version), a constraints-only version (ws.revert.nothing), a stale read (ws.service.stale), a locked
// track and a region lock (ws.service.locked), an assistant caller (ws.service.not_permitted). Reverting the revert
// re-applies the change. Planted faults (a)-(d) of tasks.md are patch files that turn this check red.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/pianoroll/version_revert.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Revert";
    int program = 33;
    for (const char* name : {"Bass", "Melody", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.program = program++;
        t.channel = static_cast<int>(c.tracks.size());
        for (int b = 0; b < 16; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = 40 + 12 * static_cast<int>(c.tracks.size());
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

const Track& track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return t;
    return c.tracks.front();
}
Track& track(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return t;
    return c.tracks.front();
}

// Every stored version on main with its content hash (verified by snapshotAt).
std::map<std::string, std::string> stored(WorkspaceService& s) {
    std::map<std::string, std::string> out;
    for (const auto& h : s.history("main", 1000).value()) {
        auto snap = s.snapshotAt(h.record.id.str());
        out[h.record.id.str()] = snap.ok() ? snap->token.contentHash : "unreadable";
    }
    return out;
}

// One edit by the person; returns the new version id ("" on failure).
std::string change(DocumentBridge& person, const std::function<void(Composition&)>& f, const std::string& label) {
    Composition c = person.score();
    f(c);
    auto r = person.edit(c, label);
    if (!r.ok()) std::fprintf(stderr, "edit %s: %s %s\n", label.c_str(), r.error().code.c_str(), r.error().message.c_str());
    return r.ok() ? r->revision.str() : std::string();
}

// A refused revert: the code matches, nothing was added and every stored version keeps its hash.
bool refused(WorkspaceService& s, DocumentBridge& person, const std::string& version, const std::string& code, const std::string& part = {},
             const Actor& caller = Actor::user(), std::string token = {}) {
    const auto before = stored(s);
    const std::string head = person.token();
    auto r = revertVersion(person, token.empty() ? head : token, version, caller);
    const bool ok = !r.ok() && r.error().code == code && (part.empty() || r.error().message.find(part) != std::string::npos) &&
                    stored(s) == before && s.snapshot("main")->token.str() == head;
    if (!ok) {
        if (r.ok()) {
            std::fprintf(stderr, "revert of %s unexpectedly stored %s\n", version.c_str(), r->commit.revision.str().c_str());
            auto locks = regionLocksOf(person.score());
            std::fprintf(stderr, "  region locks now: %d\n", locks.ok() ? static_cast<int>(locks->size()) : -1);
            for (const auto& t : person.score().tracks)
                if (t.name == "Bass" && t.notes.size() > 6)
                    std::fprintf(stderr, "  bass note 7 start %lld\n", static_cast<long long>(t.notes[6].start));
        }
        else std::fprintf(stderr, "revert of %s: %s %s (wanted %s %s)\n", version.c_str(), r.error().code.c_str(), r.error().message.c_str(),
                          code.c_str(), part.c_str());
    }
    return ok;
}

int run() {
    MemoryWorkspaceStore store;
    auto created = WorkspaceService::create(store, "Revert");
    CHECK(created.ok());
    auto& s = created.value();
    auto attached = DocumentBridge::attach(s, "main");
    CHECK(attached.ok());
    DocumentBridge& person = attached.value();
    CHECK(!change(person, [](Composition& c) { c = song(); }, "seed").empty());

    // ---- US1 scenarios 1 and 2: versions 4 (bass), 5 (melody), 6 (drums); revert 4 ----
    const Composition beforeBass = person.score();
    const std::string vBass = change(person, [](Composition& c) { track(c, "Bass").notes[0].pitch += 5; track(c, "Bass").program = 34; }, "bass");
    const std::string vMel = change(person, [](Composition& c) { track(c, "Melody").notes[1].pitch += 2; }, "melody");
    const std::string vDrum = change(person, [](Composition& c) { track(c, "Drums").notes[2].velocity = 70; }, "drums");
    CHECK(!vBass.empty() && !vMel.empty() && !vDrum.empty());
    const Composition atDrums = person.score();
    const auto hashes = stored(s);
    const std::size_t versions = s.history("main", 1000)->size();
    const auto bassSeq = s.snapshotAt(vBass)->revision.sequence;
    auto reverted = revertVersion(person, person.token(), vBass, Actor::user());
    if (!reverted.ok()) std::fprintf(stderr, "%s: %s\n", reverted.error().code.c_str(), reverted.error().message.c_str());
    CHECK(reverted.ok());
    {
        const Composition& now = person.score();
        CHECK(track(now, "Bass") == track(beforeBass, "Bass"));      // notes and settings as before version 4
        CHECK(track(now, "Melody") == track(atDrums, "Melody"));     // version 5 kept
        CHECK(track(now, "Drums") == track(atDrums, "Drums"));       // version 6 kept
        CHECK(s.history("main", 1000)->size() == versions + 1);       // exactly one version added
        auto head = s.snapshot("main").value();
        CHECK(head.revision.id == reverted->commit.revision);
        CHECK(reverted->label == "Revert version " + std::to_string(bassSeq) && reverted->restored == 1 && reverted->settingsRestored == 1);
        CHECK(head.revision.reason.find(reverted->label) != std::string::npos && head.revision.reason.find(vBass) != std::string::npos);
        auto meta = s.revisionMetadata(head.revision.id.str());
        CHECK(meta.ok() && meta->authorType == ActorKind::User && meta->operation == "manual_edit");
        auto after = stored(s);
        for (const auto& [id, hash] : hashes) CHECK(after[id] == hash);  // no stored version was edited
    }
    const std::string vRevert = reverted->commit.revision.str();

    // ---- US1 scenario 3: same track, other bars ----
    {
        const Composition before = person.score();
        const std::string vEarly = change(person, [](Composition& c) { for (int i = 0; i < 4; ++i) track(c, "Melody").notes[i].velocity = 60; }, "bars 1-4");
        const std::string vLate = change(person, [](Composition& c) { for (int i = 8; i < 12; ++i) track(c, "Melody").notes[i].pitch -= 1; }, "bars 9-12");
        CHECK(!vEarly.empty() && !vLate.empty());
        const Composition late = person.score();
        auto r = revertVersion(person, person.token(), vEarly, Actor::user());
        CHECK(r.ok());
        const Track& m = track(person.score(), "Melody");
        for (int i = 0; i < 4; ++i) CHECK(m.notes[i] == track(before, "Melody").notes[i]);
        for (int i = 8; i < 12; ++i) CHECK(m.notes[i] == track(late, "Melody").notes[i]);
    }

    // ---- US2 scenario 1: a later version moved a note the old version added ----
    {
        StableId added = 0;
        const std::string vAdd = change(person, [&](Composition& c) {
            Note n;
            n.id = added = c.allocateId();
            n.start = 4 * kBar + 960;
            n.duration = 240;
            n.pitch = 50;
            track(c, "Bass").notes.push_back(n);
            track(c, "Bass").sortEvents();
        }, "add a bass note");
        const std::string vMove = change(person, [&](Composition& c) {
            for (auto& n : track(c, "Bass").notes)
                if (n.id == added) n.start += 120;
            track(c, "Bass").sortEvents();
        }, "move it");
        CHECK(!vAdd.empty() && !vMove.empty());
        CHECK(refused(s, person, vAdd, kRevertConflictError, "Bass"));
    }

    // ---- US2 scenario 2: parts the revert does not handle ----
    {
        const std::string vTempo = change(person, [](Composition& c) { c.timeMap.setTempo(3 * kBar, 96); track(c, "Bass").notes[9].pitch += 1; },
                                          "tempo and a note");
        CHECK(!vTempo.empty());
        CHECK(refused(s, person, vTempo, kRevertUnsupportedPartError, "tempo"));
        const std::string vTrack = change(person, [](Composition& c) {
            Track t;
            t.id = c.allocateId();
            t.name = "Pad";
            t.channel = 5;
            c.tracks.push_back(t);
        }, "add a track");
        CHECK(!vTrack.empty());
        CHECK(refused(s, person, vTrack, kRevertUnsupportedPartError, "track added or removed"));
        const std::string vLock = change(person, [](Composition& c) { track(c, "Drums").locked = true; }, "lock drums");
        CHECK(!vLock.empty());
        CHECK(refused(s, person, vLock, kRevertUnsupportedPartError, "locks"));
        CHECK(!change(person, [](Composition& c) { track(c, "Drums").locked = false; }, "unlock drums").empty());
    }

    // ---- version refusals: first, unknown; nothing in the tracks ----
    {
        const auto all = s.history("main", 1000).value();
        CHECK(refused(s, person, all.back().record.id.str(), kRevertVersionError));  // the first version
        CHECK(refused(s, person, "rev_" + std::string(36, '0'), kRevertVersionError));
        std::vector<orch::IntentConstraint> cs(1);
        cs[0].id = "form";
        cs[0].kind = orch::ConstraintKind::Form;
        cs[0].value = "intro verse chorus outro";
        auto env = withConstraints(person.head().envelope, cs);
        CHECK(env.ok());
        auto plan = person.commitEnvelope(env.value(), ChangeKind::Constraints, person.token(), "constraints only");
        CHECK(plan.ok());
        CHECK(refused(s, person, plan->revision.str(), kRevertNothingError));
    }

    // ---- stale read, assistant caller ----
    {
        const std::string vBass2 = change(person, [](Composition& c) { track(c, "Bass").notes[6].pitch += 3; }, "bass bar 7");
        CHECK(!vBass2.empty());
        const std::string old = person.token();
        auto other = DocumentBridge::attach(s, "main");
        CHECK(other.ok());
        Composition o = other->score();
        track(o, "Drums").notes[12].velocity = 55;  // not the default 90: a real change by the other writer
        CHECK(other->edit(o, "someone else").ok());
        CHECK(person.refresh().ok());
        CHECK(refused(s, person, vBass2, "ws.service.stale", "", Actor::user(), old));
        CHECK(refused(s, person, vBass2, "ws.service.not_permitted", "", Actor::agent("arranger")));
        // ---- locked track ----
        CHECK(!change(person, [](Composition& c) { track(c, "Bass").locked = true; }, "lock bass").empty());
        CHECK(refused(s, person, vBass2, "ws.service.locked"));
        CHECK(!change(person, [](Composition& c) { track(c, "Bass").locked = false; }, "unlock bass").empty());
        // ---- region lock over the bars the version changed ----
        CHECK(!change(person, [&](Composition& c) {
            RegionLock l;
            l.id = "rl1";
            // Over the note vBass2 changed (index 6 of Bass; earlier cases removed a note, so it is not at bar 7).
            l.start = track(c, "Bass").notes[6].start;
            l.end = l.start + kBar;
            l.tracks = {track(c, "Bass").id};
            l.kinds = kRegionNotes;
            l.reason = "keep this bar";
            (void)setRegionLocks(c, {l});
        }, "region lock").empty());
        CHECK(refused(s, person, vBass2, "ws.service.locked"));
        CHECK(!change(person, [](Composition& c) { (void)setRegionLocks(c, {}); }, "region unlock").empty());
    }

    // ---- reverting the revert re-applies the change ----
    {
        auto again = revertVersion(person, person.token(), vRevert, Actor::user());
        if (!again.ok()) std::fprintf(stderr, "%s: %s\n", again.error().code.c_str(), again.error().message.c_str());
        CHECK(again.ok());
        CHECK(track(person.score(), "Bass").notes[0].pitch == track(beforeBass, "Bass").notes[0].pitch + 5);
        CHECK(track(person.score(), "Bass").program == 34);
    }

    // ---- a merge version (a promoted candidate) is refused ----
    {
        const auto head = s.snapshot("main").value();
        Composition cand = head.envelope.score;
        track(cand, "Drums").notes[14].pitch += 1;
        auto saved = saveCandidate(s, head, "candidate/drums", envelopeFromScore(cand).value(), "drummer", "drum idea");
        CHECK(saved.ok());
        CHECK(!change(person, [](Composition& c) { track(c, "Melody").notes[14].pitch += 1; }, "melody bar 15").empty());
        auto staged = stagePromotion(s, "main", saved->revision.str(), saved->hash);
        CHECK(staged.ok() && staged->merge.clean());
        auto merged = commitPromotion(person, staged.value(), "take the drums");
        CHECK(merged.ok());
        CHECK(person.refresh().ok());
        CHECK(refused(s, person, merged->revision.str(), kRevertVersionError, "merge"));
    }
    CHECK(s.verifyGraph(true).value().ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(version_revert_check) {
    if (run() != 0) return 1;
    std::printf("version_revert_check: OK\n");
    return 0;
}
