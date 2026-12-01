#pragma once
// Guided-session song for the fault-injection helpers (MG-560 candidates, MG-561 approval). A real song folder with the
// shared 20-bar mode song (Bass) plus a locked Pad track and a locked Bass note, a guided MG-359 session on main whose
// plan the person approved through the MG-454 inbox, the foundation tasks (form, harmony, motif) done and bass@s01
// running for the bass_specialist. Scripted fixtures only: nothing is sent to any provider.
#include <memory>
#include <optional>
#include <string>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::fault {

inline Composition sessionSong() {
    Composition c = mgtest::modeSong();
    c.tracks[0].notes[0].locked = true;  // a locked note
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.locked = true;  // a locked track
    for (int b = 0; b < 20; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * mgtest::kModeBar;
        n.duration = mgtest::kModeBar;
        n.pitch = 60 + (b % 4);
        pad.notes.push_back(n);
    }
    c.tracks.push_back(pad);
    return c;
}

struct SessionSong {
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::optional<ws::WorkspaceService> song;
    std::optional<ws::DocumentBridge> person;
    std::unique_ptr<orch::SessionService> sessions;
    std::unique_ptr<orch::GuidedMode> guided;
    std::unique_ptr<orch::ApprovalInboxActions> actions;
    ws::SessionId session;

    Status move(const std::string& key, orch::TaskState to, const orch::TaskActor& a) {
        const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState s,
                                        const orch::TaskActor& actor) -> Status {
            auto r = guided->transition(t, from, n, s, actor, "fixture");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        return mgtest::moveTask(*sessions, session, key, to, a, gated);
    }
};

inline Result<std::unique_ptr<SessionSong>> createSessionSong(const std::string& folder) {
    auto out = std::make_unique<SessionSong>();
    auto opened = ws::SqliteWorkspaceStore::open(folder + "/" + ws::kDatabaseFileName);
    if (!opened.ok()) return opened.error();
    out->store = std::move(opened).take();
    ws::IdGenerator& ids = ws::processIdGenerator();
    auto song = ws::WorkspaceService::create(*out->store, "Session crash", ids);
    if (!song.ok()) return song.error();
    out->song.emplace(std::move(song).take());
    auto person = ws::DocumentBridge::attach(*out->song);
    if (!person.ok()) return person.error();
    out->person.emplace(std::move(person).take());
    if (auto e = out->person->edit(sessionSong(), "seed"); !e.ok()) return e.error();
    out->sessions = std::make_unique<orch::SessionService>(*out->store, ids, mgtest::StepClock{});
    out->guided = std::make_unique<orch::GuidedMode>(*out->song, *out->sessions, ids, mgtest::StepClock{});
    out->actions = std::make_unique<orch::ApprovalInboxActions>(*out->song, *out->sessions, ids, mgtest::StepClock{});
    auto sid = mgtest::createModeSession(*out->sessions, ws::SessionMode::Guided, "main");
    if (!sid.ok()) return sid.error();
    out->session = sid.value();
    auto inbox = orch::buildApprovalInbox(*out->song, *out->sessions);
    if (!inbox.ok()) return inbox.error();
    if (inbox.value().items.size() != 1) return Error{"test.inbox", "expected the plan only"};
    if (auto d = out->actions->decide(inbox.value().items[0], orch::DecisionChoice::Approve, orch::TaskActor::user(), "plan ok"); !d.ok())
        return d.error();
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (orch::TaskState s : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
            if (auto st = out->move(k, s, orch::TaskActor::systemActor()); !st.ok()) return st.error();
    if (auto st = out->move("bass@s01", orch::TaskState::Ready, orch::TaskActor::systemActor()); !st.ok()) return st.error();
    if (auto st = out->move("bass@s01", orch::TaskState::Running, orch::TaskActor::agent("bass_specialist")); !st.ok()) return st.error();
    if (auto r = out->person->refresh(); !r.ok()) return r.error();
    return out;
}

}  // namespace mg::fault
