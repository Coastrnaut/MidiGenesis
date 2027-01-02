// MG-1134: the record builders of a fullsong run on planted inputs (links mg_core only; no Qt, no provider, no network).
// A hand-written song with every kind of note the records must explain: an answer note, a note a tool result offered, two
// identical notes, a note the exporter shortens, an engine note and one note nothing explains.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/fullsong_records.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::orch;

struct TempFolder {
    fs::path path;
    TempFolder() {
        std::error_code ec;
        const fs::path base = fs::temp_directory_path();
        for (int n = 0; n < 1000; ++n) {
            path = base / ("mg1134-records-" + std::to_string(n));
            if (fs::create_directory(path, ec)) return;
        }
    }
    ~TempFolder() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

std::string read(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
void write(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}
std::vector<Json> rowsOf(const std::string& text) {
    std::vector<Json> out;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t end = text.find('\n', at);
        auto j = Json::parse(text.substr(at, end - at));
        if (j.ok()) out.push_back(j.value());
        at = end + 1;
    }
    return out;
}

WindowReport window(const std::string& key, const std::string& track, int from, int to, bool provider) {
    WindowReport w;
    w.window.key = key;
    w.window.track = track;
    w.window.fromBar = from;
    w.window.toBar = to;
    w.provider = provider;
    return w;
}
WindowAttempt answer(const std::string& text, bool passed) {
    WindowAttempt a;
    a.text = text;
    a.passed = passed;
    if (!passed) a.issues = {"ingest.json"};
    return a;
}
void addNote(Track& t, StableId id, int pitch, Tick start, Tick duration, int velocity) {
    Note n;
    n.id = id;
    n.pitch = pitch;
    n.start = start;
    n.duration = duration;
    n.velocity = velocity;
    t.notes.push_back(n);
}

// Window 1 (piano, answered on the second attempt), window 2 (bass, native engine), window 3 (piano, rejected).
RecordsInput plantedRun() {
    RecordsInput in;
    in.cellId = fullsongCellId("e1", "brief-a", 7, "tool_use");
    in.arm = "tool_use";
    in.model = "fake-model";
    in.identity = {"mock", "aa", "mock", "aa"};

    WindowReport w1 = window("piano@1-1", "Piano", 1, 1, true);
    w1.attempts = {answer("not json", false), answer("{\"answer\":1}", true)};
    w1.attempts[1].toolCalls = 2;
    w1.patch.add = {{"Piano", 60, 0, 480, 90},    {"Piano", 60, 0, 480, 90},     // two identical notes
                    {"Piano", 64, 480, 480, 80},                                  // offered by the tool result below
                    {"Piano", 67, 960, 480, 100}, {"Piano", 67, 1200, 480, 100}};  // the second overlaps the first
    w1.outcome = JobOutcome::Merged;
    WindowReport w2 = window("bass@1-1", "Bass", 1, 1, false);
    w2.patch.add = {{"Bass", 36, 0, 960, 90}};
    w2.outcome = JobOutcome::Merged;
    WindowReport w3 = window("piano@2-2", "Piano", 2, 2, true);
    w3.attempts = {answer("still not json", false)};
    w3.outcome = JobOutcome::Quarantined;
    w3.errorCode = "ingest.json";
    in.windows = {w1, w2, w3};

    Track piano, bass;
    piano.name = "Piano";
    piano.channel = 0;
    addNote(piano, 1, 60, 0, 480, 90);
    addNote(piano, 2, 60, 0, 480, 90);
    addNote(piano, 3, 64, 480, 480, 80);
    addNote(piano, 4, 67, 960, 480, 100);
    addNote(piano, 5, 67, 1200, 480, 100);
    addNote(piano, 6, 72, 1920, 240, 70);  // in no answer and no engine window
    bass.name = "Bass";
    bass.channel = 1;
    addNote(bass, 7, 36, 0, 960, 90);
    in.song.tracks = {piano, bass};
    Section s;
    s.label = "theme";
    s.bars = 2;
    in.song.sections = {s};
    in.songCommitted = true;

    const std::vector<StudyWindow> plan = {w1.window, w2.window, w3.window};
    const TrackRoles roles = trackRoles(in.song, plan);
    ToolCallSite site;
    site.cell = in.cellId;
    site.window = "piano@1-1";
    site.windowTrack = "Piano";
    site.tool = "suggest_notes";
    const std::string offer = R"({"notes":[{"pitch":64,"start":480,"duration":480,"velocity":80}]})";
    site.order = 1;
    site.attempt = 0;  // the rejected attempt: never a cause
    in.toolRows.push_back(toolResultRow(site, Json::object(), true, offer, roles));
    site.order = 2;
    site.attempt = 1;
    in.toolRows.push_back(toolResultRow(site, Json::object(), true, offer, roles));
    site.order = 3;
    in.toolRows.push_back(toolResultRow(site, Json::object(), false, "tool.bad_input: pitch", roles));

    RequestRecord q;
    q.window = "piano@1-1";
    q.requestId = "req-1";
    q.textSha256 = sha256Hex(std::string("not json"));
    q.success = true;
    q.usageReported = true;
    q.inputTokens = 10;
    q.outputTokens = 2;
    in.requests.push_back(q);
    q.requestId = "req-2";
    q.textSha256 = sha256Hex(std::string("{\"answer\":1}"));
    q.fromCheckpoint = true;
    in.requests.push_back(q);
    return in;
}

int checkToolLog(const fs::path& dir) {
    static_assert(kToolResultKeepBytes == 4096);  // compile-time constant: a runtime CHECK trips C4127 under /WX
    CHECK(keepPrefix("abc", 2) == "ab");
    CHECK(keepPrefix("a\xC3\xA9", 2) == "a");  // never half a character
    const std::string longText(5000, 'x');
    ToolCallSite site;
    site.order = 1;
    site.cell = "c";
    site.window = "piano@1-1";
    site.tool = "t";
    const Json row = toolResultRow(site, Json::object(), true, longText, TrackRoles{});
    CHECK(row["kind"].asString() == "tool_result");
    CHECK(row["call_id"].asString() == "call-1" && row["result_id"].asString() == "res-1");
    CHECK(row["outcome"].asString() == "delivered");
    CHECK(row["output_bytes"].asInt() == 5000);
    CHECK(row["output_kept"].asString().size() == 4096);
    CHECK(row["output_sha256"].asString() == sha256Hex(longText));
    CHECK(row["notes"].isArray() && row["notes"].size() == 0);
    const Json refused = toolResultRow(site, Json::object(), false, "gen.cap_exceeded: too many", TrackRoles{});
    CHECK(refused["outcome"].asString() == "refused" && refused["refusal_code"].asString() == "gen.cap_exceeded");
    CHECK(!refused.contains("output_sha256") && !refused.contains("notes"));
    CHECK(toolResultRow(site, Json::object(), false, "Something went wrong", TrackRoles{})["refusal_code"].asString() == "tool.error");

    const fs::path log = dir / kToolResultLog;
    CHECK(appendToolResultRow(log, row).ok() && appendToolResultRow(log, refused).ok());
    auto back = readToolResultRows(log);
    CHECK(back.ok() && back.value().size() == 2 && back.value()[0] == row);
    const std::string first = read(log);
    CHECK(rotateExisting(log).ok() && !fs::exists(log) && read(dir / "tool-results-1.jsonl") == first);
    CHECK(rotateExisting(log).ok());  // nothing to rename
    write(log, "{}\n{torn");
    CHECK(rotateExisting(log).ok() && read(dir / "tool-results-1.jsonl") == first && fs::exists(dir / "tool-results-2.jsonl"));
    auto torn = readToolResultRows(dir / "tool-results-2.jsonl");
    CHECK(!torn.ok() && torn.error().code == "real.tool_log_unreadable" && torn.error().message.find("line 2") != std::string::npos);
    return 0;
}

int checkClasses() {
    auto failed = [](ai::FailureKind kind, const std::string& code, bool before, JobOutcome outcome = JobOutcome::Failed, const std::string& text = {}) {
        WindowReport w = window("piano@1-1", "Piano", 1, 1, true);
        WindowAttempt a;
        a.text = text;
        a.failureKind = kind;
        a.failureCode = code;
        a.beforeSending = before;
        if (before) a.requestsSent = 0;
        w.attempts = {a};
        w.errorCode = code;
        w.outcome = outcome;
        return windowClass(w);
    };
    using K = ai::FailureKind;
    CHECK(failed(K::None, "", false, JobOutcome::Merged, "{}") == "accepted");
    CHECK(failed(K::None, "", false, JobOutcome::Conflict, "{}") == "conflict");
    CHECK(failed(K::LimitExceeded, "real.paused", true) == "paused");
    CHECK(failed(K::LimitExceeded, "real.uncertain", true) == "uncertain");
    CHECK(failed(K::Network, "transport.lost", false) == "uncertain");
    CHECK(failed(K::Timeout, "transport.timeout", false) == "empty_timeout");
    CHECK(failed(K::LimitExceeded, "response.truncated", false) == "truncated");
    CHECK(failed(K::Refusal, "claude.refusal", false) == "refused");
    CHECK(failed(K::LimitExceeded, "tool.loop_limit", false) == "loop_limit");
    CHECK(failed(K::LimitExceeded, "real.song_cap", true) == "not_sent");
    CHECK(failed(K::ServerError, "http.500", false) == "provider_error");
    CHECK(failed(K::None, "ingest.json", false, JobOutcome::Quarantined, "not json") == "rejected_answer");
    return 0;
}

int checkLineage() {
    const auto notes = buildLineage(plantedRun());
    CHECK(notes.size() == 7);
    struct Want {
        const char* id;
        const char* origin;
        const char* cause;
        Tick on, off;
        std::vector<std::string> transforms;
    };
    const std::vector<Want> want = {
        {"0:1", "model_direct", "req-2", 0, 1, {"smf_overlap_trim"}},           // identical notes: the exporter separates them
        {"0:2", "model_direct", "req-2", 2, 480, {"smf_overlap_shift"}},
        {"0:3", "model_selected_tool", "res-2", 480, 960, {}},                  // the accepted attempt's result, not res-1
        {"0:4", "model_direct", "req-2", 960, 1199, {"smf_overlap_trim"}},
        {"0:5", "model_direct", "req-2", 1200, 1680, {}},
        {"0:6", "unattributed", "", 1920, 2160, {}},
        {"1:7", "native_autonomous", "offline:bass@1-1", 0, 960, {}},
    };
    for (std::size_t i = 0; i < want.size(); ++i) {
        const LineageNote& n = notes[i];
        CHECK(n.noteId == want[i].id);
        CHECK(n.origin == want[i].origin);
        CHECK(n.causeRef == want[i].cause);
        CHECK(n.note.on == want[i].on && n.note.off == want[i].off);
        CHECK(n.transforms == want[i].transforms);
        CHECK(n.multiplicityIndex == 0);
    }
    CHECK(notes[0].note.role == "piano" && notes[0].track == "Piano" && notes[0].channel == 0);
    CHECK(notes[6].note.role == "bass" && notes[6].channel == 1);
    // An answer whose request is not known is no cause.
    RecordsInput unknown = plantedRun();
    unknown.requests.clear();
    CHECK(buildLineage(unknown)[0].origin == "unattributed");
    return 0;
}

// MG-3313 oracle: a row's usage is honest when "reported" is a bool, an unreported request has both counts null, and a
// reported one has two whole numbers (zero allowed). `unreported` names the requests whose provider sent no usage.
bool usageRowsHonest(const std::vector<Json>& rows, const std::vector<std::string>& unreported) {
    for (const Json& r : rows) {
        const Json& u = r["usage"];
        if (!u["reported"].isBool()) return false;
        const bool known = u["reported"].asBool();
        const bool listed = std::find(unreported.begin(), unreported.end(), r["request_id"].asString()) != unreported.end();
        if (known == listed) return false;
        for (const char* k : {"input_tokens", "output_tokens"}) {
            if (!known && !u[k].isNull()) return false;
            if (known && (!u[k].isInt() || u[k].asInt() < 0)) return false;
        }
    }
    return true;
}

int checkUsageUnknown(const fs::path& dir) {
    // Three requests: reported counts, reported zero, not reported.
    RecordsInput in = plantedRun();
    RequestRecord zero = in.requests[0];
    zero.requestId = "req-zero";
    zero.inputTokens = 0;
    zero.outputTokens = 0;
    RequestRecord unknown = in.requests[0];
    unknown.requestId = "req-unknown";
    unknown.usageReported = false;
    unknown.inputTokens = 0;  // whatever the counts hold, an unreported request never shows them
    unknown.outputTokens = 0;
    in.requests = {in.requests[0], zero, unknown};
    CHECK(writeFullsongRecords(dir / "usage", in, "", "").ok());
    const auto wire = rowsOf(read(dir / "usage" / "wire.jsonl"));
    CHECK(wire.size() == 3);
    CHECK(wire[0]["usage"].dump() == R"({"input_tokens":10,"output_tokens":2,"reported":true})");
    CHECK(wire[1]["usage"].dump() == R"({"input_tokens":0,"output_tokens":0,"reported":true})");
    CHECK(wire[2]["usage"].dump() == R"({"input_tokens":null,"output_tokens":null,"reported":false})");
    CHECK(usageRowsHonest(wire, {"req-unknown"}));
    // Planted: a writer that puts 0 for the unknown request (or drops the flag) is refused.
    auto planted = wire;
    planted[2]["usage"]["input_tokens"] = 0;
    planted[2]["usage"]["output_tokens"] = 0;
    CHECK(!usageRowsHonest(planted, {"req-unknown"}));
    planted = wire;
    planted[2]["usage"] = Json::parse(R"({"input_tokens":0,"output_tokens":0})").value();
    CHECK(!usageRowsHonest(planted, {"req-unknown"}));
    planted = wire;
    planted[2]["usage"]["reported"] = true;
    CHECK(!usageRowsHonest(planted, {"req-unknown"}));

    // Usage changes only wire.jsonl (and its hash in manifest.json): every other file has the same bytes.
    RecordsInput all = plantedRun(), none = plantedRun();
    for (auto& r : none.requests) r.usageReported = false;
    CHECK(writeFullsongRecords(dir / "all", all, "k.mid", "ff").ok() && writeFullsongRecords(dir / "none", none, "k.mid", "ff").ok());
    int compared = 0;
    for (const auto& e : fs::recursive_directory_iterator(dir / "all")) {
        if (!e.is_regular_file()) continue;
        const fs::path rel = fs::relative(e.path(), dir / "all");
        const bool differs = rel == "wire.jsonl" || rel == "manifest.json";
        CHECK((read(e.path()) == read(dir / "none" / rel)) != differs);
        ++compared;
    }
    CHECK(compared >= 14);
    return 0;
}

int checkFolder(const fs::path& dir) {
    const RecordsInput in = plantedRun();
    const fs::path folder = dir / kRecordsFolder;
    auto written = writeFullsongRecords(folder, in, "e1/run/songs/tool_use/brief-a_s7.mid", "ff");
    CHECK(written.ok());
    CHECK(written.value().unattributedNotes == 1);
    CHECK(read(folder / "manifest.json") == written.value().manifest);
    CHECK(sha256Hex(written.value().manifest) == written.value().manifestSha256);
    const Json manifest = Json::parse(written.value().manifest).value();
    CHECK(manifest["schema"].asString() == "mg.fullsong_records/1");
    CHECK(manifest["cell_id"].asString() == "e1/brief-a/s7/tool_use");
    CHECK(manifest["model"].asString() == "fake-model");
    CHECK(manifest["kept_song"]["sha256"].asString() == "ff");
    std::vector<std::string> names;
    for (const auto& f : manifest["files"].asArray()) {
        names.push_back(f["path"].asString());
        const std::string bytes = read(folder / names.back());
        CHECK(f["sha256"].asString() == sha256Hex(bytes) && f["bytes"].asInt() == static_cast<std::int64_t>(bytes.size()));
    }
    const std::vector<std::string> wantNames = {"answers.jsonl", "answers/1-1.txt", "answers/1-2.txt", "answers/3-1.txt", "merged.jsonl", "native.jsonl",
                                                "receipts.jsonl", "run.json",        "sidecar.jsonl",   "snapshot.jsonl",  "song.json",    "song.mid",
                                                "supersede.jsonl", "wire.jsonl"};
    CHECK(names == wantNames);

    const Json song = Json::parse(read(folder / "song.json")).value();
    CHECK(song["song_id"].asString() == "e1/brief-a/s7/tool_use" && song["division"].asInt() == 480 && song["end_tick"].asInt() == 3840);
    CHECK(song["tick_rounding"].asInt() == 1 && song["windows"].size() == 3);
    CHECK(song["windows"].asArray()[2]["start_tick"].asInt() == 1920 && song["windows"].asArray()[2]["end_tick"].asInt() == 3840);
    CHECK(song["windows"].asArray()[1]["route"].asString() == "offline");
    CHECK(song["roles"]["bass"]["track"].asString() == "Bass" && song["roles"]["bass"]["channel"].asInt() == 1);
    const Json run = Json::parse(read(folder / "run.json")).value();
    CHECK(run["run_label"].asString() == "mock" && run["actual_binary_identity"].asString() == "aa" && run["events"].size() == 0);

    const auto answers = rowsOf(read(folder / "answers.jsonl"));
    CHECK(answers.size() == 3);
    CHECK(answers[0]["request_id"].asString() == "req-1" && !answers[0]["accepted"].asBool() && answers[0]["issues"].size() == 1);
    CHECK(answers[1]["attempt"].asInt() == 2 && answers[1]["accepted"].asBool() && answers[1]["answer_source"].asString() == "checkpoint");
    CHECK(answers[1]["response_sha256"].asString() == sha256Hex(read(folder / answers[1]["bytes_file"].asString())));
    const auto wire = rowsOf(read(folder / "wire.jsonl"));
    CHECK(wire.size() == 2 && wire[1]["window"].asInt() == 1 && wire[1]["usage"]["input_tokens"].asInt() == 10);
    const auto receipts = rowsOf(read(folder / "receipts.jsonl"));
    CHECK(receipts.size() == 2);  // the refused call is no receipt
    CHECK(receipts[0]["draft_state"].asString() == "stale" && receipts[1]["draft_state"].asString() == "current");
    CHECK(receipts[1]["attempt"].asInt() == 2 && receipts[1]["notes"].size() == 1);
    const auto native = rowsOf(read(folder / "native.jsonl"));
    CHECK(native.size() == 1 && native[0]["kind"].asString() == "offline_window" && native[0]["announced"].asBool() && native[0]["notes"].size() == 1);
    CHECK(rowsOf(read(folder / "merged.jsonl")).size() == 7);
    const auto sidecar = rowsOf(read(folder / "sidecar.jsonl"));
    CHECK(sidecar.size() == 7);
    CHECK(sidecar[3]["tuple"].dump() == R"(["piano",0,"Piano",960,1199,67,100])");
    CHECK(sidecar[3]["state"].asString() == "current" && sidecar[3]["parent_note_id"].asString().empty());
    CHECK(sidecar[5]["origin"].asString() == "unattributed" && sidecar[5]["cause_ref"].asString().empty());

    // A second run keeps the first folder; the same inputs give the same bytes.
    auto again = writeFullsongRecords(folder, in, "e1/run/songs/tool_use/brief-a_s7.mid", "ff");
    CHECK(again.ok() && again.value().manifestSha256 == written.value().manifestSha256 && fs::exists(dir / "records-1" / "manifest.json"));
    // Without a song: the answers stay, no .mid and no lineage.
    RecordsInput none = in;
    none.songCommitted = false;
    auto noSong = writeFullsongRecords(dir / "no-song", none, "", "");
    CHECK(noSong.ok() && !fs::exists(dir / "no-song" / "song.mid") && read(dir / "no-song" / "sidecar.jsonl").empty());
    CHECK(rowsOf(read(dir / "no-song" / "answers.jsonl")).size() == 3);

    // An answer that was cut off counts as a failed request and keeps its request id (FR-023).
    RecordsInput cut = in;
    cut.requests[0].success = false;
    CHECK(writeFullsongRecords(dir / "cut", cut, "", "").ok());
    CHECK(rowsOf(read(dir / "cut" / "answers.jsonl"))[0]["request_id"].asString() == "req-1");

    const Json outcomes = windowOutcomesJson(in.windows);
    CHECK(outcomes.size() == 3);
    CHECK(outcomes.asArray()[0]["status"].asString() == "complete" && outcomes.asArray()[0]["notes_added"].asInt() == 5);
    CHECK(outcomes.asArray()[0]["attempts"].asInt() == 2 && outcomes.asArray()[0]["tool_calls"].asInt() == 2);
    CHECK(outcomes.asArray()[2]["status"].asString() == "missing" && outcomes.asArray()[2]["class"].asString() == "rejected_answer");
    // MG-3518: every row counts the attempts that stopped at the tool limit; an accepted window keeps its earlier one.
    CHECK(outcomes.asArray()[0]["stopped_at_tool_limit"].asInt(-1) == 0 && outcomes.asArray()[1]["stopped_at_tool_limit"].asInt(-1) == 0);
    auto limited = in.windows;
    limited[0].attempts[0].stoppedAtToolLimit = true;
    const Json lo = windowOutcomesJson(limited);
    CHECK(lo.asArray()[0]["class"].asString() == "accepted" && lo.asArray()[0]["stopped_at_tool_limit"].asInt() == 1);
    CHECK(lo.asArray()[1]["stopped_at_tool_limit"].asInt(-1) == 0 && lo.asArray()[2]["stopped_at_tool_limit"].asInt(-1) == 0);
    return 0;
}

int checkUsage() {
    ai::TokenUsage u;
    CHECK(usageRow("r1", "lane", 123, u) == "r1\tlane\twire-worst/1\t123\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\n");
    u.reported = true;
    u.inputTokens = 100;
    u.cacheReadInputTokens = 5;
    u.cacheCreationInputTokens = 30;
    u.cacheCreation1hInputTokens = 10;
    u.outputTokens = 7;
    CHECK(usageRow("r2", "lane", 9, u) == "r2\tlane\twire-worst/1\t9\t100\t5\t20\t10\t7\tstandard\t-\t-\t-\tnone\n");
    u.serviceTier = "standard";
    u.inputTokens = 200001;
    CHECK(usageRow("r3", "lane", 9, u) == "r3\tlane\twire-worst/1\t9\t200001\t5\t20\t10\t7\tlong_context\tstandard\tnone\tnone\tnone\n");
    u.serviceTier = "priority";
    CHECK(usageRow("r4", "lane", 9, u).find("\tpriority\tpriority\tnone\tnone\n") != std::string::npos);
    CHECK(ai::knownServiceTier("batch") == "batch" && ai::knownServiceTier("other text").empty());
    const std::string header = kUsageHeader;
    CHECK(std::count(header.begin(), header.end(), '\t') == 13);
    return 0;
}

int checkSummary(const fs::path& dir) {
    const fs::path songs = dir / "songs-root";
    auto finishedRun = [&](const std::string& name, const std::string& status) {
        const fs::path run = dir / name;
        std::error_code ec;
        fs::create_directories(run, ec);
        fs::create_directories(songs, ec);
        write(songs / (name + ".mid"), "song " + name);
        if (!writeFullsongRecords(run / kRecordsFolder, plantedRun(), name + ".mid", sha256Hex("song " + name)).ok()) return false;
        write(run / "result.json", R"({"model":"fake-model","generation":{"status":")" + status + R"(","effort":"low"},"final":{"song_kept":true},)"
                                       R"("window_outcomes":[{"status":"complete"},{"status":"missing"}]})");
        return true;
    };
    CHECK(finishedRun("run-a", "completed") && finishedRun("run-b", "completed"));
    auto cells = parseCellList("# cells\na\tlocal\trun-a\nb\tlocal\trun-b\r\n\nc\tlocal\trun-c\n", dir);
    CHECK(cells.ok() && cells.value().size() == 3);
    Json s = fullsongSummary(cells.value(), songs);
    CHECK(s["schema"].asString() == "mg.fullsong_summary/1" && s["cells"].size() == 3);
    CHECK(s["unrun"].asInt() == 1 && s["check_failures"].asInt() == 0);
    CHECK(s["cells"].asArray()[0]["check"].asString() == "ok" && s["cells"].asArray()[0]["windows"]["missing"].asInt() == 1);
    CHECK(s["cells"].asArray()[2]["status"].asString() == "unrun");
    CHECK(s["routes"]["local"]["planned"].asInt() == 3 && s["routes"]["local"]["qualified"].asInt() == 2);
    CHECK(s["routes"]["local"]["completion_rate"].asDouble() == 2.0 / 3.0);
    CHECK(!s["routes"]["local"].contains("flagged") && !s["cells"].asArray()[0].contains("flagged"));
    // MG-1982: the same run with a flagged song is completed but not qualified; it is counted apart.
    const std::string plain = read(dir / "run-a" / "result.json");
    std::string withFlag = plain;
    withFlag.insert(withFlag.find(R"("song_kept")"), R"("flagged":true,)");
    write(dir / "run-a" / "result.json", withFlag);
    s = fullsongSummary(cells.value(), songs);
    CHECK(s["cells"].asArray()[0]["flagged"].asBool() && s["routes"]["local"]["flagged"].asInt() == 1);
    CHECK(s["routes"]["local"]["completed"].asInt() == 2 && s["routes"]["local"]["qualified"].asInt() == 1);
    write(dir / "run-a" / "result.json", plain);
    // One changed byte in the kept song, then in the run folder's own copy, then a lost file.
    write(songs / "run-b.mid", "Song run-b");
    s = fullsongSummary(cells.value(), songs);
    CHECK(s["check_failures"].asInt() == 1 && s["routes"]["local"]["qualified"].asInt() == 1);
    CHECK(s["cells"].asArray()[1]["check"].asString() == "sha256_mismatch" && s["cells"].asArray()[1]["check_detail"].asString() == "run-b.mid");
    CHECK(fullsongSummary(cells.value(), std::nullopt)["check_failures"].asInt() == 0);
    const fs::path copy = dir / "run-a" / kRecordsFolder / "song.mid";
    const std::string mid = read(copy);
    write(copy, mid.substr(0, mid.size() - 1) + "?");
    CHECK(fullsongSummary(cells.value(), std::nullopt)["cells"].asArray()[0]["check_detail"].asString() == "song.mid");
    std::error_code ec;
    fs::remove(copy, ec);
    CHECK(fullsongSummary(cells.value(), std::nullopt)["cells"].asArray()[0]["check"].asString() == "missing_file");
    // A folder in a file's place reads as no file on every system: the song's copy, the manifest, the run's result, the tool log.
    fs::create_directories(copy, ec);
    CHECK(fullsongSummary(cells.value(), std::nullopt)["cells"].asArray()[0]["check"].asString() == "missing_file");
    const fs::path recordList = dir / "run-a" / kRecordsFolder / "manifest.json";
    fs::remove(recordList, ec);
    fs::create_directories(recordList, ec);
    CHECK(fullsongSummary(cells.value(), std::nullopt)["cells"].asArray()[0]["check"].asString() == "no_records");
    fs::remove(dir / "run-a" / "result.json", ec);
    fs::create_directories(dir / "run-a" / "result.json", ec);
    CHECK(fullsongSummary(cells.value(), std::nullopt)["cells"].asArray()[0]["status"].asString() == "unrun");
    const auto noLog = readToolResultRows(copy);
    CHECK(!noLog.ok() && noLog.error().code == "real.tool_log_unreadable");
    for (const char* bad : {"", "a\tlocal\n", "a\tlocal\tx\ty\n", "a\t\tx\n", "a\tl\tx\na\tl\ty\n"}) {
        const auto r = parseCellList(bad, dir);
        CHECK(!r.ok() && r.error().code == "real.cell_list_invalid");
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(fullsong_records_check) {
    const TempFolder dir;
    if (int rc = checkToolLog(dir.path)) return rc;
    if (int rc = checkClasses()) return rc;
    if (int rc = checkLineage()) return rc;
    if (int rc = checkFolder(dir.path)) return rc;
    if (int rc = checkUsage()) return rc;
    if (int rc = checkUsageUnknown(dir.path)) return rc;
    if (int rc = checkSummary(dir.path)) return rc;
    std::printf("fullsong_records_check: OK\n");
    return 0;
}
