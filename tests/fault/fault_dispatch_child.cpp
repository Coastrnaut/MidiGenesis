// Fault-injection helper process for the crashes around a provider request (MG-558; MG-559 adds later points).
// Usage: fault_dispatch_child <song-folder> <point>
// Creates a real song folder (tests/fault/fault_pipeline.h), builds the Claude-like provider chain through the MG-482
// factory (scripted, labelled mock adapter that logs every transport attempt) and prepares one bass_specialist request:
// reserve + journal intent (recordLinkedIntent) -> journal dispatch mark -> permit consumed -> chain send. It stops at:
//   after-intent                   the intent and the linked budget reservation were committed (MG-558 K1)
//   after-dispatch-mark            the journal dispatch mark was committed; the permit is unused (MG-558 K2)
//   in-pipeline-before-transport   every chain layer ran (consent, privacy, budget, the ledger dispatch mark); the
//                                  transport line was not written (MG-558 K3)
// At the point it prints "READY <point> <json>" (the acknowledged crash fingerprint plus ids) and blocks until the test
// kills it with TerminateProcess. Offline; test-time only.
#include <QCoreApplication>

#include <cstdio>
#include <string>

#include "fault_child_support.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "midigenesis/workspace/request_journal.h"

using namespace mg;
using namespace mg::fault;

namespace {

constexpr const char* kTool = "fault_dispatch_child";

const std::vector<std::string> kPoints = {"after-intent", "after-dispatch-mark", "in-pipeline-before-transport"};

}  // namespace

int main(int argc, char** argv) {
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

    const auto report = [&](const char* where) {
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
        readyAndBlock(where, j);
    };
    if (point == "after-intent") report("after-intent");

    if (auto a = chain.value()->adoptReservation(linked->reservation.id); !a.ok()) return childFail(kTool, a.error());
    if (point == "in-pipeline-before-transport") pipe.hooks().beforeLine = [&] { report("in-pipeline-before-transport"); };
    auto sent = journal.dispatch(linked->intent.attempt, [&](ws::DispatchPermit permit) -> Status {
        if (point == "after-dispatch-mark") report("after-dispatch-mark");
        if (auto c = permit.consume(); !c.ok()) return c;
        auto answer = chain.value()->send(req);
        return answer.ok ? okStatus() : Status::fail(answer.failure.code, answer.failure.message);
    });
    if (!sent.ok()) return childFail(kTool, sent.error());
    std::fprintf(stderr, "%s: point %s was not reached\n", kTool, point.c_str());
    return 3;
}
