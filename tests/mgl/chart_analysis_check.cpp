// MG-3598 (design v2 F6): read-only chart analysis. Cases:
//   core   - the core object: refusals, unknown metrics, leads, triads, loop drift, references, MCP equality, repeat run.
//   cli    - `studio chart analyze` (in process): the success path and a references file give the core object byte for
//            byte; a malformed references file and an unapproved reference are refused; the chart file is unchanged.
//   planted - the corpus routine over a planted manifest (two fixtures, a missing file, an empty chart): outcomes and
//            missing inputs are counted apart.
//   v2     - MG-3637 CHART v2 beside v1: the v1 golden (report without O, pinned), v1 fields unchanged with O, the frozen
//            definition hash, the role cap, missing and extra lanes, frozen velocity bands, sparse and zero-span lanes,
//            the harmonic-overlap diagnostic (octave invariant, never scored), refusals, and MCP and CLI equality.
//   corpus - development run (not registered): chart_analysis_check corpus <out-dir> <manifest.tsv>...
// Argument 2 is the fixture folder (tests/fixtures/chart). Reads only, except the cli and planted cases (a temporary
// folder) and the corpus case (its out-dir).
#include "mg_test_main.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart_parity.h"
#include "midigenesis/mgl/chart_writer.h"
#include "studio_core.h"
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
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
        // MG-3637 T013: --original O gives the core object with options.original (the chart_v2 block, version named)
        {
            Json withO = options;
            withO["original"] = text;
            const auto coreO = analyzeChart(text, d, withO);
            EXPECT_ANALYSIS(coreO.ok());
            auto args = base;
            args.insert(args.end() - 1, {"--original", file.generic_string()});
            const auto withOriginal = runStudio(args);
            if (withOriginal.code != 0) std::printf("chart_analysis_check: cli --original gave %d %s\n", withOriginal.code, withOriginal.env.dump().substr(0, 600).c_str());
            EXPECT_ANALYSIS(withOriginal.code == 0 && withOriginal.env["result"].dump() == coreO.value().dump());
            EXPECT_ANALYSIS(withOriginal.env["result"]["chart_v2"]["version"].asString() == "mg.chart.v2/1");
            auto missingO = base;
            missingO.insert(missingO.end() - 1, {"--original", (dir / "absent.mgchart").generic_string()});
            const auto refusedO = runStudio(missingO);
            EXPECT_ANALYSIS(refusedO.code != 0 && !refusedO.env["ok"].asBool());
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

// ---------------- MG-3637: CHART v2 beside v1 ----------------
// v1 golden: SHA-256 of the report without O on the two fixtures, computed from the source before MG-3637.
constexpr const char* kV1GoldenFunk = "c039c317d60f1999a9ff53de63bc1726b3a6815527a59f4c9f6fc3af6fd831b3";
constexpr const char* kV1GoldenIndustrial = "14bc0f42fca15fbfb3231c311c7bc40e709c9604013d020daf76e4eb76fec3b5";
constexpr const char* kV2DefinitionSha = "8b6251709f7712c2b5b0f1b419d854a4df7d82fe63391768b85e2323adb88fa7";

Track lane(std::initializer_list<std::array<int, 4>> notes) {  // start, duration, pitch, velocity
    Track t;
    for (const auto& n : notes) {
        Note x;
        x.start = n[0];
        x.duration = n[1];
        x.pitch = n[2];
        x.velocity = n[3];
        t.notes.push_back(x);
    }
    return t;
}
Track flat(int pitch, std::initializer_list<int> velocities) {
    Track t;
    Tick at = 0;
    for (int v : velocities) {
        Note x;
        x.start = at;
        x.duration = 120;
        x.pitch = pitch;
        x.velocity = v;
        t.notes.push_back(x);
        at += 480;
    }
    return t;
}
Composition songOf(std::vector<Track> tracks) {
    Composition c;
    c.tracks = std::move(tracks);
    return c;
}
analysis::MetricResult metric(const char* id, double value) {
    analysis::MetricResult m;
    m.id = id;
    m.category = analysis::MetricCategory::Arrangement;
    m.value = value;
    return m;
}
bool near(const Json& j, double v) { return j.isNumber() && std::abs(j.asDouble() - v) < 1e-12; }

int caseV2(const fs::path& fixtures) {
    // the frozen definition
    EXPECT_ANALYSIS(chartV2DefinitionSha256() == kV2DefinitionSha);
    EXPECT_ANALYSIS(chartV2Definition().rfind("mg.chart.v2/1\n", 0) == 0);
    EXPECT_ANALYSIS(chartV2Definition().find('\r') == std::string::npos);

    const std::vector<std::string> codes = {"A", "B", "C", "D"};
    const std::vector<analysis::MetricResult> v1 = {metric("arrangement.role_separation", 0.9),
        metric("expression.velocity_range", 0.9), metric("melody.stepwise_ratio", 0.5)};
    analysis::WeightProfile profile;
    profile.name = "planted";
    profile.weights = {{"arrangement.role_separation", 1}, {"expression.velocity_range", 1}, {"melody.stepwise_ratio", 2}};

    // role cap: O pair 12 semitones apart; the candidate moves B an extra octave (24) and earns only O's 12
    const auto o2 = songOf({flat(60, {80, 80, 80, 80}), flat(72, {80, 80, 80, 80})});
    const auto wide = songOf({flat(60, {80, 80, 80, 80}), flat(84, {80, 80, 80, 80})});
    const Json capped = chartV2(wide, o2, codes, v1, profile);
    const Json self = chartV2(o2, o2, codes, v1, profile);
    EXPECT_ANALYSIS(capped["version"].asString() == "mg.chart.v2/1" && capped["definition_sha256"].asString() == kV2DefinitionSha);
    EXPECT_ANALYSIS(capped["status"].asString() == "candidate");
    EXPECT_ANALYSIS(near(capped["role"]["value"], 0.5) && near(self["role"]["value"], 0.5));
    EXPECT_ANALYSIS(capped["role"]["pairs"].asArray()[0]["c_distance"].asInt() == 24);
    EXPECT_ANALYSIS(capped["role"]["pairs"].asArray()[0]["credit"].asInt() == 12);
    EXPECT_ANALYSIS(capped["role"]["missing_lanes"].size() == 0 && capped["role"]["extra_lanes"].size() == 0);
    // versus v1: the planted v1 role 0.9 against v2 0.5
    EXPECT_ANALYSIS(near(capped["versus_v1"]["arrangement.role_separation"]["delta"], 0.5 - 0.9));

    // missing and extra lanes: O sounds A, B, C; the candidate drops C and adds D (C's pairs credit 0, weight kept)
    const auto o3 = songOf({flat(60, {80, 80, 80, 80}), flat(72, {80, 80, 80, 80}), flat(48, {80, 80, 80, 80})});
    auto dropped = songOf({flat(60, {80, 80, 80, 80}), flat(72, {80, 80, 80, 80}), Track{}, flat(90, {80, 80, 80, 80})});
    const Json gone = chartV2(dropped, o3, codes, v1, profile);
    EXPECT_ANALYSIS(near(gone["role"]["value"], 12.0 / 3 / 24));
    EXPECT_ANALYSIS(gone["role"]["pairs"].size() == 3);
    EXPECT_ANALYSIS(gone["role"]["missing_lanes"].size() == 1 && gone["role"]["missing_lanes"].asArray()[0].asString() == "C");
    EXPECT_ANALYSIS(gone["role"]["extra_lanes"].size() == 1 && gone["role"]["extra_lanes"].asArray()[0].asString() == "D");
    EXPECT_ANALYSIS(gone["role"]["pairs"].asArray()[1]["c_distance"].asString() == "missing");
    // a drum lane is never a pitched lane
    auto drums = o3;
    drums.tracks[2].role = TrackRole::Drums;
    EXPECT_ANALYSIS(chartV2(drums, drums, codes, v1, profile)["role"]["pairs"].size() == 1);
    // O with fewer than two pitched lanes: role unknown, never neutral
    EXPECT_ANALYSIS(chartV2(o2, songOf({flat(60, {80, 80, 80, 80})}), codes, v1, profile)["role"]["value"].asString() == "unknown");

    // frozen velocity bands: lane A O band 60..100, candidate 10..127 credits 40/127; B is sparse in O (separate, not
    // scored); C is eligible in O but sparse in the candidate (credit 0, weight kept); D is zero-span in O
    const auto ov = songOf({flat(60, {60, 70, 80, 90, 100}), flat(64, {50, 60, 70}), flat(67, {40, 60, 80, 100}),
                            flat(70, {90, 90, 90, 90})});
    const auto cv = songOf({flat(60, {10, 50, 80, 120, 127}), flat(64, {1, 127, 64}), flat(67, {40, 100}),
                            flat(70, {1, 50, 100, 127})});
    const Json bands = chartV2(cv, ov, codes, v1, profile);
    const Json& vel = bands["velocity"];
    EXPECT_ANALYSIS(vel["eligible"].asInt() == 2);
    EXPECT_ANALYSIS(near(vel["value"], (40.0 / 127 + 0.0) / 2));
    const Json& a = vel["lanes"].asArray()[0];
    EXPECT_ANALYSIS(a["lane"].asString() == "A" && a["o_p5"].asInt() == 60 && a["o_p95"].asInt() == 100);
    EXPECT_ANALYSIS(a["c_p5"].asInt() == 10 && a["c_p95"].asInt() == 127 && near(a["credit"], 40.0 / 127));
    EXPECT_ANALYSIS(a["pinned_127"].asInt() == 1 && a["below_band"].asInt() == 2 && a["above_band"].asInt() == 2);
    const Json& cl = vel["lanes"].asArray()[1];
    EXPECT_ANALYSIS(cl["lane"].asString() == "C" && near(cl["credit"], 0.0) && cl["c_p5"].asString() == "unknown");
    std::set<std::string> separate;
    for (const auto& row : vel["separate"].asArray())
        separate.insert(row["lane"].asString() + "/" + row["side"].asString() + "/" + row["reason"].asString());
    EXPECT_ANALYSIS(separate == (std::set<std::string>{"B/original/sparse", "C/candidate/sparse", "D/original/zero_span"}));
    // the widened band earns no more than O itself on lane A
    EXPECT_ANALYSIS(near(chartV2(ov, ov, codes, v1, profile)["velocity"]["lanes"].asArray()[0]["credit"], 40.0 / 127));
    EXPECT_ANALYSIS(chartV2(cv, songOf({flat(60, {1, 2, 3})}), codes, v1, profile)["velocity"]["value"].asString() == "unknown");

    // the v2 composite: same profile, the two terms replaced. o2's lanes are zero-span, so velocity is unknown and
    // excluded (coverage 3/4, no redistribution inside the term): (1 * 0.5 + 2 * 0.5) / 3
    const Json& comp = capped["composite"];
    EXPECT_ANALYSIS(capped["velocity"]["value"].asString() == "unknown" && capped["velocity"]["eligible"].asInt() == 0);
    EXPECT_ANALYSIS(near(comp["value"], 0.5) && near(comp["coverage"], 0.75));
    EXPECT_ANALYSIS(comp["excluded"].size() == 1 && comp["excluded"].asArray()[0].asString() == "expression.velocity_range");
    EXPECT_ANALYSIS(near(capped["versus_v1"]["composite"]["v1"], (0.9 + 0.9 + 1.0) / 4));
    EXPECT_ANALYSIS(capped["versus_v1"]["expression.velocity_range"]["delta"].asString() == "unknown");

    // harmonic overlap: B clashes a semitone against A for half the joint time
    const auto oh = songOf({lane({{0, 100, 60, 80}}), lane({{0, 50, 61, 80}, {50, 50, 64, 80}})});
    const auto up = songOf({lane({{0, 100, 60, 80}}), lane({{0, 50, 73, 80}, {50, 50, 76, 80}})});
    const auto clean = songOf({lane({{0, 100, 60, 80}}), lane({{0, 50, 62, 80}, {50, 50, 64, 80}})});
    const Json h = chartV2(oh, oh, codes, v1, profile);
    EXPECT_ANALYSIS(h["harmonic_overlap"]["diagnostic"].asBool() && !h["harmonic_overlap"]["scored"].asBool());
    EXPECT_ANALYSIS(near(h["harmonic_overlap"]["pairs"].asArray()[0]["original"], 0.5));
    EXPECT_ANALYSIS(near(chartV2(up, oh, codes, v1, profile)["harmonic_overlap"]["candidate"], 0.5));
    const Json c2 = chartV2(clean, oh, codes, v1, profile);
    EXPECT_ANALYSIS(near(c2["harmonic_overlap"]["candidate"], 1.0));
    EXPECT_ANALYSIS(c2["composite"].dump() == h["composite"].dump());  // same medians and velocities: the diagnostic is not scored
    EXPECT_ANALYSIS(chartV2(songOf({lane({{0, 10, 60, 80}}), lane({{20, 10, 61, 80}})}), songOf({lane({{0, 10, 60, 80}}), lane({{20, 10, 61, 80}})}),
                            codes, v1, profile)["harmonic_overlap"]["original"].asString() == "unknown");

    // analyze contract: the v1 golden, v1 fields unchanged with O, refusals, MCP equality
    const auto registry = mcp::builtinRegistry();
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string name = d == Dialect::Industrial ? "industrial-035" : "funk-002";
        const std::string weights = d == Dialect::Industrial ? "rock" : "funk";
        const std::string text = slurp(fixtures / (name + ".mgchart"));
        EXPECT_ANALYSIS(!text.empty());
        const Json options = JsonObject{{"weights", weights}};
        const auto plain = analyzeChart(text, d, options);
        EXPECT_ANALYSIS(plain.ok() && !plain.value().contains("chart_v2"));
        // MG-3683: the composite names its profile version; the rest of the report is the pre-MG-3683 golden byte for byte.
        EXPECT_ANALYSIS(plain.ok() && plain.value()["composite"]["profile_version"].asString() == weights + "-v1");
        Json legacy = plain.value();
        legacy.mutObject()["composite"].mutObject().erase("profile_version");
        // expression.velocity_arc goes through std::sin, which Apple libm rounds 1 ULP away from the MSVC CRT: within
        // 1e-12 of the Windows value it is hashed as that value (funk-002 0.08076000234814484, industrial-035 0.03768870221449946),
        // so every other field still has to match the Windows golden byte for byte. On Windows the value is exact and this
        // changes nothing. Remove once velocity_arc uses mg::pmath::sin (a later id, with a re-pin).
        auto& metrics = legacy.mutObject()["metrics"].mutObject();
        if (auto arc = metrics.find("expression.velocity_arc"); arc != metrics.end() && arc->second.isNumber()) {
            const double windows = d == Dialect::Funk ? 0.08076000234814484 : 0.03768870221449946;
            if (std::abs(arc->second.asDouble() - windows) <= 1e-12) arc->second = Json(windows);
        }
        const auto golden = sha256Hex(legacy.dump());
        if (golden != (d == Dialect::Funk ? kV1GoldenFunk : kV1GoldenIndustrial))
            std::printf("chart_analysis_check v2: %s v1 golden %s\n", name.c_str(), golden.c_str());
        EXPECT_ANALYSIS(golden == (d == Dialect::Funk ? kV1GoldenFunk : kV1GoldenIndustrial));
        auto withO = options;
        withO["original"] = text;
        const auto both = analyzeChart(text, d, withO);
        EXPECT_ANALYSIS(both.ok() && both.value().contains("chart_v2"));
        EXPECT_ANALYSIS(both.value().size() == plain.value().size() + 1);
        for (const auto& [key, value] : plain.value().asObject()) EXPECT_ANALYSIS(both.value()[key].dump() == value.dump());
        const Json& v2 = both.value()["chart_v2"];
        EXPECT_ANALYSIS(v2["definition_sha256"].asString() == kV2DefinitionSha);
        // O = candidate: every pair credits its full distance, so v2 role equals v1 role
        const Json& rv = v2["versus_v1"]["arrangement.role_separation"];
        if (rv["v1"].isNumber()) EXPECT_ANALYSIS(std::abs(rv["delta"].asDouble()) < 1e-12);
        EXPECT_ANALYSIS(v2["role"]["missing_lanes"].size() == 0 && v2["role"]["extra_lanes"].size() == 0);
        for (const Json& bad : {Json(""), Json(5)}) {
            auto refused = options;
            refused["original"] = bad;
            const auto r = analyzeChart(text, d, refused);
            EXPECT_ANALYSIS(!r.ok() && r.error().code == "chart.analysis.original");
        }
        auto unreadable = options;
        unreadable["original"] = std::string(262145, 'x');
        EXPECT_ANALYSIS(!analyzeChart(text, d, unreadable).ok());
        Json args = JsonObject{{"source", text}, {"dialect", dialectName(d)}, {"weights", weights}, {"original", text}};
        mcp::ToolContext ctx;
        auto response = registry.call("chart.analyze", args, ctx);
        EXPECT_ANALYSIS(response && !response->isError && response->structured.dump() == both.value().dump());
    }
    std::puts("chart_analysis_check v2: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_analysis_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_analysis_check: FAIL usage: chart_analysis_check core|cli|planted|v2 <fixture-dir> | corpus <out-dir> <manifest>...\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(argc, argv);
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "planted") return casePlanted(fs::path(argv[2]));
    if (c == "v2") return caseV2(fs::path(argv[2]));
    if (c == "corpus") {
        std::vector<std::string> manifests;
        for (int i = 3; i < argc; ++i) manifests.emplace_back(argv[i]);
        return caseCorpus(fs::path(argv[2]), manifests);
    }
    std::printf("chart_analysis_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
