// Locked bars in the song workspace are heard as before (MG-3561): every new change that gives them another tempo, metre, key
// or controller value is refused and leaves nothing behind; undo, redo and restore never are; two sections of one name are
// told apart. Links only mg_core; the store is in memory. What locked notes themselves are protected from is the subject of
// section_lock_notes_check.
#include "mg_test_main.h"
#include <cstdio>
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick kBar = 1920;  // 4/4, 480 ppq
using Edit = std::function<void(Composition&)>;

// Intro 1-4, Chorus 5-8, Verse 9-12, Chorus 13-16; Lead and Bass with a note in every bar.
Composition song() {
    Composition c;
    const char* labels[] = {"Intro", "Chorus", "Verse", "Chorus"};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.type = "custom";
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Lead" : "Bass";
        track.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        track.channel = t;
        for (int bar = 0; bar < 16; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar;
            n.duration = kBar / 2;
            n.pitch = (t == 0 ? 60 : 36) + bar;
            n.velocity = 90;
            track.notes.push_back(n);
        }
        c.tracks.push_back(track);
    }
    return c;
}

Edit key(int bar, int tonic) {
    return [=](Composition& c) { c.keyChanges.push_back({bar, {tonic, "major"}}); };
}
Edit tempo(int bar, double bpm) {
    return [=](Composition& c) { c.timeMap.setTempo(bar * kBar, bpm); };
}
Edit volume(int bar, int value) {
    return [=](Composition& c) { c.tracks[0].controls.push_back({bar * kBar, ControlType::ControlChange, 7, value}); c.tracks[0].sortEvents(); };
}
Edit both(Edit a, Edit b) {
    return [=](Composition& c) { a(c); b(c); };
}
Edit lock(std::size_t section, bool on = true) {
    return [=](Composition& c) { c.sections[section].locked = on; };
}

// The whole song as text: equal songs have equal text.
std::string text(const Composition& c) { return toJson(c).dump(); }

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    explicit World(const Edit& first) {
        svc.emplace(ws::WorkspaceService::create(store, "locked bars").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        Composition c = song();
        ok = person->edit(c, "song").ok();
        first(c);
        ok = ok && (text(c) == text(person->score()) || person->edit(c, "lock").ok());
    }
    Composition with(const Edit& e) const {
        Composition c = person->score();
        e(c);
        return c;
    }
    ws::RevisionEnvelope envelope(const Edit& e) const { return ws::envelopeWithScore(person->head().envelope, with(e), "test").take(); }
    // Versions, branches and the head: equal before and after a refusal.
    std::string state() const {
        auto& s = const_cast<ws::WorkspaceService&>(*svc);
        std::string out = s.snapshot("main").value().token.str() + " " + std::to_string(s.history("main", 1000).value().size());
        for (const auto& b : s.branches().value()) out += " " + b.name;
        return out;
    }
    bool ok = false;
};

template <class R>
bool refused(const World& w, const std::string& before, const R& r, const std::string& code, const std::string& part) {
    if (!r.ok() && r.error().code == code && has(r.error().message, part) && w.state() == before) return true;
    std::fprintf(stderr, "wanted %s '%s', got %s%s\n", code.c_str(), part.c_str(),
                 r.ok() ? "a stored change" : (r.error().code + " " + r.error().message).c_str(), w.state() == before ? "" : " and something was stored");
    return false;
}

