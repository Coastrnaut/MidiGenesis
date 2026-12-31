// MG-3602 (proof E): one sentence to a kept song (see include/midigenesis/orchestration/sentence_song.h).
#include "midigenesis/orchestration/sentence_song.h"

#include <algorithm>
#include <atomic>

#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/lock_send_check.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch::sentence {

namespace {

namespace cp = chartpatch;
namespace br = ai::brief;

std::string newRunId() {
    static std::atomic<std::uint64_t> counter{0};
    return "pe_" + sha256Hex("proof_e|" + std::to_string(ws::utcNow().ms) + "|" + std::to_string(++counter)).substr(0, 16);
}

Result<std::string> branchIdOf(ws::WorkspaceService& service, const std::string& branch) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    return head.value().branch.id.str();
}

// The F2 run events (mg.chart.repair.event/1), so one open-send rule covers every send of the draft branch.
Status appendEvent(ws::WorkspaceService& service, const std::string& branchId, const char* kind, Json payload, bool repairSchema = true) {
    if (repairSchema) payload["schema"] = Json(cp::kRepairEventSchema);
    auto eid = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, branchId, payload.dump(), ws::utcNow()}); !st.ok()) return st;
    return tx.value()->commit();
}

std::string costText(const Run& run, std::size_t bytes, int callsAfter) {
    return "this send: 1 call, " + std::to_string(bytes) + " bytes; this run: " + std::to_string(run.sends + 1) + " of at most " +
           std::to_string(callsAfter) + " calls; backend " + run.backend + (run.mock ? " (mock, not a real model)" : "");
}

// MG-4740: the new song takes the place of the open song (Apply) and of the run's copy of it (the draft), so a lock in either
// refuses it. Asked before anything is paid for.
Status lockIn(ws::WorkspaceService& service, const std::vector<std::string>& branches) {
    for (const std::string& branch : branches) {
        auto head = service.snapshot(branch);
        if (!head.ok()) return head.error();
        ws::SendReach reach;
        reach.wholeSong = true;
        if (const std::string why = ws::lockInTheWayOfSend(head.value().envelope.score, reach); !why.empty())
            return Status::fail("proof_e.locked", why);
    }
    return okStatus();
}

// MG-4447: a song that is open read-only can store neither a brief nor a song, so nothing is paid for. Reading alone, as below,
// would not show it.
Status readOnlyIn(const ws::WorkspaceService& service) {
    return service.readOnly() ? Status::fail("ws.service.read_only", "the song is open read-only, so the AI's answer could not be stored") : okStatus();
}

Error notSent(const Error& why) { return Error{why.code, why.message + ". Nothing was sent"}; }

Status refuseLocked(ws::WorkspaceService& service, const std::vector<std::string>& branches) {
    if (const Status st = lockIn(service, branches); !st.ok()) return Status::fail(st.error().code, notSent(st.error()).message);
    return okStatus();
}

Status refuseBefore(ws::WorkspaceService& service, const Run& run, const char* step) {
    Status whole = okStatus();
    auto open = cp::openRepairSends(service, run.branch, nullptr, &whole);
    if (!open.ok()) return open.error();
    if (!open.value().empty())
        return Status::fail("proof_e.open_send", "send " + open.value().front() + " has no known outcome; close it before sending again (nothing is resent)");
    if (!whole.ok()) return run.sends > 0 ? Error{whole.error().code, whole.error().message + ". Nothing more was sent"} : notSent(whole.error());  // MG-5313
    for (const auto& s : run.steps.asArray())
        if (s["step"].asString() == step) return Status::fail("proof_e.step_done", std::string("this run already sent its ") + step + "; start a new run");
    if (run.sends >= kMaxSends) return Status::fail("proof_e.send_limit", "this run has used its " + std::to_string(kMaxSends) + " sends");
    if (auto st = readOnlyIn(service); !st.ok()) return notSent(st.error());  // MG-4447: before the AI brief too
    return refuseLocked(service, {"main", run.branch});
}

