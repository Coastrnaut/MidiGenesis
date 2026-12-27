// MG-1299 (backlog.cap_0013.ac01_length_stop_retry_on_click): a provider revision request whose reply stops at the output
// limit with 8128 reasoning tokens and no answer is stored as failed with the reason, the stop facts and Retry offered.
// Between the failure and the person's click nothing is sent, also after a delay and a reopening (an independent counter:
// the calls received by this check's own counting mock and the dispatch records in the store); one click sends exactly
// once. Plant: a delayed automatic retry is detected by the same counter. Records written before this feature read as
// before. Qt-free; the mock is never a real model and nothing leaves the process
// (specs/1299-mg-1299-privacy-provider-proposal-review-musician-present).
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/ai/resilience.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/revision_request.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::size_t eventsOf(ws::WorkspaceStore& s, const char* kind) {
    std::size_t n = 0;
    for (const auto& e : s.read().value()->events(100000).value()) n += e.kind == kind ? 1 : 0;
    return n;
}
bool has(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

// The check's own scripted mock provider: it counts calls and answers each with the scripted response, normalized as
// the provider factory does.
struct CountingMock {
    int calls = 0;
    ai::StructuredResponse next;
    ai::StructuredResponse send(const RevisionDispatch&) {
        ++calls;
        return ai::normalizeResponse(next);
    }
};

ai::StructuredResponse lengthStop(bool reasoningReported) {
    ai::StructuredResponse r;
    r.ok = true;
    r.stopReason = ai::StopReason::MaxTokens;
    r.stopReasonRaw = "length";
    r.usage.reported = true;
    r.usage.outputTokens = 8192;
    r.usage.reasoningTokens = reasoningReported ? 8128 : 0;
    r.usage.reasoningReported = reasoningReported;
    r.model = "scripted-mock";
    return r;
}

struct Counter {
    std::size_t dispatchRecords = 0;
    int mockCalls = 0;
};
Counter counted(ws::WorkspaceStore& s, const CountingMock& m) { return {eventsOf(s, kRevisionDispatchEvent), m.calls}; }

// A scripted clock: the check advances it; nothing reads the system time.
struct ScriptedClock {
    std::int64_t ms = 1700000500000;
    ws::UtcTime now() const { return ws::UtcTime{ms}; }
};

// PLANT: a host loop that retries a LimitExceeded failure by itself after the backoff delay (no click).
void delayedAutoRetryPlant(ws::WorkspaceService& song, ws::IdGenerator& ids, const std::string& id, CountingMock& mock, ScriptedClock& clock) {
    const auto view = loadRevisionRequest(song, id);
    if (!view.ok() || view.value().state != RevisionState::Failed) return;
    clock.ms += ai::backoffDelayMs(ai::resilientRetryPolicy(), 0);
    auto d = beginRevisionRetry(song, ids, id, true, TaskActor::user(), clock.now());
    if (!d.ok()) return;
    (void)finishRevisionDispatchFailed(song, ids, d.value(), mock.send(d.value()), clock.now());
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "length-stop", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    CountingMock mock;
    mock.next = lengthStop(true);
    ScriptedClock clock;

    RevisionRequestSpec prov;
    prov.parent = parent.recordHash;
    prov.text = "Make the passing tone lead into bar 2 more smoothly.";
    prov.fromBar = 1;
    prov.toBar = 1;
    prov.tracks = {"Bass"};
    prov.route = RevisionRoute::Provider;
    prov.providerProfile = "pp_00000000000000a1";
    prov.model = "scripted-mock";
    prov.mock = true;

    // ---- US1: the length stop is stored with its reason; Retry is offered -------------------------------------------
    auto req = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
    auto d = beginRevisionDispatch(song, ids, req.id, true, false, TaskActor::user(), clock.now()).take();
    const ai::StructuredResponse reply = mock.send(d);
    CHECK(!reply.ok && reply.failure.code == "response.truncated");
    // A length stop is never classed as automatically resendable, whatever time has passed.
    for (std::int64_t waited : {std::int64_t{0}, std::int64_t{1000}, std::int64_t{60000}})
        CHECK(!ai::decideRetry(ai::resilientRetryPolicy(), reply.failure, 0, waited).retry);
    CHECK(!ai::isAutoResendable(reply.failure.kind));
    auto failed = finishRevisionDispatchFailed(song, ids, d, reply, clock.now());
    CHECK(failed.ok());
    const RevisionRequestView fv = failed.value();
    CHECK(fv.state == RevisionState::Failed && fv.code == "response.truncated");
    CHECK(has(fv.reason, "8128 of the 8192 output tokens were reasoning tokens") && has(fv.reason, "raise the output limit"));
    CHECK(fv.reason.size() <= kMaxRevisionReasonBytes && !has(fv.reason, prov.text));
    CHECK(fv.stopReason == "max_tokens" && fv.outputTokens == 8192 && fv.reasoningTokens == 8128);
    CHECK(fv.retryAvailable() && fv.retries == 0);
    CHECK(ai::adviseFailure(reply.failure).title == "Answer cut off");
    std::printf("view: %s\n", fv.stateText().c_str());
    CHECK(has(fv.stateText(), "8128 of the 8192") && has(fv.stateText(), "Retry sends it again only when you choose"));
    // Read back from the records only, also after a reopening, with no call.
    const Counter c0 = counted(store, mock);
    CHECK(c0.mockCalls == 1 && c0.dispatchRecords == 1);
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto v = loadRevisionRequest(reopened, req.id).take();
        CHECK(v.state == RevisionState::Failed && v.reason == fv.reason && v.reasoningTokens == 8128 && v.retryAvailable());
    }
    // A reply that reached the output limit after writing an answer is not this failure.
    {
        ai::StructuredResponse withText = lengthStop(true);
        withText.text = "{\"notes\": []}";
        CHECK(ai::normalizeResponse(withText).ok);
        CHECK(finishRevisionDispatchFailed(song, ids, d, ai::normalizeResponse(withText), clock.now()).error().code == "orch.revision.dispatch");
    }
    // No reasoning breakdown: the reason says so and names no cause.
    {
        auto r2 = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        auto d2 = beginRevisionDispatch(song, ids, r2.id, true, false, TaskActor::user(), clock.now()).take();
        ai::StructuredResponse okReply;
        okReply.ok = true;
        okReply.text = "x";
        CHECK(finishRevisionDispatchFailed(song, ids, d2, okReply, clock.now()).error().code == "orch.revision.reply");
        auto f2 = finishRevisionDispatchFailed(song, ids, d2, ai::normalizeResponse(lengthStop(false)), clock.now()).take();
        CHECK(has(f2.reason, "did not report how many were reasoning tokens") && !has(f2.reason, "of the 8192 output tokens were") && !f2.reasoningTokens);
    }

    // ---- US2: zero sends until the click, one after ---------------------------------------------------------------------
    const Counter cBefore = counted(store, mock);
    clock.ms += 120000;  // past every backoff
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        CHECK(loadRevisionRequest(reopened, req.id).take().state == RevisionState::Failed);
        CHECK(revisionRequests(reopened, fv.task).ok());
    }
    const Counter cIdle = counted(store, mock);
    std::printf("between failure and click: dispatch records +%zu, mock calls +%d\n", cIdle.dispatchRecords - cBefore.dispatchRecords,
                cIdle.mockCalls - cBefore.mockCalls);
    CHECK(cIdle.dispatchRecords == cBefore.dispatchRecords && cIdle.mockCalls == cBefore.mockCalls);
    // Refusals send nothing and write nothing.
    {
        const std::size_t e0 = events(store);
        CHECK(beginRevisionRetry(song, ids, req.id, false, TaskActor::user(), clock.now()).error().code == "orch.revision.consent");
        CHECK(beginRevisionRetry(song, ids, req.id, true, TaskActor::agent("bass_specialist"), clock.now()).error().code ==
              "orch.revision.not_permitted");
        CHECK(beginRevisionRetry(song, ids, "ev_unknown", true, TaskActor::user(), clock.now()).error().code == "orch.revision.unknown");
        CHECK(events(store) == e0);
        auto saved = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        const std::size_t e1 = events(store);
        CHECK(beginRevisionRetry(song, ids, saved.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.not_failed");
        CHECK(events(store) == e1);
        auto sd = beginRevisionDispatch(song, ids, saved.id, true, false, TaskActor::user(), clock.now()).take();  // uncertain
        (void)sd;
        const std::size_t e2 = events(store);
        CHECK(beginRevisionRetry(song, ids, saved.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.not_failed");
        CHECK(events(store) == e2);
        store.setReadOnly(true);
        {
            auto ro = ws::WorkspaceService::open(store, ids).take();
            CHECK(beginRevisionRetry(ro, ids, req.id, true, TaskActor::user(), clock.now()).error().code == "ws.service.read_only");
        }
        store.setReadOnly(false);
        CHECK(counted(store, mock).mockCalls == cIdle.mockCalls);
    }
    const Counter cClickBefore = counted(store, mock);
    // The click: one dispatch record (linked to the failure) before the send, then exactly one call.
    auto click = beginRevisionRetry(song, ids, req.id, true, TaskActor::user(), clock.now());
    CHECK(click.ok());
    const RevisionDispatch rd = click.value();
    CHECK(rd.payload.hash == req.payloadHash && rd.role == d.role && rd.providerProfile == d.providerProfile && rd.model == d.model &&
          rd.mock == d.mock && !rd.rerun);
    {
        bool linked = false;
        for (const auto& e : store.read().value()->events(100000).value())
            if (e.id.str() == rd.dispatch) linked = has(e.payload, "\"retryOf\":\"") && !has(e.payload, "\"retryOf\":\"\"");
        CHECK(linked);
    }
    CHECK(loadRevisionRequest(song, req.id).take().state == RevisionState::Uncertain);  // recorded before the send
    auto afterClick = finishRevisionDispatchFailed(song, ids, rd, mock.send(rd), clock.now());
    CHECK(afterClick.ok());
    const Counter cClick = counted(store, mock);
    std::printf("after one click: dispatch records +%zu, mock calls +%d\n", cClick.dispatchRecords - cClickBefore.dispatchRecords,
                cClick.mockCalls - cClickBefore.mockCalls);
    CHECK(cClick.dispatchRecords == cClickBefore.dispatchRecords + 1 && cClick.mockCalls == cClickBefore.mockCalls + 1);
    CHECK(afterClick.value().retries == 1 && afterClick.value().retryAvailable());
    // The retry limit: three retries, then refused.
    for (int k = 2; k <= kMaxRevisionRetries; ++k) {
        auto rk = beginRevisionRetry(song, ids, req.id, true, TaskActor::user(), clock.now()).take();
        CHECK(finishRevisionDispatchFailed(song, ids, rk, mock.send(rk), clock.now()).ok());
    }
    {
        const Counter cl = counted(store, mock);
        auto v = loadRevisionRequest(song, req.id).take();
        CHECK(v.retries == kMaxRevisionRetries && !v.retryAvailable());
        CHECK(beginRevisionRetry(song, ids, req.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.retry_limit");
        const Counter cl2 = counted(store, mock);
        CHECK(cl2.dispatchRecords == cl.dispatchRecords && cl2.mockCalls == cl.mockCalls);
    }
    // An offline request is never retried.
    {
        RevisionRequestSpec off;
        off.parent = parent.recordHash;
        off.text = "Raise it.";
        off.fromBar = 1;
        off.toBar = 1;
        off.tracks = {"Bass"};
        off.typedEdit = NativeCorrection{NativeCorrectionKind::Transpose, 1};
        auto os = saveRevisionRequest(song, ids, off, TaskActor::user(), clock.now()).take();
        CHECK(beginRevisionRetry(song, ids, os.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.route");
    }
    // A paused session refuses the retry, sending nothing.
    {
        auto r3 = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        auto d3 = beginRevisionDispatch(song, ids, r3.id, true, false, TaskActor::user(), clock.now()).take();
        CHECK(finishRevisionDispatchFailed(song, ids, d3, mock.send(d3), clock.now()).ok());
        CHECK(sessions.pause(sid, TaskActor::user()).ok());
        const Counter cp = counted(store, mock);
        CHECK(beginRevisionRetry(song, ids, r3.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.session");
        CHECK(counted(store, mock).dispatchRecords == cp.dispatchRecords);
        CHECK(sessions.resume(sid, TaskActor::user()).ok());
    }
    // What would be sent changed since the request was saved (the parent's annotation was edited): the retry is refused,
    // sending nothing (FR-005).
    {
        RevisionRequestSpec withNote = prov;  // the parent's annotation is part of what is sent
        withNote.includeAnnotation = true;
        auto r6 = saveRevisionRequest(song, ids, withNote, TaskActor::user(), clock.now()).take();
        auto d6 = beginRevisionDispatch(song, ids, r6.id, true, false, TaskActor::user(), clock.now()).take();
        CHECK(finishRevisionDispatchFailed(song, ids, d6, mock.send(d6), clock.now()).ok());
        CHECK(saveCandidateAnnotation(song, ids, parent.recordHash, {"PRIVATE-NOTE: changed after the failure", true, {}}, TaskActor::user(),
                                      clock.now())
                  .ok());
        const Counter cm = counted(store, mock);
        CHECK(beginRevisionRetry(song, ids, r6.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.payload");
        const Counter cm2 = counted(store, mock);
        CHECK(cm2.dispatchRecords == cm.dispatchRecords && cm2.mockCalls == cm.mockCalls);
    }

    // ---- SC-005: a failure stored the old way reads as before ------------------------------------------------------
    {
        auto r4 = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        auto d4 = beginRevisionDispatch(song, ids, r4.id, true, false, TaskActor::user(), clock.now()).take();
        auto old = finishRevisionDispatch(song, ids, d4, Result<RevisionReply>(Error{"ai.http.503", "scripted outage"}), clock.now()).take();
        CHECK(old.state == RevisionState::Failed && old.code == "ai.http.503" && old.reason.empty() && old.stopReason.empty());
        CHECK(!old.outputTokens && old.retries == 0 && old.dispatches == 1);
        CHECK(old.stateText() == "The request failed (ai.http.503); no candidate was stored.");
        for (const auto& e : store.read().value()->events(100000).value())
            if (e.kind == kRevisionResultEvent && has(e.payload, "ai.http.503")) CHECK(!has(e.payload, "\"stop\"") && !has(e.payload, "\"reason\""));
        auto reread = loadRevisionRequest(song, r4.id).take();
        CHECK(reread.state == old.state && reread.code == old.code && reread.dispatches == old.dispatches && reread.stateText() == old.stateText());
    }

    // ---- US3: PLANT, a delayed automatic retry is detected ---------------------------------------------------------
    {
        auto r5 = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        auto d5 = beginRevisionDispatch(song, ids, r5.id, true, false, TaskActor::user(), clock.now()).take();
        CHECK(finishRevisionDispatchFailed(song, ids, d5, mock.send(d5), clock.now()).ok());
        const Counter p0 = counted(store, mock);
        delayedAutoRetryPlant(song, ids, r5.id, mock, clock);
        const Counter p1 = counted(store, mock);
        std::printf("plant (delayed automatic retry, no click): dispatch records +%zu, mock calls +%d\n", p1.dispatchRecords - p0.dispatchRecords,
                    p1.mockCalls - p0.mockCalls);
        CHECK(p1.mockCalls == p0.mockCalls + 1 && p1.dispatchRecords == p0.dispatchRecords + 1);
        std::printf("plant detected\n");
    }

    // A cancelled session refuses the retry, sending nothing (FR-005; a completed session takes the same refusal). Last,
    // because the session stays cancelled.
    {
        auto r7 = saveRevisionRequest(song, ids, prov, TaskActor::user(), clock.now()).take();
        auto d7 = beginRevisionDispatch(song, ids, r7.id, true, false, TaskActor::user(), clock.now()).take();
        CHECK(finishRevisionDispatchFailed(song, ids, d7, mock.send(d7), clock.now()).ok());
        CHECK(sessions.cancel(sid, TaskActor::user(), "cancelled by the person").ok());
        const Counter cc = counted(store, mock);
        CHECK(beginRevisionRetry(song, ids, r7.id, true, TaskActor::user(), clock.now()).error().code == "orch.revision.session");
        const Counter cc2 = counted(store, mock);
        CHECK(cc2.dispatchRecords == cc.dispatchRecords && cc2.mockCalls == cc.mockCalls);
    }

    std::printf("length_stop_retry_check: OK\n");
    return 0;
}

MG_TEST_MAIN(length_stop_retry_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "length_stop_retry_check: unexpected exception: %s\n", e.what());
        return 1;
    }
}
