// MG-3351 (core.protected_track_mix): a strict song workspace request (the lock check's ListeningAids::Strict, which every
// approval, agent, merge and command line gets) never changes a locked track's mute, solo, program or volume (controller
// 7, added or changed): each is refused with ws.service.locked naming the track and nothing is stored; the same changes
// on an unlocked track are stored. A step that unlocks and mutes at once, and an agent's mute, are refused too.
// What this check does NOT claim: the person's own interactive studio step (ListeningAids::Allowed, MG-3938) may mute,
// solo or group a locked track; that passed rule is shown once below, so the boundary is visible.
// Planted faults (MG-3351 T005, test-only, read from the MG_PLANT environment variable; each must make this check exit
// non-zero): mute_on_unlocked, program_on_unlocked, volume_on_unlocked (the change meant for the locked Lead is made on
// the unlocked Bass, as if the lock were not checked), nothing_stored_skipped (a version is stored after the refusal) and
// stored_copy_changed (the stored song is compared with a copy that has one other pitch, spec SC-003).
// Links only mg_core; the store is in memory.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using Edit = std::function<void(Composition&)>;

// Lead (locked) and Bass (unlocked), each program 0 with controller 7 value 100 at tick 0 and a few notes.
Composition song() {
    Composition c;
    Section s;
    s.label = "Verse";
    s.type = "verse";
    s.bars = 4;
    c.sections.push_back(s);
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Lead" : "Bass";
        track.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        track.channel = t;
        track.locked = t == 0;
        track.controls.push_back({0, ControlType::ControlChange, 7, 100});
        for (int bar = 0; bar < 4; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * 1920;
            n.duration = 960;
            n.pitch = (t == 0 ? 64 : 40) + bar;
            n.velocity = 90;
            track.notes.push_back(n);
        }
        c.tracks.push_back(track);
    }
    return c;
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    bool ok = false;
    World() {
        svc.emplace(ws::WorkspaceService::create(store, "protected track mix").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        ok = person->edit(song(), "song").ok() && person->score().tracks.size() == 2 && person->score().tracks[0].locked;
    }
    Composition with(const Edit& e) const {
        Composition c = person->score();
        e(c);
        return c;
    }
    // Head token, version count and the stored song's bytes and SHA-256, read from the store by a service opened for this
    // question (never the bridge's copy): equal before and after a refusal.
    std::string stored(const std::string& branch = "main") const {
        auto fresh = ws::WorkspaceService::open(const_cast<ws::MemoryWorkspaceStore&>(store));
        if (!fresh.ok()) return "unreadable " + fresh.error().code;
        const auto head = fresh.value().snapshot(branch);
        if (!head.ok()) return "unreadable " + head.error().code;
        return head.value().token.str() + " " + std::to_string(fresh.value().history(branch, 1000).value().size()) + " " +
               head.value().revision.scoreHash + " " + toJson(head.value().envelope.score).dump();
    }
    std::size_t versions() const { return const_cast<ws::WorkspaceService&>(*svc).history("main", 1000).value().size(); }
    // A strict request as the person (manual_edit) or as `caller` with `kind`, on main.
    Result<ws::CommitResult> request(const Edit& e, ws::ChangeKind kind, const ws::Actor& caller,
                                     ws::ListeningAids aids = ws::ListeningAids::Strict) {
        ws::ChangeRequest r;
        r.branch = "main";
        r.baseToken = person->token();
        r.proposed = ws::envelopeWithScore(person->head().envelope, with(e), "test").take();
        r.kind = kind;
        r.reason = "mix";
        r.listeningAids = aids;
        auto out = svc->commit(r, caller);
        if (out.ok()) person.emplace(ws::DocumentBridge::attach(*svc).take());
        return out;
    }
};

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

template <class R>
bool refused(const World& w, const std::string& before, const R& r, const std::string& code, const std::string& part) {
    if (!r.ok() && r.error().code == code && has(r.error().message, part) && w.stored() == before) return true;
    std::printf("  wanted %s '%s', got %s%s\n", code.c_str(), part.c_str(), r.ok() ? "a stored change" : (r.error().code + " " + r.error().message).c_str(),
                w.stored() == before ? "" : " and something was stored");
    return false;
}

Edit mute(int t) { return [=](Composition& c) { c.tracks[t].muted = true; }; }
Edit solo(int t) { return [=](Composition& c) { c.tracks[t].solo = true; }; }
Edit program(int t) { return [=](Composition& c) { c.tracks[t].program = 33; }; }
Edit volumeAdded(int t) {
    return [=](Composition& c) {
        c.tracks[t].controls.push_back({960, ControlType::ControlChange, 7, 64});
        c.tracks[t].sortEvents();
    };
}
Edit volumeChanged(int t) { return [=](Composition& c) { c.tracks[t].controls[0].b = 64; }; }
}  // namespace