// MG-4447: whether a whole new song of this run could be stored on its own draft line, asked of the workspace service
// with a stand-in (an empty song by the run's writer) that is staged and never written. Asked before Write's request is
// shown and again right before it is sent, so a store that would be refused costs no request. Before the AI brief in the
// same way: a song that could not take the Write (a private mark, for example) would leave a paid brief without use.
Status canStoreSong(ws::WorkspaceService& service, const Run& run) {
    if (auto st = readOnlyIn(service); !st.ok()) return notSent(st.error());
    auto head = service.snapshot(run.branch);
    if (!head.ok()) return head.error();
    Composition standIn;
    standIn.metadata[ws::chartproj::kWriterKey] = run.backend;
    auto env = ws::envelopeFromScore(std::move(standIn));
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = run.branch;
    req.baseToken = head.value().token.str();
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "MG Chart import (proof E writer, run " + run.id + ")";
    req.scope = "song";
    req.ownRun = run.id;
    auto staged = service.stage(req, ws::Actor::agent("writer"));
    if (!staged.ok())
        return notSent(Error{staged.error().code, "the AI's song could not be stored on this run's draft line (" + staged.error().message + ")"});
    return okStatus();
}

// One send: the sent event before it, the transport once, the outcome event after it. Returns the reply.
Result<std::string> sendOnce(ws::WorkspaceService& service, Run& run, const PreparedSend& send, const std::string& backend,
                             const Transport& transport, std::size_t replyLimit) {
    using R = Result<std::string>;
    // MG-3450: a sentence with personal details goes only after the person kept that exact sentence; before any record.
    if (auto st = ai::personal::checkSend(send.personal, run.personalKept); !st.ok()) return st.error();
    if (backend != run.backend)
        return R::fail("proof_e.backend", "this run sends through " + run.backend + "; another backend (" + backend +
                                              ") starts a new run only when the person chooses it");
    if (auto st = refuseBefore(service, run, send.step.c_str()); !st.ok()) return st.error();
    if (sha256Hex(send.text) != send.sha256) return R::fail("proof_e.stale_send", "the prepared text changed after its preview");
    auto bid = branchIdOf(service, run.branch);
    if (!bid.ok()) return bid.error();
    const int attempt = run.sends + 1;
    Json sent = Json::object();
    sent["run"] = Json(run.id);
    sent["attempt"] = Json(attempt);
    sent["kind"] = Json(send.step);
    sent["backend"] = Json(run.backend);
    sent["request_sha256"] = Json(send.sha256);
    sent["request_bytes"] = Json(static_cast<std::int64_t>(send.bytes));
    if (auto st = appendEvent(service, bid.value(), cp::kRepairSentEvent, sent); !st.ok()) return st.error();  // durable first
    const cp::Dispatch d = transport(send.text);
    const bool sentOut = d.status != cp::DispatchStatus::NotSent;
    if (sentOut) ++run.sends;
    Json row = Json::object();
    row["step"] = Json(send.step);
    row["attempt"] = Json(attempt);
    row["request_sha256"] = Json(send.sha256);
    row["request_bytes"] = Json(static_cast<std::int64_t>(send.bytes));
    row["status"] = Json(cp::dispatchStatusName(d.status));
    if (send.personal.flagged()) row["personal"] = ai::personal::rowRecord(send.personal, "kept");  // counts only
    if (d.status == cp::DispatchStatus::Ok) {
        row["reply_sha256"] = Json(sha256Hex(d.reply));
        row["reply_bytes"] = Json(static_cast<std::int64_t>(d.reply.size()));
    }
    if (d.status == cp::DispatchStatus::Failed && !d.failureCode.empty()) row["code"] = Json(d.failureCode);  // MG-4374 FR-004
    Json out = Json::object();
    out["run"] = Json(run.id);
    out["attempt"] = Json(attempt);
    out["status"] = row["status"];
    if (row.contains("code")) out["code"] = row["code"];
    if (row.contains("reply_sha256")) out["reply_sha256"] = row["reply_sha256"];
    if (d.status == cp::DispatchStatus::Cancelled && d.requestLeft) out["request_left"] = Json(true);  // MG-4784
    if (auto st = appendEvent(service, bid.value(), cp::kRepairOutcomeEvent, out); !st.ok()) {
        row["status"] = Json("failed");
        run.steps.push(row);
        run.outcome = "failed";
        run.code = st.error().code;
        return st.error();
    }
    run.steps.push(row);
    switch (d.status) {
        case cp::DispatchStatus::Ok: break;
        case cp::DispatchStatus::NotSent:  // MG-4740: the attempt is closed; asking again starts a new run
            run.outcome = "refused";
            run.code = d.code;
            return notSent(Error{d.code, d.reply});
        case cp::DispatchStatus::Uncertain:
            run.outcome = "uncertain";
            run.code = "proof_e.send_uncertain";
            return R::fail(run.code, "the " + send.step + " send has no known outcome; it is never resent, and the person closes it");
        case cp::DispatchStatus::Cancelled:
            run.outcome = "cancelled";
            if (!d.reply.empty()) {  // MG-4260 FR-032: a setting stopped it (the words name it), not the person
                run.code = "proof_e.send_stopped_by_settings";
                return R::fail(run.code, "the " + send.step + " send was stopped: " + d.reply + "; it is never resent, and the person closes it");
            }
            run.code = "proof_e.send_cancelled";
            if (d.requestLeft) return R::fail(run.code, kSendCancelled);  // MG-4784, MG-5256
            // gate 12 list, A30 (decision 476): it isn't known whether the request left
            return R::fail(run.code, "the " + send.step + " send was cancelled. It may or may not have reached the provider. It is never sent again; "
                                     "close it when you are done");  // the window adds the full stop
        case cp::DispatchStatus::Failed:
            run.outcome = "failed";
            run.code = d.code.empty() ? "proof_e.send_failed" : d.code;
            if (!d.code.empty()) return R::fail(run.code, d.reply);  // MG-4969: another model answered; the words name both
            return R::fail(run.code, "the backend refused or failed the " + send.step + " send; nothing is resent or switched");
    }
    if (d.reply.size() > replyLimit) {
        run.outcome = "refused";
        run.code = send.step == "brief" ? "brief.reply_invalid" : "proof_e.reply_too_large";
        return R::fail(run.code, "the reply is " + std::to_string(d.reply.size()) + " bytes, above the limit of " + std::to_string(replyLimit));
    }
    return d.reply;
}

