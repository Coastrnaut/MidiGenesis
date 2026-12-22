// `studio validity metamorphic|levels|matrix` (MG-722, R6-139). Contract:
// specs/722-mg-722-validity-studio-commands-metamorphic-levels-and/contracts/validity-commands.md.
//  - metamorphic: the R6-137 property harness (pbt::runProperty) for every requested registered metric x relation,
//    judged against the R6-138 declarations; --component canary runs the harness self-check (pbt::canaryMetric).
//    Counterexamples are written under --out DIR as <metric>__<relation>.{mgl,mid,json}. Needs no song.
//  - levels: the R6-145 construct planting levels of the song head with metric values per piece (label consistency
//    checked: output hash, level-0 identity, the level rule).
//  - matrix: the registered metric values of the song head (per piece and per song).
// MG-3066: metamorphic --max-seconds N skips pairs not started within N seconds (reason time_budget, outcome
// incomplete) and adds result.time_budget; without the option the output is unchanged.
// Outcomes in result.outcome (pass | violations | incomplete) with exit 0; usage errors studio.usage.* (2); input and
// output errors keep their R6-061 codes. No clock, path or machine data in the result: every run with the same seed on
// the same binary gives the same bytes. Qt-free, offline: no provider, no network, no process launch.
#include <algorithm>
#include <chrono>
#include <functional>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/metamorphic_harness.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/build_provenance.h"

