// MG-4131: a received AI answer that is refused says why in words and is kept in the song. Modes:
//   kept           stored before the next request goes out; the notes equal the answer; listed again after reopening, nothing sent
//   store_failure  the store refuses the record: the action ends with the store's error after one request
//   revision       the same for a revision; one record, one request; the original stays
//   old_song       records written before this feature read as before; a damaged record hides no other
//   private        no word of the answer and no invented track name is stored
//   words          action, preview, revision and variant name track, bar, beat, note and range
// Offline: scripted MOCK answers only.
#include "mg_test_main.h"

#include <cstdio>

#include "midigenesis/ai/audit.h"
#include "midigenesis/orchestration/ai_activity.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "tuned_answer_fixture.h"

using namespace tuned;

namespace {

constexpr const char* kWhy = "Guitar, bar 5, beat 3: pitch 35 (B1) is outside drop c guitar C2..E6 (36..88)";
constexpr const char* kPlace = "The answer is kept: AI activity, Refused AI answers. Nothing was sent again.";

std::string kept() {
    World w;
    int sent = 0;
    std::size_t keptAtSecond = 99;
    NotePatch low = guitarNote(35);
    low.add.push_back(NoteAdd{"Guitar", 40, kFree + 480, 240, 80});
    low.remove = {w.base.tracks[1].notes[5].id};
    auto seam = [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        ++sent;
        (void)call.onAnswer(answer(low), "mock-model-served");
        keptAtSecond = refusedAnswers(w.store).value().answers.size();
        ++sent;
        (void)call.onAnswer(answer(guitarNote(36)), "mock-model-served");
        reply.requests = 2;
        reply.delivered = 2;
        return reply;
    };
    auto v = w.act(w.request(ContextActionKind::Vary, 2), seam);
    T_CHECK(v.ok() && sent == 2 && keptAtSecond == 1);
    T_CHECK(v.value().state == ContextActionState::Stored && v.value().candidates.size() == 1);
    T_CHECK(v.value().refused == 1 && v.value().refusedWithNotes == 1);
    T_CHECK(has(v.value().stateText(), kWhy) && has(v.value().stateText(), kPlace));
    // Read again from the store, as after a restart.
    auto reopened = ws::WorkspaceService::open(w.store, w.ids).take();
    SessionService sessions(w.store, w.ids, mgtest::StepClock{});
    auto list = refusedAnswers(reopened.store());
    T_CHECK(list.ok() && list.value().answers.size() == 1 && list.value().unreadable == 0);
    const RefusedAnswer& a = list.value().answers[0];
    T_CHECK(a.notes && notePatchHash(*a.notes) == notePatchHash(low));
    T_CHECK(a.of == v.value().id && a.code == "ingest.instrument_range" && a.model == "mock-model-served" && a.mock);
    T_CHECK(a.lines.size() == 3 && has(a.lines[0], "add Guitar, bar 5, beat 3: B1 (35)") && has(a.lines[2], "remove Guitar, bar 6, beat 1: E3 (52)"));
    T_CHECK(has(a.title, "Vary") && has(a.title, "Guitar"));
    auto activity = buildAiActivity(reopened, sessions);
    T_CHECK(activity.ok() && activity.value().refused.size() == 1 && !activity.value().empty());
    T_CHECK(has(activity.value().text(), "Refused AI answers:") && has(activity.value().text(), kWhy));
    T_CHECK(sent == 2);

    // An answer that could not be read: the reason is kept, without notes.
    World u;
    auto cut = [](const ContextProviderCall&) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 1;
        reply.failure = ContextProviderFailure{kContextReplyCutOff, "the answer was cut off"};
        return reply;
    };
    auto f = u.act(u.request(ContextActionKind::Vary, 2), cut);
    T_CHECK(f.ok() && f.value().state == ContextActionState::Failed && f.value().refused == 1 && f.value().refusedWithNotes == 0);
    T_CHECK(has(f.value().stateText(), "The reason is kept") && has(f.value().stateText(), "no notes could be read"));
    auto one = refusedAnswers(u.store).take();
    T_CHECK(one.answers.size() == 1 && !one.answers[0].notes && one.answers[0].reasons == std::vector<std::string>{"the answer was cut off"});
    // A failure without an answer leaves no record.
    World n;
    auto down = [](const ContextProviderCall&) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 1;
        reply.failure = ContextProviderFailure{"provider.overloaded", "mock"};
        return reply;
    };
    T_CHECK(n.act(n.request(ContextActionKind::Vary, 2), down).ok() && refusedAnswers(n.store).value().answers.empty());
    // The largest answer: 512 changes. The notes are complete, the lines are shortened.
    World big;
    NotePatch many;
    for (int i = 0; i < static_cast<int>(kMaxPatchOps); ++i) many.add.push_back(NoteAdd{"Guitar", 10 + i % 25, kFree + i, 10, 80});
    int one1 = 0;
    auto b = big.act(big.request(ContextActionKind::Regenerate), scripted(one1, {answer(many)}));
    T_CHECK(b.ok() && b.value().refused == 1);
    auto large = refusedAnswers(big.store).take();
    T_CHECK(large.answers.size() == 1 && large.answers[0].notes && large.answers[0].notes->size() == kMaxPatchOps);
    T_CHECK(!large.answers[0].lines.empty() && large.answers[0].lines.size() <= kMaxRefusedNoteLines);
    // A sentence is said once: 25 different ones, of which 20 are kept and three are shown.
    T_CHECK(large.answers[0].reasons.size() == kMaxRefusalReasons && has(refusalText(large.answers[0].reasons), "and 17 more"));
    return {};
}