// The brief the run writes from (its hash only when the text does not fit an event).
Json briefEvent(const Run& run, const std::string& profileSha) {
    Json e = Json::object();
    e["schema"] = Json(kRunSchema);
    e["run"] = Json(run.id);
    e["brief_sha256"] = Json(br::briefHash(*run.brief));
    e["profile_sha256"] = Json(profileSha);
    const std::string text = br::briefJson(*run.brief);
    if (text.size() < 12 * 1024) e["brief"] = Json(text);
    return e;
}

void endRun(ws::WorkspaceService& service, const Run& run) {
    auto bid = branchIdOf(service, run.branch);
    if (!bid.ok()) return;
    Json e = Json::object();
    e["run"] = Json(run.id);
    e["outcome"] = Json(run.outcome);
    (void)appendEvent(service, bid.value(), cp::kRepairEndedEvent, e);
}

}  // namespace

Status lockBeforeSend(ws::WorkspaceService& service, const Run& run) {
    if (auto st = readOnlyIn(service); !st.ok()) return st;  // MG-4447
    return lockIn(service, {"main", run.branch});
}

Result<Run> startRun(ws::WorkspaceService& service, std::string backend, bool mock, const ws::Actor& person) {
    Status whole = okStatus();
    if (auto open = openSongSends(service, &whole); !open.ok()) return open.error();
    else if (!open.value().empty())
        return Result<Run>::fail("proof_e.open_send", "send " + open.value().front().key + " on " + open.value().front().branch +
                                                          " has no known outcome; close it before a new run (nothing is resent)");
    if (!whole.ok()) return notSent(whole.error());  // MG-5313: such a send may stand in the part that can't be read
    // MG-4740: a draft made now would keep the lock, also after the person has unlocked the song.
    if (auto st = refuseLocked(service, {"main"}); !st.ok()) return st.error();
    Run run;
    run.id = newRunId();
    run.branch = "brief/" + run.id;
    run.backend = std::move(backend);
    run.mock = mock;
    auto b = service.createRunBranch(run.branch, "main", run.id, person);  // MG-4447: marked as this run's own line
    if (!b.ok()) return b.error();
    return run;
}

