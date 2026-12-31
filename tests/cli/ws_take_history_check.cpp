// MG-2470 (CTest cli.ws_take_history): `midigenesis_ws take-history` in process on a real song folder. A request of three
// takes written through the shipped retry policy (mock provider): the task list names it, the JSON and text forms show
// three takes and one pending candidate, no prompt text and no path comes out, an unknown task and a wrong id are
// refused, and the song folder's database is unchanged by reading.
// Usage: mg_core_tests ws_take_history_check <work dir>
#include "mg_test_main.h"

#include <QCoreApplication>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../core_standalone/take_history_scenario.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

namespace {
using namespace mg::ws;
using mg::Json;
namespace fs = std::filesystem;
namespace ts = take_scenario;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
struct Out {
    int code = -1;
    std::string out, err;
};
Out cli(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    const int code = mg::wscli::run(args, o, e, in);
    return {code, o.str(), e.str()};
}
std::size_t count(const std::string& s, const std::string& what) {
    std::size_t n = 0;
    for (std::size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + 1)) ++n;
    return n;
}
}  // namespace

MG_TEST_MAIN_ARGS(ws_take_history_check, int argc, char** argv) {
    if (argc < 2) return 2;
    QCoreApplication app(argc, argv);  // the project lock and the SQLite plugin need it
    std::error_code ec;
    const fs::path song = fs::path(argv[1]) / "song.mgworkspace";
    fs::remove_all(argv[1], ec);
    fs::create_directories(argv[1], ec);
    const std::string dir = mg::pathToUtf8(song);
    check(cli({"create", dir, "--title", "Takes"}).code == 0, "create the song");
    ts::Made m;
    {
        auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(song / kDatabaseFileName), SqliteOptions{});
        check(store.ok(), "open the song's database");
        if (!store.ok()) return 1;
        m = ts::request(*store.value(), "bass", 3, 44);
        check(m.error.empty(), "fixture " + m.error);
    }
    const std::string task = m.task.task.str();
    // Everything that the song's database holds: the bytes of its file and of what is not yet moved into it (-wal, when
    // there is one with content).
    const std::string database = mg::pathToUtf8(song / kDatabaseFileName);
    auto fingerprint = [&] {
        std::string all;
        for (const std::string& file : {database, database + "-wal"}) {
            const auto h = mg::sha256File(file);
            all += h.ok() && h->second > 0 ? h->first + " " : "none ";
        }
        return all;
    };
    const std::string before = fingerprint();
    check(before.rfind("none", 0) != 0, "the database can be read");

    const Out list = cli({"take-history", dir, "--json"});
    const auto lj = Json::parse(list.out);
    check(list.code == 0 && lj.ok() && lj.value()["tasks"].size() == 1 && lj.value()["tasks"].asArray()[0]["task"].asString() == task &&
              lj.value()["tasks"].asArray()[0]["takes"].asInt() == 3,
          "the task list names the task: " + list.out + list.err);

    const Out json = cli({"take-history", dir, "--task", task, "--json"});
    const auto j = Json::parse(json.out);
    check(json.code == 0 && j.ok() && j.value()["ok"].asBool() && j.value()["schema"].asString() == "mg.take_history/1", "JSON form: " + json.out + json.err);
    if (j.ok()) {
        const Json& c = j.value()["chains"].asArray().at(0);
        check(j.value()["chains"].size() == 1 && c["takes"].size() == 3 && c["candidate"].asString() == m.receipt->candidate.str() &&
                  c["proposal"].asString() == "pending" && c["problem"].isNull() && c["takes"].asArray()[1]["retried_by"].asString() == "automatic",
              "three takes, one pending candidate: " + json.out);
    }
    const Out text = cli({"take-history", dir, "--task", task});
    check(text.code == 0 && count(text.out, "chain 1 take ") == 3 && count(text.out, "candidate " + m.receipt->candidate.str()) == 1 &&
              text.out.find("proposal pending") != std::string::npos,
          "text form: " + text.out + text.err);
    for (const std::string& s : {json.out, text.out, list.out})
        check(s.find(retry_scenario::kSecret) == std::string::npos && s.find("mgworkspace") == std::string::npos, "no prompt and no path: " + s);

    const Out unknown = cli({"take-history", dir, "--task", processIdGenerator().next<IdKind::Task>().value().str(), "--json"});
    check(unknown.code != 0 && unknown.out.find("ws.take_history.not_found") != std::string::npos, "unknown task: " + unknown.out);
    check(cli({"take-history", dir, "--task", "bass"}).code != 0, "a wrong id is refused");
    check(fingerprint() == before, "reading changed nothing");
    {  // planted: a reader that changes one row, which is in no event and no branch, is seen
        auto store = SqliteWorkspaceStore::open(database, SqliteOptions{});
        check(store.ok(), "open the song's database again");
        if (!store.ok()) return 1;
        const std::size_t events = ts::eventCount(*store.value());
        {  // the store reads again only when this write is gone
            auto tx = std::move(store.value()->write()).take();
            check(tx->setTaskStatus(m.task.task, TaskStatus::Failed, "planted", utcNow()).ok() && tx->commit().ok(), "planted task change");
        }
        check(ts::eventCount(*store.value()) == events, "that change is in no event");
    }
    check(fingerprint() != before, "planted change of a task is caught");

    std::printf(failures ? "ws_take_history_check: %d FAIL\n" : "ws_take_history_check: OK\n", failures);
    return failures ? 1 : 0;
}