int changes() {
    World w(lock(1));
    CHECK(w.ok);
    const std::string s = w.state();
    // Before the locked bars and still in force there; inside them.
    const std::string chorus = "section 'Chorus' (bars 5-8) is locked (its ";
    CHECK(refused(w, s, w.person->edit(w.with(key(2, 7)), "key"), "ws.service.locked", chorus + "key would change from bar 5)"));
    CHECK(refused(w, s, w.person->edit(w.with(tempo(5, 90)), "tempo"), "ws.service.locked", chorus + "tempo would change from bar 6)"));
    CHECK(refused(w, s, w.person->edit(w.with([](Composition& c) { c.timeMap.setMeter(4, 2, 4); }), "metre"), "ws.service.locked", "metre"));
    CHECK(refused(w, s, w.person->edit(w.with(volume(0, 40)), "volume"), "ws.service.locked", "track 'Lead' would enter bar 5 with another controller 7"));
    // What to do: giving the old value back is only offered when the change begins before the bars.
    const auto early = w.person->edit(w.with(key(2, 7)), "key"), inside = w.person->edit(w.with(tempo(5, 90)), "tempo");
    CHECK(has(early.error().message, "Unlock it first, change it and lock it again, or leave it out of the change, or set the old value again where the locked bars begin: "));
    CHECK(has(inside.error().message, "or leave it out of the change: ") && !has(inside.error().message, "set the old value again"));
    // Every other way to store a new change.
    const auto bad = w.envelope(key(2, 7));
    const std::string base = w.person->token();
    CHECK(refused(w, s, w.person->approve(w.with(key(2, 7)), base, "approve"), "ws.service.locked", "key"));
    CHECK(refused(w, s, w.person->commitCompiled(bad, base, "compile", std::nullopt), "ws.service.locked", "key"));
    CHECK(refused(w, s, w.person->commitEnvelope(bad, ws::ChangeKind::Constraints, base, "constraints"), "ws.service.locked", "key"));
    CHECK(refused(w, s, ws::saveCandidate(*w.svc, w.person->head(), "idea", bad, "arranger", "idea", "song", std::nullopt), "ws.service.locked", "key"));
    CHECK(refused(w, s, ws::applyManualEdit(w.person->head().envelope, w.with(key(2, 7)), "import"), "ws.envelope.locked", "key"));
    // A compiled plan keeps no controllers, and says so.
    World set(both(volume(0, 80), lock(1)));
    CHECK(set.ok);
    const std::string t = set.state();
    CHECK(refused(set, t, set.person->commitCompiled(set.envelope([](Composition& c) { c.tracks[0].controls.clear(); }), set.person->token(), "compile", std::nullopt),
                  "ws.service.locked", "compiling a plan keeps none but those that a PATCH in the plan writes"));
    // Allowed: after the bars, taken back before them, a track that is silent there, and the same without a lock.
    CHECK(w.person->edit(w.with(tempo(8, 90)), "later").ok());
    CHECK(w.person->edit(w.with(both(key(2, 7), key(4, 0))), "back again").ok());
    World silent([](Composition& c) { std::erase_if(c.tracks[0].notes, [](const Note& n) { return n.start / kBar >= 4 && n.start / kBar < 8; }); });
    CHECK(silent.ok && silent.person->edit(silent.with(lock(1)), "lock").ok() && silent.person->edit(silent.with(volume(0, 40)), "volume").ok());
    World open([](Composition&) {});
    CHECK(open.ok && open.person->edit(open.with(both(key(2, 7), tempo(5, 90))), "open").ok());
    return 0;
}

