// G004 (MG-1511, MG-1512, MG-1514, MG-1515, MG-1516): the musician commands of mg_evidence on planted factory song
// folders (built through the MG-3659 record API) and planted charts, in a scratch folder. No model, no network.
// Usage: mg_evidence_musician_test CASE WORK-FOLDER
#include "cli.h"
#include "files.h"

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_record.h"

#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace mgevidence;
namespace frec = mg::factory;
using mg::Json;

namespace {

int failures = 0;
void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

const std::string kA(64, 'a'), kB(64, 'b');

Json header() {
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-musician-test";
    h["cell"] = 1;
    h["purpose"] = "dev";
    h["mock"] = true;
    Json b = Json::object();
    b["version"] = "0.0.0-test";
    b["commit"] = "0000000";
    h["build"] = b;
    Json br = Json::object();
    br["sha256"] = kA;
    br["seed"] = "7";
    h["brief"] = br;
    Json p = Json::object();
    p["schema"] = "mg.factory.prompt/1";
    p["sha256"] = kB;
    h["prompt"] = p;
    Json a = Json::object();
    a["label"] = "cli test";
    a["route"] = "cli";
    a["model"] = "test-model";
    a["effort"] = "default";
    a["tools"] = "none";
    h["arm"] = a;
    Json c = Json::object();
    c["version"] = "0.0.0";
    c["flags"] = Json::array();
    c["argv_sha256"] = kA;
    c["auth_mode"] = "subscription";
    h["cli"] = c;
    h["consent"] = "consent-test-1";
    return h;
}

// A planted song folder; each step appends events through the record API.
struct Song {
    fs::path dir;
    explicit Song(const fs::path& d) : dir(d) {
        fs::remove_all(d);
        fs::create_directories(d);
        const auto r = frec::writeHeader(pathToUtf8(d), header());
        check(r.ok(), "header of " + pathToUtf8(d));
    }
    void ev(const std::string& kind, Json data, std::vector<std::string> files = {}, const std::string& authorKind = "tool") {
        frec::EventInput e;
        e.kind = kind;
        e.authorKind = authorKind;
        e.author = "test";
        if (authorKind == "tool") e.authorVersion = "1";
        e.reason = "planted";
        e.files = std::move(files);
        e.data = std::move(data);
        e.utc = "2026-12-18T20:00:00Z";
        const auto r = frec::appendEvent(pathToUtf8(dir), e);
        check(r.ok(), kind + " event in " + pathToUtf8(dir) + (r.ok() ? "" : ": " + r.error().message));
    }
    void send(const std::string& attempt = "first") {
        Json d = Json::object();
        d["attempt"] = attempt;
        if (attempt != "first") d["parent"] = kA;
        d["user_sha256"] = kA;
        d["system_sha256"] = kB;
        ev("send", d);
    }
    void ok() {
        writeBytes(dir / "reply.txt", "reply");
        Json d = Json::object();
        d["outcome"] = "ok";
        d["reply_sha256"] = sha256("reply");
        ev("result", d, {"reply.txt"});
    }
    void fail(const std::string& outcome, const std::string& code, const std::string& message = "") {
        Json f = Json::object();
        f["code"] = code;
        if (!message.empty()) f["message"] = message;
        f["stream_sha256"] = "absent";
        f["partial_sha256"] = "absent";
        f["stderr_sha256"] = "absent";
        Json d = Json::object();
        d["outcome"] = outcome;
        d["failure"] = f;
        ev("result", d);
    }
    // A MIDI file of `quarters` quarter notes at 120 bpm, recorded as the midi step.
    void midi(int quarters = 32, const std::string& rel = "attempt-1/song.mid") {
        mg::Composition c;
        mg::Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        for (int i = 0; i < quarters; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = 60 + i % 12;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
        fs::create_directories((dir / pathFromUtf8(rel)).parent_path());
        writeBytes(dir / pathFromUtf8(rel), std::string(bytes.begin(), bytes.end()));
        Json d = Json::object();
        d["name"] = "midi";
        d["input_sha256"] = kA;
        d["output_sha256"] = fileSha256(dir / pathFromUtf8(rel)).value_or("");
        ev("step", d, {rel});
    }
    void state(const std::string& value, std::vector<std::string> reasons = {}) {
        Json d = Json::object();
        d["value"] = value;
        Json r = Json::array();
        for (const auto& x : reasons) r.push(x);
        d["reasons"] = r;
        ev("state", d);
    }
};

struct Run {
    int exit = 0;
    Json doc;
    std::string text, err;
};
Run cli(std::vector<std::string> words, bool json = true) {
    if (json) words.push_back("--json");
    Run r;
    r.exit = runCli(words, r.text, r.err);
    if (json)
        if (auto d = Json::parse(r.text); d.ok()) r.doc = d.value();
    return r;
}

std::string logOf(const fs::path& song) { return readBytes(song / "events.jsonl").value_or(""); }

// ---------------- MG-1511 ----------------
void exportBatchCounts(const fs::path& w) {
    const fs::path songs = w / "songs";
    {
        Song s(songs / "s1-delivered");
        s.send();
        s.ok();
        s.midi();
        s.state("delivered");
    }
    {
        Song s(songs / "s2-held");
        s.send();
        s.ok();
        s.state("held", {"likeness above the cap"});
    }
    {
        Song s(songs / "s3-open-send");
        s.send();
    }
    {
        Song s(songs / "s4-failed");
        s.send();
        s.fail("failed", "factory.empty_reply");
    }
    { Song s(songs / "s5-never-sent"); }
    fs::create_directories(songs / "not-a-song");  // no record.json: skipped by --songs

    const fs::path lib = w / "library";
    const Run r = cli({"library-export", "--songs", pathToUtf8(songs), "--out", pathToUtf8(lib), "--batch", "b1"});
    check(r.exit == 0, "library-export passes (" + r.text + r.err + ")");
    const Json& c = r.doc["result"]["counts"];
    check(c["completed"].asInt() == 1, "completed 1");
    check(c["refused"].asInt() == 1, "refused 1");
    check(c["interrupted"].asInt() == 2, "interrupted 2");
    check(c["ambiguous"].asInt() == 1, "ambiguous 1");
    check(c["total"].asInt() == 5, "total 5");
    const auto& rows = r.doc["result"]["songs"].asArray();
    check(rows.size() == 5, "five rows");
    const char* reasons[] = {"delivered", "held", "uncertain_send", "failed_failed", "not_sent"};
    for (std::size_t i = 0; i < rows.size() && i < 5; ++i) check(rows[i]["reason"].asString() == reasons[i], std::string("reason ") + reasons[i]);
    const std::string sha = rows.empty() ? "" : rows[0]["sha256"].asString();
    check(sha.size() == 64, "the completed song has a sha256");
    check(fileSha256(lib / "b1" / "s1-delivered.mid").value_or("") == sha, "the copy's sha256 equals the report");
    check(fileSha256(songs / "s1-delivered" / "attempt-1" / "song.mid").value_or("") == sha, "the source MIDI's sha256 equals the report");
    std::size_t files = 0;
    for (const auto& e : fs::directory_iterator(lib / "b1")) {
        (void)e;
        ++files;
    }
    check(files == 2, "the batch holds the one MIDI and batch.json");
    const auto written = Json::parse(readBytes(lib / "b1" / "batch.json").value_or(""));
    check(written.ok() && written.value()["counts"] == c, "batch.json holds the same counts");
    check(!fs::exists(lib / ".b1.partial"), "no partial folder is left");

    const std::string before = readBytes(lib / "b1" / "batch.json").value_or("");
    const Run again = cli({"library-export", "--songs", pathToUtf8(songs), "--out", pathToUtf8(lib), "--batch", "b1"});
    check(again.exit == kExitRefused && again.doc["error"]["code"].asString() == "evidence.library.batch_exists", "a taken batch name is refused");
    check(readBytes(lib / "b1" / "batch.json").value_or("") == before, "the earlier batch is unchanged");
    const Run twice = cli({"library-export", "--song", pathToUtf8(songs / "s1-delivered"), "--song", pathToUtf8(songs / "s1-delivered"), "--out",
                           pathToUtf8(lib), "--batch", "b2"});
    check(twice.exit == kExitUsage, "a song given twice is a usage error");
    check(!fs::exists(lib / "b2"), "nothing is written on a usage error");
}

// The other reasons of FR-002: each song folder is planted with one fault, only the two finished songs are copied.
void exportBatchReasons(const fs::path& w) {
    const fs::path songs = w / "more songs";
    const auto finished = [&](const char* name, bool midi) {
        Song s(songs / name);
        s.send();
        s.ok();
        if (midi) s.midi();
        return s;
    };
    const auto ended = [&](const char* name, const char* outcome) {
        Song s(songs / name);
        s.send();
        s.fail(outcome, "factory.test_ending");
    };
    finished("a-replied", true);
    finished("b-no-midi", false);
    finished("c-midi-changed", true);
    writeBytes(songs / "c-midi-changed" / "attempt-1" / "song.mid", "edited by hand");
    finished("d-stray-file", true);
    writeBytes(songs / "d-stray-file" / "stray.txt", "no event names this file");
    ended("e-refused", "refused");
    ended("f-timeout", "timeout");
    ended("g-uncertain", "uncertain");
    finished("h-unreadable", true);
    writeBytes(songs / "h-unreadable" / "record.json", "{ cut off");
    {
        // A refusal that was answered by a new, still open send is an uncertain send, not a refusal.
        Song s(songs / "i-refused-then-open");
        s.send();
        s.fail("refused", "factory.test_ending");
        s.send();
    }
    finished("j-delivered", true).state("delivered");

    const fs::path lib = w / "library";
    const Run r = cli({"library-export", "--songs", pathToUtf8(songs), "--out", pathToUtf8(lib), "--batch", "reasons"});
    check(r.exit == 0, "library-export of the planted faults passes (" + r.text + r.err + ")");
    const char* wanted[][3] = {{"a-replied", "completed", "replied"},
                               {"b-no-midi", "interrupted", "no_midi"},
                               {"c-midi-changed", "ambiguous", "midi_changed"},
                               {"d-stray-file", "ambiguous", "record_broken"},
                               {"e-refused", "refused", "provider_refused"},
                               {"f-timeout", "interrupted", "failed_timeout"},
                               {"g-uncertain", "ambiguous", "uncertain_send"},
                               {"h-unreadable", "ambiguous", "record_unreadable"},
                               {"i-refused-then-open", "ambiguous", "uncertain_send"},
                               {"j-delivered", "completed", "delivered"}};
    const auto& rows = r.doc["result"]["songs"].asArray();
    check(rows.size() == std::size(wanted), "one row for every planted song");
    for (std::size_t i = 0; i < rows.size() && i < std::size(wanted); ++i) {
        const std::string name = wanted[i][0];
        check(rows[i]["class"].asString() == wanted[i][1] && rows[i]["reason"].asString() == wanted[i][2], name + ": " + rows[i].dump());
        check(fs::exists(lib / "reasons" / (name + ".mid")) == (std::string(wanted[i][1]) == "completed"), name + ": only a finished song is copied");
    }
}

// ---------------- MG-1512 ----------------
void issueReportKeepsExcerpt(const fs::path& w) {
    Song s(w / "song");
    s.send();
    s.ok();
    s.midi(32);  // 16 s at 120 bpm
    const std::string dir = pathToUtf8(s.dir);
    const std::string renderer = "FluidSynth 2.4 GeneralUser GS";
    const Run add = cli({"issue-report", "add", "--song", dir, "--author", "ana", "--text", "the snare is too loud", "--from", "4.5", "--to", "9",
                         "--renderer", renderer, "--heard-utc", "2026-12-18T21:15:00Z"});
    check(add.exit == 0, "issue-report add passes (" + add.text + add.err + ")");
    const Run list = cli({"issue-report", "list", "--song", dir});
    check(list.exit == 0, "issue-report list passes");
    const auto& issues = list.doc["result"]["issues"].asArray();
    check(issues.size() == 1, "one issue listed");
    if (!issues.empty()) {
        const Json& i = issues[0];
        check(i["text"].asString() == "the snare is too loud", "text kept");
        check(i["excerpt"]["from_s"].asDouble() == 4.5 && i["excerpt"]["to_s"].asDouble() == 9.0, "excerpt 4.5-9 s kept");
        check(i["renderer"].asString() == renderer, "renderer kept");
        check(i["heard_utc"].asString() == "2026-12-18T21:15:00Z", "heard time kept");
        check(i["revision"]["path"].asString() == "attempt-1/song.mid", "revision path kept");
        check(i["revision"]["sha256"].asString() == fileSha256(s.dir / "attempt-1" / "song.mid").value_or("x"), "revision sha256 is the MIDI's");
        check(i["author"].asString() == "ana", "author kept");
    }
    check(frec::checkRecord(dir).problems.empty(), "the record still checks clean");

    const std::string log = logOf(s.dir);
    auto refused = [&](std::vector<std::string> words, int exit, const std::string& what) {
        std::vector<std::string> all = {"issue-report", "add", "--song", dir, "--author", "ana", "--text", "x"};
        all.insert(all.end(), words.begin(), words.end());
        const Run r = cli(all);
        check(exit < 0 ? r.exit != 0 : r.exit == exit, what + " is refused (exit " + std::to_string(r.exit) + ")");
        check(logOf(s.dir) == log, what + " leaves the log unchanged");
    };
    refused({"--renderer", renderer}, kExitUsage, "a missing range");
    refused({"--from", "1", "--to", "2"}, kExitUsage, "a missing renderer");
    refused({"--from", "10", "--to", "100", "--renderer", renderer}, kExitValidation, "a range past the end");
    refused({"--from", "5", "--to", "5", "--renderer", renderer}, kExitValidation, "an empty range");
    refused({"--from", "1", "--to", "2", "--renderer", renderer, "--heard-utc", "yesterday"}, kExitUsage, "a malformed heard time");
    // Built at run time so the repository's tracked-secret scan never sees a key-shaped literal here.
    const std::string fakeKey = std::string("sk") + "-ant-" + "api03-" + std::string(44, 'A');
    refused({"--from", "1", "--to", "2", "--renderer", "key " + fakeKey}, -1, "a secret-looking renderer");
    writeBytes(s.dir / "attempt-1" / "song.mid", "changed");
    refused({"--from", "1", "--to", "2", "--renderer", renderer}, kExitValidation, "a changed MIDI");
}

// ---------------- MG-1514 ----------------
const char* kChart = R"(SONG "Report fixture"
TEMPO 120
METRE 4/4
KEY E F# G A B C D
LAYER LEAD2 from LEAD steps=-2 vel=-12 in "Hook"
PAT b BASS
N 1:4:E1:100
N 9:4:G1:100
PAT l LEAD
N 1:4:E4:90
N 5:4:G4:90
SECTION "Verse" bars=1
1 b
SECTION "Take" bars=1
TAKE BASS 0 240 40 100 960 240 43 90
SECTION "Hook" bars=1
1 l
END OF SONG
)";
const char* kBefore = R"(SONG "Report fixture"
TEMPO 120
METRE 4/4
KEY E F# G A B C D
LAYER LEAD2 from LEAD steps=-2 vel=-12 in "Hook"
PAT b BASS
N 1:4:E1:100
PAT l LEAD
N 1:4:E4:90
N 5:4:G4:90
SECTION "Verse" bars=1
1 b
SECTION "Hook" bars=1
1 l
END OF SONG
)";

