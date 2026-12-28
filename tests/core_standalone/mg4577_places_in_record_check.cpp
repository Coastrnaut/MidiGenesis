// MG-4577: the places of the judge's findings in a song's record. The chart is made up; nothing is sent. Cases:
//   record        the factory's post step writes the places and their mark, and the place beside each stored reason of a hold;
//                 an unreadable line gives its number as a field, a warning without a line says "whole song";
//   proved_again  a record that an older program wrote (tests/fixtures/factory_places/post-before.json, as it came from it) is
//                 proved again without a difference and stays as it is; a new record too; a changed place is found; an unknown
//                 mark is refused by name;
//   not_for_ai    no source file that writes a text for an AI reads the judge's result, a song's record or a place.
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

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_reprove.h"

using namespace mg;
namespace fp = mg::orch::factory;
namespace frec = mg::factory;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("mg4577_places_in_record_check: FAIL %s\n", what.c_str());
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
Json entry(const Json& list, const std::string& code) {
    for (const auto& e : list.asArray())
        if (e["code"].asString() == code) return e;
    return Json::object();
}

void record(const fs::path& source) {
    const std::string reply = read(source / "tests/fixtures/factory_places/reply.txt");
    auto made = fp::computeAttempt(options(), reply, 1, std::nullopt, "s1");
    check(made.ok(), "the post step runs");
    if (!made.ok()) return;
    const Json& r = made.value().record;
    const Json& guards = r["judge"]["guards"];
    check(r["judge"]["places_rules"].asString() == "mg.factory.places/1", "the record says that it has places");
    check(entry(guards, "factory.judge.silence")["where"].asString() == "bar 4", "silence: " + entry(guards, "factory.judge.silence").dump());
    check(entry(guards, "factory.judge.copied_bars")["where"].asString() == "bars 5 to 6 equal bars 2 to 3; 5 copied bars in all",
          "copied bars: " + entry(guards, "factory.judge.copied_bars").dump());
    const Json lines = entry(guards, "factory.judge.unreadable");
    check(lines["kind"].asString() == "chart_lines" && lines["at"].dump() == R"([{"line":10}])" && lines["places"].asInt() == 1 &&
              lines["where"].asString() == "chart line 10",
          "an unreadable line: " + lines.dump());
    const Json warning = entry(guards, "factory.judge.warnings");
    check(warning["kind"].asString() == "whole_song" && warning["where"].asString() == "whole song" && !warning.contains("at") && !warning.contains("places"),
          "a warning without a line: " + warning.dump());
    std::set<std::string> held;
    for (const auto& x : r["reasons"].asArray()) {
        const std::string code = x["code"].asString();
        held.insert(code);
        check(!x["where"].asString().empty() && x["where"].asString() == entry(guards, code)["where"].asString(), "the reason " + code + " gives the place");
    }
    check(held.count("factory.judge.silence") && held.count("factory.judge.length"), "the song is held");
    // A warning that has a line: a drum row that stops inside a bar and is filled with rests.
    const std::string row = "SONG \"Made Up\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT low BASS\nN 1:4:E2:100\nPAT beat KIT\nkick X\n"
                            "snare ....X.......X.......X...\nSECTION \"Groove\" bars=4\n1-4 low, beat\nEND OF SONG\n";
    auto filled = fp::computeAttempt(options(), row, 1, std::nullopt, "s1");
    const Json w = filled.ok() ? entry(filled.value().record["judge"]["guards"], "factory.judge.warnings") : Json::object();
    check(w["where"].asString() == "chart line 9", "a warning with a line: " + w.dump());
    // Without places the record has none of the new fields.
    auto o = options();
    o.judgePlaces = false;
    auto old = fp::computeAttempt(o, reply, 1, std::nullopt, "s1");
    const std::string text = old.ok() ? old.value().record.dump() : std::string("\"where\"");
    for (const char* name : {"\"where\"", "\"places\"", "\"places_rules\"", "\"kind\":\"bars\""}) check(text.find(name) == std::string::npos, std::string("no ") + name + " without places");
}

Json header() {
    const std::string hash(64, 'a');
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-places";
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

// Files the made-up song in root/name/s1 and puts `record` (when not empty) in place of the record, logged as an edit.
void file(const fs::path& root, const std::string& name, const fs::path& reply, const std::function<std::string(const std::string&)>& change) {
    const fs::path dir = root / name / "s1";
    fs::create_directories(dir);
    check(frec::writeHeader(pathToUtf8(dir), header()).ok(), name + ": the song folder is made");
    auto o = options();
    o.reply = pathToUtf8(reply);
    o.songDir = pathToUtf8(dir);
    const auto posted = fp::postReply(o);
    check(posted.ok(), name + ": the song is filed");
    const fs::path post = dir / "attempt-1" / "post.json";
    const std::string before = read(post), text = change(before);
    if (text == before) return;
    write(post, text);
    frec::EventInput e;
    e.kind = "hand_edit";
    e.authorKind = "person";
    e.author = "test";
    e.reason = "the record as another program wrote it";
    e.files = {"attempt-1/post.json"};
    e.utc = "2026-12-25T00:00:00Z";
    check(frec::appendEvent(pathToUtf8(dir), e).ok(), name + ": the edit is logged");
}
std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    check(at != std::string::npos, "the record has " + from);
    return at == std::string::npos ? text : text.replace(at, from.size(), to);
}

