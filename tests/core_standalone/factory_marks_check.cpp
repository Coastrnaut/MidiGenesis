// MG-4188: a finished song names the marks that had no effect. Argument 1 is the mode, argument 2 the fixture root
// (tests/fixtures). Made-up charts (tests/fixtures/factory_marks); mock song folders in a temporary folder; nothing is sent.
//   record   computeAttempt: post.json "remarks" hold one entry per unplayed-control code (code, lines, count, unit,
//            message with no chart text) after MG-4253's; a remark adds no reason (the twin without the mark has the
//            same reasons and state); a chart without such a remark gets no "remarks" at all (AC-3);
//   songs    postReply into mock song folders of one run: the song list names each song's entries and
//            ignoredMarkTotals gives one line per code; a song without remarks lists none;
//   planted  each check above catches its planted fault: the entry not written, the summary dropping it, a reason added
//            for it, and an empty remarks list written for a song without remarks.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_songs.h"

using namespace mg;
namespace fp = mg::orch::factory;
namespace frec = mg::factory;
namespace fs = std::filesystem;

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Case {
    const char* file;
    std::vector<std::string> entries;  // "<code>: <message>" in record order; empty: the record has no "remarks"
};

// The counts the made-up charts were written to produce (data-model.md): marked notes, notes on the listed lines,
// one control per control finding.
const std::vector<Case> kCases = {
    {"short.mgchart", {"chart.mark.short_ignored: 4 notes on line(s) 7"}},
    {"not_carried.mgchart", {"chart.velocity.not_carried: 2 notes on line(s) 8"}},
    {"rest_only.mgchart", {"chart.velocity.rest_only: 1 controls on line(s) 7"}},
    {"outside.mgchart", {"chart.control.outside: 1 controls on line(s) 8"}},
    {"ramp.mgchart", {"chart.control.ramp_past_end: 1 controls on line(s) 7"}},
    {"two.mgchart", {"chart.mark.short_ignored: 4 notes on line(s) 7", "chart.velocity.not_carried: 2 notes on line(s) 10"}},
    {"plain1.mgchart", {}},
    {"plain2.mgchart", {}},
    {"plain3.mgchart", {}},
};

// A guitar grid: one ' among eight names, on mute hits (X, x), for which the reader keeps no marks (reader V 4188-5).
const char* kGuitar =
    "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT g GTL\nG X.x.X.x.X.x.X.x. : E2' E2 E2 E2 E2 E2 E2 E2\n"
    "SECTION \"A\" bars=1\n1-1 g\nEND OF SONG\n";

// Made-up variants of the fixtures, built in the test: a short.mgchart with two copies of its pattern still counts each
// marked note once (reader V 4188-1).
std::string withCopies(const std::string& chart) {
    std::string out = chart;
    const auto at = out.find("SECTION ");
    out.insert(at, "PAT b = a\nPAT c = a\n");
    const auto use = out.find("1-1 a");
    out.replace(use, 5, "1-1 a, b, c");
    return out;
}

std::vector<std::string> entriesOf(const Json& record) {
    std::vector<std::string> out;
    if (!record.contains("remarks")) return out;
    for (const auto& m : record["remarks"].asArray())
        if (chart::isUnplayedControlCode(m["code"].asString())) out.push_back(m["code"].asString() + ": " + m["message"].asString());
    return out;
}

std::string reasonsOf(const Json& record) { return record["reasons"].dump() + " " + record["state"].asString(); }

using RecordTamper = std::function<void(const std::string& file, Json& record)>;

