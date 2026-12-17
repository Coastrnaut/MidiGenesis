// MG-3672: factory rebuild and run decisions in the Qt-free core. A stale MIDI is rebuilt from its recorded chart and
// the record checks clean; an unchanged rebuild is still recorded; refusals (unknown builder, unrecorded change,
// broken chain, bad chart, empty reason) leave every file byte-identical; the run decision log is chained and checked.
// The chart is the product's synthetic funk example (MG-3654); no model, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_rebuild_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');

Json header() {
    return Json::parse(std::string(R"({"schema":"mg.factory.song/1","run_id":"run-test","cell":1,"purpose":"dev","mock":false,
"build":{"version":"0.0.0-test","commit":"0000000"},"brief":{"sha256":")") + kHash + R"(","seed":"1"},
"prompt":{"schema":"mg.factory.prompt/1","sha256":")" + kHash + R"("},
"arm":{"label":"t","route":"api","model":"test-model","effort":"default","tools":"none"},
"api":{"model_id":"test-model","key_label":"key-test"},"consent":"c1",
"created":{"utc":"2026-12-17T20:00:00Z","est":"2026-12-17T15:00:00-05:00"}})").value();
}

EventInput who(const std::string& kind, std::vector<std::string> files, const std::string& reason = "test") {
    EventInput e;
    e.kind = kind;
    e.authorKind = "person";
    e.author = "tester";
    e.reason = reason;
    e.files = std::move(files);
    e.utc = "2026-12-17T20:05:00Z";
    return e;
}

void put(const fs::path& p, const std::string& t) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << t;
}
std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

RebuildInput input(const std::string& reason = "builder fix: late bend resets") {
    RebuildInput r;
    r.chart = "chart.txt";
    r.midi = "song.mid";
    r.dialect = "funk";
    r.builder = chart::kTimingRules;
    r.event = who("rebuild", {}, reason);
    return r;
}

// A song with a recorded chart and a recorded stale MIDI (a build with another credit).
fs::path song(const fs::path& root, const std::string& name, const std::string& chartText) {
    const fs::path d = root / name;
    fs::remove_all(d);
    writeHeader(d.string(), header());
    put(d / "chart.txt", chartText);
    appendEvent(d.string(), who("hand_edit", {"chart.txt"}));
    chart::ExpandOptions o;
    o.credit = "Old build";
    auto old = chart::compileChart(chartText, chart::Dialect::Funk, o);
    if (old) {
        const auto& b = old.value().smf;
        put(d / "song.mid", std::string(b.begin(), b.end()));
        appendEvent(d.string(), who("hand_edit", {"song.mid"}));
    }
    return d;
}

int run() {
    const fs::path root = fs::current_path() / "factory_rebuild_check";
    fs::remove_all(root);
    const std::string chartText = findSheet("funk-chart3@1").value().example;

    // A stale MIDI is rebuilt and recorded; the record checks clean (SC-001).
    const fs::path a = song(root, "a", chartText);
    const std::string stale = get(a / "song.mid");
    CHECK(!stale.empty() && checkRecord(a.string()).problems.empty());
    auto r = rebuildMidi(a.string(), input());
    CHECK(r && r.value().changed);
    const std::string now = get(a / "song.mid");
    CHECK(now != stale && sha256Hex(now) == r.value().after);
    const Json& ev = r.value().event;
    CHECK(ev["kind"].asString() == "rebuild" && ev["data"]["builder"].asString() == chart::kTimingRules);
    CHECK(ev["data"]["chart_sha256"].asString() == sha256Hex(chartText) && ev["data"]["changed"].asBool());
    CHECK(ev["files"].asArray()[1]["before"].asString() == sha256Hex(stale) && ev["files"].asArray()[1]["after"].asString() == sha256Hex(now));
    CHECK(checkRecord(a.string()).problems.empty());
    // Again: nothing rewritten, the event still recorded.
    auto r2 = rebuildMidi(a.string(), input("second pass"));
    CHECK(r2 && !r2.value().changed && get(a / "song.mid") == now && r2.value().event["seq"].asInt() == 4);
    CHECK(checkRecord(a.string()).problems.empty());

    // Refusals leave every file byte-identical (SC-002).
    auto snapshot = [](const fs::path& d) { return get(d / "song.mid") + "|" + get(d / kEventsFile); };
    const fs::path b = song(root, "b", chartText);
    std::string before = snapshot(b);
    RebuildInput bad = input();
    bad.builder = "mgchart-timing/0";
    auto x = rebuildMidi(b.string(), bad);
    CHECK(!x && x.error().code == "factory.rebuild_builder" && snapshot(b) == before);
    CHECK(!rebuildMidi(b.string(), input("")) && snapshot(b) == before);
    put(b / "song.mid", "MThd changed by hand");
    before = snapshot(b);
    x = rebuildMidi(b.string(), input());
    CHECK(!x && x.error().code == "factory.record_mismatch" && snapshot(b) == before);

    const fs::path c = song(root, "c", chartText);
    std::string log = get(c / kEventsFile);
    put(c / kEventsFile, log.substr(0, log.size() - 5));
    before = snapshot(c);
    x = rebuildMidi(c.string(), input());
    CHECK(!x && x.error().code == "factory.record_chain" && snapshot(c) == before);

    const fs::path e = song(root, "e", chartText);
    put(e / "chart.txt", "SONG \"broken\"\nTEMPO 98\nPAT x NOPE\n");
    appendEvent(e.string(), who("hand_edit", {"chart.txt"}));
    before = snapshot(e);
    x = rebuildMidi(e.string(), input());
    CHECK(!x && x.error().code == "factory.rebuild_chart" && snapshot(e) == before);

    // Run decisions (US3).
    const fs::path run = root / "run";
    EventInput d1 = who("decision", {}, "owner set the likeness guard");
    d1.data["rule"] = "likeness.threshold";
    d1.data["value"] = 0.9;
    d1.data["ref"] = "decision 121";
    CHECK(appendDecision(run.string(), d1));
    EventInput d2 = who("decision", {}, "exempt a pair");
    d2.data["rule"] = "likeness.exempt";
    d2.data["value"] = "003+017";
    CHECK(appendDecision(run.string(), d2));
    auto dc = checkDecisions(run.string());
    CHECK(dc.problems.empty() && dc.events == 2);
    EventInput d3 = d2;
    d3.data["value"] = "token=" + std::string(44, 'k');
    auto ds = appendDecision(run.string(), d3);
    CHECK(!ds && ds.error().code == "factory.record_secret");
    std::string dl = get(run / kDecisionsFile);
    const auto at = dl.find("003+017");
    CHECK(at != std::string::npos);
    dl.replace(at, 7, "003+018");
    put(run / kDecisionsFile, dl);
    CHECK(!checkDecisions(run.string()).problems.empty() && checkDecisions(run.string()).problems[0].code == "factory.record_chain");
    fs::remove_all(root);
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_rebuild_check) {
    if (int rc = run()) return rc;
    std::printf("factory_rebuild_check: OK\n");
    return 0;
}