void provedAgain(const fs::path& source) {
    const fs::path root = fs::temp_directory_path() / ("mg4577_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path fixtures = source / "tests/fixtures/factory_places";
    const std::string older = read(fixtures / "post-before.json");
    check(older.find("places_rules") == std::string::npos && !older.empty(), "the older record has no mark");
    file(root, "older", fixtures / "reply.txt", [&](const std::string&) { return older; });
    file(root, "newer", fixtures / "reply.txt", [](const std::string& text) { return text; });
    file(root, "moved", fixtures / "reply.txt", [](const std::string& text) { return replaced(text, "\"song_bar\": 4", "\"song_bar\": 3"); });
    file(root, "unknown", fixtures / "reply.txt", [](const std::string& text) { return replaced(text, "mg.factory.places/1", "mg.factory.places/9"); });
    std::string items;
    for (const char* name : {"older", "newer", "moved", "unknown"})
        items += (items.empty() ? "" : ",") + std::string(R"({"id":")") + name + R"(","kind":"song","dir":")" + name + "/s1\"}";
    write(root / "plan.json", R"({"schema":"mg.factory.reprove.plan/1","items":[)" + items + "]}");
    fp::ReproveOptions ro;
    ro.plan = pathToUtf8(root / "plan.json");
    ro.out = pathToUtf8(root / "out");
    ro.reprovedBy = JsonObject{{"id", "0.0.0-test@0000000"}, {"program_sha256", "unknown"}};
    const auto proved = fp::reprove(ro);
    check(proved.ok(), "the proof runs");
    std::map<std::string, Json> results;
    if (proved.ok())
        for (const auto& r : proved.value().report["results"].asArray()) results[r["item"].asString()] = r;
    for (const char* name : {"older", "newer"})
        check(results[name]["state"].asString() == "reproved" && results[name]["codes"].size() == 0, std::string(name) + ": " + results[name].dump());
    check(read(root / "older" / "s1" / "attempt-1" / "post.json") == older, "nothing is written into the older record");
    check(results["moved"]["codes"].dump().find("reprove.decision_differs") != std::string::npos || results["moved"]["codes"].dump().find("reprove.score_differs") != std::string::npos,
          "a changed place is found: " + results["moved"].dump());
    const std::string refused = results["unknown"]["codes"].dump();
    check(refused.find("reprove.input_mismatch") != std::string::npos && refused.find("mg.factory.places/9") != std::string::npos, "an unknown mark: " + refused);
    std::error_code ec;
    fs::remove_all(root, ec);
}

// The files that may read the judge's result, a song's record or a place: they judge, file, prove, list or print, and none of
// them writes a request (specs/4577, research R6). A new reader is looked at first: if it writes a text for an AI, it leaves
// `kind`, `at`, `places`, `where` and `places_rules` out.
void notForAi(const fs::path& source) {
    const std::set<std::string> readers = {
        "analysis/factory_judge.cpp",         "analysis/song_silence.cpp",          "cli/factory_post_cli.cpp",
        "orchestration/factory_parity.cpp",   "orchestration/factory_post.cpp",     "orchestration/factory_rebuild.cpp",
        "orchestration/factory_reprove.cpp",  "orchestration/factory_takes.cpp"};
    const std::set<std::string> found = [&] {
        std::set<std::string> out;
        for (const auto& e : fs::recursive_directory_iterator(source / "src")) {
            const std::string ext = e.path().extension().string();
            if (!e.is_regular_file() || (ext != ".cpp" && ext != ".h")) continue;
            const std::string text = read(e.path());
            for (const char* sign : {"post.json", "factory_judge.h", "factory_post.h", "places_rules", "kPlacesRules", "judgementJson"})
                if (text.find(sign) != std::string::npos) out.insert(e.path().lexically_relative(source / "src").generic_string());
        }
        return out;
    }();
    for (const auto& f : found) check(readers.count(f) > 0, "src/" + f + " reads the judge's result: look whether it writes a text for an AI");
    for (const auto& f : readers) check(found.count(f) > 0, "src/" + f + " no longer reads the judge's result: take it out of this list");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4577_places_in_record_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::map<std::string, std::function<void(const fs::path&)>> all = {{"record", record}, {"proved_again", provedAgain}, {"not_for_ai", notForAi}};
    const auto it = all.find(argv[1]);
    if (it == all.end()) return 2;
    failures = 0;
    it->second(fs::path(argv[2]));
    if (failures == 0) std::printf("mg4577_places_in_record_check %s: OK\n", argv[1]);
    return failures ? 1 : 0;
}
