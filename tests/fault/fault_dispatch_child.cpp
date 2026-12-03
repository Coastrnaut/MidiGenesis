// Fault-injection helper process for the crashes around a provider request (MG-558, MG-559).
// Usage: fault_dispatch_child <song-folder> <point>
// Creates a real song folder (tests/fault/fault_pipeline.h), builds the Claude-like provider chain through the MG-482
// factory (scripted, labelled mock adapter that logs every transport attempt) and prepares one bass_specialist request:
// reserve + journal intent (recordLinkedIntent) -> journal dispatch mark -> permit consumed -> chain send -> receipt.
// It stops at:
//   after-intent                   the intent and the linked budget reservation were committed (MG-558 K1)
//   after-dispatch-mark            the journal dispatch mark was committed; the permit is unused (MG-558 K2)
//   in-pipeline-before-transport   every chain layer ran (consent, privacy, budget, the ledger dispatch mark); the
//                                  transport line was not written (MG-558 K3)
//   in-call                        the scripted transport recorded the attempt (the request "left"); no answer yet (MG-559)
//   response-before-receipt        the chain returned a valid answer (the ledger settled it); no receipt started (MG-559)
//   receipt-in-transaction         recordReceipt staged everything; blocked before its COMMIT statement ran (MG-559);
//                                  an ACK line before the receipt carries proposedEnvelopeHash
//   receipt-committed              the receipt's COMMIT statement ran (durable); still inside recordReceipt (MG-560)
//   receipt-returned               recordReceipt returned; nothing has shown the result yet (MG-560)
// At the point it prints "READY <point> <json>" (the acknowledged crash fingerprint plus ids) and blocks until the test
// kills it with TerminateProcess. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "fault_child_support.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/request_journal.h"

using namespace mg;
using namespace mg::fault;

namespace {

constexpr const char* kTool = "fault_dispatch_child";

const std::vector<std::string> kPoints = {"after-intent", "after-dispatch-mark",     "in-pipeline-before-transport",
                                          "in-call",      "response-before-receipt", "receipt-in-transaction",
                                          "receipt-committed", "receipt-returned"};

std::string verbOf(const std::string& sql) {
    const auto s = sql.find_first_not_of(" \t\r\n");
    if (s == std::string::npos) return {};
    const auto e = sql.find_first_of(" \t\r\n(", s);
    return sql.substr(s, e == std::string::npos ? std::string::npos : e - s);
}

}  // namespace

MG_TEST_MAIN_ARGS(fault_dispatch_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "usage: fault_dispatch_child <song-folder> <point>\n");
        return 2;
    }
    const std::string folder = argv[1], point = argv[2];
    if (std::find(kPoints.begin(), kPoints.end(), point) == kPoints.end()) {
        std::fprintf(stderr, "%s: unknown point %s\n", kTool, point.c_str());
        return 2;
    }
    auto song = createCrashSong(folder);
    if (!song.ok()) return childFail(kTool, song.error());
    ws::WorkspaceStore& store = *song->store;
    CrashPipeline pipe(folder);
    auto chain = pipe.claude(store);
    if (!chain.ok()) return childFail(kTool, chain.error());
    const auto req = roleRequest();
    auto reservation = chain.value()->reservationFor(req);
    if (!reservation.ok()) return childFail(kTool, reservation.error());
    ws::RequestJournal journal(store);
    ws::DirectBudgetPort port(store);
    ws::IntentInput in;
    in.task = song->task;
    in.requestDigest = requestDigest(req);
    auto linked = ws::recordLinkedIntent(journal, port, reservation.value(), in);
    if (!linked.ok()) return childFail(kTool, linked.error());

    const auto acknowledged = [&]() {
        auto fp = crashFingerprint(store, song->session.str(), kBudget);
        if (!fp.ok()) {
            childFail(kTool, fp.error());
            killSelf();
        }
        Json j = fp.value();
        j["attempt"] = Json(linked->intent.attempt.str());
        j["reservation"] = Json(linked->reservation.id.str());
        j["session"] = Json(song->session.str());
        j["task"] = Json(song->task.str());
        j["transportAttempts"] = Json(static_cast<std::int64_t>(transportAttempts(folder)));
        return j;
    };
    const auto report = [&](const char* where) { readyAndBlock(where, acknowledged()); };
    if (point == "after-intent") report("after-intent");

    if (auto a = chain.value()->adoptReservation(linked->reservation.id); !a.ok()) return childFail(kTool, a.error());
    if (point == "in-pipeline-before-transport") pipe.hooks().beforeLine = [&] { report("in-pipeline-before-transport"); };
    if (point == "in-call") pipe.hooks().afterLine = [&] { report("in-call"); };
    auto sent = journal.dispatch(linked->intent.attempt, [&](ws::DispatchPermit permit) -> Status {
        if (point == "after-dispatch-mark") report("after-dispatch-mark");
        if (auto c = permit.consume(); !c.ok()) return c;
        auto answer = chain.value()->send(req);
        if (answer.ok && point == "response-before-receipt") report("response-before-receipt");
        return answer.ok ? okStatus() : Status::fail(answer.failure.code, answer.failure.message);
    });
    if (!sent.ok()) return childFail(kTool, sent.error());

    // The validated answer becomes a proposed version (one unlocked Bass note changed) stored by the receipt.
    auto svc = ws::WorkspaceService::open(store);
    if (!svc.ok()) return childFail(kTool, svc.error());
    auto head = svc->snapshot("main");
    if (!head.ok()) return childFail(kTool, head.error());
    Composition changed = head->envelope.score;
    changed.tracks[0].notes[2].pitch -= 1;
    auto proposed = ws::envelopeWithScore(head->envelope, changed, "bass tightened");
    if (!proposed.ok()) return childFail(kTool, proposed.error());
    ws::ReceiptInput receipt;
    receipt.attempt = linked->intent.attempt;
    receipt.proposed = proposed.value();
    receipt.provenance = std::string("{\"model\":\"claude-mock\",\"profile\":\"") + kProfile + "\",\"role\":\"" + kRole + "\"}";
    Json before = acknowledged();
    before["proposedEnvelopeHash"] = Json(ws::envelopeHash(proposed.value()));
    ack(before);
    auto& sqlite = *song->store;
    if (point == "receipt-in-transaction")
        sqlite.setStatementHookForTest([&](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::Before && verbOf(i.sql) == "COMMIT") readyAndBlock("receipt-in-transaction", before);
            return std::nullopt;
        });
    if (point == "receipt-committed")
        sqlite.setStatementHookForTest([&](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::After && verbOf(i.sql) == "COMMIT") readyAndBlock("receipt-committed", before);
            return std::nullopt;
        });
    auto stored = journal.recordReceipt(receipt);
    sqlite.setStatementHookForTest({});
    if (!stored.ok()) return childFail(kTool, stored.error());
    if (point == "receipt-returned") {
        Json j = acknowledged();
        j["proposedEnvelopeHash"] = before["proposedEnvelopeHash"];
        j["candidate"] = Json(stored->candidate.str());
        j["proposal"] = Json(stored->proposal.str());
        readyAndBlock("receipt-returned", j);
    }
    std::fprintf(stderr, "%s: point %s was not reached\n", kTool, point.c_str());
    return 3;
}
