// MG-3598 (design v2 F6): read-only chart analysis. Cases:
//   core   - the core object: refusals, unknown metrics, leads, triads, loop drift, references, MCP equality, repeat run.
//   cli    - `studio chart analyze` (in process): the success path and a references file give the core object byte for
//            byte; a malformed references file and an unapproved reference are refused; the chart file is unchanged.
//   planted - the corpus routine over a planted manifest (two fixtures, a missing file, an empty chart): outcomes and
//            missing inputs are counted apart.
//   corpus - development run (not registered): chart_analysis_check corpus <out-dir> <manifest.tsv>...
// Argument 2 is the fixture folder (tests/fixtures/chart). Reads only, except the cli and planted cases (a temporary
// folder) and the corpus case (its out-dir).
#include "mg_test_main.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart_parity.h"
#include "midigenesis/mgl/chart_writer.h"
#include "studio_core.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#define EXPECT_ANALYSIS(x) do { if (!(x)) { std::fprintf(stderr, "chart analysis failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>{f}, {});
}
void spit(const fs::path& p, const std::string& text) {
    std::ofstream o(p, std::ios::binary);
    o << text;
}
fs::path scratchDir(const char* tag) {
    auto dir = fs::temp_directory_path() / (std::string("mg_chart_analysis_") + tag + "_" +
                                            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    return dir;
}

int caseCore(int argc, char** argv) {
    EXPECT_ANALYSIS(argc == 3);
    ++argv;  // argv[1] is the fixture folder below
    const Json options = JsonObject{{"weights", "rock"}, {"loop_bars", 3}};
    EXPECT_ANALYSIS(!analyzeChart("", Dialect::Funk, options).ok());
    // Interval probes only. A low step count is insufficient evidence of a triad.
    const auto observe = [](std::initializer_list<int> pitches) {
        std::vector<Note> line;
        for (int pitch : pitches) {
            Note n;
            n.pitch = pitch;
            line.push_back(n);
        }
        return leadObservation(line);
    };
    EXPECT_ANALYSIS(observe({})["stepwise_share"].asString() == "unknown");
    EXPECT_ANALYSIS(observe({60, 60, 60, 60})["possible_arpeggio_only"].asString() == "unknown");
    EXPECT_ANALYSIS(observe({60, 60, 62, 66})["stepwise_share"].asDouble() == 0.5);
    EXPECT_ANALYSIS(observe({60, 64, 67, 60})["possible_arpeggio_only"].asBool());
    EXPECT_ANALYSIS(!observe({60, 65, 70, 60})["possible_arpeggio_only"].asBool());
    const auto registry = mcp::builtinRegistry();
    const auto* spec = registry.find("chart.analyze");
    EXPECT_ANALYSIS(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string name = d == Dialect::Industrial ? "industrial-035" : "funk-002";
        std::ifstream f(std::string(argv[1]) + "/" + name + ".mgchart", std::ios::binary);
        const std::string text(std::istreambuf_iterator<char>{f}, {});
        EXPECT_ANALYSIS(!text.empty());
        EXPECT_ANALYSIS(!analyzeChart(text, d, Json::object()).ok());
        EXPECT_ANALYSIS(!analyzeChart(text, d, JsonObject{{"weights", "rock"}, {"loop_bars", -1}}).ok());
        if (d == Dialect::Funk) {
            // Isolate the first existing kit placement. No pitched evidence remains.
            const auto section = text.find("SECTION ");
            const auto kit = text.find("3 kitI", section);
            EXPECT_ANALYSIS(section != std::string::npos && kit != std::string::npos);
            auto drums = text.substr(0, text.find('\n', section) + 1) + text.substr(kit, text.find('\n', kit) - kit) + "\nEND OF SONG\n";
            auto sparse = analyzeChart(drums, d, options);
            EXPECT_ANALYSIS(sparse.ok() && sparse.value()["key_estimate"]["status"].asString() == "declared");
            EXPECT_ANALYSIS(sparse.value()["key_estimate"]["tonic_pc"].asInt() == 9);
            EXPECT_ANALYSIS(sparse.value()["key_estimate"]["scale"].asString() == "mixolydian");
            auto noKey = drums;
            const auto keyAt = noKey.find("KEY A B C# D E F# G");
            EXPECT_ANALYSIS(keyAt != std::string::npos);
            noKey.erase(keyAt, noKey.find('\n', keyAt) - keyAt);
            auto undeclared = analyzeChart(noKey, d, options);
            EXPECT_ANALYSIS(undeclared.ok() && undeclared.value()["key_estimate"]["status"].asString() == "unknown");
            EXPECT_ANALYSIS(sparse.value()["metrics"]["melody.stepwise_ratio"].asString() == "unknown");
            EXPECT_ANALYSIS(sparse.value()["metrics"]["harmony.scale_alignment"].asString() == "unknown");
            const auto bass = text.find("4 bassPick", section);
            EXPECT_ANALYSIS(bass != std::string::npos);
            auto isolated = text.substr(0, text.find('\n', section) + 1) +
                            text.substr(bass, text.find('\n', bass) - bass) + "\nEND OF SONG\n";
            auto single = analyzeChart(isolated, d, options);
            EXPECT_ANALYSIS(single.ok());
            EXPECT_ANALYSIS(single.value()["metrics"]["arrangement.role_separation"].asString() == "unknown");
            EXPECT_ANALYSIS(single.value()["metrics"]["harmony.dissonance_rate"].asString() == "unknown");
        }
        EXPECT_ANALYSIS(!analyzeChart(text, d, JsonObject{{"weights", "unknown-profile"}}).ok());
        auto result = analyzeChart(text, d, options);
        EXPECT_ANALYSIS(result.ok());
        const Json& j = result.value();
        EXPECT_ANALYSIS(j["metrics"]["longform.energy_arc_fit"].asString() == "unknown");
        EXPECT_ANALYSIS(j["metrics"]["expression.dynamic_arc_fit"].asString() == "unknown");
        EXPECT_ANALYSIS(j["metrics"]["harmony.dissonance_rate"].isNumber());
        EXPECT_ANALYSIS(j["leads"].size() == 3);
        EXPECT_ANALYSIS(j["composite"]["name"].asString() == "C_W");
        EXPECT_ANALYSIS(j["loop_bars"]["value"].asInt() == 3);
        for (const auto& pat : j["patterns"].asArray()) {
            const auto bars = pat["bars"].asInt();
            EXPECT_ANALYSIS(bars > 0 && pat["loop_drift"].asBool() == (bars % 3 != 0 && 3 % bars != 0));
        }
        EXPECT_ANALYSIS(j["leads"].asArray()[2]["lane"].asString() == (d == Dialect::Funk ? "LEAD" : "LEAD2"));
        EXPECT_ANALYSIS(j["sections"].size() > 0 && j["patterns"].size() > 0);
        EXPECT_ANALYSIS(j["metrics"]["harmony.chord_tone_ratio"].asString() == "unknown");
        EXPECT_ANALYSIS(j["likeness"]["maximum_reference_overlap"].asString() == "unknown");
        EXPECT_ANALYSIS(j["composite"]["weights"].asString() == "rock");
        Json args = JsonObject{{"source", text}, {"dialect", dialectName(d)}, {"weights", "rock"}, {"loop_bars", 3}};
        mcp::ToolContext ctx;
        auto response = registry.call("chart.analyze", args, ctx);
        EXPECT_ANALYSIS(response && !response->isError && response->structured.dump() == j.dump());
        if (d == Dialect::Funk) {
            auto selected = args;
            selected["lead_lane"] = "EP";
            auto ep = analyzeChart(text, d, selected);
            EXPECT_ANALYSIS(ep.ok() && ep.value()["leads"].size() == 1);
            EXPECT_ANALYSIS(ep.value()["leads"].asArray()[0]["lane"].asString() == "EP");
            EXPECT_ANALYSIS(ep.value()["metrics"]["melody.motif_recurrence"].isNumber());
            EXPECT_ANALYSIS(ep.value()["metrics"]["rhythm.syncopation"].dump() == j["metrics"]["rhythm.syncopation"].dump());
            auto call = registry.call("chart.analyze", selected, ctx);
            EXPECT_ANALYSIS(call && !call->isError && call->structured.dump() == ep.value().dump());
            for (const char* lane : {"KICK", "VIBES", "absent", ""}) {
                selected["lead_lane"] = lane;
                EXPECT_ANALYSIS(!analyzeChart(text, d, selected).ok());
            }
        }
        Json ref = JsonObject{{"id", name}, {"dialect", dialectName(d)}, {"source", text}, {"provenance", "unknown"}};
        args["references"] = JsonArray{ref};
        EXPECT_ANALYSIS(!analyzeChart(text, d, args).ok());
        ref["provenance"] = "approved:project test fixture";
        args["references"] = JsonArray{ref};
        auto same = analyzeChart(text, d, args);
        EXPECT_ANALYSIS(same.ok() && same.value()["likeness"]["maximum_reference_overlap"].asDouble() == 1.0);
        EXPECT_ANALYSIS(analyzeChart(text, d, options).value().dump() == j.dump());
    }
    std::puts("chart_analysis_check core: OK");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
};
RunOut runStudio(const std::vector<std::string>& args) {
    std::ostringstream out, err;
    std::istringstream in;
    studio::Host host;
    host.program = "chart_analysis_check";
    RunOut r;
    r.code = studio::run(args, host, out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

// T007: the success path of `studio chart analyze` and its references file.
int caseCli(const fs::path& fixtures) {
    const fs::path dir = scratchDir("cli");
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string name = d == Dialect::Industrial ? "industrial-035" : "funk-002";
        const std::string weights = d == Dialect::Industrial ? "rock" : "funk";
        const std::string text = slurp(fixtures / (name + ".mgchart"));
        EXPECT_ANALYSIS(!text.empty());
        const fs::path file = dir / (name + ".mgchart");
        spit(file, text);
        const std::vector<std::string> base = {"studio", "chart", "analyze", file.generic_string(), "--dialect", dialectName(d),
                                               "--weights", weights, "--loop-bars", "4", "--json"};
        const Json options = JsonObject{{"weights", weights}, {"loop_bars", 4}};
        const std::string core = analyzeChart(text, d, options).value().dump();
        RunOut r = runStudio(base);
        if (r.code != 0) std::printf("chart_analysis_check: cli gave %d %s\n", r.code, r.env.dump().substr(0, 600).c_str());
        EXPECT_ANALYSIS(r.code == 0 && r.env["ok"].asBool() && r.env["result"].dump() == core);
        EXPECT_ANALYSIS(r.env["result"]["likeness"]["maximum_reference_overlap"].asString() == "unknown");
        if (d == Dialect::Funk) {
            auto piano = base;
            piano.insert(piano.end() - 1, {"--lead-lane", "EP"});
            auto report = runStudio(piano);
            EXPECT_ANALYSIS(report.code == 0 && report.env["result"]["leads"].size() == 1);
            EXPECT_ANALYSIS(report.env["result"]["leads"].asArray()[0]["lane"].asString() == "EP");
            const Json query = JsonObject{{"dialect","funk"},{"source",text},{"lane","KICK"},{"section",1}};
            const auto take = extractChart(query);
            EXPECT_ANALYSIS(take);
            auto named = take.value()["request"];
            named["source"] = text;
            const auto proposal = writeChart(named);
            EXPECT_ANALYSIS(proposal);
            const auto candidate = dir / "review.mgchart";
            spit(candidate, proposal.value()["source"].asString());
            piano[3] = candidate.generic_string();
            const auto reviewed = runStudio(piano);
            EXPECT_ANALYSIS(reviewed.code == 0 && reviewed.env["result"]["metrics"].dump() == report.env["result"]["metrics"].dump());
            const auto checked = runStudio({"studio", "chart", "check", candidate.generic_string(), "--dialect", "funk", "--json"});
            EXPECT_ANALYSIS(checked.code == 0 && checked.env["result"]["accepted"].asBool());
        }
        // the references file: one approved reference (the chart itself) gives the core object with that reference
        Json ref = JsonObject{{"id", name}, {"dialect", dialectName(d)}, {"source", text}, {"provenance", "approved:project test fixture"}};
        const fs::path refs = dir / (name + ".refs.json");
        spit(refs, Json(JsonArray{ref}).dump());
        Json withRefs = options;
        withRefs["references"] = JsonArray{ref};
        const auto coreRefs = analyzeChart(text, d, withRefs);
        EXPECT_ANALYSIS(coreRefs.ok());
        auto args = base;
        args.insert(args.end() - 1, {"--references", refs.generic_string()});
        r = runStudio(args);
        if (r.code != 0) std::printf("chart_analysis_check: cli references gave %d %s\n", r.code, r.env.dump().substr(0, 600).c_str());
        EXPECT_ANALYSIS(r.code == 0 && r.env["result"].dump() == coreRefs.value().dump());
        EXPECT_ANALYSIS(r.env["result"]["likeness"]["maximum_reference_overlap"].asDouble() == 1.0);
        // an unapproved reference is refused with the core code; a file that is not a JSON array is a usage error
        ref["provenance"] = "unknown";
        spit(refs, Json(JsonArray{ref}).dump());
        r = runStudio(args);
        EXPECT_ANALYSIS(r.code != 0 && r.env["error"]["code"].asString().rfind("chart.analysis.reference", 0) == 0);
        spit(refs, "{\"id\": 1}");
        r = runStudio(args);
        EXPECT_ANALYSIS(r.code == 2 && r.env["error"]["code"].asString() == "studio.usage.chart");
        EXPECT_ANALYSIS(slurp(file) == text);  // nothing written
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::puts("chart_analysis_check cli: OK");
    return 0;
}

// The corpus routine (T006): per song, the analysis once plain and once with the chart as its own approved reference.
// A missing chart file is a missing input and is counted apart from the analysis outcomes; refusals stay in the
// denominator of the analysed songs.
struct Totals {
    int songs = 0, missing = 0, analysed = 0, refused = 0, repeatEqual = 0, keyEstimated = 0, compositeKnown = 0,
        selfOverlapOne = 0, silentLeads = 0;
    std::map<std::string, int> codes;
};
std::map<std::string, Totals> analyseCorpus(const std::vector<ManifestRow>& rows, std::ostream& table, std::string& slowestId, double& slowest) {
    table << "id\tdialect\tinput\toutcome\tcode\tdiagnostics\tleads\tsilent_leads\tkey\tcoverage\tcomposite\tunknown_metrics\tsections\tpatterns\trepeat_equal\tself_overlap\tms\n";
    std::map<std::string, Totals> totals;
    for (const auto& row : rows) {
        const auto d = dialectFromName(row.dialect);
        if (!d) continue;
        Totals& T = totals[row.dialect];
        ++T.songs;
        std::error_code ec;
        if (!fs::is_regular_file(fs::path(row.effectiveSource), ec)) {
            ++T.missing;
            table << row.id << '\t' << row.dialect << "\tmissing\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";
            continue;
        }
        const std::string text = slurp(fs::path(row.effectiveSource));
        const std::string weights = *d == Dialect::Industrial ? "rock" : "funk";
        const Json options = JsonObject{{"weights", weights}, {"loop_bars", 4}};
        const auto t0 = std::chrono::steady_clock::now();
        auto a = analyzeChart(text, *d, options);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms > slowest) slowest = ms, slowestId = row.id;
        if (!a.ok()) {
            ++T.refused;
            ++T.codes[a.error().code];
            table << row.id << '\t' << row.dialect << "\tpresent\trefused\t" << a.error().code << "\t\t\t\t\t\t\t\t\t\t\t\t" << ms << '\n';
            continue;
        }
        ++T.analysed;
        const Json& j = a.value();
        int silent = 0, unknown = 0;
        for (const auto& lead : j["leads"].asArray())
            if (lead["onsets"].asInt() == 0) ++silent;
        for (const auto& [id, v] : j["metrics"].asObject())
            if (v.isString()) ++unknown;
        T.silentLeads += silent;
        const bool keyed = j["key_estimate"]["status"].asString() == "estimated";
        const bool composite = j["composite"]["value"].isNumber();
        T.keyEstimated += keyed;
        T.compositeKnown += composite;
        const bool repeat = analyzeChart(text, *d, options).value().dump() == j.dump();
        T.repeatEqual += repeat;
        Json self = options;
        self["references"] = JsonArray{JsonObject{{"id", row.id}, {"dialect", row.dialect}, {"source", text}, {"provenance", "approved:corpus self comparison"}}};
        auto s = analyzeChart(text, *d, self);
        std::string overlap = "refused";
        if (s.ok()) {
            const Json& o = s.value()["likeness"]["maximum_reference_overlap"];
            overlap = o.isNumber() ? std::to_string(o.asDouble()) : o.asString();
            T.selfOverlapOne += o.isNumber() && o.asDouble() == 1.0;
        }
        table << row.id << '\t' << row.dialect << "\tpresent\tanalysed\t\t" << j["diagnostics"].asInt() << '\t' << j["leads"].size() << '\t' << silent << '\t'
              << j["key_estimate"]["status"].asString() << '\t' << j["composite"]["coverage"].asDouble() << '\t'
              << (composite ? std::to_string(j["composite"]["value"].asDouble()) : std::string("unknown")) << '\t' << unknown << '\t'
              << j["sections"].size() << '\t' << j["patterns"].size() << '\t' << (repeat ? "yes" : "no") << '\t' << overlap << '\t' << ms << '\n';
    }
    return totals;
}
void printTotals(const char* tag, const std::map<std::string, Totals>& totals) {
    for (const auto& [dialect, T] : totals) {
        std::printf("chart_analysis_check %s %s: songs %d missing_input %d analysed %d refused %d repeat_equal %d key_estimated %d composite_known %d self_overlap_1 %d silent_leads %d\n",
                    tag, dialect.c_str(), T.songs, T.missing, T.analysed, T.refused, T.repeatEqual, T.keyEstimated, T.compositeKnown, T.selfOverlapOne, T.silentLeads);
        for (const auto& [code, n] : T.codes) std::printf("chart_analysis_check %s %s refused %s %d\n", tag, dialect.c_str(), code.c_str(), n);
    }
}

int casePlanted(const fs::path& fixtures) {
    const fs::path dir = scratchDir("planted");
    spit(dir / "industrial-035.mgchart", slurp(fixtures / "industrial-035.mgchart"));
    spit(dir / "funk-002.mgchart", slurp(fixtures / "funk-002.mgchart"));
    spit(dir / "empty.mgchart", "");
    spit(dir / "manifest.tsv",
         "id\tdialect\traw_reply\teffective_source\tdelivered_midi\n"
         "industrial-035\tindustrial\tnone\tindustrial-035.mgchart\tnone\n"
         "funk-002\tfunk\tnone\tfunk-002.mgchart\tnone\n"
         "funk-missing\tfunk\tnone\tno-such-file.mgchart\tnone\n"
         "funk-empty\tfunk\tnone\tempty.mgchart\tnone\n");
    auto rows = readManifest((dir / "manifest.tsv").string());
    EXPECT_ANALYSIS(rows.ok() && rows.value().size() == 4);
    std::ostringstream table;
    std::string slowestId;
    double slowest = 0;
    auto totals = analyseCorpus(rows.value(), table, slowestId, slowest);
    printTotals("planted", totals);
    const Totals& I = totals["industrial"];
    const Totals& F = totals["funk"];
    EXPECT_ANALYSIS(I.songs == 1 && I.missing == 0 && I.analysed == 1 && I.refused == 0 && I.repeatEqual == 1 && I.selfOverlapOne == 1);
    EXPECT_ANALYSIS(F.songs == 3 && F.missing == 1 && F.analysed == 1 && F.refused == 1 && F.repeatEqual == 1 && F.selfOverlapOne == 1);
    EXPECT_ANALYSIS(F.codes.size() == 1 && F.codes.begin()->first.rfind("chart.analysis.", 0) == 0);
    EXPECT_ANALYSIS(table.str().find("funk-missing\tfunk\tmissing") != std::string::npos);
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::puts("chart_analysis_check planted: OK");
    return 0;
}

int caseCorpus(const fs::path& outDir, const std::vector<std::string>& manifests) {
    std::vector<ManifestRow> rows;
    for (const auto& m : manifests) {
        auto part = readManifest(m);
        if (!part.ok()) return std::printf("chart_analysis_check: FAIL manifest %s: %s\n", m.c_str(), part.error().message.c_str()), 1;
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    fs::create_directories(outDir);
    std::ofstream table(outDir / "analysis.tsv", std::ios::binary);
    std::string slowestId;
    double slowest = 0;
    printTotals("corpus", analyseCorpus(rows, table, slowestId, slowest));
    std::printf("chart_analysis_check corpus: slowest %s %.1f ms\n", slowestId.c_str(), slowest);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_analysis_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_analysis_check: FAIL usage: chart_analysis_check core|cli|planted <fixture-dir> | corpus <out-dir> <manifest>...\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(argc, argv);
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "planted") return casePlanted(fs::path(argv[2]));
    if (c == "corpus") {
        std::vector<std::string> manifests;
        for (int i = 3; i < argc; ++i) manifests.emplace_back(argv[i]);
        return caseCorpus(fs::path(argv[2]), manifests);
    }
    std::printf("chart_analysis_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
