// MG-4448: an AI answer that arrived and could not be stored in the song is handed to the caller, who can store it later: on the
// version it was made for, once, listed in Approvals or among the refused answers, and counted in the action's record.
// Scripted MOCK answers only: no provider, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>

#include "tuned_answer_fixture.h"

using namespace tuned;

namespace {

struct Case {
    World w;
    int sent = 0;
    std::optional<UnfinishedAction> kept;

    // `before(n)` runs when answer n has arrived; `all`: every answer is handed over, also after one could not be stored.
    Result<ContextActionView> run(std::vector<Json> answers, const std::function<void(int)>& before, bool all = false) {
        const auto r = w.request(ContextActionKind::Vary, static_cast<int>(answers.size()));
        auto p = w.actions->preview("main", r, true);
        if (!p.ok()) return p.error();
        return w.actions->create("main", r, p.value().digest, TaskActor::user(), [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
            ContextProviderReply reply;
            reply.requests = 0;
            for (const auto& a : answers) {
                before(++sent);
                ++reply.requests;
                const auto st = call.onAnswer(a, "mock-model-served");
                if (st.ok()) ++reply.delivered;
                else if (!all) {
                    reply.failure = ContextProviderFailure{st.error().code, st.error().message};
                    break;
                }
            }
            return reply;
        }, &kept);
    }
    std::string head() { return w.song->snapshot("main").value().revision.id.str(); }
    ContextActionView view() { return w.actions->load(kept->id).value(); }
};

std::string lateAnswerOnItsVersion() {
    Case c;
    const std::string asked = c.head();
    auto v = c.run({answer(guitarNote(45), "one more note")}, [&](int) { c.w.store.failNextCommitForTest(); });
    T_CHECK(!v.ok() && v.error().code == "ctx.answer_unstored" && c.sent == 1);
    T_CHECK(c.kept && c.kept->unstored.size() == 1 && !c.kept->unstoredReason.empty() && !c.kept->recorded);
    T_CHECK(has(c.kept->unstored.front().text, "one more note"));
    T_CHECK(c.w.patchesWaiting() == 0);

    Composition edited = c.w.base;
    edited.tracks[0].notes[0].velocity = edited.tracks[0].notes[0].velocity == 64 ? 65 : 64;
    T_CHECK(c.w.person->edit(edited, "edited meanwhile").ok());
    const std::string now = c.head();
    T_CHECK(now != asked);
    const auto stored = c.w.actions->storeUnstored(*c.kept);
    T_CHECK(stored.ok() && c.kept->unstored.empty() && c.kept->recorded);
    T_CHECK(c.w.patchesWaiting() == 1 && c.head() == now && c.sent == 1);
    const auto view = c.view();
    T_CHECK(view.state == ContextActionState::Stored && view.requests == 1 && view.unstored == 0 && view.failure.empty());
    T_CHECK(view.candidates.size() == 1);
    const auto inbox = buildApprovalInbox(*c.w.song, *c.w.sessions);
    bool stale = false;
    for (const auto& i : inbox.value().items)
        if (i.kind == InboxItemKind::Patch) stale = i.stale;
    T_CHECK(stale);  // made for the version before the edit
    const auto made = loadCandidate(*c.w.song, view.candidates.front());
    T_CHECK(made.ok() && made.value().envelope.score.tracks[0].notes[0].velocity == c.w.base.tracks[0].notes[0].velocity);
    return {};
}

std::string lateAfterTheOthersWereDecided() {
    Case c;
    auto v = c.run({answer(guitarNote(45)), answer(guitarNote(47)), answer(guitarNote(48))}, [&](int n) { if (n == 3) c.w.store.failNextCommitForTest(); });
    T_CHECK(v.ok() && v.value().candidates.size() == 2 && v.value().unstored == 1);
    T_CHECK(c.kept && c.kept->unstored.size() == 1 && c.kept->recorded && c.w.patchesWaiting() == 2);
    for (int k = 0; k < 2 && c.w.patchesWaiting() > 0; ++k) {  // a decision about one alternative decides the action
        const auto inbox = buildApprovalInbox(*c.w.song, *c.w.sessions);
        T_CHECK(inbox.ok());
        const InboxItem* waiting = nullptr;
        for (const auto& i : inbox.value().items)
            if (i.kind == InboxItemKind::Patch) waiting = &i;
        T_CHECK(waiting);
        ApprovalInboxActions actions(*c.w.song, *c.w.sessions, c.w.ids, mgtest::StepClock{});
        T_CHECK(actions.decide(*waiting, DecisionChoice::Reject, TaskActor::user(), "no").ok());
    }
    T_CHECK(c.w.patchesWaiting() == 0);
    T_CHECK(c.w.actions->storeUnstored(*c.kept).ok());
    T_CHECK(c.w.patchesWaiting() == 1 && c.sent == 3);
    const auto view = c.view();
    T_CHECK(view.candidates.size() == 3 && view.unstored == 0 && view.failure.empty());
    return {};
}

std::string joinsTheWaitingOnes() {
    Case c;
    (void)c.run({answer(guitarNote(45)), answer(guitarNote(47)), answer(guitarNote(48))}, [&](int n) { if (n == 3) c.w.store.failNextCommitForTest(); });
    T_CHECK(c.kept && c.w.patchesWaiting() == 2);
    T_CHECK(c.w.actions->storeUnstored(*c.kept).ok());
    T_CHECK(c.w.patchesWaiting() == 3 && c.view().candidates.size() == 3);
    return {};
}

// The song fails again at each write of the retry in turn; whatever was written before it, the answer is there once in the end.
std::string secondFailureStoresNoneTwice() {
    int failures = 0;
    for (int writes = 0; writes < 8; ++writes) {
        Case c;
        (void)c.run({answer(guitarNote(45))}, [&](int) { c.w.store.failNextCommitForTest(); });
        T_CHECK(c.kept && c.kept->unstored.size() == 1);
        if (writes == 0) c.w.store.failNextCommitForTest();
        else c.w.store.failCommitAfterForTest(writes);
        const bool first = c.w.actions->storeUnstored(*c.kept).ok();
        failures += first ? 0 : 1;
        T_CHECK(first || !c.kept->unstored.empty() || !c.kept->reason.empty());
        for (int k = 0; k < 3; ++k) (void)c.w.actions->storeUnstored(*c.kept);
        T_CHECK(c.kept->unstored.empty() && c.kept->recorded && c.w.patchesWaiting() == 1);
        T_CHECK(c.view().candidates.size() == 1 && c.sent == 1);
    }
    T_CHECK(failures >= 2);
    return {};
}

std::string refusedAnswer() {
    Case c;
    auto v = c.run({answer(guitarNote(10))}, [&](int) { c.w.store.failNextCommitForTest(); });
    T_CHECK(!v.ok() && v.error().code == "ctx.answer_unstored" && c.kept->unstored.size() == 1 && c.kept->unstored.front().refused);
    T_CHECK(c.w.actions->storeUnstored(*c.kept).ok());
    const auto view = c.view();
    T_CHECK(view.state == ContextActionState::Refused && view.refused == 1 && view.unstored == 0 && view.candidates.empty());
    T_CHECK(c.w.patchesWaiting() == 0);
    return {};
}

std::string severalAnswers() {
    Case c;
    auto v = c.run({answer(guitarNote(45)), answer(guitarNote(10)), answer(guitarNote(48))}, [&](int n) { if (n == 1) c.w.store.failNextCommitForTest(); }, true);
    T_CHECK(!v.ok() && c.kept && c.kept->unstored.size() == 3);
    T_CHECK(c.w.actions->storeUnstored(*c.kept).ok());
    const auto view = c.view();
    T_CHECK(view.candidates.size() == 2 && view.refused == 1 && view.unstored == 0 && c.w.patchesWaiting() == 2);
    return {};
}

std::string discarded() {
    Case c;
    (void)c.run({answer(guitarNote(45))}, [&](int) { c.w.store.failNextCommitForTest(); });
    T_CHECK(c.w.actions->discardUnstored(*c.kept).ok());
    const auto view = c.view();
    T_CHECK(view.state == ContextActionState::Failed && view.unstored == 1 && view.candidates.empty() && c.w.patchesWaiting() == 0);
    return {};
}

}  // namespace

MG_TEST_MAIN(mg4448_unstored_answer_check) {
    struct Named {
        const char* name;
        std::string (*run)();
    };
    static const Named cases[] = {{"late answer on its version", lateAnswerOnItsVersion},
                                  {"late after the others were decided", lateAfterTheOthersWereDecided},
                                  {"joins the waiting ones", joinsTheWaitingOnes},
                                  {"second failure stores none twice", secondFailureStoresNoneTwice},
                                  {"refused answer", refusedAnswer},
                                  {"several answers", severalAnswers},
                                  {"discarded", discarded}};
    int failed = 0;
    for (const auto& c : cases) {
        const std::string err = c.run();
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        failed += err.empty() ? 0 : 1;
    }
    if (failed == 0) std::printf("mg4448_unstored_answer_check: OK\n");
    return failed ? 1 : 0;
}