void sectionSourceAndDeltas(const fs::path& w) {
    fs::create_directories(w);
    writeBytes(w / "now.mgchart", kChart);
    writeBytes(w / "before.mgchart", kBefore);
    writeBytes(w / "broken.mgchart", "SONG \"x\"\nPAT k KIT\nkick X...\nSECTION \"a\" bars=1\n1 k\nTAKE KICK 0 99999 36 100\nEND OF SONG\n");
    const Run alone = cli({"song-report", "--chart", pathToUtf8(w / "now.mgchart"), "--dialect", "industrial"});
    check(alone.exit == 0, "song-report passes (" + alone.text + alone.err + ")");
    const auto& rows = alone.doc["result"]["sections"].asArray();
    check(rows.size() == 3, "three sections");
    if (rows.size() == 3) {
        check(rows[0]["source"].asString() == "authored" && rows[0]["authored_notes"].asInt() == 2 && rows[0]["engine_notes"].asInt() == 0,
              "Verse authored with 2 notes (" + rows[0].dump() + ")");
        check(rows[1]["source"].asString() == "authored" && rows[1]["authored_notes"].asInt() == 2, "Take authored with 2 notes (" + rows[1].dump() + ")");
        check(rows[2]["source"].asString() == "mixed" && rows[2]["authored_notes"].asInt() == 2 && rows[2]["engine_notes"].asInt() == 2,
              "Hook mixed with 2 authored and 2 layer notes (" + rows[2].dump() + ")");
        for (const auto& r : rows) {
            check(r["unknowns"].asArray().size() == 1 && r["unknowns"].asArray()[0].asString() == "no_earlier_version", "no earlier version is an unknown");
            check(r["deltas"].isNull(), "no deltas are invented");
        }
    }
    const Run cmp = cli({"song-report", "--chart", pathToUtf8(w / "now.mgchart"), "--before", pathToUtf8(w / "before.mgchart"), "--dialect", "industrial"});
    check(cmp.exit == 0, "song-report with --before passes (" + cmp.text + cmp.err + ")");
    const auto& rc = cmp.doc["result"]["sections"].asArray();
    if (rc.size() == 3) {
        check(rc[0]["deltas"]["notes_added"].asInt() == 1 && rc[0]["deltas"]["notes_removed"].asInt() == 0, "Verse +1 -0 (" + rc[0].dump() + ")");
        check(rc[0]["unknowns"].asArray().empty(), "Verse has no unknowns");
        check(rc[1]["deltas"].isNull() && rc[1]["unknowns"].asArray().size() == 1 && rc[1]["unknowns"].asArray()[0].asString() == "new_section",
              "Take is a new section");
        check(rc[2]["deltas"]["notes_added"].asInt() == 0 && rc[2]["deltas"]["notes_removed"].asInt() == 0, "Hook unchanged (" + rc[2].dump() + ")");
    } else {
        check(false, "three sections with --before");
    }
    const Run bad = cli({"song-report", "--chart", pathToUtf8(w / "now.mgchart"), "--before", pathToUtf8(w / "broken.mgchart"), "--dialect", "industrial"});
    check(bad.exit == kExitValidation && bad.doc["error"]["code"].asString() == "evidence.song_report.chart",
          "an earlier chart that cannot be built is refused (" + bad.text + bad.err + ")");
}

