// MG-1378 Qt-free check (backlog.cap_0092.ac01_per_song_reported_tokens_tagged): the per-song token report of a factory run
// folder. A planted run folder with varied attempts (reported, not reported, reported with and without a reasoning breakdown,
// a planted reasoning count on an unreported attempt, an unreadable record, a bad field, a cell with no attempt, an old record)
// gives the figures computed here by hand, and the folder's bytes are unchanged after the report. Then the runner over a
// planted route (no program, no model, no connection) writes usage.reasoning_tokens only for the answer that gave a breakdown.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
std::map<std::string, std::string> snapshot(const fs::path& dir) {
    std::map<std::string, std::string> files;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file()) files[e.path().lexically_relative(dir).generic_string()] = readFile(e.path());
    return files;
}
// One attempt record with a usage block (usage "" leaves the block out).
void record(const fs::path& run, int cell, int attempt, const std::string& usage) {
    const std::string body = "{\"schema\":\"mg.factory.attempt/1\",\"cell\":" + std::to_string(cell) + ",\"attempt\":" + std::to_string(attempt) +
                             ",\"state\":\"replied\"" + (usage.empty() ? std::string() : ",\"usage\":" + usage) + "}";
    writeFile(attemptFolder(run, cell, attempt) / "record.json", body);
}

const SongTokenUsage* song(const std::vector<SongTokenUsage>& v, int cell) {
    for (const auto& s : v)
        if (s.cell == cell) return &s;
    return nullptr;
}

// A planted route whose answers carry reported usage; cell 1's with a reasoning breakdown, cell 2's without one, cell 3's
// with a negative count.
struct PlantedSender : RouteSender {
    std::map<std::string, int> numberByText;
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        const int n = numberByText.at(req.turns.front().text);
        SendOutcome o;
        o.response.ok = true;
        o.response.isMock = true;
        o.response.text = "SONG \"x\"\nEND OF SONG\n";
        o.response.model = req.model;
        o.response.stopReason = StopReason::EndTurn;
        o.response.usage.reported = true;
        o.response.usage.inputTokens = 1000 + n;
        o.response.usage.outputTokens = 500 + n;
        o.response.usage.reasoningTokens = n == 1 ? 12 : n == 3 ? -4 : 5;  // cell 2's 5 is not a breakdown and must never be written
        o.response.usage.reasoningReported = n != 2;
        return o;
    }
};
struct PlantedRoute : Route {
    std::map<std::string, int> numberByText;
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        auto s = std::make_unique<PlantedSender>();
        s->numberByText = numberByText;
        return s;
    }
};

}  // namespace

