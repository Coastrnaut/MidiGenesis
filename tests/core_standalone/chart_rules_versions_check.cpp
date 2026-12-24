// MG-4187 with MG-4253 and MG-4221: the eighteen versions of the chart check's rules (/3 /4 /6, /7 to /9, /10 to /12, /13 to
// /15, /16 to /18, /19 to /21), one table with what each reads (chart version, drum rows filled, MG-4187's notes, MG-4221's
// note and its HITS line). Modes:
//   table    every version is named by the check that reads as it says (a chart of its version, with a filled row where it
//            fills one, with or without the notes and the line) and by no other; an unknown id is found nowhere;
//   reprove  a song record of each of the eighteen versions is re-proved by its own rules without a difference; a joined reply
//            held for a cut row re-proves as held and is not rebuilt as a song from one reply; a record that names an id this
//            build does not know is refused by name, never read as the newest; a chart with HITS louder held under /10 stays
//            held in the proof, and one built under /16 stays built; a short mark filed under /3 gets no MG-4188 entry, and its
//            record without remarks (as filed before MG-4188) re-proves clean;
//   planted  each check catches its fault: the table with /7 to /9 read as MG-4187's (its notes) or /10 to /12 as filling a
//            row; and records of /10 to /12 named as 4187 would have named them with the clash (/7 to /9) or as filling
//            (/13 to /15); and a record of a chart with HITS louder under /10 named /16, or the other way;
//   corpus   (FR-014) `studio chart check-corpus`'s rules: a CHART 3 corpus alone, a corpus of CHART 3 and version-1 rows and a
//            version-1 corpus of plain and filled rows each name the rules their rows were checked under (rules_used only for
//            the mixed one; cli.chart_check_corpus_rules compares the version-1 corpus byte for byte);
//   corpus_planted  the same checks with today's summary line (any row other than /16 gives /19) fail the first two corpora.
// Made-up charts; nothing is sent.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_reprove.h"