namespace mg::studio {

namespace {

namespace pbt = analysis::pbt;

constexpr const char* kMetamorphicSchema = "midigenesis.r6.validity_metamorphic.v1";
constexpr const char* kLevelsSchema = "midigenesis.r6.validity_levels.v1";
constexpr const char* kMatrixSchema = "midigenesis.r6.validity_matrix.v1";
constexpr const char* kManifestSchema = "midigenesis.r6.validity_manifest.v1";
constexpr int kMaxCases = 10000;
constexpr int kDefaultCases = 100;
constexpr int kMaxBudgetSeconds = 86400;  // MG-3066: --max-seconds 0..86400

// MG-3066: test-only elapsed-time source (setValidityElapsedForTest); empty means the steady clock.
std::function<double()>& elapsedForTest() {
    static std::function<double()> f;
    return f;
}

Result<Json> usage(const std::string& code, const std::string& message) { return Result<Json>::fail("studio.usage." + code, message); }

// A comma-separated option value: items trimmed; nullopt (empty list) when no item is left.
std::optional<std::vector<std::string>> splitList(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    auto flush = [&] {
        const auto b = cur.find_first_not_of(" \t");
        const auto e = cur.find_last_not_of(" \t");
        if (b != std::string::npos) out.push_back(cur.substr(b, e - b + 1));
        cur.clear();
    };
    for (char ch : text) {
        if (ch == ',') flush();
        else cur += ch;
    }
    flush();
    if (out.empty()) return std::nullopt;
    return out;
}

// Requested items of `universe` (in universe order, duplicates removed); `all` selects every item. Unknown -> error.
Result<std::vector<std::string>> select(const Json& param, const std::vector<std::string>& universe, const std::vector<std::string>& defaults,
                                        const std::string& code, const std::string& what, std::vector<std::string>* unknownOut = nullptr) {
    if (!param.isString()) return defaults;
    auto items = splitList(param.asString());
    if (!items) return Result<std::vector<std::string>>::fail("studio.usage." + code, "the " + what + " list is empty");
    std::set<std::string> want;
    for (const auto& i : *items) {
        if (i == "all") {
            want.insert(defaults.begin(), defaults.end());
            continue;
        }
        if (std::find(universe.begin(), universe.end(), i) == universe.end()) {
            if (unknownOut) {
                unknownOut->push_back(i);
                continue;
            }
            return Result<std::vector<std::string>>::fail("studio.usage." + code, "unknown " + what + " '" + i + "'");
        }
        want.insert(i);
    }
    std::vector<std::string> out;
    for (const auto& u : universe)
        if (want.count(u)) out.push_back(u);
    return out;
}

std::vector<std::string> registryIds(bool includeAudio) {
    std::vector<std::string> out;
    std::set<std::string> seen;
    for (const auto& m : analysis::metricRegistry())
        if ((includeAudio || m.family != "audio") && seen.insert(m.id).second) out.push_back(m.id);
    return out;
}

bool isAudio(const std::string& id) {
    const auto* s = analysis::findMetricSpec(id);
    return s && s->family == "audio";
}

Result<int> parseCount(const Json& param, int def, int lo, int hi, const std::string& code, const std::string& what) {
    if (!param.isString()) return def;
    const std::string s = param.asString();
    bool ok = !s.empty() && s.size() <= 6;
    for (char ch : s) ok = ok && ch >= '0' && ch <= '9';
    const int v = ok ? std::stoi(s) : -1;
    if (!ok || v < lo || v > hi)
        return Result<int>::fail("studio.usage." + code, what + " must be a whole number from " + std::to_string(lo) + " to " + std::to_string(hi));
    return v;
}

Json numberOrNull(std::optional<double> v) { return v && std::isfinite(*v) ? Json(*v) : Json(); }

Json manifest(const std::string& command, std::uint64_t seed, std::optional<int> cases) {
    Json m = Json::object();
    m["schema"] = kManifestSchema;
    m["command"] = command;
    m["build"] = thisBuild().toJson();
    m["preset"] = Json();
    m["preset_source"] = "recorded by the experiment runner from docs/lab/engineering/rounds/round6/evidence-build.json (MG-769)";
    m["binary_sha256"] = Json();
    m["binary_sha256_note"] = "informational; computed by the experiment runner, not in-process";
    m["seed"] = std::to_string(seed);
    m["cases"] = cases ? Json(*cases) : Json();
    m["relation_declarations_sha256"] = analysis::metricRelationsSha256();
    m["metric_registry_size"] = Json(static_cast<std::uint64_t>(analysis::metricCount()));
    return m;
}

std::string fileStem(const std::string& metric, const std::string& relation) {
    std::string r = relation;
    std::replace(r.begin(), r.end(), ':', '_');
    return metric + "__" + r;
}

bool refuseArgs(const Invocation& inv) { return inv.params["args"].isArray() && inv.params["args"].size() > 0; }

// ---------------- metamorphic ----------------
Result<Json> cmdMetamorphic(Invocation& inv) {
    if (refuseArgs(inv)) return usage("option", "validity metamorphic takes no positional words; use --metrics and --relation");
    const std::string component = inv.params["component"].isString() ? inv.params["component"].asString() : "metric";
    if (component != "metric" && component != "canary")
        return usage("component", "unknown component '" + component + "'; use metric or canary");
    const bool canary = component == "canary";
    if (canary && inv.params["metrics"].isString())
        return usage("component", "--component canary runs the harness self-check; do not give --metrics with it");
    auto cases = parseCount(inv.params["cases"], kDefaultCases, 1, kMaxCases, "cases", "--cases");
    if (!cases.ok()) return Result<Json>(cases.error());
    const std::uint64_t seed = inv.seed.value_or(pbt::kDefaultSeed);

    const auto& keys = analysis::metricRelationKeys();
    auto relations = select(inv.params["relation"], keys, canary ? std::vector<std::string>{"transpose"} : keys, "relation", "relation");
    if (!relations.ok()) return Result<Json>(relations.error());

    std::vector<std::string> metrics;
    if (canary) {
        metrics = {pbt::kCanaryMetricId};
    } else {
        auto m = select(inv.params["metrics"], registryIds(true), registryIds(false), "metric", "metric id");
        if (!m.ok()) return Result<Json>(m.error());
        metrics = m.value();
    }

    const bool hasOut = inv.params["out"].isString();
    const std::string outDir = hasOut ? inv.params["out"].asString() : std::string();

    // MG-3066: --max-seconds N; checked before each pair starts. Absent: no budget and no time_budget key.
    std::optional<int> budget;
    if (inv.params["max_seconds"].isString()) {
        auto b = parseCount(inv.params["max_seconds"], 0, 0, kMaxBudgetSeconds, "max_seconds", "--max-seconds");
        if (!b.ok()) return Result<Json>(b.error());
        budget = b.value();
    } else if (inv.params.contains("max_seconds") && !inv.params["max_seconds"].isNull()) {
        return usage("max_seconds", "--max-seconds must be a whole number from 0 to " + std::to_string(kMaxBudgetSeconds));
    }
    const auto started = std::chrono::steady_clock::now();
    auto elapsed = [&]() -> double {
        if (elapsedForTest()) return elapsedForTest()();
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    };
    bool budgetSpent = false;
    int pairsNotRun = 0;

    pbt::RunConfig cfg;
    cfg.seed = seed;
    cfg.cases = cases.value();

    Json runs = Json::array(), skipped = Json::array();
    int pairs = 0, violationPairs = 0, passedPairs = 0, notCheckablePairs = 0, uncheckedPairs = 0;
    for (const auto& id : metrics) {
        for (const auto& rel : relations.value()) {
            std::optional<pbt::MetricUnderTest> mut;
            if (canary) {
                mut = pbt::canaryMetric();
                if (rel != "transpose") {  // the self-check declares transposition only
                    mut->decl.relation = rel;
                    mut->decl.kind = "undeclared";
                    mut->decl.reason = "harness self-check: declared for transpose only";
                }
            } else {
                mut = pbt::registryMetric(id, rel);
            }
            if (!mut) {
                Json s = Json::object();
                s["metric"] = id;
                s["relation"] = rel;
                s["reason"] = isAudio(id) ? "audio_family" : "no_declaration";
                skipped.push(s);
                continue;
            }
            if (budget && !budgetSpent && elapsed() >= static_cast<double>(*budget)) budgetSpent = true;
            if (budgetSpent) {
                Json s = Json::object();
                s["metric"] = id;
                s["relation"] = rel;
                s["reason"] = "time_budget";
                skipped.push(s);
                ++pairsNotRun;
                continue;
            }
            ++pairs;
            const pbt::RunReport r = pbt::runProperty(*mut, rel, cfg);
            Json row = pbt::reportJson(r);
            Json files = Json::array(), outputs = Json::array();
            if (r.violations > 0) {
                ++violationPairs;
                if (hasOut) {
                    auto cx = pbt::counterexampleFiles(r);
                    if (!cx.ok()) return Result<Json>(cx.error());
                    const std::string stem = fileStem(id, rel);
                    const std::string mid(cx->smf.begin(), cx->smf.end());
                    const std::pair<std::string, std::pair<const std::string*, std::string>> parts[] = {
                        {stem + ".mgl", {&cx->mgl, "mgl"}}, {stem + ".mid", {&mid, "mid"}}, {stem + ".json", {&cx->json, "json"}}};
                    for (const auto& [name, data] : parts) {
                        auto w = inv.writeOutput(outDir + "/" + name, *data.first, data.second);
                        if (!w.ok()) return w;
                        files.push(name);
                        Json o = w.value();
                        o["name"] = name;
                        outputs.push(o);
                    }
                }
            } else if (mut->decl.kind != "invariant" && mut->decl.kind != "equivariant") {
                ++notCheckablePairs;
            } else if (r.passed == 0) {
                ++uncheckedPairs;
            } else {
                ++passedPairs;
            }
            row["counterexample_files"] = files;
            row["outputs"] = outputs;
            runs.push(row);
        }
    }

    Json j = Json::object();
    j["schema"] = kMetamorphicSchema;
    j["component"] = component;
    j["seed"] = std::to_string(seed);
    j["cases"] = cases.value();
    Json ms = Json::array(), rs = Json::array();
    for (const auto& m : metrics) ms.push(m);
    for (const auto& r : relations.value()) rs.push(r);
    j["metrics"] = ms;
    j["relations"] = rs;
    j["runs"] = runs;
    j["skipped"] = skipped;
    Json totals = Json::object();
    totals["pairs"] = pairs;
    totals["passed_pairs"] = passedPairs;
    totals["violation_pairs"] = violationPairs;
    totals["not_checkable_pairs"] = notCheckablePairs;
    totals["unchecked_pairs"] = uncheckedPairs;
    j["totals"] = totals;
    if (budget) {
        Json tb = Json::object();
        tb["max_seconds"] = *budget;
        tb["stopped"] = pairsNotRun > 0;
        tb["pairs_not_run"] = pairsNotRun;
        j["time_budget"] = tb;
    }
    j["outcome"] = violationPairs > 0 ? "violations" : (uncheckedPairs > 0 || skipped.size() > 0) ? "incomplete" : "pass";
    j["manifest"] = manifest("validity metamorphic", seed, cases.value());
    return j;
}

// Metric columns for levels and matrix: requested ids in registry order; audio ids requested by name go to skipped.
Result<std::vector<std::string>> metricColumns(const Invocation& inv, Json& skipped) {
    auto m = select(inv.params["metrics"], registryIds(true), registryIds(false), "metric", "metric id");
    if (!m.ok()) return m;
    std::vector<std::string> cols;
    for (const auto& id : m.value()) {
        if (isAudio(id)) {
            Json s = Json::object();
            s["metric"] = id;
            s["reason"] = "audio_family";
            skipped.push(s);
        } else {
            cols.push_back(id);
        }
    }
    return cols;
}

// Raw values of `cols` on `c` (null when unknown or not finite).
std::vector<std::optional<double>> metricValues(const Composition& c, const std::vector<std::string>& cols) {
    std::map<std::string, std::optional<double>> byId;
    for (const auto& v : analysis::registryReport(c).values)
        byId.emplace(v.id, v.unknown || !std::isfinite(v.raw) ? std::nullopt : std::optional<double>(v.raw));
    std::vector<std::optional<double>> out;
    for (const auto& id : cols) {
        auto it = byId.find(id);
        out.push_back(it == byId.end() ? std::nullopt : it->second);
    }
    return out;
}

Json valuesJson(const std::vector<std::optional<double>>& v) {
    Json a = Json::array();
    for (const auto& x : v) a.push(numberOrNull(x));
    return a;
}

Result<Composition> headScore(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Composition>(snap.error());
    return snap->envelope.score;
}

// ---------------- levels ----------------
Result<Json> cmdLevels(Invocation& inv) {
    // MG-929: --summary rho summarises recorded results (no song); without it a song is still required.
    if (inv.params["summary"].isString() || inv.params["recorded"].isString()) return cmdLevelsSummary(inv);
    if (inv.inputPath.empty() && inv.projectDir.empty()) return Result<Json>::fail("studio.usage.song", "give --project DIR or --input FILE");
    if (refuseArgs(inv)) return usage("option", "validity levels takes no positional words; use --construct and --levels");
    const auto& names = analysis::constructNames();
    auto constructs = select(inv.params["construct"], names, names, "construct", "construct");
    if (!constructs.ok()) return Result<Json>(constructs.error());
    std::vector<std::string> levelUniverse;
    for (int l = 0; l < analysis::kConstructLevels; ++l) levelUniverse.push_back(std::to_string(l));
    auto levelNames = select(inv.params["levels"], levelUniverse, levelUniverse, "level", "level (0.." + std::to_string(analysis::kConstructLevels - 1) + ")");
    if (!levelNames.ok()) return Result<Json>(levelNames.error());
    Json skipped = Json::array();
    auto cols = metricColumns(inv, skipped);
    if (!cols.ok()) return Result<Json>(cols.error());
    const std::uint64_t seed = inv.seed.value_or(pbt::kDefaultSeed);
    auto score = headScore(inv);
    if (!score.ok()) return Result<Json>(score.error());
    const Composition& song = score.value();
    const std::string songId = inv.service.info().title;
    const std::string inSha = analysis::compositionSha256(song);

    Json pieces = Json::array(), songTable = Json::object();
    bool inconsistent = false, inapplicable = false;
    for (const auto& c : constructs.value()) {
        std::vector<std::vector<std::optional<double>>> perLevel;
        for (const auto& ln : levelNames.value()) {
            const int level = std::stoi(ln);
            Json row = Json::object();
            row["construct"] = c;
            row["level"] = level;
            auto r = analysis::plantConstruct(song, {songId, c, level, seed});
            if (!r.ok()) return Result<Json>(r.error());
            const Json& label = r->label;
            const std::string pieceSha = analysis::compositionSha256(r->output);
            const std::int64_t eligible = label["eligible"].asInt();
            const std::int64_t planted = label["planted"].asInt();
            const std::int64_t expected = c == "motif_recurrence" ? std::min<std::int64_t>(level, eligible)
                                                                  : (2 * level * eligible + analysis::kConstructLevels - 1) / (2 * (analysis::kConstructLevels - 1));
            std::string status = "ok", reason;
            if (label["output_sha256"].asString() != pieceSha) {
                status = "inconsistent";
                reason = "label output_sha256 differs from the piece";
            } else if (level == 0 && pieceSha != inSha) {
                status = "inconsistent";
                reason = "level 0 changed the song";
            } else if (planted != expected) {
                status = "inconsistent";
                reason = "planted " + std::to_string(planted) + " differs from the level rule " + std::to_string(expected);
            } else if (level > 0 && eligible == 0) {
                status = "inapplicable";
                reason = "no_eligible_units";
            }
            inconsistent = inconsistent || status == "inconsistent";
            inapplicable = inapplicable || status == "inapplicable";
            row["status"] = status;
            row["reason"] = reason.empty() ? Json() : Json(reason);
            row["label"] = label;
            row["piece_sha256"] = pieceSha;
            auto values = metricValues(r->output, cols.value());
            row["values"] = valuesJson(values);
            perLevel.push_back(values);
            pieces.push(row);
        }
        Json byMetric = Json::object();
        for (std::size_t k = 0; k < cols->size(); ++k) {
            Json series = Json::array();
            for (const auto& v : perLevel) series.push(numberOrNull(v[k]));
            byMetric[cols.value()[k]] = series;
        }
        songTable[c] = byMetric;
    }
    Json j = Json::object();
    j["schema"] = kLevelsSchema;
    j["seed"] = std::to_string(seed);
    j["song_id"] = songId;
    j["input_sha256"] = inSha;
    Json cs = Json::array(), ls = Json::array();
    for (const auto& id : cols.value()) cs.push(id);
    for (const auto& l : levelNames.value()) ls.push(std::stoi(l));
    j["columns"] = cs;
    j["levels"] = ls;
    j["pieces"] = pieces;
    j["song"] = songTable;
    j["skipped"] = skipped;
    j["outcome"] = inconsistent ? "violations" : (inapplicable || skipped.size() > 0) ? "incomplete" : "pass";
    j["manifest"] = manifest("validity levels", seed, std::nullopt);
    return j;
}

// ---------------- matrix ----------------
// MG-897: the engine family block, printed only with --engine-family (without it the result is unchanged).
// Chore C19 (E44 census) adds own_engine, the fallback rows (refusing engine and its diagnostic) and the realised-note
// hash (the notes_sha256 of `realisation`), so duplicate realisations across families are found by notes alone.
Json familyJson(const std::string& name, const mgl::FamilyCounts& c, const std::string& notesSha256) {
    Json f = Json::object();
    f["name"] = name;
    f["engine_cells"] = Json(static_cast<std::uint64_t>(c.engineCells));
    f["substituted"] = Json(static_cast<std::uint64_t>(c.substituted));
    f["kept_declared"] = Json(static_cast<std::uint64_t>(c.keptDeclared));
    f["fallback"] = Json(static_cast<std::uint64_t>(c.fallback));
    f["authored_cells"] = Json(static_cast<std::uint64_t>(c.authoredCells));
    f["own_engine"] = Json(static_cast<std::uint64_t>(c.ownEngine));
    Json rows = Json::array();
    for (const auto& r : c.fallbacks) {
        Json x = Json::object();
        x["track"] = r.track;
        x["section"] = r.section;
        x["refusing_engine"] = r.requested;
        x["fallback_engine"] = r.used;
        x["diagnostic"] = r.code;
        x["family_pick"] = r.familyPick;
        rows.push(x);
    }
    f["fallbacks"] = rows;
    f["notes_sha256"] = notesSha256;
    return f;
}

Result<Json> cmdMatrix(Invocation& inv) {
    if (refuseArgs(inv)) return usage("option", "validity matrix takes no positional words; use --metrics");
    if (inv.params["engine_family"].isString() && !inv.inputEngineFamily)
        return Result<Json>::fail("studio.usage.engine_family", "--engine-family needs --input with an MGL plan (.mgl or .json)");
    Json skipped = Json::array();
    auto cols = metricColumns(inv, skipped);
    if (!cols.ok()) return Result<Json>(cols.error());
    auto score = headScore(inv);
    if (!score.ok()) return Result<Json>(score.error());
    const auto values = metricValues(score.value(), cols.value());
    std::uint64_t unknown = 0;
    for (const auto& v : values) unknown += v ? 0 : 1;
    Json piece = Json::object();
    piece["piece"] = "head";
    piece["piece_sha256"] = analysis::compositionSha256(score.value());
    piece["values"] = valuesJson(values);
    Json pieces = Json::array();
    pieces.push(piece);
    Json song = Json::object();
    song["pieces"] = 1;
    song["values"] = valuesJson(values);  // mean over the song's pieces (one piece per call)
    Json j = Json::object();
    j["schema"] = kMatrixSchema;
    j["song_id"] = inv.service.info().title;
    Json cs = Json::array();
    for (const auto& id : cols.value()) cs.push(id);
    j["columns"] = cs;
    j["pieces"] = pieces;
    j["song"] = song;
    j["unknown"] = Json(unknown);
    j["skipped"] = skipped;
    j["outcome"] = skipped.size() > 0 ? "incomplete" : "pass";
    j["manifest"] = manifest("validity matrix", inv.seed.value_or(pbt::kDefaultSeed), std::nullopt);
    if (inv.inputEngineFamily)
        j["engine_family"] = familyJson(*inv.inputEngineFamily, inv.inputFamilyCounts, realisationJson(inv, score.value())["notes_sha256"].asString());
    return j;
}

// ---------------- catalog ----------------
Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

const char* kListProps = R"json(
    "metrics": {"type": "string", "minLength": 1, "maxLength": 65536, "description": "comma-separated metric ids or all (default all non-audio metrics)"},
    "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"},
    "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read, default main"})json";

