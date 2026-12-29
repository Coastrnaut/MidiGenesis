// MG-4758: `factory record from-cell` cleans up only after itself. While the record is being made, another program puts a
// record, a needed file or an event into the song folder: it stays with its bytes. A failure without another program leaves
// the folder as it was before. A synthetic run folder in this test's own temporary folder; nothing is sent.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_from_cell.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"
#include "mg_temp_dir.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("from_cell_undo_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

void put(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream(p, std::ios::binary) << text;
}

std::string bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Every file of a folder with its bytes.
std::map<std::string, std::string> files(const fs::path& d) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(d, ec)) m[pathToUtf8(e.path().filename())] = e.is_regular_file() ? bytes(e.path()) : "(folder)";
    return m;
}

// A run folder with one replied cell, as tests/cli/factory_from_cell.cmake plants it.
bool plant(const fs::path& base, const std::string& chart) {
    const auto pool = makePool("funk", 2, 5);
    const auto sheet = findSheet("funk-chart3@1");
    if (!pool || !sheet) return false;
    const auto prompt = assemblePrompt(sheet.value(), pool.value().briefs[0]);
    if (!prompt) return false;
    put(base / "pool.json", poolToJson(pool.value()).dump(1) + "\n");
    const fs::path run = base / "run", cell = run / "cells" / "001";
    put(cell / "request.txt", prompt.value().user);
    Json row = JsonObject{{"number", 1}, {"title", "One"}, {"seed", 1}, {"brief_sha256", std::string(64, 'c')},
                          {"request_sha256", sha256Hex(prompt.value().user)}};
    if (!prompt.value().system.empty()) {
        put(cell / "system.txt", prompt.value().system);
        row["system_sha256"] = sha256Hex(prompt.value().system);
    }
    const std::string label(64, '1'), b64(64, 'b'), binary(64, 'e'), id = "run-20261220T010203Z-0123456789ab";
    put(run / "run.json", Json(JsonObject{{"schema", "mg.factory.run/1"}, {"label", label},
                                          {"arm", JsonObject{{"route", "cli"}, {"sheet", "funk-chart3@1"}, {"model", "claude-test"}, {"effort", "high"}}},
                                          {"pool_sha256", b64}, {"purpose", "dev"}, {"pilot", 0}, {"cells", JsonArray{row}}}).dump());
    put(run / "run-id.json", Json(JsonObject{{"schema", "mg.factory.run_id/1"}, {"run_id", id}, {"created_utc", "2026-12-20T01:02:03Z"}}).dump());
    put(cell / "attempt-1" / "reply.txt", chart);
    const Json identity = JsonObject{{"cell", JsonObject{{"cli_version", "2.1.0 (Claude Code)"}, {"argv_sha256", std::string(64, 'd')}, {"auth_mode", "subscription"},
                                                         {"isolation", JsonObject{{"flags", JsonArray{"--strict-mcp-config"}}}},
                                                         {"stream", JsonObject{{"plugins", JsonArray{}}}}}}};
    put(cell / "attempt-1" / "record.json",
        Json(JsonObject{{"schema", "mg.factory.attempt/1"}, {"label", label}, {"purpose", "dev"}, {"mock", false}, {"cell", 1}, {"attempt", 1},
                        {"state", "replied"}, {"class", "ok"}, {"reply_sha256", sha256Hex(chart)}, {"consent_receipt_id", "consent:" + b64},
                        {"model_served", "claude-test"}, {"route_actual", "cli"}, {"run_id", id},
                        {"build", JsonObject{{"version", "9.9.9"}, {"commit", std::string(40, '1')}, {"binary_sha256", binary}, {"gated", true}, {"gate_ref", "gate MG-1 run X"}}},
                        {"started_at", 1797735600}, {"started_at_utc", "2026-12-20T03:00:00Z"}, {"ended_at", 1797735725}, {"ended_at_utc", "2026-12-20T03:02:05Z"},
                        {"bench", JsonObject{{"state", "done"}, {"reached_model", true}, {"settings", JsonObject{{"binary_sha256", binary}}}}},
                        {"send_identity", identity}}).dump());
    return true;
}

Result<FromCellResult> make(const fs::path& base, const fs::path& song, const std::string& at = "", const std::function<void()>& then = {},
                            const RecordAppendOptions& append = {}) {
    FromCellInput in;
    in.runDir = pathToUtf8(base / "run");
    in.cell = 1;
    in.songDir = pathToUtf8(song);
    in.appendForTest = append;
    in.stepForTest = [&](const std::string& step) {
        if (step == at && then) then();
    };
    return recordFromCell(in);
}

