#pragma once
// MG-4131 fixture: a song workspace whose song has a Bass (bars 1-20) and a Guitar part (one note per bar) and a tuning, and
// scripted MOCK answers for a contextual action. Nothing is sent to a real provider.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/theory/low_tuning.h"
#include "session_mode_fixture.h"

#define T_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace tuned {

using namespace mg;
using namespace mg::orch;
using mgtest::kModeBar;

inline constexpr int kGuitarProgram = 30;  // distortion guitar, usual lowest note E2 (40)
inline constexpr Tick kFree = 4 * kModeBar + kModeBar / 2;  // bar 5, beat 3: no note of the song starts here

inline Composition songWithGuitar(const char* tuning = "drop_c") {
    Composition c = mgtest::modeSong();
    Track t;
    t.id = c.allocateId();
    t.name = "Guitar";
    t.role = TrackRole::Guitar;
    t.program = kGuitarProgram;
    for (int b = 0; b < 20; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kModeBar;
        n.duration = kModeBar / 2;
        n.pitch = 52;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    if (tuning) (void)theory::setSongTuning(c, tuning);
    return c;
}

inline NotePatch guitarNote(int pitch, Tick at = kFree) {
    NotePatch p;
    p.add = {NoteAdd{"Guitar", pitch, at, kModeBar / 4, 90}};
    return p;
}
inline Json answer(const NotePatch& p, const char* words = "scripted mock reply") { return roleResultDocument(words, {}, p); }
inline IngestScope guitarScope() { return IngestScope::bars("bass_specialist", 5, 6, {"Guitar"}); }

struct World {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<ws::DocumentBridge> person;
    std::optional<SessionService> sessions;
    std::optional<ContextActionService> actions;
    Composition base;
    explicit World(const Composition& first = songWithGuitar()) {
        song.emplace(ws::WorkspaceService::create(store, "mg4131", ids).take());
        person.emplace(ws::DocumentBridge::attach(*song).take());
        (void)person->edit(first, "seed");
        base = song->snapshot("main").value().envelope.score;
        sessions.emplace(store, ids, mgtest::StepClock{});
        actions.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    ContextActionRequest request(ContextActionKind kind, int count = 1) const {
        ContextActionRequest r;
        r.action = kind;
        r.target = ContextTargetKind::Selection;
        r.context.surface = ContextSurface::LayeredRoll;
        for (const auto& n : base.tracks[1].notes)
            if (n.start >= 4 * kModeBar && n.start < 6 * kModeBar) r.context.notes.push_back(n.id);
        r.route = ContextRoute::Provider;
        r.text = "lower";
        r.providerProfile = "pp_0011223344556677";
        r.model = "mock-model";
        r.mock = true;
        r.count = count;
        return r;
    }
    Result<ContextActionView> act(const ContextActionRequest& r, const ContextProviderSeam& seam) {
        auto p = actions->preview("main", r, true);
        if (!p.ok()) return p.error();
        return actions->create("main", r, p.value().digest, TaskActor::user(), seam);
    }
    std::size_t patchesWaiting() {
        auto inbox = buildApprovalInbox(*song, *sessions);
        std::size_t n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
        return n;
    }
};

// Hands out the scripted answers one after the other, as the studio does: each is stored before the next is "sent".
inline ContextProviderSeam scripted(int& sent, std::vector<Json> answers) {
    return [&sent, answers = std::move(answers)](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 0;
        for (const auto& a : answers) {
            ++sent;
            ++reply.requests;
            if (auto st = call.onAnswer(a, "mock-model-served"); !st.ok()) {
                reply.failure = ContextProviderFailure{st.error().code, st.error().message};
                break;
            }
            ++reply.delivered;
        }
        return reply;
    };
}

inline bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace tuned