// "" when every case holds, else the first problem.
std::string recordProblem(const fs::path& root, const RecordTamper& tamper) {
    for (const auto& c : kCases) {
        const std::string text = slurp(root / "factory_marks" / c.file);
        if (text.empty()) return std::string(c.file) + ": missing";
        fp::PostOptions o;
        o.dialect = chart::Dialect::Funk;
        o.joinedReply = false;
        auto a = fp::computeAttempt(o, text, 1, std::nullopt, "001");
        if (!a.ok()) return std::string(c.file) + ": not computed: " + a.error().message;
        Json r = a.value().record;
        if (tamper) tamper(c.file, r);
        if (c.entries.empty()) {
            if (r.contains("remarks")) return std::string(c.file) + ": a song without such a remark has a remarks list: " + r["remarks"].dump();
            continue;
        }
        if (entriesOf(r) != c.entries) return std::string(c.file) + ": entries differ: " + r["remarks"].dump();
        for (const auto& m : r["remarks"].asArray()) {
            if (!chart::isUnplayedControlCode(m["code"].asString())) continue;
            const std::string unit = m["unit"].asString();
            if ((unit != "notes" && unit != "controls") || m["lines"].size() == 0 || m["count"].asInt(-1) < 0)
                return std::string(c.file) + ": entry fields: " + m.dump();
            // FR-008: the message holds only the count, the unit and line numbers
            const std::string msg = m["message"].asString();
            if (msg.find_first_of("\"'@[]") != std::string::npos || msg.find(" on line(s) ") == std::string::npos)
                return std::string(c.file) + ": the message carries chart text: " + msg;
        }
        for (const auto& reason : r["reasons"].asArray())
            if (chart::isUnplayedControlCode(reason["code"].asString()) || reason["message"].asString().find("no effect") != std::string::npos)
                return std::string(c.file) + ": a remark became a reason: " + reason.dump();
    }
    // a copied pattern is not counted again (reader V 4188-1)
    {
        fp::PostOptions o;
        o.dialect = chart::Dialect::Funk;
        o.joinedReply = false;
        auto a = fp::computeAttempt(o, withCopies(slurp(root / "factory_marks" / "short.mgchart")), 1, std::nullopt, "001");
        if (!a.ok()) return "short.mgchart with copies: not computed: " + a.error().message;
        Json r = a.value().record;
        if (tamper) tamper("copies", r);
        const std::vector<std::string> want = {"chart.mark.short_ignored: 4 notes on line(s) 7"};
        if (entriesOf(r) != want) return "short.mgchart with copies: entries differ: " + r["remarks"].dump();
    }
    // a guitar grid counts the marked names only (reader V 4188-5)
    {
        fp::PostOptions o;
        o.dialect = chart::Dialect::Funk;
        o.joinedReply = false;
        auto a = fp::computeAttempt(o, kGuitar, 1, std::nullopt, "001");
        if (!a.ok()) return "the guitar grid: not computed: " + a.error().message;
        Json r = a.value().record;
        if (tamper) tamper("guitar", r);
        const std::vector<std::string> want = {"chart.mark.short_ignored: 1 notes on line(s) 7"};
        if (entriesOf(r) != want) return "the guitar grid: entries differ: " + r["remarks"].dump();
    }
    // a refused chart gets no entries (reader V 4188-7): short.mgchart with one bad grid line after its marked line
    {
        std::string refused = slurp(root / "factory_marks" / "short.mgchart");
        const auto after = refused.find('\n', refused.find("G x.x."));
        refused.insert(after + 1, "G x.q. : E1\n");
        fp::PostOptions o;
        o.dialect = chart::Dialect::Funk;
        o.joinedReply = false;
        auto a = fp::computeAttempt(o, refused, 1, std::nullopt, "001");
        if (!a.ok()) return "the refused chart: not computed: " + a.error().message;
        Json r = a.value().record;
        if (tamper) tamper("refused", r);
        if (r["check"]["accepted"].asBool(true)) return "the refused chart was accepted: " + r["check"].dump();
        if (!entriesOf(r).empty()) return "the refused chart has entries: " + r["remarks"].dump();
    }
    // T014: a song held for another reason (16 BASS hits of one loudness: the judge's flat-loudness hold) that also has an
    // entry stays held, with its twin's reasons only, and the entry is written
    {
        const std::string held =
            "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT a BASS len=0.9\n"
            "G xxxxxxxxxxxxxxxx : E1' E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1\nSECTION \"A\" bars=2\n1-2 a\nEND OF SONG\n";
        std::string heldTwin = held;
        heldTwin.erase(std::remove(heldTwin.begin(), heldTwin.end(), '\''), heldTwin.end());
        fp::PostOptions o;
        o.dialect = chart::Dialect::Funk;
        o.joinedReply = false;
        auto a = fp::computeAttempt(o, held, 1, std::nullopt, "001");
        auto b = fp::computeAttempt(o, heldTwin, 1, std::nullopt, "001");
        if (!a.ok() || !b.ok()) return "the held song: not computed";
        Json r = a.value().record;
        if (tamper) tamper("held", r);
        if (r["state"].asString() != "held" || r["reasons"].size() == 0) return "the held song is not held: " + reasonsOf(r);
        if (reasonsOf(r) != reasonsOf(b.value().record)) return "the held song's reasons differ from its twin's: " + reasonsOf(r);
        if (entriesOf(r) != std::vector<std::string>{"chart.mark.short_ignored: 1 notes on line(s) 7"})
            return "the held song's entries differ: " + r["remarks"].dump();
    }
    // AC-2: the twin without the marks has the same reasons and state
    std::string marked = slurp(root / "factory_marks" / "short.mgchart"), twin = marked;
    twin.erase(std::remove(twin.begin(), twin.end(), '\''), twin.end());
    fp::PostOptions o;
    o.dialect = chart::Dialect::Funk;
    o.joinedReply = false;
    auto withMark = fp::computeAttempt(o, marked, 1, std::nullopt, "001");
    auto without = fp::computeAttempt(o, twin, 1, std::nullopt, "001");
    if (!withMark.ok() || !without.ok()) return "the twin attempts are not computed";
    Json w = withMark.value().record;
    if (tamper) tamper("short.mgchart", w);
    if (reasonsOf(w) != reasonsOf(without.value().record))
        return "the remark changes the reasons or the state: " + reasonsOf(w) + " / " + reasonsOf(without.value().record);
    if (without.value().record.contains("remarks")) return "the twin without the mark has remarks";
    return {};
}