int merges() {
    World w(lock(1));
    CHECK(w.ok);
    const auto base = w.person->head();
    // Whole merged song with another key: refused when it is stored.
    const auto agent = ws::Actor::agent("arranger");
    auto branch = w.svc->createBranch("draft/idea", ws::BranchKind::Draft, base.revision.id.str(), agent);
    CHECK(branch.ok());
    ws::ChangeRequest r;
    r.branch = "draft/idea";
    r.baseToken = base.token.str();
    r.proposed = w.envelope([](Composition& c) { c.tracks[0].notes[11].pitch += 2; });
    r.kind = ws::ChangeKind::AgentPatch;
    r.reason = "idea";
    const auto idea = w.svc->commit(r, agent);
    CHECK(idea.ok());
    const std::string t = w.state();
    CHECK(refused(w, t, w.person->merge(w.envelope(key(2, 7)), base.token.str(), {idea.value().revision}, "merge"), "ws.service.locked", "key"));
    // The rule for a track in a merge: controllers in or before the locked bars count, notes and other settings don't.
    const Composition& now = w.person->score();
    auto heard = [&](const Edit& e) { return orch::trackHeardOtherwise(now, w.with(e).tracks[0]); };
    CHECK(heard(volume(0, 40)) && heard(volume(5, 40)));
    CHECK(!heard(volume(8, 40)) && !heard([](Composition& c) { c.tracks[0].notes[5].pitch += 1; }) && !heard([](Composition&) {}));
    Track fresh = now.tracks[0];
    fresh.id = 99999;
    fresh.controls = {{0, ControlType::ControlChange, 7, 40}};
    CHECK(!orch::trackHeardOtherwise(now, fresh) && !orch::trackHeardOtherwise(song(), w.with(volume(0, 40)).tracks[0]));
    // SC-003a: the other version gives the Lead a new volume at bar 1 and changes ten Bass notes outside the locked Chorus. The
    // ten come over; the Lead is one question, "locked", whose only answer is to keep the current track.
    {
        const auto& cur = w.person->head().envelope;
        const auto theirs = w.envelope([](Composition& c) {
            c.tracks[0].controls.push_back({0, ControlType::ControlChange, 7, 40});
            c.tracks[0].sortEvents();
            for (int bar : {0, 1, 2, 3, 8, 9, 10, 11, 12, 13}) c.tracks[1].notes[static_cast<std::size_t>(bar)].pitch += 1;
        });
        const auto m = ws::mergeEnvelopes(&cur, cur, theirs, ws::MergeScope{});
        CHECK(m.ok() && m.value().conflicts.size() == 1);
        const auto& q = m.value().conflicts.front();
        CHECK(q.kind == ws::MergeItemKind::Track && q.identity == std::to_string(cur.score.tracks[0].id) && q.reason == "locked");
        CHECK(m.value().applied.size() == 10);
        const Composition& got = m.value().proposed.score;
        CHECK(got.tracks[0].controls == cur.score.tracks[0].controls);
        for (int bar : {0, 1, 2, 3, 8, 9, 10, 11, 12, 13})
            CHECK(got.tracks[1].notes[static_cast<std::size_t>(bar)].pitch == cur.score.tracks[1].notes[static_cast<std::size_t>(bar)].pitch + 1);
        const auto rows = ws::conflictRows(m.value());
        CHECK(rows.size() == 1 && rows.front().options == std::vector<ws::ConflictChoice>{ws::ConflictChoice::KeepCurrent});
        const auto kept = ws::resolveConflicts(m.value(), {{rows.front().key, ws::ConflictChoice::KeepCurrent, std::nullopt}});
        CHECK(kept.ok() && text(kept.value().proposed.score) == text(got));
    }
    // A resolved merge is checked again.
    ws::StagedMerge staged;
    staged.current = w.person->head().envelope;
    staged.proposed = w.envelope(tempo(5, 90));
    const auto resolved = ws::resolveConflicts(staged, {});
    CHECK(!resolved.ok() && resolved.error().code == "ws.merge.locked" && has(resolved.error().message, "tempo would change from bar 6"));
    return 0;
}

int goingBack() {
    // A project from before the rule: the key changed under the Chorus, which was locked before and after. Such a version can't
    // be stored any more, so the two states are made with the lock taken off and put on again.
    World w(lock(1));
    CHECK(w.ok);
    const auto locked = w.person->head();
    CHECK(w.person->edit(w.with(lock(1, false)), "unlock").ok());
    CHECK(w.person->edit(w.with(key(2, 7)), "key").ok());
    CHECK(w.person->edit(w.with(lock(1)), "lock again").ok());
    const auto changed = w.person->head();
    CHECK(changed.envelope.score.sections[1].locked && !changed.envelope.score.keyChanges.empty());
    // Restore across it, from locked to locked with another key: the case that the rule would refuse as an edit.
    CHECK(!orch::checkHeardAsBefore(changed.envelope.score, locked.envelope.score).ok());
    CHECK(w.person->restoreTo(locked, "back").ok());
    CHECK(text(w.person->score()) == text(locked.envelope.score));
    CHECK(w.person->undo().ok() && text(w.person->score()) == text(changed.envelope.score));
    CHECK(w.person->redo().ok() && text(w.person->score()) == text(locked.envelope.score));
    CHECK(w.person->undo().ok());
    for (int i = 0; i < 3; ++i) CHECK(w.person->undo().ok());
    CHECK(text(w.person->score()) == text(locked.envelope.score));
    for (int i = 0; i < 3; ++i) CHECK(w.person->redo().ok());
    CHECK(text(w.person->score()) == text(changed.envelope.score));
    // The stored versions open and can be read.
    auto again = ws::DocumentBridge::attach(*w.svc);
    CHECK(again.ok() && text(again.value().score()) == text(changed.envelope.score));
    CHECK(w.svc->snapshotAt(locked.revision.id.str()).ok() && w.svc->snapshotAt(changed.revision.id.str()).ok());
    // One step that unlocks and changes the key together.
    const std::string s = w.state();
    CHECK(refused(w, s, w.person->edit(w.with(both(lock(1, false), key(3, 2))), "both"), "ws.service.lock_change_content", "unlock first, then edit"));
    return 0;
}