MG_TEST_MAIN(factory_song_usage_check) {
    const fs::path root = fs::temp_directory_path() /
                          ("mg_song_usage_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);

    // --- the planted run folder
    const fs::path run = root / "planted";
    writeFile(run / "run.json",
              R"({"schema":"mg.factory.run/1","label":"L","cells":[{"number":1,"title":"Song A","seed":1},{"number":2,"title":"Song B","seed":2},)"
              R"({"number":3,"title":"Song C","seed":3},{"number":4,"title":"Song D","seed":4},{"number":5,"title":"Song E","seed":5}]})");
    // song 1: (100,50), (200,80) reported; one not reported, stored as (0,0)
    record(run, 1, 1, R"({"reported":true,"input_tokens":100,"output_tokens":50})");
    record(run, 1, 2, R"({"reported":true,"input_tokens":200,"output_tokens":80})");
    record(run, 1, 3, R"({"reported":false,"input_tokens":0,"output_tokens":0})");
    // song 2: one reported with a reasoning breakdown of 40, one reported without
    record(run, 2, 1, R"({"reported":true,"input_tokens":10,"output_tokens":20,"reasoning_tokens":40})");
    record(run, 2, 2, R"({"reported":true,"input_tokens":30,"output_tokens":40})");
    // song 3: a planted reasoning count on an unreported attempt, and an unreadable record
    record(run, 3, 1, R"({"reported":false,"input_tokens":7,"output_tokens":8,"reasoning_tokens":99})");
    writeFile(attemptFolder(run, 3, 2) / "record.json", "{not json");
    // song 4: no attempt. song 5: an old record (no reasoning field, before MG-1378) and a reported field that is no whole number
    record(run, 5, 1, R"({"reported":true,"input_tokens":7,"output_tokens":9})");
    record(run, 5, 2, R"({"reported":true,"input_tokens":-1,"output_tokens":3})");
    const auto before = snapshot(run);

    auto report = songTokenUsage(run);
    check(report.ok() && report.value().size() == 5, "every planned song is listed once");
    if (report.ok() && report.value().size() == 5) {
        const auto& v = report.value();
        check(v[0].cell == 1 && v[1].cell == 2 && v[4].cell == 5, "in cell order");
        const SongTokenUsage* s1 = song(v, 1);
        check(s1 && s1->title == "Song A" && s1->attempts == 3 && s1->reported == 2 && s1->missing == 1, "song 1 counts");
        check(s1 && s1->inputTokens && s1->inputTokens->sum == 100 + 200 && s1->inputTokens->attempts == 2 && s1->outputTokens &&
                  s1->outputTokens->sum == 50 + 80 && s1->outputTokens->attempts == 2,
              "song 1 totals are the reported attempts only; the unreported (0,0) is not summed");
        check(s1 && !s1->reasoningTokens && s1->reasoningMissing == 3, "song 1: reasoning missing for every attempt, never derived");
        check(s1 && s1->hasMean && s1->meanInput && *s1->meanInput == (100 + 200) / 2 && s1->meanOutput && *s1->meanOutput == (50 + 80) / 2 &&
                  s1->reported == 2,
              "song 1 mean over the 2 reported attempts");
        check(s1 && !s1->complete && s1->unreadable.empty(), "song 1 is incomplete");

        const SongTokenUsage* s2 = song(v, 2);
        check(s2 && s2->attempts == 2 && s2->reported == 2 && s2->missing == 0 && s2->complete, "song 2 is complete");
        check(s2 && s2->inputTokens && s2->inputTokens->sum == 40 && s2->outputTokens && s2->outputTokens->sum == 60, "song 2 totals");
        check(s2 && s2->reasoningTokens && s2->reasoningTokens->sum == 40 && s2->reasoningTokens->attempts == 1 && s2->reasoningMissing == 1,
              "song 2 reasoning only from the one breakdown (1 of 2)");
        check(s2 && s2->meanInput && *s2->meanInput == 20 && s2->meanOutput && *s2->meanOutput == 30, "song 2 mean");

        const SongTokenUsage* s3 = song(v, 3);
        check(s3 && s3->attempts == 2 && s3->reported == 0 && s3->missing == 2 && !s3->inputTokens && !s3->outputTokens, "song 3: nothing reported");
        check(s3 && !s3->reasoningTokens && s3->reasoningMissing == 2, "a reasoning count of an unreported attempt is not taken");
        check(s3 && !s3->hasMean && !s3->complete && s3->unreadable.size() == 1 && s3->unreadable[0] == 2,
              "song 3: no mean, incomplete, the unreadable record named");

        const SongTokenUsage* s4 = song(v, 4);
        check(s4 && s4->attempts == 0 && s4->reported == 0 && s4->missing == 0 && !s4->inputTokens && !s4->hasMean && s4->complete,
              "a song with no attempt is complete with no figures");

        const SongTokenUsage* s5 = song(v, 5);
        check(s5 && s5->reported == 2 && s5->inputTokens && s5->inputTokens->sum == 7 && s5->inputTokens->attempts == 1 &&
                  s5->outputTokens && s5->outputTokens->sum == 12 && s5->outputTokens->attempts == 2,
              "a field that is no whole number is missing for that field only");
        check(s5 && !s5->meanInput && s5->meanOutput && *s5->meanOutput == 6 && !s5->complete && !s5->reasoningTokens && s5->reasoningMissing == 2,
              "old records: reasoning missing; the mean names no figure a reported attempt lacks");

        const Json j = songTokenUsageJson(v, "planted");
        check(j["schema"].asString() == kSongUsageSchema && j["run"].asString() == "planted" && j["songs"].size() == 5, "the JSON report");
        const Json& first = j["songs"].asArray()[0];
        check(first["input_tokens"]["origin"].asString() == "reported" && first["input_tokens"]["sum"].asInt() == 300 &&
                  first["reasoning_tokens"].isNull() && first["mean_per_reported_attempt"]["denominator"].asInt() == 2 &&
                  !first["complete"].asBool(true),
              "each value names its origin; missing is null, never 0");
        const Json& third = j["songs"].asArray()[2];
        check(third["input_tokens"].isNull() && third["mean_per_reported_attempt"].isNull() && third["unreadable"].size() == 1, "song 3 in JSON");
        const std::string dumped = j.dump();
        for (const char* word : {"charged", "spent", "billed", "cost"}) check(dumped.find(word) == std::string::npos, std::string("no word ") + word);
        check(songTokenUsageLine(*s1) == "cell 1 attempts 3 reported 2 missing 1 input 300 output 130 reasoning - (0 of 3) incomplete",
              "the text line of song 1: " + songTokenUsageLine(*s1));
        check(songTokenUsageLine(*s2) == "cell 2 attempts 2 reported 2 missing 0 input 40 output 60 reasoning 40 (1 of 2) complete",
              "the text line of song 2: " + songTokenUsageLine(*s2));
    }
    check(snapshot(run) == before, "the report writes nothing in the run folder");
    fs::create_directories(root / "plain");
    auto notRun = songTokenUsage(root / "plain");
    check(!notRun.ok() && notRun.error().code == "factory.run", "a folder that is not a factory run: factory.run");

    // --- FR-001: the runner writes usage.reasoning_tokens only with a reported breakdown
    {
        writeFile(root / "arm" / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
        const Json armJson(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock-model")}, {"mock", Json("mock.json")}});
        auto arm = parseArm(armJson, root / "arm");
        check(arm.ok(), "planted arm");
        std::vector<Cell> cells{Cell{1, "Song 1", "a funk song number 1", 11}, Cell{2, "Song 2", "a funk song number 2", 12}, Cell{3, "Song 3", "a funk song number 3", 13}};
        std::map<std::string, int> numberByText;
        for (const auto& c : cells) numberByText[cellRequestText(c).value()] = c.number;
        RunOptions o;
        o.runDir = root / "runner";
        o.jobs = 1;
        o.programSha256 = std::string(64, 'e');
        o.print = [](const std::string&) {};
        RouteResolver resolve = [&numberByText](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            auto r = std::make_unique<PlantedRoute>();
            r->numberByText = numberByText;
            return std::unique_ptr<Route>(std::move(r));
        };
        if (arm.ok()) {
            auto res = runFactory(arm.value(), cells, "pool-sha", resolve, o);
            check(res.ok() && res.value().sends == 3, "the planted run sent all three cells");
            const auto r1 = Json::parse(readFile(attemptFolder(o.runDir, 1, 1) / "record.json"));
            const auto r2 = Json::parse(readFile(attemptFolder(o.runDir, 2, 1) / "record.json"));
            check(r1.ok() && r1.value()["usage"]["reasoning_tokens"].isInt() && r1.value()["usage"]["reasoning_tokens"].asInt() == 12 &&
                      r1.value()["usage"]["input_tokens"].asInt() == 1001,
                  "a reported breakdown is written as usage.reasoning_tokens");
            check(r2.ok() && r2.value()["usage"].isObject() && !r2.value()["usage"].contains("reasoning_tokens") &&
                      r2.value()["usage"]["reported"].asBool(false),
                  "no breakdown: no reasoning_tokens field (never 0, never the unreported count)");
            const auto r3 = Json::parse(readFile(attemptFolder(o.runDir, 3, 1) / "record.json"));
            check(r3.ok() && r3.value()["usage"].isObject() && !r3.value()["usage"].contains("reasoning_tokens") &&
                      r3.value()["usage"]["input_tokens"].asInt() == 1003,
                  "a negative reasoning count is left out (never 0)");
            auto rows = songTokenUsage(o.runDir);
            check(rows.ok() && rows.value().size() == 3 && rows.value()[0].reasoningTokens && rows.value()[0].reasoningTokens->sum == 12 &&
                      !rows.value()[1].reasoningTokens && rows.value()[1].complete && !rows.value()[2].reasoningTokens &&
                      rows.value()[2].reasoningMissing == 1,
                  "the report of the runner's folder");
        }
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_song_usage_check: OK\n");
    return failures == 0 ? 0 : 1;
}
