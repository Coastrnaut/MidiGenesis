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
#include "midigenesis/orchestration/factory_post.h"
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

    // MG-4253: a chart with a drum row that stops inside a bar (made up, 20 of 32 steps). Planted faults: wholeDrumRows left out
    // of rebuildMidi (the songs from several and from an unknown number of replies are rebuilt); filledRows left empty.
    const std::string cut = "CHART 3\nSONG \"Row Test\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT beat KIT\nsnare ....X.......X......X\n"
                            "PAT low BASS\nN 1:4:E2:100\nSECTION \"Verse\" bars=4\n1-4 low, beat\nSECTION \"Break\" bars=2\n1-2 low\n"
                            "SECTION \"Outro\" bars=2\n1-2 beat\nEND OF SONG\n";
    const fs::path unknown = song(root, "unknown", chartText);
    put(unknown / "chart.txt", cut);
    appendEvent(unknown.string(), who("hand_edit", {"chart.txt"}));
    before = snapshot(unknown);
    x = rebuildMidi(unknown.string(), input());
    CHECK(songReplies(unknown.string()) == SongReplies::Unknown);
    CHECK(!x && x.error().code == "factory.rebuild_chart" && snapshot(unknown) == before);
    CHECK(x.error().message.find("drum row has 20 steps, not whole bars of 16") != std::string::npos &&
          x.error().message.find("does not say how many replies") != std::string::npos);
    put(root / "reply.txt", cut);
    for (const bool several : {true, false}) {
        const fs::path d = root / (several ? "several" : "one");
        Json h = header();
        if (several) h["from_cell"] = JsonObject{{"joined_reply", true}};
        CHECK(writeHeader(d.string(), h));
        mg::orch::factory::PostOptions post;
        post.reply = (root / "reply.txt").string();
        post.songDir = d.string();
        post.dialect = chart::Dialect::Funk;
        CHECK(mg::orch::factory::postReply(post));
        RebuildInput in = input();
        in.chart = "attempt-1/chart.mgchart";
        in.midi = "again.mid";
        x = rebuildMidi(d.string(), in);
        if (several) {
            CHECK(songReplies(d.string()) == SongReplies::Several && !x && x.error().code == "factory.rebuild_chart" && !fs::exists(d / "again.mid"));
            CHECK(x.error().message.find("came from several replies") != std::string::npos);
            post.kind = "hand";  // a later attempt of the same song is read as strictly
            post.reason = "a later hand edit";
            const auto later = mg::orch::factory::postReply(post);
            CHECK(later && later.value().record["check"]["first_error"].asString() == "chart.count.bar_steps@7");
            continue;
        }
        CHECK(songReplies(d.string()) == SongReplies::One && x && fs::exists(d / "again.mid"));
        const std::string row = "chart.count.bar_steps: line 7: the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars; "
                                "pattern beat, sections \"Verse\", \"Outro\"";
        CHECK(x.value().filledRows == std::vector<std::string>{row} && x.value().event["data"]["remarks"].asArray()[0].asString() == row);
        CHECK(get(d / "again.mid") == get(d / "attempt-1" / "song.mid") && checkRecord(d.string()).problems.empty());
    }

    // MG-3657 FR-017: a post-step with any path into the closed evidence folder is refused before anything is read or written.
    // The name is put together here; nothing at that place is made or read.
    const fs::path guarded = root / "guarded";
    const std::string closed = (guarded / "out" / (std::string("r6-") + "hold" + "out") / "x.txt").string();
    using Post = mg::orch::factory::PostOptions;
    const std::vector<std::pair<const char*, void (*)(Post&, const std::string&)>> places = {
        {"reply", [](Post& p, const std::string& c) { p.reply = c; }},
        {"song folder", [](Post& p, const std::string& c) { p.songDir = c; }},
        {"catalogue", [](Post& p, const std::string& c) { p.catalogues = {c}; }},
        {"parent chart", [](Post& p, const std::string& c) { p.parentChart = c; }},
        {"binding", [](Post& p, const std::string& c) { p.parentChart = p.reply; p.binding = c; }},
        {"coverage receipt", [](Post& p, const std::string& c) { p.parentChart = p.reply; p.coverage = c; }},
        {"pin", [](Post& p, const std::string& c) { p.pins = {{"extra", c}}; }}};
    put(root / "reply.txt", chartText);
    for (const auto& [place, set] : places) {
        const fs::path d = root / "guard-song";
        fs::remove_all(d);
        CHECK(writeHeader(d.string(), header()));
        before = snapshot(d);
        Post post;
        post.reply = (root / "reply.txt").string();
        post.songDir = d.string();
        post.dialect = chart::Dialect::Funk;
        set(post, closed);
        const auto refused = mg::orch::factory::postReply(post);
        if (refused || refused.error().code != "factory.holdout_path" || snapshot(d) != before || fs::exists(guarded)) {
            std::printf("factory_rebuild_check: FAIL the %s is not guarded: %s\n", place, refused ? "posted" : refused.error().code.c_str());
            return 1;
        }
    }
    // MG-3657 FR-018: a likeness exemption clears the hold up to a riff likeness of 0.90 and not above it, and stays listed.
    {
        const fs::path d = root / "likeness";
        CHECK(writeHeader(d.string(), header()));
        Post post;
        post.reply = (root / "reply.txt").string();
        post.songDir = d.string();
        post.dialect = chart::Dialect::Funk;
        CHECK(mg::orch::factory::postReply(post));
        EventInput exempt = who("override", {}, "the pair is meant to be alike");
        exempt.data["rule"] = "factory.likeness.riff";
        exempt.data["attempt"] = 1;
        CHECK(appendEvent(d.string(), exempt));
        Json record = Json::parse(get(d / "attempt-1" / "post.json")).value();
        for (const double likeness : {0.90, 0.91}) {
            Json reason = Json::object();
            reason["code"] = "factory.likeness.riff";
            reason["value"] = likeness;
            Json reasons = Json::array();
            reasons.push(reason);
            record["reasons"] = reasons;
            put(d / "attempt-1" / "post.json", record.dump(1));
            const auto state = mg::orch::factory::songState(d.string());
            CHECK(state && state.value()["overrides"].asArray().size() == 1);
            const bool cleared = likeness <= 0.90;
            CHECK(state.value()["reasons"].asArray().size() == (cleared ? 0u : 1u));
            CHECK(state.value()["state"].asString() == (cleared ? "ready" : "held"));
        }
    }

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