// ---------------- MG-1515 ----------------
void failedRunCauseClass(const fs::path& w) {
    const fs::path songs = w / "songs";
    auto failed = [&](const std::string& name, const std::string& outcome, const std::string& code) {
        Song s(songs / name);
        s.send();
        s.fail(outcome, code, "planted " + code);
    };
    failed("a-model", "refused", "provider.refusal");
    failed("b-spend", "refused", "provider.credit_balance_too_low");
    failed("c-rate", "refused", "provider.Rate_Limited");
    failed("d-timeout", "timeout", "provider.timeout");
    failed("e-malformed", "failed", "factory.empty_reply");
    failed("f-other", "failed", "provider.server_error");
    {
        Song s(songs / "g-repaired");
        s.send();
        s.fail("failed", "provider.server_error");
        s.send("repair-1");
        s.fail("failed", "factory.empty_reply");
    }
    {
        Song s(songs / "h-open");
        s.send();
    }
    {
        Song s(songs / "i-held");
        s.send();
        s.ok();
        s.state("held", {"chart check failed"});
    }
    { Song s(songs / "j-never"); }
    {
        Song s(songs / "k-replied");
        s.send();
        s.ok();
    }
    const Run r = cli({"run-report", "--songs", pathToUtf8(songs)});
    check(r.exit == 0, "run-report passes (" + r.text + r.err + ")");
    std::map<std::string, Json> by;
    for (const auto& row : r.doc["result"]["songs"].asArray()) by[row["song"].asString()] = row;
    const std::pair<const char*, const char*> want[] = {{"a-model", "refused_by_model"}, {"b-spend", "spend"},      {"c-rate", "rate_limit"},
                                                       {"d-timeout", "timeout"},         {"e-malformed", "malformed"}, {"f-other", "other"},
                                                       {"g-repaired", "malformed"},      {"h-open", "interrupted"},   {"i-held", "held"},
                                                       {"j-never", "not_sent"},          {"k-replied", "none"}};
    for (const auto& [song, cls] : want) check(by[song]["class"].asString() == cls, std::string(song) + " is " + cls + " (" + by[song].dump() + ")");
    for (const char* song : {"a-model", "b-spend", "c-rate", "d-timeout", "e-malformed", "f-other"}) {
        check(!by[song]["code"].asString().empty(), std::string(song) + " shows its failure code");
        check(by[song]["message"].asString().rfind("planted ", 0) == 0, std::string(song) + " shows its failure message");
        check(by[song]["repair_tried"].isBool() && !by[song]["repair_tried"].asBool() && by[song]["repairs"].asInt() == 0, std::string(song) + " had no repair");
    }
    check(by["g-repaired"]["repair_tried"].asBool() && by["g-repaired"]["repairs"].asInt() == 1 &&
              by["g-repaired"]["last_repair_outcome"].asString() == "failed",
          "the repaired song shows its failed repair");
    check(by["i-held"]["message"].asString() == "chart check failed", "the held song shows its reason");
    const Run f = cli({"run-report", "--songs", pathToUtf8(songs), "--failed-only"});
    bool replied = false;
    for (const auto& row : f.doc["result"]["songs"].asArray()) replied = replied || row["song"].asString() == "k-replied";
    check(f.exit == 0 && f.doc["result"]["songs"].asArray().size() == 10 && !replied, "--failed-only leaves out the replied song");
    const Run text = cli({"run-report", "--song", pathToUtf8(songs / "b-spend")}, false);
    check(text.text.find("\tspend\t") != std::string::npos && text.text.find("\tno\t") != std::string::npos, "the table shows the class and the repair");
}