const char* kManifestOut = R"json("manifest": {"type": "object", "required": ["schema", "command", "build", "seed", "relation_declarations_sha256", "metric_registry_size"], "properties": {"schema": {"type": "string"}, "command": {"type": "string"}, "build": {"type": "object"}, "seed": {"type": "string"}, "relation_declarations_sha256": {"type": "string"}, "metric_registry_size": {"type": "integer", "minimum": 0}}})json";

CatalogInfo metamorphicCatalog() {
    CatalogInfo c;
    c.params = schemaOf((std::string(R"json({"type": "object", "additionalProperties": false, "properties": {)json") + kListProps + R"json(,
        "relation": {"type": "string", "minLength": 1, "maxLength": 1024, "description": "comma-separated relation keys or all (default all; canary: transpose)"},
        "component": {"type": "string", "enum": ["metric", "canary"], "description": "metric (registered metrics, default) or canary (the harness self-check)"},
        "cases": {"type": "string", "minLength": 1, "maxLength": 6, "description": "generated cases per metric and relation, 1..10000, default 100"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing folder for counterexample files"},
        "overwrite": {"type": "boolean", "description": "replace existing counterexample files"},
        "max_seconds": {"type": "string", "minLength": 1, "maxLength": 6, "description": "MG-3066: time budget in whole seconds, 0..86400; checked before each metric and relation pair, pairs not started in time are skipped with reason time_budget and the outcome is incomplete"}}})json")
                            .c_str());
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "component", "outcome", "seed", "cases", "metrics", "relations", "runs",
        "skipped", "totals", "manifest"], "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.r6.validity_metamorphic.v1"]},
        "component": {"type": "string", "enum": ["metric", "canary"]}, "seed": {"type": "string"},
        "cases": {"type": "integer", "minimum": 1}, "metrics": {"type": "array", "items": {"type": "string"}}, "relations": {"type": "array", "items": {"type": "string"}},
        "outcome": {"type": "string", "enum": ["pass", "violations", "incomplete"]},
        "runs": {"type": "array", "items": {"type": "object", "required": ["schema", "metric", "relation", "cases", "violations", "counterexample_files"], "properties": {"schema": {"type": "string"}, "metric": {"type": "string"}, "relation": {"type": "string"}, "cases": {"type": "integer", "minimum": 0}, "violations": {"type": "integer", "minimum": 0}, "counterexample_files": {"type": "array", "items": {"type": "string"}}}}},
        "skipped": {"type": "array", "items": {"type": "object", "required": ["metric", "relation", "reason"], "properties": {"metric": {"type": "string"}, "relation": {"type": "string"}, "reason": {"type": "string"}}}},
        "totals": {"type": "object"},
        "time_budget": {"type": "object", "required": ["max_seconds", "stopped", "pairs_not_run"], "description": "MG-3066: only with --max-seconds", "properties": {"max_seconds": {"type": "integer", "minimum": 0}, "stopped": {"type": "boolean"}, "pairs_not_run": {"type": "integer", "minimum": 0}}}, )json") + kManifestOut + "}}")
                            .c_str());
    c.outcomes = {"pass", "violations", "incomplete"};
    c.sideEffect = "read";  // generated songs only; --out writes copies outside the project
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "metamorphic", "--component", "canary", "--out", "{outdir}", "--json"}, 0,
                   "harness self-check: the planted bug is found (outcome violations) and its counterexample written"},
                  {{"studio", "validity", "metamorphic", "--metrics", "harmony.scale_alignment", "--relation", "transpose", "--cases", "20", "--json"}, 0,
                   "one registered metric under transposition, 20 generated cases"},
                  {{"studio", "validity", "metamorphic", "--relation", "rotate", "--json"}, 2, "an unknown relation is refused with studio.usage.relation"},
                  {{"studio", "validity", "metamorphic", "--metrics", "harmony.scale_alignment", "--max-seconds", "0", "--json"}, 0,
                   "MG-3066: a zero time budget runs no pair; every pair is skipped with reason time_budget and the outcome is incomplete"}};
    return c;
}

