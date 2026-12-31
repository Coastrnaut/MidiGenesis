// MG-4575 FR-010: the three new warnings (a bend that falls back, a mute of more lanes, a long silence) are printed and never
// stored. tests/fixtures/factory_places/warnings-reply.txt is a made-up chart that has all three. Beside it lie the check
// (`studio chart check --json`) and the record (`factory post`) that a program from before MG-4575 wrote for it, as they came
// from it (it had no such warning and no places). The program of commit fc642405e1 (gate 2, 2026-12-24) writes both files byte
// for byte; how to make them again: specs/4575-mg-4575-chart-warnings-name-bar-lane/quickstart.md. Nothing is sent. Cases:
//   stored_check          the check of the chart is the older program's check, value for value;
//   stored_record         the record of the song is the older program's record, byte for byte, when the places of MG-4577 are left
//                         out; with them, nothing stored holds one of the three codes;
//   older_record_proved   the older record is proved again without a difference and stays as it is.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/analysis/song_silence.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_reprove.h"

using namespace mg;
namespace fp = mg::orch::factory;
namespace frec = mg::factory;
namespace fs = std::filesystem;

namespace {

const std::set<std::string> kNew = {"chart.bend.falls_back", "chart.mute.more_lanes", "chart.song.silence"};

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("mg4575_record_unchanged_check: FAIL %s\n", what.c_str());
    ++failures;
}
std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

fp::PostOptions options() {
    fp::PostOptions o;
    o.rules = "judge-400";  // builds a chart with up to 4 unreadable lines
    o.joinedReply = false;
    return o;
}

// The chart's text, after a look that it still has all three warnings: without them the cases below would prove nothing.
std::string chartText(const fs::path& fixtures) {
    const std::string text = read(fixtures / "warnings-reply.txt");
    const auto built = chart::compileChart(text, chart::Dialect::Funk);
    check(built.ok() && built.value().doc.fatal.empty(), "the chart is built");
    std::set<std::string> found;
    if (built.ok())
        for (const auto& w : analysis::songWarnings(built.value().song, built.value().doc)) found.insert(w.code);
    check(found == kNew, "the chart has all three new warnings and no other");
    return text;
}
void holdsNone(const std::string& text, const std::string& what) {
    for (const auto& code : kNew) check(text.find(code) == std::string::npos, what + " holds " + code);
}

void storedCheck(const fs::path& fixtures) {
    const std::string now = chart::checkJson(chart::checkChart(chartText(fixtures), chart::Dialect::Funk)).dump(1);
    const auto before = Json::parse(read(fixtures / "warnings-check-before.json"));
    check(before.ok() && before.value()["result"]["schema"].asString() == "mg.chart.check/1", "the older check is read");
    if (before.ok()) check(now == before.value()["result"].dump(1), "the check differs from the older program's: " + now);
    holdsNone(now, "the check");
}

void storedRecord(const fs::path& fixtures) {
    const std::string text = chartText(fixtures);
    auto o = options();
    o.judgePlaces = false;  // the older program wrote no places (MG-4577)
    const auto old = fp::computeAttempt(o, text, 1, std::nullopt, "s1");
    check(old.ok(), "the post step runs");
    if (old.ok()) check(old.value().record.dump(1) + "\n" == read(fixtures / "warnings-post-before.json"), "the record differs from the older program's");
    const auto now = fp::computeAttempt(options(), text, 1, std::nullopt, "s1");
    check(now.ok(), "the post step runs with places");
    if (!now.ok()) return;
    const Json& r = now.value().record;
    check(r["check"]["errors"].asInt() == 0 && r["check"]["warnings"].asInt() == 0, "the counts of the check: " + r["check"].dump());
    holdsNone(r.dump(), "the record");
    for (const auto& [name, bytes] : now.value().files)
        if (name != "song.mid") holdsNone(bytes, name);
}

Json header() {
    const std::string hash(64, 'a');
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-warnings";
    h["cell"] = 1;
    h["purpose"] = "dev";
    h["mock"] = true;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", hash}, {"seed", "7"}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", hash}};
    h["arm"] = JsonObject{{"label", "api dev"}, {"route", "api"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["api"] = JsonObject{{"model_id", "test-model"}, {"key_label", "dev"}};
    h["consent"] = "consent-dev";
    return h;
}

void olderRecordProved(const fs::path& fixtures) {
    chartText(fixtures);
    const fs::path root = fs::temp_directory_path() / ("mg4575_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path dir = root / "older" / "s1", post = dir / "attempt-1" / "post.json";
    const std::string older = read(fixtures / "warnings-post-before.json");
    fs::create_directories(dir);
    check(frec::writeHeader(pathToUtf8(dir), header()).ok(), "the song folder is made");
    auto o = options();
    o.reply = pathToUtf8(fixtures / "warnings-reply.txt");
    o.songDir = pathToUtf8(dir);
    check(fp::postReply(o).ok(), "the song is filed");
    write(post, older);
    frec::EventInput e;
    e.kind = "hand_edit";
    e.authorKind = "person";
    e.author = "test";
    e.reason = "the record as the older program wrote it";
    e.files = {"attempt-1/post.json"};
    e.utc = "2026-12-25T00:00:00Z";
    check(frec::appendEvent(pathToUtf8(dir), e).ok(), "the edit is logged");
    write(root / "plan.json", R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"older","kind":"song","dir":"older/s1"}]})");
    fp::ReproveOptions ro;
    ro.plan = pathToUtf8(root / "plan.json");
    ro.out = pathToUtf8(root / "out");
    ro.reprovedBy = JsonObject{{"id", "0.0.0-test@0000000"}, {"program_sha256", "unknown"}};
    const auto proved = fp::reprove(ro);
    check(proved.ok(), "the proof runs");
    if (proved.ok()) {
        const Json& results = proved.value().report["results"];
        check(results.size() == 1 && results.asArray()[0]["state"].asString() == "reproved" && results.asArray()[0]["codes"].size() == 0,
              "the older record: " + results.dump());
    }
    check(!older.empty() && read(post) == older, "nothing is written into the older record");
    std::error_code ec;
    fs::remove_all(root, ec);
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4575_record_unchanged_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::map<std::string, std::function<void(const fs::path&)>> all = {
        {"stored_check", storedCheck}, {"stored_record", storedRecord}, {"older_record_proved", olderRecordProved}};
    const auto it = all.find(argv[1]);
    if (it == all.end()) return 2;
    failures = 0;
    it->second(fs::path(argv[2]) / "tests/fixtures/factory_places");
    if (failures == 0) std::printf("mg4575_record_unchanged_check %s: OK\n", argv[1]);
    return failures ? 1 : 0;
}