std::string storeFailure() {
    World w;
    int sent = 0;
    auto r = w.request(ContextActionKind::Vary, 3);
    auto p = w.actions->preview("main", r, true).take();
    auto inner = scripted(sent, {answer(guitarNote(35)), answer(guitarNote(36)), answer(guitarNote(37))});
    auto v = w.actions->create("main", r, p.digest, TaskActor::user(), [&](const ContextProviderCall& call) {
        w.store.setReadOnly(true);
        return inner(call);
    });
    w.store.setReadOnly(false);
    T_CHECK(!v.ok() && sent == 1);
    return {};
}

struct Revised {
    ws::SessionId session;
    StoredCandidate parent;
};
Revised parentOf(World& w) {
    Revised r;
    r.session = mgtest::createModeSession(*w.sessions, ws::SessionMode::Guided, "main").take();
    r.parent = mgtest::produceCandidate(*w.song, *w.sessions, r.session, "bass@s01", "main", 43).take();
    return r;
}
RevisionRequestSpec revisionSpec(const std::string& parent, RevisionRoute route) {
    RevisionRequestSpec s;
    s.parent = parent;
    s.text = "lower";
    s.tracks = {"Guitar"};
    s.route = route;
    if (route == RevisionRoute::Provider) {
        s.providerProfile = "pp_0011223344556677";
        s.model = "mock-model";
        s.mock = true;
    } else {
        s.exactEdit = guitarNote(35, kModeBar / 2);
    }
    return s;
}
Result<RevisionRequestView> revise(World& w, const std::string& parent, const Json& reply) {
    auto saved = saveRevisionRequest(*w.song, w.ids, revisionSpec(parent, RevisionRoute::Provider), TaskActor::user(), ws::UtcTime{1700000300000});
    if (!saved.ok()) return saved.error();
    auto d = beginRevisionDispatch(*w.song, w.ids, saved.value().id, true, false, TaskActor::user(), ws::UtcTime{1700000301000});
    if (!d.ok()) return d.error();
    return finishRevisionDispatch(*w.song, w.ids, d.value(), Result<RevisionReply>(RevisionReply{reply, 1, {}, "served"}), ws::UtcTime{1700000302000});
}

std::string revision() {
    World w;
    const auto base = parentOf(w);
    auto v = revise(w, base.parent.recordHash, answer(guitarNote(35, kModeBar / 2)));
    T_CHECK(v.ok() && v.value().state == RevisionState::Refused && v.value().kept && v.value().keptNotes && v.value().dispatches == 1);
    auto again = loadRevisionRequest(*w.song, v.value().id).take();
    T_CHECK(has(again.stateText(), "Guitar, bar 1, beat 3: pitch 35 (B1) is outside drop c guitar") && has(again.stateText(), kPlace));
    auto list = refusedAnswers(w.store).take();
    T_CHECK(list.answers.size() == 1 && list.answers[0].of == v.value().id && list.answers[0].title == "Revision: Guitar, bar 1" && list.answers[0].notes);
    T_CHECK(listCandidates(*w.song, base.parent.record.task).value().size() == 1);
    // Offline: the reason in words, nothing kept (nothing was paid for).
    auto saved = saveRevisionRequest(*w.song, w.ids, revisionSpec(base.parent.recordHash, RevisionRoute::Offline), TaskActor::user(), ws::UtcTime{5}).take();
    auto off = applyOfflineRevision(*w.song, w.ids, saved.id, TaskActor::user(), ws::UtcTime{6});
    T_CHECK(off.ok() && off.value().state == RevisionState::Refused && !off.value().reason.empty() && !off.value().kept);
    T_CHECK(refusedAnswers(w.store).value().answers.size() == 1);
    return {};
}