CatalogInfo levelsCatalog() {
    CatalogInfo c;
    c.params = schemaOf((std::string(R"json({"type": "object", "additionalProperties": false, "properties": {)json") + kListProps + R"json(,
        "construct": {"type": "string", "minLength": 1, "maxLength": 1024, "description": "comma-separated construct names or all (default all)"},
        "levels": {"type": "string", "minLength": 1, "maxLength": 64, "description": "comma-separated levels 0..5 (default all)"},
        "summary": {"type": "string", "enum": ["rho"], "description": "MG-929: summarise recorded results (E43 song and metric rows) instead of planting; needs --recorded, no song"},
        "recorded": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "MG-929: list of recorded validity levels results {stratum, results [{song, seed, file, status}]}"},
        "stratum": {"type": "string", "minLength": 1, "maxLength": 64, "description": "MG-929: stratum label of the summary rows (default the list's, else main)"},
        "min_clusters": {"type": "string", "minLength": 1, "maxLength": 6, "description": "MG-929: validated minimum number of song clusters for intervals, integer >= 2 (default 12)"}}})json")
                            .c_str());
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "outcome"], "description": "the planting result, or with --summary rho the mg.studio.levels_summary/1 block (stratum, threshold, min_clusters, songs, metrics, controls, verdicts, void)", "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.r6.validity_levels.v1", "mg.studio.levels_summary/1"]},
        "stratum": {"type": "string"}, "threshold": {"type": "number"}, "min_clusters": {"type": "integer", "minimum": 2},
        "songs": {"type": "array", "items": {"type": "object"}}, "metrics": {"type": "array", "items": {"type": "object"}},
        "controls": {"type": "array", "items": {"type": "object"}}, "verdicts": {"type": "object"}, "void": {"type": "array", "items": {"type": "string"}},
        "seed": {"type": "string"}, "song_id": {"type": "string"}, "input_sha256": {"type": "string"},
        "columns": {"type": "array", "items": {"type": "string"}}, "levels": {"type": "array", "items": {"type": "integer", "minimum": 0, "maximum": 5}},
        "skipped": {"type": "array", "items": {"type": "object", "required": ["metric", "reason"], "properties": {"metric": {"type": "string"}, "reason": {"type": "string"}}}},
        "outcome": {"type": "string", "enum": ["pass", "violations", "incomplete", "summarised", "void"]},
        "pieces": {"type": "array", "items": {"type": "object", "required": ["construct", "level", "status", "label", "piece_sha256"], "properties": {"construct": {"type": "string"}, "level": {"type": "integer", "minimum": 0, "maximum": 5}, "status": {"type": "string", "enum": ["ok", "inconsistent", "inapplicable"]}, "label": {"type": "object"}, "piece_sha256": {"type": "string"}}}},
        "song": {"type": "object"}, )json") + kManifestOut + "}}")
                            .c_str());
    c.outcomes = {"pass", "violations", "incomplete", "summarised", "void"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "validity", "levels", "--input", "{song}", "--construct", "repetition", "--json"}, 0,
                   "the six repetition levels of the song with every non-audio metric value per piece"},
                  {{"studio", "validity", "levels", "--input", "{song}", "--levels", "6", "--json"}, 2, "a level outside 0..5 is refused with studio.usage.level"},
                  {{"studio", "validity", "levels", "--summary", "rho", "--recorded", "{outdir}/none.json", "--json"}, 3,
                   "MG-929: a recorded list that does not exist is studio.io.levels_summary"}};
    return c;
}