using namespace mg;
namespace fp = mg::orch::factory;
namespace frec = mg::factory;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what, bool loud = true) {
    if (ok) return;
    if (loud) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// Bass and a drum pattern; `cut` leaves the snare row at 20 steps, so it stops inside the second bar.
std::string song(int version, bool cut) {
    const std::string head = version == 3 ? "CHART 3\n" : version == 2 ? "CHART 2\n" : "";
    return head + "SONG \"Rules Test\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT low BASS\nN 1:4:E2:100\nPAT beat KIT\nkick X\nsnare " +
           std::string("....X.......X.......X...") + (cut ? "" : "........") + "\nSECTION \"Groove\" bars=4\n1-4 low, beat\nEND OF SONG\n";
}

Json header() {
    const std::string hash(64, 'a');
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-rules";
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

// The check a version describes: a chart of its version (a cut row where it fills one), read as it reads.
std::string idOf(const chart::CheckRulesVersion& v) {
    chart::CheckOptions o;
    o.wholeDrumRows = !v.fillsDrumRows;
    o.marks = v.marks;
    o.hits = v.hits;
    return chart::checkChart(song(v.chartVersion, v.fillsDrumRows), chart::Dialect::Funk, o).rules();
}

// "" when every version of `table` is named by its own check and the ids are distinct, else the first that is not.
std::string tableProblem(const std::vector<chart::CheckRulesVersion>& table) {
    std::set<std::string> ids;
    for (const auto& v : table) {
        if (!ids.insert(v.id).second) return std::string(v.id) + " twice";
        if (idOf(v) != v.id) return std::string(v.id) + " is checked as " + idOf(v);
        if (chart::rulesFillDrumRows(v.id) != v.fillsDrumRows) return std::string(v.id) + " fills rows differently";
    }
    return {};
}

struct Made {
    std::string id, dir, post;  // post: the post.json as made
    bool held = false;
};

// One song folder per version and the joined reply; returns the folders. A version that does not fill a row is made with
// the cut chart read strictly (held for the row), so the re-proof shows which reading it used.
std::vector<Made> makeSongs(const fs::path& root) {
    std::vector<Made> out;
    int k = 0;
    const auto post = [&](const std::string& name, const std::string& text, bool whole, bool marks, bool hits, bool joined) {
        const fs::path dir = root / name;
        fs::create_directories(dir);
        write(root / (name + ".txt"), text);
        check(frec::writeHeader(dir.string(), header()).ok(), "the song folder " + name + " is made");
        fp::PostOptions o;
        o.reply = (root / (name + ".txt")).string();
        o.songDir = dir.string();
        o.wholeDrumRows = whole;
        o.checkMarks = marks;
        o.checkHits = hits;
        o.joinedReply = joined;
        auto posted = fp::postReply(o);
        Made m;
        m.dir = dir.string();
        if (posted.ok()) {
            m.id = posted.value().record["check"]["rules"].asString();
            m.held = !posted.value().record["built"].asBool(false);
            m.post = read(dir / "attempt-1" / "post.json");
        }
        check(posted.ok(), "posted " + name + ": " + (posted.ok() ? std::string() : posted.error().message));
        return m;
    };
    for (const auto& v : chart::checkRulesVersions()) {
        Made m = post("v" + std::to_string(++k), song(v.chartVersion, true), !v.fillsDrumRows, v.marks, v.hits, false);
        check(m.id == v.id && m.held != v.fillsDrumRows, "the record of " + std::string(v.id) + " names it (" + m.id + ")");
        out.push_back(m);
    }
    Made j = post("joined", song(3, true), false, true, true, true);
    check(j.id == chart::kCheckRulesV3 && j.held, "a joined reply is held for the cut row under " + j.id);
    out.push_back(j);
    // MG-4221: the same chart with the line: unknown (held) under /10, read (built) under /16
    const std::string line = "HITS louder\n" + song(1, false);
    Made held = post("line-before", line, true, true, false, false);
    check(held.id == "mgchart-check/10" && held.held, "HITS louder is an unknown line under " + held.id);
    out.push_back(held);
    Made built = post("line", line, false, true, true, false);
    check(built.id == "mgchart-check/16" && !built.held, "HITS louder is read under " + built.id);
    out.push_back(built);
    // MG-4188 with MG-4187 (reader V 4188-3): a short mark in a song filed under /3. A check that reads no marks writes no
    // entries, so a record filed before MG-4188 (no remarks, as here) is re-proved clean by its own rules.
    const std::string shortMark = "SONG \"Rules Test\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT low BASS len=0.9\n"
                                  "G x.x.x.x.x.x.x.x. : E2 E2' E2 E2 E2 E2 E2 E2\nSECTION \"Groove\" bars=4\n1-4 low\nEND OF SONG\n";
    Made early = post("short-before", shortMark, true, false, false, false);
    check(early.id == "mgchart-check/3", "the short mark is posted under " + early.id);
    // The judge's own count of checker warnings (MG-3670) names the mark in every version; the entries are the remarks.
    auto parsed = Json::parse(early.post);
    const bool entries = parsed.ok() && parsed.value().contains("remarks") &&
                         parsed.value()["remarks"].dump().find("chart.mark.short_ignored") != std::string::npos;
    check(parsed.ok() && !entries, "a check that reads no marks writes no entry: " + early.post);
    if (parsed.ok() && parsed.value().contains("remarks")) {  // as filed before MG-4188
        Json before = Json::object();
        for (const auto& [name, value] : parsed.value().asObject())
            if (name != "remarks") before[name] = value;
        early.post = before.dump(1) + "\n";
    }
    out.push_back(early);
    return out;
}

// Re-proves the folders; returns the item -> result. `rename` first rewrites the rules a record names, as a hand edit in its
// log (so the record still checks clean), as a build with that fault would have written it.
std::map<std::string, Json> reproveAll(const fs::path& root, const std::vector<Made>& songs, const std::map<std::string, std::string>& rename) {
    std::string items;
    for (const auto& m : songs) {
        const fs::path post = fs::path(m.dir) / "attempt-1" / "post.json";
        std::string text = m.post;
        if (auto to = rename.find(m.id); to != rename.end()) {
            const std::string from = "\"" + m.id + "\"";
            if (auto at = text.find(from); at != std::string::npos) text.replace(at, from.size(), "\"" + to->second + "\"");
        }
        if (text != read(post)) {
            write(post, text);
            frec::EventInput e;
            e.kind = "hand_edit";
            e.authorKind = "person";
            e.author = "test";
            e.reason = "the rules id as another build would have written it";
            e.files = {"attempt-1/post.json"};
            e.utc = "2026-12-23T00:00:00Z";
            check(frec::appendEvent(m.dir, e).ok(), "the edit is logged");
        }
        const std::string name = fs::path(m.dir).filename().string();
        items += (items.empty() ? "" : ",") + std::string(R"({"id":")") + name + R"(","kind":"song","dir":")" + name + "\"}";
    }
    write(root / "plan.json", R"({"schema":"mg.factory.reprove.plan/1","items":[)" + items + "]}");
    fp::ReproveOptions ro;
    ro.plan = (root / "plan.json").string();
    ro.out = (root / ("out" + std::to_string(rename.size()) + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))).string();
    ro.reprovedBy = JsonObject{{"id", "0.0.0-test@0000000"}, {"program_sha256", "unknown"}};
    std::map<std::string, Json> out;
    auto proved = fp::reprove(ro);
    check(proved.ok(), "the proof runs: " + (proved.ok() ? std::string() : proved.error().message));
    if (proved.ok())
        for (const auto& r : proved.value().report["results"].asArray()) out[r["item"].asString()] = r;
    return out;
}

bool clean(const Json& r) { return r["state"].asString() == "reproved" && r["codes"].size() == 0; }

// ---- FR-014: the rules `studio chart check-corpus` names ----
// A corpus of funk charts (chart version, a cut drum row) read as `studio chart check-corpus` reads its manifest rows.
chart::CheckCorpusRun corpus(const fs::path& root, const std::string& name, const std::vector<std::pair<int, bool>>& charts) {
    std::vector<chart::CorpusManifestRow> rows;
    for (std::size_t i = 0; i < charts.size(); ++i) {
        const fs::path p = root / name / ("c" + std::to_string(i) + ".txt");
        write(p, song(charts[i].first, charts[i].second));
        chart::CorpusManifestRow m;
        m.row.id = "funk-" + std::to_string(101 + i);
        m.row.dialect = "funk";
        m.row.rawReply = m.row.effectiveSource = pathToUtf8(p);
        m.rawFrom = "source";
        rows.push_back(m);
    }
    return chart::runCheckCorpus(rows);
}

// The rules cell of each row of the table the command writes.
std::vector<std::string> tableRules(const chart::CheckCorpusRun& run) {
    std::vector<std::string> out;
    std::istringstream in(chart::checkCorpusTableText(run));
    std::string line;
    std::getline(in, line);  // the header
    while (std::getline(in, line)) {
        std::istringstream cells(line);
        std::string cell;
        for (int k = 0; k < 5 && std::getline(cells, cell, '\t'); ++k) {
        }
        out.push_back(cell);
    }
    return out;
}

// The summary line before FR-014 (any row other than the version-1 id named the whole corpus as filled) in place of `rules`;
// rules_used as now.
chart::CheckCorpusRules todaysRules(const chart::CheckCorpusRun& run) {
    chart::CheckCorpusRules out = chart::checkCorpusRules(run);
    out.rules = chart::kCheckRules;
    for (const auto& r : run.rows)
        if (r.raw.rules != chart::kCheckRules || r.source.rules != chart::kCheckRules) out.rules = chart::kCheckRulesFilled;
    return out;
}

using RulesOf = chart::CheckCorpusRules (*)(const chart::CheckCorpusRun&);

// The number of the three corpora whose rows or summary name rules other than the ones used (printed when loud).
int corpusFaults(const fs::path& root, RulesOf rulesOf, bool loud) {
    struct Case {
        const char* name;
        std::vector<std::pair<int, bool>> charts;
        std::vector<std::string> rows, used;
        std::string rules;
    };
    const std::vector<Case> cases = {
        {"chart3", {{3, false}, {3, false}}, {"mgchart-check/18", "mgchart-check/18"}, {}, "mgchart-check/18"},
        {"mixed", {{3, false}, {1, false}}, {"mgchart-check/18", "mgchart-check/16"}, {"mgchart-check/16", "mgchart-check/18"}, "mixed"},
        // version 1 as today: the rows and `rules` keep the bytes they had apart from the version ids
        {"version1", {{1, false}, {1, true}}, {"mgchart-check/16", "mgchart-check/19"}, {}, "mgchart-check/19"},
    };
    int faults = 0;
    for (const auto& c : cases) {
        const auto run = corpus(root, c.name, c.charts);
        const auto got = rulesOf(run);
        std::string why;
        if (tableRules(run) != c.rows) why = "the rows name other rules";
        else if (got.rules != c.rules) why = "rules is " + got.rules + ", not " + c.rules;
        else if (got.used != c.used) why = "rules_used lists " + std::to_string(got.used.size()) + " ids";
        if (std::string(c.name) == "version1" && why.empty()) {
            if (got.rules != todaysRules(run).rules) why = "rules differs from the value before FR-014";
            for (const auto& r : run.rows)
                if (chart::checkCorpusRowRules(r) != (r.raw.rules != chart::kCheckRules ? r.raw.rules : r.source.rules)) why = "a row differs from before FR-014";
        }
        if (why.empty()) continue;
        ++faults;
        if (loud) std::printf("FAIL corpus %s: %s\n", c.name, why.c_str());
    }
    return faults;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_rules_versions_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const auto& table = chart::checkRulesVersions();
    if (mode == "table") {
        check(table.size() == 18, "eighteen versions");
        const std::string why = tableProblem(table);
        check(why.empty(), "the table: " + why);
        const std::vector<std::string> older{"mgchart-check/3", "mgchart-check/4", "mgchart-check/6", "mgchart-check/7", "mgchart-check/8", "mgchart-check/9"};
        for (const auto& id : older) {
            const auto* v = chart::findCheckRules(id);
            check(v && !v->marks && !v->hits, id + " is a version from before MG-4187");
        }
        for (const char* id : {"mgchart-check/10", "mgchart-check/11", "mgchart-check/12", "mgchart-check/13", "mgchart-check/14", "mgchart-check/15"}) {
            const auto* v = chart::findCheckRules(id);
            check(v && v->marks && !v->hits, std::string(id) + " is a version from before MG-4221");
        }
        for (const char* id : {"mgchart-check/1", "mgchart-check/5", "mgchart-check/22", "", "mgchart-check/10x"})
            check(!chart::findCheckRules(id) && !chart::rulesFillDrumRows(id), std::string("'") + id + "' is unknown");
        if (failures == 0) std::printf("chart_rules_versions_check table: OK\n");
        return failures == 0 ? 0 : 1;
    }
    const fs::path root = fs::temp_directory_path() / ("mg_rules_versions_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (mode == "corpus" || mode == "corpus_planted") {
        if (mode == "corpus")
            check(corpusFaults(root, &chart::checkCorpusRules, true) == 0, "every corpus names the rules its rows used");
        else  // today's summary line fails the CHART 3 corpus and the mixed corpus
            check(corpusFaults(root, &todaysRules, false) == 2, "planted: today's summary line is caught in the CHART 3 and the mixed corpus");
        std::error_code ec;
        fs::remove_all(root, ec);
        if (failures == 0) std::printf("chart_rules_versions_check %s: OK\n", mode.c_str());
        return failures == 0 ? 0 : 1;
    }
    const auto songs = makeSongs(root);
    if (mode == "reprove") {
        auto results = reproveAll(root, songs, {});
        check(results.size() == songs.size(), "a result per song");
        for (const auto& m : songs) {
            const std::string name = fs::path(m.dir).filename().string();
            check(clean(results[name]), name + " (" + m.id + ") is re-proved by its own rules: " + results[name].dump());
        }
        const auto joined = std::find_if(songs.begin(), songs.end(), [](const Made& m) { return fs::path(m.dir).filename() == "joined"; });
        check(joined != songs.end(), "the joined reply is among the songs");
        check(frec::songReplies(joined->dir) == frec::SongReplies::Several, "the joined reply is not rebuilt as a song from one reply");
        // An id this build does not know: refused by name
        std::vector<Made> one{songs.front()};
        auto unknown = reproveAll(root, one, {{songs.front().id, "mgchart-check/99"}});
        const Json& u = unknown[fs::path(one.front().dir).filename().string()];
        check(!clean(u) && u.dump().find("reprove.input_mismatch") != std::string::npos && u.dump().find("'mgchart-check/99'") != std::string::npos,
              "an unknown id is refused by name: " + u.dump());
        if (failures == 0) std::printf("chart_rules_versions_check reprove: OK\n");
    } else if (mode == "planted") {
        // 1. the table with /7 to /9 read as MG-4187's: each of them is checked as another id
        auto clash = table;
        for (auto& v : clash)
            if (v.fillsDrumRows && !v.marks) v.marks = true;
        check(!tableProblem(clash).empty(), "planted: /7 to /9 as MG-4187's are caught");
        // 2. /10 to /12 as filling a row
        auto fills = table;
        for (auto& v : fills)
            if (!v.fillsDrumRows && v.marks) v.fillsDrumRows = true;
        check(!tableProblem(fills).empty(), "planted: /10 to /12 filling a row is caught");
        // MG-4221: /16 and later without its note and line, or /10 to /15 with them
        auto silent = table, early = table;
        for (auto& v : silent) v.hits = false;
        for (auto& v : early) v.hits = v.marks;
        check(!tableProblem(silent).empty() && !tableProblem(early).empty(), "planted: a table with the wrong hits column is caught");
        for (const auto& [name, id] : std::map<std::string, std::string>{{"line-before", "mgchart-check/16"}, {"line", "mgchart-check/10"}}) {
            std::vector<Made> one;
            for (const auto& m : songs)
                if (fs::path(m.dir).filename() == name) one.push_back(m);
            check(one.size() == 1, "the song " + name);
            auto results = reproveAll(root, one, {{one.front().id, id}});
            check(!clean(results[name]), "planted: the record of " + name + " named " + id + " comes back different");
        }
        // 3. and 4. records of /10 to /12 named /7 to /9 (the clash) or /13 to /15: re-proved with the other reading
        for (const auto& rename : {std::map<std::string, std::string>{{"mgchart-check/10", "mgchart-check/7"}, {"mgchart-check/11", "mgchart-check/8"}, {"mgchart-check/12", "mgchart-check/9"}},
                                   std::map<std::string, std::string>{{"mgchart-check/10", "mgchart-check/13"}, {"mgchart-check/11", "mgchart-check/14"}, {"mgchart-check/12", "mgchart-check/15"}}}) {
            std::vector<Made> three;
            for (const auto& m : songs)
                if (rename.count(m.id) && fs::path(m.dir).filename().string().rfind("v", 0) == 0) three.push_back(m);
            auto results = reproveAll(root, three, rename);
            int differ = 0;
            for (const auto& m : three) differ += clean(results[fs::path(m.dir).filename().string()]) ? 0 : 1;
            check(three.size() == 3 && differ == 3, "planted: renamed records come back different (" + std::to_string(differ) + " of 3)");
        }
        if (failures == 0) std::printf("chart_rules_versions_check planted: every planted fault is caught\nchart_rules_versions_check planted: OK\n");
    } else {
        std::printf("chart_rules_versions_check: unknown mode %s\n", mode.c_str());
        ++failures;
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    return failures == 0 ? 0 : 1;
}