Result<std::vector<std::string>> openRunSends(ws::WorkspaceService& service, const Run& run) { return cp::openRepairSends(service, run.branch); }

Result<PreparedSend> prepareBrief(ws::WorkspaceService& service, const Run& run, std::string_view sentence) {
    using R = Result<PreparedSend>;
    if (sentence.empty() || sentence.size() > br::kMaxSentenceChars * 4) return R::fail("brief.sentence", "write a sentence of 1 to 4000 characters");
    if (auto st = refuseBefore(service, run, "brief"); !st.ok()) return st.error();
    if (auto st = canStoreSong(service, run); !st.ok()) return st.error();
    PreparedSend p;
    p.step = "brief";
    p.text = br::interpreterText(sentence);
    p.personal = ai::personal::scan(sentence);  // MG-3450
    p.sha256 = sha256Hex(p.text);
    p.bytes = p.text.size();
    p.cost = costText(run, p.bytes, kMaxSends);
    // MG-1365 FR-003: the sentence is read locally first; the interpreter text above is unchanged. A sentence the local
    // reading cannot take (no profile, two genres) gives share 0, not a refusal.
    PreparedSend::LocalShare share;
    share.totalFields = static_cast<int>(br::briefFields().size());
    share.sentenceChars = sentence.size();
    if (auto local = br::localBrief(sentence); local.ok()) share.explicitFields = static_cast<int>(local.value().explicitFields.size());
    if (share.totalFields > 0)
        share.share = static_cast<double>(static_cast<long long>(1000.0 * share.explicitFields / share.totalFields + 0.5)) / 1000.0;
    p.localShare = share;
    return p;
}

Result<br::Brief> sendBrief(ws::WorkspaceService& service, Run& run, const PreparedSend& send, const std::string& backend, const Transport& transport) {
    using R = Result<br::Brief>;
    if (send.step != "brief") return R::fail("proof_e.step", "this is not a brief send");
    // The sentence is the one the interpreter text holds (between SENTENCE and END SENTENCE).
    const auto a = send.text.find("SENTENCE\n"), e = send.text.find("\nEND SENTENCE\n");
    if (a == std::string::npos || e == std::string::npos || e < a + 9) return R::fail("proof_e.step", "this is not a brief send");
    const std::string sentence = send.text.substr(a + 9, e - a - 9);
    if (!send.localShare) return R::fail("proof_e.no_local_read", "the sentence was not read locally before this send; prepare it again (nothing was sent)");
    // MG-1365 FR-003: one log line of the local reading beside the run's send records, before the send (counts only).
    if (auto st = ai::personal::checkSend(send.personal, run.personalKept); !st.ok()) return st.error();
    if (auto st = refuseBefore(service, run, send.step.c_str()); !st.ok()) return st.error();
    if (auto st = canStoreSong(service, run); !st.ok()) return st.error();  // again right before the send and its records
    if (backend != run.backend || sha256Hex(send.text) != send.sha256) return sendOnce(service, run, send, backend, transport, br::kMaxReplyBytes).error();
    {
        auto bid = branchIdOf(service, run.branch);
        if (!bid.ok()) return bid.error();
        Json line = Json::object();
        line["schema"] = Json(kLocalShareSchema);
        line["run"] = Json(run.id);
        line["explicit_fields"] = Json(send.localShare->explicitFields);
        line["total_fields"] = Json(send.localShare->totalFields);
        line["sentence_chars"] = Json(static_cast<std::int64_t>(send.localShare->sentenceChars));
        line["share"] = Json(send.localShare->share);
        if (auto st = appendEvent(service, bid.value(), kLocalShareEvent, line, false); !st.ok()) return st.error();
    }
    auto reply = sendOnce(service, run, send, backend, transport, br::kMaxReplyBytes);
    if (!reply.ok()) {
        endRun(service, run);
        return reply.error();
    }
    auto b = br::readBriefReply(reply.value(), sentence);
    if (!b.ok()) {
        run.outcome = "refused";
        run.code = b.error().code;
        endRun(service, run);
        return b.error();
    }
    run.brief = b.value();
    return b;
}