const char* kFamilyParam = R"json(,
    "engine_family": {"type": "string", "minLength": 1, "maxLength": 64, "description": "declared (the plan's engines), primary, alternate or contrast: the engine family the --input MGL plan is realised with (MG-897); another name is refused with studio.usage.engine_family"})json";
const char* kFamilyOut = R"json("engine_family": {"type": "object", "required": ["name", "engine_cells", "substituted", "kept_declared", "fallback", "authored_cells"], "properties": {"name": {"type": "string", "enum": ["declared", "primary", "alternate", "contrast"]}, "engine_cells": {"type": "integer", "minimum": 0}, "substituted": {"type": "integer", "minimum": 0}, "kept_declared": {"type": "integer", "minimum": 0}, "fallback": {"type": "integer", "minimum": 0}, "authored_cells": {"type": "integer", "minimum": 0}, "own_engine": {"type": "integer", "minimum": 0}, "notes_sha256": {"type": "string"}, "fallbacks": {"type": "array", "items": {"type": "object", "required": ["track", "section", "refusing_engine", "fallback_engine", "diagnostic", "family_pick"], "properties": {"track": {"type": "string"}, "section": {"type": "string"}, "refusing_engine": {"type": "string"}, "fallback_engine": {"type": "string"}, "diagnostic": {"type": "string"}, "family_pick": {"type": "boolean"}}}}}}, )json";