void append(World& w, const char* kind, const std::string& subject, const std::string& payload) {
    auto tx = w.store.write().take();
    (void)tx->appendEvent(ws::EventRecord{w.ids.next<ws::IdKind::Event>().value(), kind, subject, payload, ws::UtcTime{1700000900000}});
    (void)tx->commit();
}

std::string oldSong() {
    World w;
    int sent = 0;
    auto v = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {answer(guitarNote(35))})).take();
    // The result as older versions wrote it: without reason and count.
    for (const auto& e : w.store.read().value()->events(1000).value()) {
        if (e.kind != std::string(kContextResultEvent)) continue;
        Json j = Json::parse(e.payload).take();
        for (const char* key : {"reason", "refused", "refusedWithNotes"}) j.mutObject().erase(key);
        append(w, kContextResultEvent, e.subject.value_or(""), j.dump());
        break;
    }
    auto listed = w.actions->list();
    T_CHECK(listed.ok() && listed.value().size() == 1 && listed.value()[0].refused == 0 && listed.value()[0].reason.empty());
    T_CHECK(listed.value()[0].stateText() == "refused (ingest.instrument_range): no candidate was stored");
    // A damaged record is counted; the other one is still listed.
    append(w, kRefusedAnswerEvent, v.task.str(), "{not json");
    auto list = refusedAnswers(w.store);
    T_CHECK(list.ok() && list.value().answers.size() == 1 && list.value().unreadable == 1);
    auto activity = buildAiActivity(*w.song, *w.sessions);
    T_CHECK(activity.ok() && activity.value().refused.size() == 1 && has(activity.value().text(), "1 record of refused answers could not be read"));
    // Many of them: the newest 20 are listed, older ones are counted and stay stored.
    for (int i = 1; i <= 20; ++i) {
        RefusedAnswer more;
        more.of = v.id;
        more.task = v.task;
        more.title = "answer " + std::to_string(i);
        more.reasons = {"a reason"};
        T_CHECK(keepRefusedAnswer(*w.song, w.ids, more, ws::UtcTime{1700001000000 + i}).ok());
    }
    activity = buildAiActivity(*w.song, *w.sessions);
    T_CHECK(activity.ok() && activity.value().refused.size() == 20 && activity.value().earlierRefused == 1);
    T_CHECK(activity.value().refused.front().title == "answer 20" && activity.value().refused.back().title == "answer 1");
    T_CHECK(has(activity.value().text(), "1 earlier refused answer") && refusedAnswers(w.store).value().answers.size() == 21);
    return {};
}

std::string privateWords() {
    World w;
    int sent = 0;
    NotePatch p = guitarNote(35);
    p.add.push_back(NoteAdd{"SECRET-TRACK", 60, kFree, 240, 80});
    auto v = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {answer(p, "SECRET-SENTENCE of the model")}));
    T_CHECK(v.ok() && v.value().refused == 1);
    auto rd = w.store.read().take();
    for (const auto& e : rd->events(1000).value()) {
        T_CHECK(!has(e.payload, "SECRET"));
        if (e.kind != std::string(kRefusedAnswerEvent)) continue;
        auto bytes = rd->blobs().get(Json::parse(e.payload).value()["notes"].asString());
        T_CHECK(bytes.ok() && !has(bytes.value(), "SECRET"));
    }
    auto list = refusedAnswers(w.store).take();
    T_CHECK(list.answers.size() == 1 && has(list.answers[0].lines[1], "a track that this song does not have"));
    return {};
}