bool succeeds(const fs::path& base, const fs::path& song) {
    const auto r = make(base, song);
    if (!r) std::printf("from_cell_undo_check: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.ok() && checkRecord(song.string()).problems.empty();
}

bool says(const Error& e, const std::string& text) {
    if (e.message.find(text) != std::string::npos) return true;
    std::printf("from_cell_undo_check: '%s' is not in: %s\n", text.c_str(), e.message.c_str());
    return false;
}

// SC-001: a record of another program appears after the folder was found free.
int foreignRecord(const fs::path& base, const fs::path& song, bool folderThere) {
    if (folderThere) fs::create_directories(song);
    const auto r = make(base, song, "folder_checked", [&] {
        put(song / "record.json", "foreign record\n");
        put(song / "notes.txt", "foreign notes\n");
    });
    CHECK(!r);
    CHECK(r.error().code == "factory.record_exists");
    CHECK((files(song) == std::map<std::string, std::string>{{"notes.txt", "foreign notes\n"}, {"record.json", "foreign record\n"}}));
    return 0;
}

// SC-002: a write failure without another program leaves the folder as it was, and the same call then works.
int ownFailure(const fs::path& base, const fs::path& song, bool folderThere) {
    for (const char* name : {"record.json", "request.txt", "reply.txt"}) {
        if (folderThere) fs::create_directories(song);
        platform::setSaveFaultForTest(platform::SaveStep::Write, name);
        const auto r = make(base, song);
        platform::setSaveFaultForTest(platform::SaveStep::None);
        CHECK(!r);
        CHECK(r.error().code == "io.write");
        CHECK(fs::exists(song) == folderThere);
        CHECK(files(song).empty());
    }
    CHECK(succeeds(base, song));
    return 0;
}

// Another program creates a file that the record needs: refused by name, that file stays, ours go.
int foreignFile(const fs::path& base, const fs::path& song) {
    const auto r = make(base, song, "header_written", [&] { put(song / "request.txt", "foreign request\n"); });
    CHECK(!r);
    CHECK(r.error().code == "factory.record_exists");
    CHECK(says(r.error(), "request.txt appeared in the song folder"));
    CHECK((files(song) == std::map<std::string, std::string>{{"request.txt", "foreign request\n"}}));
    return 0;
}

// Another program adds an event to our unfinished record: nothing is removed, because its entry needs the record.
int foreignEvent(const fs::path& base, const fs::path& song) {
    std::map<std::string, std::string> then;
    const auto r = make(base, song, "send_recorded", [&] {
        EventInput e;
        e.kind = "decision";
        e.authorKind = "tool";
        e.author = "other";
        e.authorVersion = "1";
        e.reason = "other";
        e.data = JsonObject{{"rule", "test"}, {"value", "other"}};
        if (const auto added = appendEvent(song.string(), e); !added) std::printf("from_cell_undo_check: %s\n", added.error().message.c_str());
        put(song / "reply.txt", "foreign reply\n");
        then = files(song);
    });
    CHECK(!r);
    CHECK(says(r.error(), "nothing was removed from") && says(r.error(), ", because another program added to this record"));
    CHECK(then.count("record.json") == 1 && then.count("events.jsonl") == 1);
    CHECK(files(song) == then);
    return 0;
}

// Another program makes an event log, also an empty one, before our first entry: it stays with its bytes and we refuse.
int foreignLog(const fs::path& base, const fs::path& song, const std::string& text) {
    const auto r = make(base, song, "header_written", [&] { put(song / kEventsFile, text); });
    CHECK(!r);
    CHECK(r.error().code == "factory.record_exists");
    CHECK(says(r.error(), "events.jsonl appeared in the song folder"));
    CHECK(files(song)[kEventsFile] == text);
    CHECK(fs::exists(song / kRecordFile));  // the foreign log needs it
    return 0;
}

// Our own entry fails. Cut back: the folder is as it was. Not cut back: the message says that it is our own entry, and it
// blames no other program.
int ownEntry(const fs::path& base, const fs::path& root) {
    RecordAppendOptions o;
    o.failAtForTest = platform::AppendFault::ShortWrite;
    const auto gone = make(base, root / "cut", "", {}, o);
    CHECK(!gone);
    CHECK(gone.error().code == "io.write");
    CHECK(!fs::exists(root / "cut"));
    CHECK(succeeds(base, root / "cut"));
    o.cutFailsForTest = true;
    const auto left = make(base, root / "uncut", "", {}, o);
    CHECK(!left);
    CHECK(says(left.error(), "could not be removed from"));
    CHECK(says(left.error(), "this program's own unfinished entry is still in its event log"));
    CHECK(left.error().message.find("another program") == std::string::npos);
    CHECK(fs::exists(root / "uncut" / kRecordFile) && fs::exists(root / "uncut" / kEventsFile));
    return 0;
}

// Another program changed one of our files: that file stays and is named, the others go.
int changedFile(const fs::path& base, const fs::path& song) {
    const auto r = make(base, song, "send_recorded", [&] {
        put(song / "request.txt", "changed\n");
        put(song / "reply.txt", "foreign reply\n");
    });
    CHECK(!r);
    CHECK(says(r.error(), "are still in"));
    CHECK(says(r.error(), ": request.txt"));
    CHECK((files(song) == std::map<std::string, std::string>{{"reply.txt", "foreign reply\n"}, {"request.txt", "changed\n"}}));
    return 0;
}

int all(const char* chartFile) {
    const mgtest::ScopedTempDir tmp("mg4758_");
    CHECK(tmp.ok());
    const std::string chart = bytes(chartFile);
    CHECK(!chart.empty());
    const fs::path base = tmp.path() / "planted", songs = tmp.path() / "songs";
    CHECK(plant(base, chart));
    CHECK(succeeds(base, songs / "good"));
    CHECK(succeeds(base, songs / "slash" / ""));
    int failed = 0;  // every case runs, so that a plant shows all the cases it turns red
    failed += foreignRecord(base, songs / "foreign-new", false);
    failed += foreignRecord(base, songs / "foreign-there", true);
    failed += ownFailure(base, songs / "own-new", false);
    failed += ownFailure(base, songs / "own-there", true);
    failed += foreignFile(base, songs / "foreign-file");
    failed += foreignEvent(base, songs / "foreign-event");
    failed += foreignLog(base, songs / "foreign-log", "foreign log\n");
    failed += foreignLog(base, songs / "foreign-log-empty", "");
    failed += ownEntry(base, songs / "own-entry");
    failed += changedFile(base, songs / "changed");
    if (failed == 0) std::printf("from_cell_undo_check: OK\n");
    return failed == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(from_cell_undo_check, int argc, char** argv) {
    if (argc != 2) return 2;
    return all(argv[1]);
}