CatalogInfo matrixCatalog() {
    CatalogInfo c;
    c.params = schemaOf((std::string(R"json({"type": "object", "additionalProperties": false, "properties": {)json") + kListProps + kFamilyParam + "}}").c_str());
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "outcome", "song_id", "columns", "pieces", "song", "unknown", "skipped",
        "manifest"], "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.r6.validity_matrix.v1"]},
        "song_id": {"type": "string"}, "columns": {"type": "array", "items": {"type": "string"}}, "skipped": {"type": "array", "items": {"type": "object", "required": ["metric", "reason"], "properties": {"metric": {"type": "string"}, "reason": {"type": "string"}}}},
        "outcome": {"type": "string", "enum": ["pass", "incomplete"]},
        "pieces": {"type": "array", "items": {"type": "object", "required": ["piece", "piece_sha256"], "properties": {"piece": {"type": "string"}, "piece_sha256": {"type": "string"}}}},
        "song": {"type": "object"}, "unknown": {"type": "integer", "minimum": 0}, )json") + kFamilyOut + kManifestOut + "}}")
                            .c_str());
    c.outcomes = {"pass", "incomplete"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "validity", "matrix", "--input", "{song}", "--json"}, 0, "every non-audio registered metric value of the song head"},
                  {{"studio", "validity", "matrix", "--input", "{song}", "--engine-family", "contrast", "--json"}, 0,
                   "the metric values of the plan realised with the contrast engine family (MG-897), with its cell counts"}};
    return c;
}

}  // namespace

void setValidityElapsedForTest(std::function<double()> elapsedSeconds) { elapsedForTest() = std::move(elapsedSeconds); }

void addValidityCommands(Registry& r) {
    CommandRow m{"validity metamorphic", "metamorphic relation census of registered metrics (or --component canary, the harness self-check); no song needed",
                 nullptr, false, {0, 1, 2, 3, 4, 7}, cmdMetamorphic};
    m.catalog = metamorphicCatalog();
    m.songOptional = true;
    r.add(std::move(m));
    CommandRow l{"validity levels", "construct planting levels 0..5 of the song with metric values per piece and per song", nullptr, false,
                 {0, 1, 2, 3, 4, 5}, cmdLevels};
    l.catalog = levelsCatalog();
    l.songOptional = true;  // MG-929: --summary rho reads --recorded; without it the handler requires a song
    r.add(std::move(l));
    CommandRow x{"validity matrix", "registered metric values of the song head (per piece and per song)", nullptr, false, {0, 1, 2, 3, 4, 5},
                 cmdMatrix};
    x.catalog = matrixCatalog();
    r.add(std::move(x));
}

}  // namespace mg::studio
