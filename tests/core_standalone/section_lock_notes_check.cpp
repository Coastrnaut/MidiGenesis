// Qt-free locked-section material check (MG-202 FR-006, the album plan lock-enforcement fix): links only mg_core and runs in
// every preset incl. core-only. A locked section protects its Section record AND the material inside its bar range on
// every track: notes whose sounding interval [start, start + max(duration, 1)) overlaps
// [barToTick(startBar), barToTick(startBar + bars)), controller events with a tick inside the range and chords whose
// interval overlaps it (the MG-443 region-lock bounds, so a note crossing the section boundary is protected and a note
// ending exactly at the section start is not). Checked through orch::lockViolations, the workspace service commit and
// the shared JSON command contract (cli, gui and mcp hosts), agent patches on a draft branch, edits outside the locked
// bars, and the person's unlock path (lock_change, which since RP-179 C07 #6 changes locks only).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick B = 1920;  // 4/4, 480 ppq

// Four 4-bar sections (bars 0-3, 4-7, 8-11, 12-15); "chorus" is bars 8-11 = ticks [8B, 12B). One note per bar on two
// tracks (half a bar long), one controller event per section start on the lead, one chord per section.
Composition song(bool lockChorus) {
    Composition c;
    c.title = "locked section fixture";
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = i == 2 ? "chorus" : "part" + std::to_string(i);
        s.type = i == 2 ? "chorus" : "verse";
        s.startBar = i * 4;
        s.bars = 4;
        s.locked = lockChorus && i == 2;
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
            n.velocity = 90;
            tr.notes.push_back(n);
        }
        if (t == 0)
            for (int s = 0; s < 4; ++s) tr.controls.push_back({s * 4 * B, ControlType::ControlChange, 1, 10 + s});
        c.tracks.push_back(tr);
    }
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * B;
        ch.duration = 4 * B;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}

Note* noteAt(Composition& c, std::size_t track, Tick start) {
    for (auto& n : c.tracks[track].notes)
        if (n.start == start) return &n;
    return nullptr;
}

bool refusedAsSection(const Composition& a, const Composition& b) {
    const auto v = orch::lockViolations(a, b);
    return v == std::vector<std::string>{"section:chorus"};
}

ws::ChangeRequest change(const ws::Snapshot& base, Composition score, ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
    ws::ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = ws::envelopeWithScore(base.envelope, std::move(score), "user").take();
    r.kind = kind;
    r.reason = "edit";
    return r;
}

}  // namespace