Result<PreparedSend> prepareWrite(ws::WorkspaceService& service, const Run& run, const br::Brief& approved) {
    using R = Result<PreparedSend>;
    if (auto st = br::readyToWrite(approved); !st.ok()) return st.error();
    if (auto st = refuseBefore(service, run, "write"); !st.ok()) return st.error();
    if (auto st = canStoreSong(service, run); !st.ok()) return st.error();  // MG-4447: before the request is shown
    ai::verbs::VerbInput in;
    in.verb = ai::verbs::Verb::Create;
    in.sentence = approved.sentence;
    in.brief = br::writerBriefBlock(approved);
    auto prepared = ai::verbs::buildVerbRequest(in);
    if (!prepared.ok()) return prepared.error();
    if (!prepared.value().request) return R::fail("proof_e.question", prepared.value().question->text);
    PreparedSend p;
    p.step = "write";
    p.text = prepared.value().request->text;
    p.sha256 = sha256Hex(p.text);
    p.bytes = p.text.size();
    p.briefHash = br::briefHash(approved);
    p.personal = ai::personal::reviewBrief(approved);  // MG-3450; MG-5360: the whole brief leaves, not only the sentence
    p.cost = costText(run, p.bytes, kMaxSends);
    return p;
}

Result<Json> sendWrite(ws::WorkspaceService& service, CandidateFlow& flow, Run& run, const PreparedSend& send, const br::Brief& approved,
                       const std::string& backend, const Transport& transport, const Transport& repairTransport,
                       const std::function<bool(const std::string& request)>& confirmRepair) {
    using R = Result<Json>;
    if (send.step != "write") return R::fail("proof_e.step", "this is not a write send");
    run.songOnDraft = run.briefStored = false;  // MG-4803: of this reply, not of an earlier one in the same run
    if (br::briefHash(approved) != send.briefHash)
        return R::fail("proof_e.stale_brief", "the brief changed after the preview; prepare the write again");
    auto prof = br::findProfile(approved.profile);
    if (!prof.ok()) return prof.error();
    run.dialect = prof.value().dialect;
    // MG-4740: before sendOnce, whose refusals end the run: after the unlock the same run goes on.
    if (auto st = refuseLocked(service, {"main", run.branch}); !st.ok()) return st.error();
    if (auto st = canStoreSong(service, run); !st.ok()) return st.error();  // MG-4447: again right before the send
    auto reply = sendOnce(service, run, send, backend, transport, ai::verbs::kRouteLimitBytes);
    if (!reply.ok()) {
        endRun(service, run);
        return reply.error();
    }
    run.brief = approved;
    auto bid = branchIdOf(service, run.branch);
    if (!bid.ok()) return bid.error();
    {  // the brief the run writes from, beside its sends
        const Json e = briefEvent(run, prof.value().sha256);
        if (auto st = appendEvent(service, bid.value(), kBriefEvent, e, false); !st.ok()) return st.error();
        run.briefStored = e.contains("brief");
    }
    // The reply's chart: MG-3589 Create's reader (BEGIN CHART ... END CHART, or a whole song); a decline is no chart.
    ai::verbs::VerbRequest req;
    req.verb = ai::verbs::Verb::Create;
    req.sentence = approved.sentence;
    auto chk = ai::verbs::checkVerbReply(req, nullptr, reply.value(), run.dialect);
    if (!chk.ok() || chk.value().kind != ai::verbs::ReplyKind::ChartSong) {
        run.outcome = "declined";
        run.code = "proof_e.no_chart";
        endRun(service, run);
        return R::fail(run.code, "the reply holds no whole MG Chart song (a decline or a fragment); nothing is kept or resent");
    }
    // MG-4619 FR-007, FR-012: a song with no END OF SONG line, or whose reading stopped, is cut off: never on the draft, never repaired
    // or resent, and no reply text is recorded (FR-013).
    if (chk.value().cutOff) {
        run.outcome = "cut_off";
        run.code = "proof_e.reply_cut_off";
        endRun(service, run);
        // MG-4619 T3 waits for the owner's yes: until then the message is the existing no-whole-song sentence above.
        return R::fail(run.code, "the reply holds no whole MG Chart song (a decline or a fragment); nothing is kept or resent");
    }
    const std::string text = chk.value().resultChart;
    // AI-written notes on the draft branch: the writer is the backend; the main line is not touched.
    // An agent commits only agent_patch changes, and only off the main line (ws.service.not_permitted otherwise).
    auto imp = [&]() -> Result<ws::CommitResult> {
        auto env = ws::chartproj::chartEnvelope(text, run.dialect, run.backend);
        if (!env.ok()) return env.error();
        auto head = service.snapshot(run.branch);
        if (!head.ok()) return head.error();
        ws::ChangeRequest req;
        req.branch = run.branch;
        req.baseToken = head.value().token.str();
        req.proposed = std::move(env).take();
        req.kind = ws::ChangeKind::AgentPatch;
        req.reason = "MG Chart import (proof E writer, run " + run.id + ")";
        req.scope = "song";
        req.ownRun = run.id;  // MG-4447: the run's own song on its own draft line
        return service.commit(req, ws::Actor::agent("writer"));
    }();
    if (!imp.ok()) {
        run.outcome = "refused";
        run.code = imp.error().code;
        endRun(service, run);
        return imp.error();
    }
    run.songOnDraft = true;
    const auto check = chart::checkChart(text, run.dialect);
    run.check = chart::checkJson(check);
    std::string kept = text;
    if (check.errors > 0) {
        if (auto st = flow.reload(); !st.ok()) return st.error();
        std::string lockCode = "proof_e.locked";
        cp::RepairOptions o;
        o.branch = run.branch;
        o.maxRequestBytes = 0;
        Transport counted = [&](const std::string& request) {
            cp::Dispatch d = repairTransport(request);
            if (d.status != cp::DispatchStatus::NotSent) ++run.sends;
            else run.lockInTheWay = d.reply, lockCode = d.code;
            if (d.status == cp::DispatchStatus::Cancelled && d.requestLeft) run.repairMayBeCharged = true;  // MG-4784
            return d;
        };
        // Each repair send is the caller's to confirm (its own preview); the transport is the run's backend.
        // MG-4740: the locks are asked before the question and again after it, right before the send.
        const auto unlocked = [&] {
            const Status st = lockIn(service, {"main", run.branch});  // the Write was sent, so the reason says nothing about that
            run.lockInTheWay = st.ok() ? std::string() : st.error().message;
            return st.ok();
        };
        o.confirm = [&](const std::string& request) {
            return run.sends < kMaxSends && unlocked() && confirmRepair && confirmRepair(request) && unlocked();
        };
        run.repair = cp::repairChart(service, flow, counted, o);
        for (const auto& a : run.repair["attempts"].asArray()) {
            const std::string st = a["status"].asString();
            if (st == "declined" || st == "not_sent" || !a.contains("request_sha256")) continue;
            Json row = Json::object();
            row["step"] = Json("repair");
            row["attempt"] = a["n"];
            row["request_sha256"] = a["request_sha256"];
            row["status"] = Json(st);
            if (a.contains("reply_sha256")) row["reply_sha256"] = a["reply_sha256"];
            run.steps.push(row);
        }
        const std::string outcome = run.repair["outcome"].asString();
        run.candidate = run.repair["candidate"].asString();
        if (outcome != "repaired" || run.candidate.empty()) {
            run.outcome = outcome == "uncertain" || outcome == "cancelled" || outcome == "declined" ? outcome : "refused";
            run.code = "proof_e.repair_" + (outcome.empty() ? std::string("refused") : outcome);
            if (!run.lockInTheWay.empty()) run.code = lockCode;
            Json rec = runRecord(run);
            endRun(service, run);
            return rec;  // a record, not an error: the person sees the errors that remain; nothing is kept
        }
        const Composition* result = flow.resultOf(run.candidate);
        auto src = result ? ws::chartproj::chartSourceOf(*result) : Result<std::string>::fail("chart.project.no_source", "no result");
        if (!src.ok()) return src.error();
        kept = src.value();
    }
    run.chart = kept;
    run.comparison = br::compareBrief(approved, kept, run.dialect).toJson();
    if (auto m = service.snapshot("main"); m.ok()) run.mainToken = m.value().token.str();
    run.outcome = "kept";
    endRun(service, run);
    return runRecord(run);
}

