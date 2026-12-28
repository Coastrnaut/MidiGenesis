// MG-4400: when a later answer of an AI action can't be stored, the answers stored before it are listed in Approvals at once, and
// the action's record says what arrived without being stored. When the end of the action can't be written either, the caller gets
// what it needs to try again. Scripted MOCK answers only: no provider, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>

#include "tuned_answer_fixture.h"

using namespace tuned;

namespace {

using Before = std::function<void(int)>;

// Hands out `answers` as the studio does (each is stored before the next is "sent"); `before(n)` runs when answer n has arrived.
ContextProviderSeam counted(int& sent, std::vector<Json> answers, Before before) {
    return [&sent, answers = std::move(answers), before = std::move(before)](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 0;
        for (const auto& a : answers) {
            ++sent;
            ++reply.requests;
            before(sent);
            if (auto st = call.onAnswer(a, "mock-model-served"); !st.ok()) {
                reply.failure = ContextProviderFailure{st.error().code, st.error().message};
                break;
            }
            ++reply.delivered;
        }
        return reply;
    };
}
std::vector<Json> goodAnswers() { return {answer(guitarNote(45)), answer(guitarNote(47)), answer(guitarNote(48))}; }

Result<ContextActionView> vary(World& w, const ContextProviderSeam& seam, std::optional<UnfinishedAction>& unfinished) {
    const auto r = w.request(ContextActionKind::Vary, 3);
    auto p = w.actions->preview("main", r, true);
    if (!p.ok()) return p.error();
    return w.actions->create("main", r, p.value().digest, TaskActor::user(), seam, &unfinished);
}

std::string laterStoreFails() {
    World w;
    const auto head = w.song->snapshot("main").value().revision.id;
    int sent = 0;
    std::optional<UnfinishedAction> unfinished;
    auto v = vary(w, counted(sent, goodAnswers(), [&](int n) { if (n == 3) w.store.failNextCommitForTest(); }), unfinished);
    T_CHECK(v.ok() && unfinished && unfinished->recorded && unfinished->unstored.size() == 1);  // MG-4448
    T_CHECK(sent == 3 && v.value().requests == 3);
    T_CHECK(v.value().state == ContextActionState::Stored && v.value().candidates.size() == 2);
    T_CHECK(w.patchesWaiting() == 2);
    T_CHECK(v.value().failure == "ws.store.io" && !v.value().failureReason.empty() && v.value().unstored == 1);
    T_CHECK(has(v.value().stateText(), "1 more answer arrived but could not be stored: " + v.value().failureReason));
    T_CHECK(w.song->snapshot("main").value().revision.id == head);
    return {};
}

std::string handOverAgain() {
    World w;
    int sent = 0;
    std::optional<UnfinishedAction> unfinished;
    auto v = vary(w, counted(sent, goodAnswers(), [&](int n) { if (n == 3) w.store.setReadOnly(true); }), unfinished);
    T_CHECK(!v.ok() && v.error().code == "ctx.kept_unlisted" && has(v.error().message, "2 answers are stored in the song"));
    T_CHECK(unfinished && unfinished->candidates.size() == 2 && unfinished->asked == 3 && !unfinished->reason.empty());
    T_CHECK(!unfinished->listed && has(unfinished->unstoredText, "1 more answer arrived but could not be stored: "));
    T_CHECK(!w.actions->finish(*unfinished).ok());  // still not writable
    T_CHECK(w.patchesWaiting() == 0);
    w.store.setReadOnly(false);
    T_CHECK(w.actions->finish(*unfinished).ok());
    T_CHECK(w.patchesWaiting() == 2 && sent == 3);
    auto done = w.actions->load(unfinished->id);
    T_CHECK(done.ok() && done.value().state == ContextActionState::Stored && done.value().requests == 3 && done.value().unstored == 1);
    return {};
}

// The answers are listed, but the action's record can't be written: the next try writes only the record.
std::string recordOnlyAfter(int writes, bool& listed) {
    World w;
    int sent = 0;
    std::optional<UnfinishedAction> unfinished;
    auto v = vary(w, counted(sent, goodAnswers(), [&](int n) {
        if (n == 3) w.store.failCommitAfterForTest(writes);
    }), unfinished);
    listed = unfinished && unfinished->listed && unfinished->unstored.empty();  // MG-4448: not when an answer itself was not stored
    if (!listed) return {};
    T_CHECK(!v.ok() && v.error().code == "ctx.kept_unlisted");
    T_CHECK(has(v.error().message, "3 answers are stored and listed in Approvals") && unfinished->unstoredText.empty());
    T_CHECK(w.actions->finish(*unfinished).ok());
    T_CHECK(w.patchesWaiting() == 3);
    auto done = w.actions->load(unfinished->id);
    T_CHECK(done.ok() && done.value().candidates.size() == 3 && done.value().unstored == 0 && done.value().failure.empty());
    return {};
}

// Storing and listing take some writes; the one that fails here is moved on until it is the record's.
std::string recordOnly() {
    bool listed = false;
    for (int writes = 1; writes < 12 && !listed; ++writes)
        if (const std::string err = recordOnlyAfter(writes, listed); !err.empty()) return err;
    T_CHECK(listed);
    return {};
}

std::string firstStoreFails() {
    World w;
    int sent = 0;
    std::optional<UnfinishedAction> unfinished;
    auto v = vary(w, counted(sent, goodAnswers(), [&](int) { w.store.failNextCommitForTest(); }), unfinished);
    T_CHECK(!v.ok() && v.error().code == "ctx.answer_unstored" && sent == 1);  // MG-4448: the caller gets the answer
    T_CHECK(unfinished && unfinished->candidates.empty() && unfinished->unstored.size() == 1);
    T_CHECK(w.patchesWaiting() == 0);
    return {};
}

std::string refusedThenStoreFails() {
    World w;
    int sent = 0;
    std::optional<UnfinishedAction> unfinished;
    auto v = vary(w, counted(sent, {answer(guitarNote(10)), answer(guitarNote(45))}, [&](int n) { if (n == 2) w.store.failNextCommitForTest(); }),
                  unfinished);
    T_CHECK(!v.ok() && v.error().code == "ctx.answer_unstored" && unfinished && unfinished->unstored.size() == 1 && sent == 2);  // MG-4448
    T_CHECK(w.actions->discardUnstored(*unfinished).ok());
    const auto view = w.actions->load(unfinished->id);
    T_CHECK(view.ok() && view.value().state == ContextActionState::Failed && view.value().code == "ws.store.io");
    T_CHECK(view.value().refused == 1 && view.value().unstored == 1 && view.value().requests == 2);
    T_CHECK(has(view.value().stateText(), "AI activity") && has(view.value().stateText(), "1 more answer arrived but could not be stored"));
    T_CHECK(w.patchesWaiting() == 0);
    return {};
}

}  // namespace

MG_TEST_MAIN(mg4400_earlier_answers_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {{"later store fails", laterStoreFails},
                                 {"hand-over again", handOverAgain},
                                 {"record only", recordOnly},
                                 {"first store fails", firstStoreFails},
                                 {"refused, then store fails", refusedThenStoreFails}};
    int failed = 0;
    for (const auto& c : cases) {
        const std::string err = c.run();
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        failed += err.empty() ? 0 : 1;
    }
    if (failed == 0) std::printf("mg4400_earlier_answers_check: OK\n");
    return failed ? 1 : 0;
}