MG_TEST_MAIN(section_lock_notes_check) {
    const Composition locked = song(true);

    // ---------------- workspace service commit + shared command contract ----------------
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "locked section").take();
        CHECK(svc.commit(change(svc.snapshot("main").value(), song(false)), ws::Actor::user()).ok());
        CHECK(svc.commit(change(svc.snapshot("main").value(), song(true), ws::ChangeKind::LockChange), ws::Actor::user()).ok());
        const auto head = svc.snapshot("main").take();
        CHECK(head.envelope.locks.sections == std::vector<std::string>{"chorus"});
        const std::size_t versions = svc.history("main", 100).value().size();

        // Whole-score manual edit changing one note inside the locked bars: refused, nothing stored.
        Composition edited = head.envelope.score;
        noteAt(edited, 1, 9 * B)->pitch += 2;
        auto r = svc.commit(change(head, edited), ws::Actor::user());
        CHECK(!r.ok() && r.error().code == "ws.service.locked" && r.error().message.find("section:chorus") != std::string::npos);
        CHECK(svc.snapshot("main").value().token.str() == head.token.str());

        // An agent (the MCP host binds callers as agents) works on a draft branch from the locked version.
        const auto agent = ws::Actor::agent("arranger");
        auto branch = svc.createBranch("draft/arranger", ws::BranchKind::Draft, head.revision.id.str(), agent).take();
        auto draft = svc.snapshot(branch.name).take();

        // The same whole score through the shared command contract: the person on main (cli, gui hosts) and an agent
        // patch on the draft branch (mcp host). All refused with ws.service.locked.
        for (auto host : {ws::Host::Cli, ws::Host::Gui, ws::Host::Mcp}) {
            const bool mcp = host == ws::Host::Mcp;
            Json p = Json::object();
            p["branch"] = mcp ? branch.name : std::string("main");
            p["base"] = mcp ? draft.token.str() : head.token.str();
            p["kind"] = mcp ? "agent_patch" : "manual_edit";
            p["reason"] = "whole-score edit";
            p["score"] = toJson(edited);
            const Json resp = ws::executeCommand(svc, ws::makeCommand("change.commit", p), ws::hostActor(host));
            if (resp["ok"].asBool(false) || resp["error"]["code"].asString() != "ws.service.locked")
                std::fprintf(stderr, "host %d: %s\n", static_cast<int>(host), resp.dump().c_str());
            CHECK(!resp["ok"].asBool(false));
            CHECK(resp["error"]["code"].asString() == "ws.service.locked");
        }
        CHECK(svc.history("main", 100).value().size() == versions);
        CHECK(svc.snapshot(branch.name).value().token.str() == draft.token.str());

        // An agent patch through the service API touching the locked bars is refused too.
        auto ap = svc.commit(change(draft, edited, ws::ChangeKind::AgentPatch), agent);
        CHECK(!ap.ok() && ap.error().code == "ws.service.locked");
        // ... while the agent's edit outside the locked bars is accepted.
        Composition outside = draft.envelope.score;
        noteAt(outside, 1, 13 * B)->pitch += 2;
        CHECK(svc.commit(change(draft, outside, ws::ChangeKind::AgentPatch), agent).ok());

        // The person's edit outside the locked bars is accepted.
        Composition personOutside = head.envelope.score;
        noteAt(personOutside, 0, 3 * B)->pitch += 1;
        CHECK(svc.commit(change(head, personOutside), ws::Actor::user()).ok());

        // Unlock path: the person unlocks (lock_change). RP-179 C07 #6: a lock_change changes locks only, so unlocking and
        // changing the same notes in that one change is refused (ws.service.lock_change_content); unlock, then edit.
        auto cur = svc.snapshot("main").take();
        Composition unlocked = cur.envelope.score;
        unlocked.sections[2].locked = false;
        Composition unlockedEdited = unlocked;
        noteAt(unlockedEdited, 1, 9 * B)->pitch += 2;
        auto mixed = svc.commit(change(cur, unlockedEdited, ws::ChangeKind::LockChange), ws::Actor::user());
        CHECK(!mixed.ok() && mixed.error().code == "ws.service.lock_change_content");
        CHECK(svc.commit(change(cur, unlocked, ws::ChangeKind::LockChange), ws::Actor::user()).ok());
        CHECK(svc.snapshot("main").value().envelope.locks.sections.empty());
        CHECK(svc.commit(change(svc.snapshot("main").value(), unlockedEdited), ws::Actor::user()).ok());
    }

    // ---------------- two sections with one name, only the second is locked (MG-3558) ----------------
    {
        Composition two = song(false);
        two.sections[0].label = "chorus";  // bars 1-4; the locked one is bars 9-12
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "two choruses").take();
        CHECK(svc.commit(change(svc.snapshot("main").value(), two), ws::Actor::user()).ok());
        two.sections[2].locked = true;
        CHECK(svc.commit(change(svc.snapshot("main").value(), two, ws::ChangeKind::LockChange), ws::Actor::user()).ok());
        auto head = svc.snapshot("main").take();
        Composition edited = head.envelope.score;
        noteAt(edited, 1, 0)->pitch += 2;  // bar 1, in the chorus that is not locked
        CHECK(svc.commit(change(head, edited), ws::Actor::user()).ok());
        head = svc.snapshot("main").take();
        edited = head.envelope.score;
        noteAt(edited, 1, 9 * B)->pitch += 2;
        const auto r = svc.commit(change(head, edited), ws::Actor::user());
        CHECK(!r.ok() && r.error().code == "ws.service.locked" && r.error().message.find("section:chorus") != std::string::npos);
    }

    // ---------------- lock invariant (orch::lockViolations) ----------------
    {
        // Unlocked section: any note edit inside its bars passes.
        Composition open = song(false), e = open;
        noteAt(e, 0, 9 * B)->pitch += 1;
        CHECK(orch::lockViolations(open, e).empty());

        // Changed, removed and added notes inside the locked bars, on every track, are refused.
        Composition a = locked;
        noteAt(a, 0, 9 * B)->pitch += 1;  // changed pitch (lead)
        CHECK(refusedAsSection(locked, a));
        a = locked;
        noteAt(a, 1, 11 * B)->velocity = 40;  // changed velocity (bass, last bar of the section)
        CHECK(refusedAsSection(locked, a));
        a = locked;
        noteAt(a, 1, 8 * B)->start += 120;  // moved inside the section
        CHECK(refusedAsSection(locked, a));
        a = locked;
        std::erase_if(a.tracks[0].notes, [](const Note& n) { return n.start == 10 * B; });  // removed
        CHECK(refusedAsSection(locked, a));
        a = locked;
        {
            Note n;
            n.id = a.allocateId();
            n.start = 10 * B + 960;
            n.duration = 240;
            n.pitch = 72;
            a.tracks[1].notes.push_back(n);  // added
            a.tracks[1].sortEvents();
        }
        CHECK(refusedAsSection(locked, a));
        a = locked;
        a.tracks[0].controls[2].b = 99;  // controller event at the section start
        CHECK(refusedAsSection(locked, a));
        a = locked;
        a.chords[2].symbol = "Am";  // chord over the section
        CHECK(refusedAsSection(locked, a));

        // Edits outside the locked bars pass (before, after, other sections, other tracks).
        a = locked;
        noteAt(a, 0, 7 * B)->pitch += 2;   // bar 7, ends at 7B + 960 < 8B
        noteAt(a, 1, 12 * B)->pitch -= 1;  // first bar after the section
        noteAt(a, 0, 0)->velocity = 50;
        a.tracks[0].controls[3].b = 77;    // controller event at 12B (outside [8B, 12B))
        a.chords[1].symbol = "F";          // chord [4B, 8B) ends exactly at the section start
        CHECK(orch::lockViolations(locked, a).empty());

        // Boundary rule: a note whose sounding interval crosses into the locked bars is protected.
        a = locked;
        noteAt(a, 0, 7 * B)->duration = B;  // ends exactly at 8B: still outside
        CHECK(orch::lockViolations(locked, a).empty());
        Composition crossing = a;
        noteAt(crossing, 0, 7 * B)->duration = B + 1;  // now sounds into bar 8: adds material to the locked bars
        CHECK(refusedAsSection(locked, crossing));
        Composition held = locked;
        noteAt(held, 0, 7 * B)->duration = B + 480;  // a base whose bar-7 note already crosses into the section
        Composition heldEdit = held;
        noteAt(heldEdit, 0, 7 * B)->pitch += 1;  // changing the crossing note is refused
        CHECK(refusedAsSection(held, heldEdit));
        heldEdit = held;
        noteAt(heldEdit, 0, 11 * B)->duration = B + 480;  // a note leaving the section at its end changes it too
        CHECK(refusedAsSection(held, heldEdit));

        // The person's unlock (exempt section key) lets the same change through; the Section record check is unchanged.
        a = locked;
        noteAt(a, 0, 9 * B)->pitch += 1;
        CHECK(orch::lockViolations(locked, a, {"section:chorus"}).empty());
        a = locked;
        a.sections[2].energy = 0.9;
        CHECK(refusedAsSection(locked, a));
        a = locked;
        a.sections[2].locked = false;  // unlocking without the exemption is a change of the locked section
        CHECK(refusedAsSection(locked, a));
    }

    std::printf("section_lock_notes_check: OK\n");
    return 0;
}