Json runRecord(const Run& run) {
    Json r = Json::object();
    r["schema"] = Json(kRunSchema);
    r["run"] = Json(run.id);
    r["branch"] = Json(run.branch);
    r["backend"] = Json(run.backend);
    r["mock"] = Json(run.mock);
    r["real_model"] = Json(!run.mock);
    if (run.brief) {
        r["brief_sha256"] = Json(br::briefHash(*run.brief));
        auto p = br::findProfile(run.brief->profile);
        r["profile"] = Json(run.brief->profile);
        r["profile_sha256"] = Json(p.ok() ? p.value().sha256 : std::string());
    }
    r["dialect"] = Json(chart::dialectName(run.dialect));
    r["steps"] = run.steps;
    r["sends"] = Json(run.sends);
    r["check"] = run.check;
    r["repair"] = run.repair;
    r["comparison"] = run.comparison;
    r["chart_sha256"] = Json(run.chart.empty() ? std::string() : sha256Hex(run.chart));
    r["candidate"] = Json(run.candidate);
    r["outcome"] = Json(run.outcome);
    r["code"] = Json(run.code);
    return r;
}

}  // namespace mg::orch::sentence

namespace mg::orch::sentence {

Result<ws::CommitResult> applyKept(ws::WorkspaceService& service, const Run& run, const br::Brief& current, const ws::Actor& caller) {
    using R = Result<ws::CommitResult>;
    if (caller.kind != ws::ActorKind::User) return R::fail("candidate.person_only", "only the person applies a kept song");
    if (run.outcome != "kept" || run.chart.empty() || !run.brief) return R::fail("proof_e.not_kept", "this run kept no chart; nothing to apply");
    if (br::briefHash(current) != br::briefHash(*run.brief))
        return R::fail("candidate.stale", "the brief was edited after this song was written; write again");
    auto head = service.snapshot("main");
    if (!head.ok()) return head.error();
    if (head.value().token.str() != run.mainToken)
        return R::fail("candidate.stale", "the main line changed after this song was shown; write again");
    Json e = Json::object();
    e["schema"] = Json(kRunSchema);
    e["run"] = Json(run.id);
    e["brief_sha256"] = Json(br::briefHash(*run.brief));
    // An event holds at most 16 KiB: the brief text when small (it is on the draft branch's proof_e.brief event in any
    // case), the check counts, the comparison and the run record by hash, the mismatch count, the backend and mock flag.
    const std::string text = br::briefJson(*run.brief);
    if (text.size() < 6 * 1024) e["brief"] = Json(text);
    e["branch"] = Json(run.branch);
    e["backend"] = Json(run.backend);
    e["mock"] = Json(run.mock);
    e["chart_sha256"] = Json(sha256Hex(run.chart));
    e["check_counts"] = run.check["counts"];
    e["check_sha256"] = Json(sha256Hex(run.check.dump()));
    int mismatches = 0;
    for (const auto& row : run.comparison.asArray()) mismatches += row["status"].asString() == "mismatch";
    e["mismatches"] = Json(mismatches);
    e["comparison_sha256"] = Json(sha256Hex(run.comparison.dump()));
    e["record_sha256"] = Json(sha256Hex(runRecord(run).dump()));
    // L1: the version and its proof_e.apply event are one transaction (the store's same-transaction hook): both or
    // neither. The base is the main head the result was shown on, so a move in between is refused by the service too.
    auto env = ws::chartproj::chartEnvelope(run.chart, run.dialect, run.backend);
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = run.mainToken;
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::ManualEdit;
    req.reason = "MG Chart import";
    req.scope = "song";
    const std::string mainId = head.value().branch.id.str();
    req.alsoInTransaction = [e, mainId](ws::StoreTransaction& tx, const ws::RevisionId& revision) mutable -> Status {
        e["version"] = Json(revision.str());
        auto eid = ws::processIdGenerator().next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        return tx.appendEvent(ws::EventRecord{eid.value(), kApplyEvent, mainId, e.dump(), ws::utcNow()});
    };
    return service.commit(req, caller);
}

Status recordBrief(ws::WorkspaceService& service, const Run& run) {
    if (!run.brief) return okStatus();
    auto prof = br::findProfile(run.brief->profile);
    if (!prof.ok()) return prof.error();
    auto bid = branchIdOf(service, "main");
    if (!bid.ok()) return bid.error();
    const Json e = briefEvent(run, prof.value().sha256);
    if (!e.contains("brief")) return Status::fail("proof_e.brief_too_long", "the brief is too long for a record");
    return appendEvent(service, bid.value(), kBriefEvent, e, false);
}

void cancelRun(Run& run) {
    if (run.outcome == "kept" || run.outcome == "open") run.outcome = "cancelled";
    run.chart.clear();
}

}  // namespace mg::orch::sentence