// ---------------- MG-1516 ----------------
void cleanupReportsSpace(const fs::path& w) {
    Song s(w / "song");
    const fs::path frag = s.dir / "fragments";
    fs::create_directories(frag);
    writeBytes(frag / "keep-riff.mid", "keep me");
    writeBytes(frag / "recorded.txt", "recorded");
    writeBytes(frag / "trial-1.mid", "12345");
    writeBytes(frag / "trial-2.txt", "1234567890");
    writeBytes(s.dir / "outside.txt", "never touched");
    fs::create_directories(frag / "sub");
    Json d = Json::object();
    d["name"] = "chart";
    d["input_sha256"] = kA;
    d["output_sha256"] = kB;
    s.ev("step", d, {"fragments/recorded.txt"});
    const std::string ws = pathToUtf8(s.dir);

    check(cli({"fragments", "mark", "--workspace", ws, "--name", "keep-riff.mid"}).exit == 0, "mark passes");
    check(cli({"fragments", "mark", "--workspace", ws, "--name", "nothing.mid"}).exit == kExitValidation, "marking a missing fragment is refused");
    check(cli({"fragments", "mark", "--workspace", ws, "--name", "../outside.txt"}).exit == kExitUsage, "a name with a folder is refused");
    check(cli({"fragments", "mark", "--workspace", ws, "--name", "trial-1.mid"}).exit == 0 &&
              cli({"fragments", "mark", "--workspace", ws, "--name", "trial-1.mid", "--unmark"}).exit == 0,
          "mark and unmark pass");

    const Run dry = cli({"fragments", "cleanup", "--workspace", ws, "--dry-run"});
    check(dry.exit == 0 && dry.doc["result"]["removed"].asArray().size() == 2 && fs::exists(frag / "trial-1.mid") && fs::exists(frag / "trial-2.txt"),
          "a dry run lists two and deletes nothing");
    const Run r = cli({"fragments", "cleanup", "--workspace", ws});
    check(r.exit == 0, "cleanup passes (" + r.text + r.err + ")");
    const Json& res = r.doc["result"];
    check(res["removed"].asArray().size() == 2 && res["freed_bytes"].asInt() == 15, "two removed, 15 bytes freed (" + res.dump() + ")");
    check(res["available_bytes"].isInt() && res["available_bytes"].asInt() > 0, "the space available is stated");
    check(res["kept_reuse"].asArray().size() == 1 && res["kept_reuse"].asArray()[0].asString() == "keep-riff.mid", "the marked fragment is kept for reuse");
    check(res["kept_recorded"].asArray().size() == 1, "the recorded fragment is kept");
    check(readBytes(frag / "keep-riff.mid").value_or("") == "keep me", "the marked fragment is unchanged");
    check(readBytes(frag / "recorded.txt").value_or("") == "recorded", "the recorded fragment is unchanged");
    check(!fs::exists(frag / "trial-1.mid") && !fs::exists(frag / "trial-2.txt"), "the unmarked fragments are gone");
    check(fs::exists(s.dir / "outside.txt") && fs::exists(frag / "sub") && fs::exists(frag / "reuse.json"), "nothing else is touched");
    const Run text = cli({"fragments", "cleanup", "--workspace", ws}, false);
    check(text.text.find("available ") != std::string::npos && text.text.find(" MiB)") != std::string::npos, "the text states the space available");

    writeBytes(frag / "trial-3.mid", "x");
    // FR-005: a song record whose event log was changed by hand says nothing sure about the recorded fragments.
    const std::string log = logOf(s.dir);
    std::string changed = log;
    const auto at = changed.find("\"chart\"");
    check(at != std::string::npos, "the event log names the step");
    if (at != std::string::npos) changed.replace(at, 7, "\"other\"");
    writeBytes(s.dir / "events.jsonl", changed);
    const Run broken = cli({"fragments", "cleanup", "--workspace", ws});
    check(broken.exit == kExitValidation && broken.doc["error"]["code"].asString() == "evidence.fragments.record_unreadable",
          "a changed event log is refused (" + broken.text + broken.err + ")");
    check(fs::exists(frag / "trial-3.mid") && fs::exists(frag / "recorded.txt"), "nothing is deleted when the record is refused");
    writeBytes(s.dir / "events.jsonl", log);

    writeBytes(frag / "reuse.json", "not json");
    const Run bad = cli({"fragments", "cleanup", "--workspace", ws});
    check(bad.exit == kExitValidation && bad.doc["error"]["code"].asString() == "evidence.fragments.reuse_unreadable", "an unreadable reuse list is refused");
    check(fs::exists(frag / "trial-3.mid") && fs::exists(frag / "keep-riff.mid"), "nothing is deleted on the refusal");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cout << "usage: mg_evidence_musician_test CASE WORK-FOLDER\n";
        return 2;
    }
    const std::string which = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    fs::remove_all(work);
    fs::create_directories(work);
    if (which == "export_batch_counts") {
        exportBatchCounts(work);
        exportBatchReasons(work);
    }
    else if (which == "issue_report_keeps_excerpt") issueReportKeepsExcerpt(work);
    else if (which == "section_source_and_deltas") sectionSourceAndDeltas(work);
    else if (which == "failed_run_cause_class") failedRunCauseClass(work);
    else if (which == "cleanup_reports_space_keeps_reuse") cleanupReportsSpace(work);
    else {
        std::cout << "unknown case " << which << "\n";
        return 2;
    }
    if (failures == 0) std::cout << which << ": OK\n";
    return failures == 0 ? 0 : 1;
}