std::string words() {
    World w;
    int sent = 0;
    auto v = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {answer(guitarNote(35))}));
    T_CHECK(v.ok() && v.value().state == ContextActionState::Refused && v.value().reason == kWhy);
    T_CHECK(v.value().stateText() ==
            std::string("refused (ingest.instrument_range): no candidate was stored. ") + kWhy + ". " + kPlace);
    // An empty answer.
    auto none = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {answer(NotePatch{})}));
    T_CHECK(none.ok() && none.value().state == ContextActionState::Refused && !none.value().reason.empty());
    // A variant: words beside the code.
    const auto sid = mgtest::createModeSession(*w.sessions, ws::SessionMode::Guided, "main").take();
    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec vs;
    vs.task = mgtest::taskId(*w.sessions, sid, "bass@s02");
    vs.count = 1;
    vs.baseSeed = 1;
    vs.tracks = {"Guitar"};
    auto job = jobs.request(vs, TaskActor::user());
    T_CHECK(job.ok());
    auto ran = jobs.run(job.value().id, [](const VariantWork&) -> Result<VariantProduct> {
        VariantProduct p;
        p.roleResult = answer(guitarNote(35));
        return p;
    }, TaskActor::user());
    T_CHECK(ran.ok() && ran.value().rows[0].result && ran.value().rows[0].result->message == kWhy);
    T_CHECK(jobs.load(job.value().id).value().rows[0].result->message == kWhy);
    // A variant that changes no note, and a model that sent no answer: words too, not only a code.
    std::string missing;
    auto same = jobs.request(vs, TaskActor::user());
    T_CHECK(same.ok());
    auto unchanged = jobs.run(same.value().id, [](const VariantWork&) -> Result<VariantProduct> {
        VariantProduct p;
        p.roleResult = answer(NotePatch{});
        return p;
    }, TaskActor::user());
    T_CHECK(unchanged.ok() && unchanged.value().rows[0].result && unchanged.value().rows[0].result->code == "ingest.no_change");
    if (unchanged.value().rows[0].result->message != "the answer changes no note") missing += "variant without a change; ";
    auto silent = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {}));
    T_CHECK(silent.ok() && silent.value().state == ContextActionState::Refused && silent.value().code == "ctx.empty_reply");
    T_CHECK(silent.value().refused == 0);
    if (!has(silent.value().stateText(), "the model sent no answer")) missing += "no answer; ";
    if (!missing.empty()) return "without words: " + missing;
    return {};
}

// MG-4969: the answer of another model than the pinned one is kept with its notes and is no candidate; one that names no model is
// kept without a model name; a later refusal, which was never sent, keeps nothing.
std::string otherModel() {
    World w;
    ContextProviderFailure why{ai::kPinMismatchCode, "the answer came from model-b, not from the pinned model-a", "model-b", "", true, answer(guitarNote(36))};
    auto seam = [&](const ContextProviderCall&) -> Result<ContextProviderReply> {
        ContextProviderReply reply;
        reply.requests = 1;
        reply.failure = why;
        return reply;
    };
    auto v = w.act(w.request(ContextActionKind::Regenerate), seam);
    T_CHECK(v.ok() && v.value().candidates.empty() && v.value().refused == 1 && v.value().refusedWithNotes == 1);
    T_CHECK(has(v.value().stateText(), "model-b") && has(v.value().stateText(), "model-a") && has(v.value().stateText(), kPlace));
    T_CHECK(w.patchesWaiting() == 0);
    auto list = refusedAnswers(w.store).take();
    T_CHECK(list.answers.size() == 1 && list.answers[0].code == ai::kPinMismatchCode && list.answers[0].model == "model-b");
    T_CHECK(list.answers[0].notes && notePatchHash(*list.answers[0].notes) == notePatchHash(guitarNote(36)));

    why = {ai::kPinNotReportedCode, "the answer did not name its model", "", "", true, std::nullopt};
    T_CHECK(w.act(w.request(ContextActionKind::Regenerate), seam).ok());
    list = refusedAnswers(w.store).take();
    T_CHECK(list.answers.size() == 2 && list.answers[0].model.empty() && !list.answers[0].notes);

    why = {ai::kPinMismatchCode, "nothing was sent"};
    T_CHECK(w.act(w.request(ContextActionKind::Regenerate), seam).ok());
    T_CHECK(refusedAnswers(w.store).value().answers.size() == 2);
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(refused_answer_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::string why = mode == "kept"            ? kept()
                            : mode == "store_failure" ? storeFailure()
                            : mode == "revision"      ? revision()
                            : mode == "old_song"      ? oldSong()
                            : mode == "private"       ? privateWords()
                            : mode == "words"         ? words()
                            : mode == "other_model"   ? otherModel()
                                                      : "unknown mode";
    if (!why.empty()) {
        std::fprintf(stderr, "refused_answer_check %s: %s\n", mode.c_str(), why.c_str());
        return 1;
    }
    std::printf("refused_answer_check %s: OK\n", mode.c_str());
    return 0;
}
