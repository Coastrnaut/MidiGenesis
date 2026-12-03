// Fault-injection helper process for crashes right after a role candidate was stored (MG-560, MG-363 candidates).
// Usage: fault_candidate_child <song-folder> count
//        fault_candidate_child <song-folder> kill <transaction> <before|after>
//        fault_candidate_child <song-folder> returned
// Builds the guided-session song (tests/fault/fault_session_setup.h) with bass@s01 running, prints "ACK <json>" (the
// acknowledged crash fingerprint) and stores one scripted bass_specialist result as an MG-363 candidate
// (storeIngestedCandidate), the step after which the studio would refresh its views.
//   count     prints "TX <transaction> <statements>" for every write transaction of the store and "DONE <json>"; exit 0.
//   kill      blocks at the COMMIT statement of transaction <transaction>, before it runs or after it ran, and prints
//             "READY kill <json>"; the test kills it.
//   returned  prints "READY returned <json>" (fingerprint with the candidate record hash) after the store returned and
//             before any view refresh; the test kills it.
// Offline; the result is a scripted fixture, nothing is sent to any provider.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "fault_child_support.h"
#include "fault_oracle.h"
#include "fault_session_setup.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::fault;

namespace {
constexpr const char* kTool = "fault_candidate_child";
bool isCommit(const std::string& sql) { return sql.find("COMMIT") != std::string::npos && sql.size() < 32; }
}  // namespace

MG_TEST_MAIN_ARGS(fault_candidate_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::fprintf(stderr, "usage: fault_candidate_child <song-folder> count|kill <tx> <before|after>|returned\n");
        return 2;
    }
    const std::string folder = argv[1], mode = argv[2];
    int killTx = -1;
    bool killAfter = false;
    if (mode == "kill") {
        if (argc != 5) return 2;
        killTx = std::atoi(argv[3]);
        killAfter = std::string(argv[4]) == "after";
    } else if (mode != "count" && mode != "returned") {
        return 2;
    }
    auto made = createSessionSong(folder);
    if (!made.ok()) return childFail(kTool, made.error());
    SessionSong& s = *made.value();
    auto fp = crashFingerprint(*s.store);
    if (!fp.ok()) return childFail(kTool, fp.error());
    Json acked = fp.value();
    acked["session"] = Json(s.session.str());
    ack(acked);

    int tx = 0;
    std::vector<std::pair<int, int>> counts;
    s.store->setStatementHookForTest([&](const ws::StatementInfo& i) -> std::optional<Error> {
        if (i.index == 1 && i.phase == ws::StatementPhase::Before) ++tx;
        if (i.phase == ws::StatementPhase::Before && isCommit(i.sql)) counts.emplace_back(tx, i.index);
        if (mode == "kill" && tx == killTx && isCommit(i.sql) && (i.phase == ws::StatementPhase::After) == killAfter) {
            Json j = Json::object();
            j["transaction"] = Json(static_cast<std::int64_t>(tx));
            j["phase"] = Json(std::string(killAfter ? "after" : "before"));
            readyAndBlock("kill", j);
        }
        return std::nullopt;
    });
    auto cand = mgtest::produceCandidate(*s.song, *s.sessions, s.session, "bass@s01", "main", 47);
    s.store->setStatementHookForTest({});
    if (!cand.ok()) return childFail(kTool, cand.error());
    auto after = crashFingerprint(*s.store);
    if (!after.ok()) return childFail(kTool, after.error());
    Json done = after.value();
    done["candidate"] = Json(cand->recordHash);
    done["session"] = Json(s.session.str());
    done["transactions"] = Json(static_cast<std::int64_t>(tx));
    if (mode == "returned") readyAndBlock("returned", done);  // acknowledged; no view was refreshed yet
    if (mode == "count") {
        for (const auto& [t, n] : counts) std::printf("TX %d %d\n", t, n);
        std::printf("DONE %s\n", done.dump().c_str());
        std::fflush(stdout);
        return 0;
    }
    std::fprintf(stderr, "%s: transaction %d was not reached\n", kTool, killTx);
    return 3;
}