namespace mg::orch::sentence {

Result<std::vector<OpenSend>> openSongSends(ws::WorkspaceService& service, Status* whole) {
    auto branches = [&]() -> Result<std::vector<ws::BranchRecord>> {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto all = rd.value()->branches();
        if (whole) *whole = rd.value()->whole();
        return all;
    }();
    if (!branches.ok()) return branches.error();
    std::vector<OpenSend> out;
    for (const auto& b : branches.value()) {
        if (b.name.rfind("brief/", 0) != 0) continue;
        std::vector<std::string> left;
        Status read = okStatus();
        auto open = cp::openRepairSends(service, b.name, &left, &read);
        if (whole && whole->ok()) *whole = read;
        if (!open.ok()) return open.error();
        for (const auto& k : open.value()) out.push_back(OpenSend{b.name, k.substr(0, k.rfind('/')), k, std::count(left.begin(), left.end(), k) > 0});
    }
    return out;
}

Result<Json> closeSend(ws::WorkspaceService& service, const OpenSend& send, const ws::Actor& person) {
    return cp::closeOpenSend(service, send.branch, send.run, person);
}

std::string closedSendsText(int closed, int left) {
    std::string text = "Closed " + std::to_string(closed) + (closed == 1 ? " send" : " sends") + " whose outcome is not known. ";
    if (left > 0 && left < closed) text += std::string(ai::verbs::kMayBeCharged) + " ";  // not known of all of them
    else if (left > 0) text += closed == 1 ? "It had already been sent, so it may still be charged. " : "They had already been sent, so they may still be charged. ";
    return text + "Nothing was sent again; you can start a new run.";
}

}  // namespace mg::orch::sentence