Json header(int cell) {
    const std::string hash(64, 'a');
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-marks";
    h["cell"] = cell;
    h["purpose"] = "dev";
    h["mock"] = true;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", hash}, {"seed", "7"}, {"title", "Made-up " + std::to_string(cell)}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", hash}};
    h["arm"] = JsonObject{{"label", "api dev"}, {"route", "api"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["api"] = JsonObject{{"model_id", "test-model"}, {"key_label", "dev"}};
    h["consent"] = "consent-dev";
    return h;
}

using SongsTamper = std::function<void(std::vector<frec::SongRow>&)>;

// Posts short, two and plain1 as songs 001..003 of one run; "" when the song list and the totals are right.
std::string songsProblem(const fs::path& fixtures, const fs::path& run, const SongsTamper& tamper) {
    const std::vector<std::pair<std::string, std::string>> songs = {{"001", "short.mgchart"}, {"002", "two.mgchart"}, {"003", "plain1.mgchart"}};
    int cell = 0;
    for (const auto& [number, file] : songs) {
        const fs::path dir = run / number;
        fs::create_directories(dir);
        if (!frec::writeHeader(dir.string(), header(++cell)).ok()) return number + ": header not written";
        fp::PostOptions o;
        o.reply = (fixtures / "factory_marks" / file).string();
        o.songDir = dir.string();
        o.number = number;
        o.dialect = chart::Dialect::Funk;
        if (!fp::postReply(o).ok()) return number + ": not posted";
    }
    auto rows = frec::listSongs(run.string());
    if (tamper) tamper(rows);
    if (rows.size() != 3) return "the run lists " + std::to_string(rows.size()) + " songs";
    const auto find = [&](const std::string& rel) -> const frec::SongRow* {
        for (const auto& r : rows)
            if (r.rel == rel) return &r;
        return nullptr;
    };
    const auto* a = find("001");
    const auto* b = find("002");
    const auto* c = find("003");
    if (!a || !b || !c) return "a song is missing from the list";
    if (a->ignoredMarks != std::vector<std::string>{"chart.mark.short_ignored: 4 notes on line(s) 7"}) return "song 001 lists the wrong marks";
    if (b->ignoredMarks.size() != 2) return "song 002 lists " + std::to_string(b->ignoredMarks.size()) + " marks";
    if (!c->ignoredMarks.empty()) return "song 003 has no such remark but lists one";
    // T016: song 003 holds what a folder filed before MG-4188 holds (no remarks in post.json or its scores event); it and
    // every other song check clean
    for (const auto* s : {a, b, c})
        if (!s->problems.empty()) return "song " + s->rel + " has a record problem: " + s->problems.front().code + " " + s->problems.front().detail;
    const auto totals = frec::ignoredMarkTotals(rows);
    const std::vector<std::string> want = {"chart.mark.short_ignored: 8 notes in 2 song(s)", "chart.velocity.not_carried: 2 notes in 1 song(s)"};
    if (totals != want) {
        std::string got;
        for (const auto& t : totals) got += t + "; ";
        return "the run totals differ: " + got;
    }
    return {};
}

fs::path freshRun(const char* what) {
    const fs::path p = fs::temp_directory_path() /
                       ("mg_factory_marks_" + std::string(what) + "_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(p);
    return p;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_marks_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("factory_marks_check: usage: MODE FIXTURES\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fixtures = argv[2];
    std::error_code ec;
    if (mode == "record") {
        const std::string why = recordProblem(fixtures, {});
        if (!why.empty()) {
            std::printf("factory_marks_check: FAIL %s\n", why.c_str());
            return 1;
        }
        std::printf("factory_marks_check record: %zu charts\nfactory_marks_check record: OK\n", kCases.size());
        return 0;
    }
    if (mode == "songs") {
        const fs::path run = freshRun("songs");
        const std::string why = songsProblem(fixtures, run, {});
        fs::remove_all(run, ec);
        if (!why.empty()) {
            std::printf("factory_marks_check: FAIL %s\n", why.c_str());
            return 1;
        }
        std::printf("factory_marks_check songs: OK\n");
        return 0;
    }
    if (mode == "planted") {
        int caught = 0, planted = 0;
        const auto expectFail = [&](const std::string& what, const std::string& why) {
            ++planted;
            if (!why.empty()) ++caught;
            else std::printf("factory_marks_check: planted fault not caught: %s\n", what.c_str());
        };
        expectFail("the entry is not written", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f != "short.mgchart" || !r.contains("remarks")) return;
                       Json kept = Json::array();
                       for (const auto& m : r["remarks"].asArray())
                           if (!chart::isUnplayedControlCode(m["code"].asString())) kept.push(m);
                       r["remarks"] = kept;
                   }));
        expectFail("a reason is added for the remark", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f != "short.mgchart") return;
                       Json reasons = r["reasons"];
                       reasons.push(JsonObject{{"code", "chart.mark.short_ignored"}, {"message", "a mark has no effect"}});
                       r["reasons"] = reasons;
                       r["state"] = "held";
                   }));
        expectFail("a copied pattern counted again", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f != "copies" || !r.contains("remarks")) return;
                       Json kept = Json::array();
                       for (auto m : r["remarks"].asArray()) {
                           if (m["code"].asString() == "chart.mark.short_ignored") m["message"] = "12 notes on line(s) 7";
                           kept.push(m);
                       }
                       r["remarks"] = kept;
                   }));
        expectFail("a reason added to the held song", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f != "held") return;
                       Json reasons = r["reasons"];
                       reasons.push(JsonObject{{"code", "chart.mark.short_ignored"}, {"message", "a mark has no effect"}});
                       r["reasons"] = reasons;
                   }));
        expectFail("entries for a refused chart", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f != "refused") return;
                       Json list = Json::array();
                       list.push(JsonObject{{"code", "chart.mark.short_ignored"}, {"message", "4 notes on line(s) 7"}});
                       r["remarks"] = list;
                   }));
        expectFail("an empty remarks list for a song without remarks", recordProblem(fixtures, [](const std::string& f, Json& r) {
                       if (f == "plain1.mgchart" && !r.contains("remarks")) r["remarks"] = Json::array();
                   }));
        const fs::path run = freshRun("planted");
        expectFail("the summary drops the entry", songsProblem(fixtures, run, [](std::vector<frec::SongRow>& rows) {
                       for (auto& r : rows)
                           if (r.rel == "002") r.ignoredMarks.clear();
                   }));
        fs::remove_all(run, ec);
        if (caught != planted) return 1;
        std::printf("factory_marks_check planted: %d of %d planted faults caught\nfactory_marks_check planted: OK\n", caught, planted);
        return 0;
    }
    std::printf("factory_marks_check: unknown mode %s\n", mode.c_str());
    return 2;
}
