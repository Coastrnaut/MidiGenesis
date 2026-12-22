// MG-4048: a contextual AI action stores each answer before the next request. A scripted MOCK seam that behaves like
// the studio's (it hands each good answer to onAnswer before it "sends" the next) answers good, good, then fails: two
// candidates wait for approval, the record counts three requests and names the failure. A store that refuses the first
// candidate stops the seam after one request. A seam without onAnswer is judged after the reply, as before, and a first
// failure is recorded as failed with one request. Offline: no provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define K_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ContextActionService> actions;
    Composition base;
    World() {
        song.emplace(WorkspaceService::create(store, "mg4048", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        (void)person.edit(mgtest::modeSong(), "seed");
        base = song->snapshot("main").value().envelope.score;
        sessions.emplace(store, ids, mgtest::StepClock{});
        actions.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    std::vector<StableId> bassNotes(int fromBar, int toBar) const {
        std::vector<StableId> out;
        for (const auto& t : base.tracks)
            if (t.name == "Bass")
                for (const auto& n : t.notes)
                    if (n.start >= (fromBar - 1) * kBar && n.start < toBar * kBar) out.push_back(n.id);
        return out;
    }
    std::size_t patchesWaiting() {
        auto inbox = buildApprovalInbox(*song, *sessions);
        std::size_t n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
        return n;
    }
};

ContextActionRequest varyRequest(const World& w, std::uint64_t seed) {
    ContextActionRequest r;
    r.action = ContextActionKind::Vary;
    r.target = ContextTargetKind::Selection;
    r.context.surface = ContextSurface::LayeredRoll;
    r.context.notes = w.bassNotes(5, 6);
    r.route = ContextRoute::Provider;
    r.text = "vary the bass in bars 5 and 6";
    r.providerProfile = "pp_0011223344556677";
    r.model = "mock-model";
    r.mock = true;
    r.count = 3;
    r.seed = seed;
    return r;
}

Json answer(int pitch) {  // one scripted MOCK answer: one Bass note inside bars 5-6, a different pitch each time
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, 4 * kBar + kBar / 2, kBar / 4, 90}};
    return roleResultDocument("scripted mock reply", {}, p);
}

// A seam like the studio's: request i answers good until `failAt` (1-based), which fails with `code`.
ContextProviderSeam handingSeam(int& sent, int failAt, std::string code, World* w = nullptr, bool readOnlyFirst = false) {
    return [&sent, failAt, code, w, readOnlyFirst](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 0;
        if (readOnlyFirst && w) w->store.setReadOnly(true);  // the song can no longer be written
        for (int i = 1; i <= call.count; ++i) {
            ++sent;
            ++reply.requests;
            if (i == failAt) {
                reply.failure = ContextProviderFailure{code, "mock: overloaded"};
                break;
            }
            if (!call.onAnswer) return Error{"test.call", "the service set no onAnswer"};
            if (auto st = call.onAnswer(answer(40 + i), "mock-model-served"); !st.ok()) {
                reply.failure = ContextProviderFailure{st.error().code, st.error().message};
                break;
            }
            ++reply.delivered;
        }
        return reply;
    };
}

std::string goodGoodFailure() {
    World w;
    auto r = varyRequest(w, 11);
    auto p = w.actions->preview("main", r, true);
    K_CHECK(p.ok());
    int sent = 0;
    auto v = w.actions->create("main", r, p.value().digest, TaskActor::user(), handingSeam(sent, 3, "provider.overloaded"));
    K_CHECK(v.ok());
    K_CHECK(sent == 3);
    K_CHECK(v.value().state == ContextActionState::Stored);
    K_CHECK(v.value().candidates.size() == 2);
    K_CHECK(v.value().requests == 3);
    K_CHECK(v.value().failure == "provider.overloaded");
    K_CHECK(v.value().stateText().find("stopped early (provider.overloaded)") != std::string::npos);
    K_CHECK(w.patchesWaiting() == 2);
    for (const auto& h : v.value().candidates) {
        auto l = loadCandidate(*w.song, h);
        K_CHECK(l.ok() && l.value().record.provenance.mock);
    }
    return {};
}

std::string storedBeforeTheNextSend() {
    // The candidates exist in the song (not only in memory) when the third request goes out.
    World w;
    auto r = varyRequest(w, 12);
    auto p = w.actions->preview("main", r, true).take();
    std::size_t candidatesAtThird = 0;
    int sent = 0;
    auto seam = [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 0;
        for (int i = 1; i <= call.count; ++i) {
            ++sent;
            ++reply.requests;
            if (i == 3) {
                auto rd = w.store.read();
                auto evs = rd.value()->events(100000).value();
                for (const auto& e : evs) candidatesAtThird += e.kind == kCandidateStoredEvent ? 1 : 0;
                reply.failure = ContextProviderFailure{"provider.overloaded", "mock"};
                break;
            }
            if (auto st = call.onAnswer(answer(50 + i), "m"); !st.ok()) return st.error();
            ++reply.delivered;
        }
        return reply;
    };
    auto v = w.actions->create("main", r, p.digest, TaskActor::user(), seam);
    K_CHECK(v.ok() && v.value().candidates.size() == 2);
    K_CHECK(candidatesAtThird == 2);
    return {};
}

std::string storeFailureStops() {
    World w;
    auto r = varyRequest(w, 13);
    auto p = w.actions->preview("main", r, true).take();
    int sent = 0;
    auto v = w.actions->create("main", r, p.digest, TaskActor::user(), handingSeam(sent, 99, "", &w, true));
    w.store.setReadOnly(false);
    K_CHECK(!v.ok());   // the action ends with the store's error
    K_CHECK(sent == 1);  // no second request after the store refused the first answer
    return {};
}

std::string firstFailureAndOldSeams() {
    World w;
    // The first request fails: failed, one request, the code.
    auto r = varyRequest(w, 14);
    auto p = w.actions->preview("main", r, true).take();
    int sent = 0;
    auto v = w.actions->create("main", r, p.digest, TaskActor::user(), handingSeam(sent, 1, "provider.overloaded"));
    K_CHECK(v.ok() && v.value().state == ContextActionState::Failed);
    K_CHECK(v.value().code == "provider.overloaded" && v.value().requests == 1 && v.value().failure.empty());
    K_CHECK(sent == 1);
    // A seam that ignores onAnswer returns every answer; they are judged after the reply, as before.
    auto r2 = varyRequest(w, 15);
    auto p2 = w.actions->preview("main", r2, true).take();
    auto old = [](const ContextProviderCall&) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.roleResults = {answer(60), answer(61), answer(62)};
        reply.requests = 3;
        return reply;
    };
    auto v2 = w.actions->create("main", r2, p2.digest, TaskActor::user(), old);
    K_CHECK(v2.ok() && v2.value().state == ContextActionState::Stored && v2.value().candidates.size() == 3);
    K_CHECK(v2.value().requests == 3 && v2.value().failure.empty());
    return {};
}

}  // namespace

MG_TEST_MAIN(mg4048_context_answers_kept) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"good, good, failure", goodGoodFailure},
        {"stored before the next send", storedBeforeTheNextSend},
        {"store failure stops", storeFailureStops},
        {"first failure and seams without onAnswer", firstFailureAndOldSeams},
    };
    int failed = 0;
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        if (!err.empty()) ++failed;
    }
    if (failed) {
        std::printf("mg4048_context_answers_kept: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("mg4048_context_answers_kept ac01: OK\n");
    return 0;
}
