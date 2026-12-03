// Fault-injection helper process for crashes during the person's approval of a stored candidate (MG-561).
// Usage: fault_approval_child <song-folder> count
//        fault_approval_child <song-folder> kill <transaction> <statement> <before|after>
//        fault_approval_child <song-folder> ack
// Builds the guided-session song (tests/fault/fault_session_setup.h), stores one MG-363 candidate for bass@s01 (a
// scripted fixture result), moves the task to waiting approval, prints "ACK <json>" (the acknowledged crash fingerprint,
// the candidate record hash and the head content the approval would produce) and approves the candidate through the
// MG-454 approval inbox as the person.
//   count  prints "STMT <transaction> <statement> <verb>" for every statement of every write transaction of the approval
//          (counted from 1; COMMIT included), then "DONE <json>"; exit 0.
//   kill   blocks at that statement (before it runs, or after it ran) and prints "READY kill <json>"; the test kills it.
//   ack    prints "READY ack <json>" after the approval returned (acknowledged); the test kills it.
// Offline; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "fault_child_support.h"
#include "fault_oracle.h"
#include "fault_session_setup.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::fault;

namespace {

constexpr const char* kTool = "fault_approval_child";

std::string verb(const std::string& sql) {
    const auto s = sql.find_first_not_of(" \t\r\n");
    if (s == std::string::npos) return "?";
    const auto e = sql.find_first_of(" \t\r\n(", s);
    return sql.substr(s, e == std::string::npos ? std::string::npos : e - s);
}

}  // namespace

MG_TEST_MAIN_ARGS(fault_approval_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::fprintf(stderr, "usage: fault_approval_child <song-folder> count|kill <tx> <stmt> <before|after>|ack\n");
        return 2;
    }
    const std::string folder = argv[1], mode = argv[2];
    int killTx = -1, killStmt = -1;
    bool killAfter = false;
    if (mode == "kill") {
        if (argc != 6) return 2;
        killTx = std::atoi(argv[3]);
        killStmt = std::atoi(argv[4]);
        killAfter = std::string(argv[5]) == "after";
    } else if (mode != "count" && mode != "ack") {
        return 2;
    }
    auto made = createSessionSong(folder);
    if (!made.ok()) return childFail(kTool, made.error());
    SessionSong& s = *made.value();
    auto cand = mgtest::produceCandidate(*s.song, *s.sessions, s.session, "bass@s01", "main", 47);
    if (!cand.ok()) return childFail(kTool, cand.error());
    if (auto st = s.move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")); !st.ok()) return childFail(kTool, st.error());
    auto inbox = buildApprovalInbox(*s.song, *s.sessions);
    if (!inbox.ok() || inbox.value().items.size() != 1 || inbox.value().items[0].kind != InboxItemKind::Patch)
        return childFail(kTool, Error{"test.inbox", "expected one patch item"});
    const InboxItem item = inbox.value().items[0];
    if (auto r = s.person->refresh(); !r.ok()) return childFail(kTool, r.error());

    auto fp = crashFingerprint(*s.store);
    if (!fp.ok()) return childFail(kTool, fp.error());
    Json acked = fp.value();
    acked["candidate"] = Json(cand->recordHash);
    acked["newEnvelopeHash"] = Json(cand->record.candidateHash);
    acked["session"] = Json(s.session.str());
    ack(acked);

    int tx = 0;
    s.store->setStatementHookForTest([&](const ws::StatementInfo& i) -> std::optional<Error> {
        if (i.index == 1 && i.phase == ws::StatementPhase::Before) ++tx;
        if (mode == "count" && i.phase == ws::StatementPhase::Before) {
            std::printf("STMT %d %d %s\n", tx, i.index, verb(i.sql).c_str());
            std::fflush(stdout);
        }
        if (mode == "kill" && tx == killTx && i.index == killStmt && (i.phase == ws::StatementPhase::After) == killAfter) {
            Json j = Json::object();
            j["transaction"] = Json(static_cast<std::int64_t>(tx));
            j["statement"] = Json(static_cast<std::int64_t>(i.index));
            j["verb"] = Json(verb(i.sql));
            j["phase"] = Json(std::string(killAfter ? "after" : "before"));
            readyAndBlock("kill", j);
        }
        return std::nullopt;
    });
    auto decided = s.actions->decide(item, DecisionChoice::Approve, TaskActor::user(), "the higher note");
    s.store->setStatementHookForTest({});
    if (!decided.ok()) return childFail(kTool, decided.error());
    auto after = crashFingerprint(*s.store);
    if (!after.ok()) return childFail(kTool, after.error());
    Json done = after.value();
    done["transactions"] = Json(static_cast<std::int64_t>(tx));
    if (mode == "ack") readyAndBlock("ack", done);
    if (mode == "count") {
        std::printf("DONE %s\n", done.dump().c_str());
        std::fflush(stdout);
        return 0;
    }
    std::fprintf(stderr, "%s: kill point transaction %d statement %d was not reached\n", kTool, killTx, killStmt);
    return 3;
}