int twoOfOneName() {
    World w(both(lock(1), lock(3)));
    CHECK(w.ok);
    CHECK((w.person->head().envelope.locks.sections == std::vector<std::string>{"Chorus", "Chorus"}));  // the stored list keeps its form
    const std::string s = w.state();
    // The second alone; the first stays locked and protected, the second is free.
    Composition open = w.with(lock(3, false));
    CHECK((orch::sectionLockChanges(w.person->score(), open).cleared == std::vector<std::string>{"sectionat:13:Chorus"}));
    CHECK(orch::sectionLockChanges(w.person->score(), open).set.empty());
    CHECK(refused(w, s, w.svc->commit([&] {
        ws::ChangeRequest r;
        r.branch = "main";
        r.baseToken = w.person->token();
        r.proposed = w.envelope(lock(3, false));
        r.kind = ws::ChangeKind::LockChange;
        r.reason = "unlock";
        return r;
    }(), ws::Actor::cli(false)), "ws.service.lock_override_required", "section:Chorus, bar 13"));
    CHECK(w.person->edit(open, "unlock the second").ok());
    CHECK(w.person->score().sections[1].locked && !w.person->score().sections[3].locked);
    const std::string t = w.state();
    CHECK(refused(w, t, w.person->edit(w.with([](Composition& c) { c.tracks[1].notes[5].pitch += 1; }), "first"), "ws.service.locked", "section:Chorus"));
    CHECK(refused(w, t, w.person->edit(w.with(tempo(5, 90)), "first"), "ws.service.locked", "(bars 5-8)"));
    CHECK(w.person->edit(w.with([](Composition& c) { c.tracks[1].notes[13].pitch += 1; }), "second").ok());
    CHECK(w.person->edit(w.with(tempo(13, 90)), "second").ok());
    // Undo over the unlocking, and lock the second again.
    CHECK(w.person->undo().ok() && w.person->undo().ok() && w.person->undo().ok() && w.person->score().sections[3].locked);
    CHECK(w.person->redo().ok() && w.person->edit(w.with(lock(3)), "lock the second").ok());
    // Both at once, and an agent can't do either.
    CHECK(w.person->edit(w.with(both(lock(1, false), lock(3, false))), "unlock both").ok());
    CHECK(w.person->edit(w.with(lock(1)), "lock the first").ok());
    const std::string u = w.state();
    CHECK(refused(w, u, ws::saveCandidate(*w.svc, w.person->head(), "idea", w.envelope(lock(3)), "arranger", "idea", "song", std::nullopt),
                  "ws.service.not_permitted", "only the person"));
    return 0;
}

int keys() {
    Composition c = song(), other = c;
    c.sections[1].locked = c.sections[3].locked = true;
    other = c;
    tempo(5, 90)(other);
    CHECK((orch::heardOtherwiseKeys(c, other) == std::vector<std::string>{"section:Chorus"}));  // once, also for two sections
    CHECK(orch::heardOtherwiseKeys(c, c).empty() && orch::checkHeardAsBefore(c, c).ok());
    // Locked notes themselves are not this rule's subject: the older one refuses them with its own words.
    Composition note = c;
    note.tracks[0].notes[5].pitch += 1;
    CHECK(orch::checkHeardAsBefore(c, note).ok() && !orch::lockViolations(c, note).empty());
    // Exempt by place: only that section.
    Composition edited = c;
    edited.tracks[0].notes[13].pitch += 1;
    CHECK(orch::lockViolations(c, edited, {"sectionat:13:Chorus"}).empty() && !orch::lockViolations(c, edited, {"sectionat:5:Chorus"}).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(locked_bars_workspace_check) {
    if (int rc = changes(); rc != 0) return rc;
    if (int rc = merges(); rc != 0) return rc;
    if (int rc = goingBack(); rc != 0) return rc;
    if (int rc = twoOfOneName(); rc != 0) return rc;
    if (int rc = keys(); rc != 0) return rc;
    std::printf("locked_bars_workspace_check: OK\n");
    return 0;
}