MG_TEST_MAIN(protected_track_mix_check) {
    const ws::Actor person = ws::Actor::user();
    const struct {
        const char* name;
        Edit (*edit)(int);
    } changes[] = {{"mute", mute}, {"solo", solo}, {"program", program}, {"volume_added", volumeAdded}, {"volume_changed", volumeChanged}};
    // ---- US1: the five changes on the locked Lead are refused; on the unlocked Bass they are stored (SC-001) ----
    const char* plantEnv = std::getenv("MG_PLANT");
    const std::string plant = plantEnv ? plantEnv : "";
    if (!plant.empty() && plant != "mute_on_unlocked" && plant != "program_on_unlocked" && plant != "volume_on_unlocked" &&
        plant != "nothing_stored_skipped" && plant != "stored_copy_changed")
        check(false, "unknown MG_PLANT mode " + plant);
    if (!plant.empty()) std::printf("planted fault: %s\n", plant.c_str());
    int refusedCount = 0, storedCount = 0;
    for (const auto& ch : changes) {
        World w;
        check(w.ok, std::string(ch.name) + ": song with a locked Lead");
        std::string before = w.stored();
        if (plant == "stored_copy_changed") before.replace(before.rfind("\"pitch\":") + 8, 1, "9");  // compared with a changed copy
        const std::string name = ch.name;
        const bool onUnlocked = (plant == "mute_on_unlocked" && name == "mute") || (plant == "program_on_unlocked" && name == "program") ||
                                (plant == "volume_on_unlocked" && name.rfind("volume", 0) == 0);
        const auto asked = w.request(ch.edit(onUnlocked ? 1 : 0), ws::ChangeKind::ManualEdit, person);
        if (plant == "nothing_stored_skipped") (void)w.request(mute(1), ws::ChangeKind::ManualEdit, person);
        if (refused(w, before, asked, "ws.service.locked", "Lead")) ++refusedCount;
        else std::printf("FAIL %s on the locked Lead was not refused\n", ch.name);
        const std::size_t n = w.versions();
        const auto okBass = w.request(ch.edit(1), ws::ChangeKind::ManualEdit, person);
        if (okBass.ok() && w.versions() == n + 1) ++storedCount;
        else std::printf("FAIL %s on the unlocked Bass was not stored: %s\n", ch.name, okBass.ok() ? "no new version" : okBass.error().message.c_str());
    }
    check(refusedCount == 5, "5 refusals on the locked track (" + std::to_string(refusedCount) + ")");
    check(storedCount == 5, "5 acceptances on the unlocked track (" + std::to_string(storedCount) + ")");

    // ---- edge cases (FR-004) ----
    {
        World w;
        const std::string before = w.stored();
        auto mixed = [](Composition& c) {
            c.tracks[0].muted = true;
            c.tracks[1].muted = true;
        };
        check(refused(w, before, w.request(mixed, ws::ChangeKind::ManualEdit, person), "ws.service.locked", "Lead"),
              "mixed: muting both tracks in one change is refused whole");
        auto unlockMute = [](Composition& c) {
            c.tracks[0].locked = false;
            c.tracks[0].muted = true;
        };
        check(refused(w, before, w.request(unlockMute, ws::ChangeKind::LockChange, person), "ws.service.lock_change_content", ""),
              "unlock and mute as lock_change: ws.service.lock_change_content");
        check(refused(w, before, w.request(unlockMute, ws::ChangeKind::ManualEdit, person), "ws.service.locked", "lock changes need kind lock_change"),
              "unlock and mute as manual_edit: ws.service.locked, lock changes need kind lock_change");
    }
    {
        World w;
        const auto base = w.person->head();
        const auto agent = ws::Actor::agent("arranger");
        check(w.svc->createBranch("draft/mix", ws::BranchKind::Draft, base.revision.id.str(), agent).ok(), "agent draft branch");
        ws::ChangeRequest r;
        r.branch = "draft/mix";
        r.baseToken = base.token.str();
        r.proposed = ws::envelopeWithScore(base.envelope, w.with(mute(0)), "test").take();
        r.kind = ws::ChangeKind::AgentPatch;
        r.reason = "mute the lead";
        r.listeningAids = ws::ListeningAids::Allowed;  // asked for, but an agent's step is always strict
        const std::string before = w.stored(), draftBefore = w.stored("draft/mix");
        const auto out = w.svc->commit(r, agent);
        check(w.stored() == before && w.stored("draft/mix") == draftBefore, "agent mute: nothing stored on main or on its draft");
        check(!out.ok() && out.error().code == "ws.service.locked" && has(out.error().message, "Lead"),
              "agent mute: ws.service.locked (" + (out.ok() ? std::string("stored") : out.error().code) + ")");
    }
    // ---- the boundary: the person's own interactive studio step may mute a locked track (passed MG-3938) ----
    {
        World w;
        const std::size_t n = w.versions();
        const auto own = w.request(mute(0), ws::ChangeKind::ManualEdit, person, ws::ListeningAids::Allowed);
        check(own.ok() && w.versions() == n + 1, "MG-3938 kept: the person's own studio step may mute the locked Lead");
        const auto prog = w.request(program(0), ws::ChangeKind::ManualEdit, person, ws::ListeningAids::Allowed);
        check(!prog.ok() && prog.error().code == "ws.service.locked", "MG-3938 kept: the program of a locked track stays protected even then");
    }

    if (failures) {
        std::printf("protected_track_mix_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("protected_track_mix_check: OK\n");
    return 0;
}
