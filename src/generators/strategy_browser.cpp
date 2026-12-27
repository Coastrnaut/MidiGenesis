// MG-256 generator browsing and preview. See midigenesis/generators/strategy_browser.h.
#include "midigenesis/generators/strategy_browser.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <sstream>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
Error pinsErr(const std::string& code, const std::string& msg) { return Error{"pins." + code, msg}; }
}  // namespace

std::vector<StrategyInfo> findStrategies(const GeneratorRegistry& reg, const StrategyQuery& q) {
    std::vector<std::string> words;
    std::istringstream ss(lower(q.text));
    for (std::string w; ss >> w;) words.push_back(w);
    std::vector<StrategyInfo> out;
    for (const auto& s : reg.list(true)) {
        if (!q.includeDisabled && !reg.enabled(s.id)) continue;
        if (!q.category.empty() && s.category != q.category) continue;
        if (q.role && std::find(s.roles.begin(), s.roles.end(), *q.role) == s.roles.end()) continue;
        if (q.seedPolicy && s.seedPolicy != *q.seedPolicy) continue;
        if (!words.empty()) {
            const std::string hay = lower(s.id + "\n" + s.name + "\n" + s.category + "\n" + s.description + "\n" + s.provenance);
            bool all = true;
            for (const auto& w : words) all = all && hay.find(w) != std::string::npos;
            if (!all) continue;
        }
        out.push_back(s);
    }
    std::sort(out.begin(), out.end(), [](const StrategyInfo& a, const StrategyInfo& b) { return a.id < b.id; });
    return out;
}

std::vector<std::string> strategyCategories(const GeneratorRegistry& reg) {
    std::set<std::string> s;
    for (const auto& i : reg.list(true)) s.insert(i.category);
    return {s.begin(), s.end()};
}

Result<SeedPolicy> parseSeedPolicy(const std::string& name) {
    if (name == "open") return SeedPolicy::Open;
    if (name == "limited") return SeedPolicy::Limited;
    if (name == "independent") return SeedPolicy::Independent;
    return Result<SeedPolicy>::fail("browser.bad_seed_policy", "seed policy must be open, limited or independent");
}

Result<Pipeline> previewPipeline(const PreviewRequest& r, const GeneratorRegistry& reg) {
    Pipeline p;
    p.seed = r.seed;
    p.startBar = r.startBar;
    p.bars = r.bars;
    PipelineStage s;
    s.id = kPreviewStage;
    s.op = "generate";
    s.strategy = r.strategy;
    s.role = r.role;
    s.params = r.params;
    TrackRole role = r.role.value_or(TrackRole::Lead);
    if (!r.role) {
        auto info = reg.info(r.strategy);
        if (info && !info.value().roles.empty()) role = info.value().roles.front();
    }
    p.stages.push_back(s);
    p.outputs.push_back({kPreviewStage, role, 0});
    if (auto st = validatePipeline(p, reg); !st) return Result<Pipeline>(st.error());
    return p;
}

Result<StrategyPreview> previewStrategy(const PreviewRequest& r, const Context& ctx, const GeneratorRegistry& reg) {
    using R = Result<StrategyPreview>;
    auto p = previewPipeline(r, reg);
    if (!p) return R(p.error());
    auto res = runPipeline(p.value(), ctx, reg);
    if (!res) return R(res.error());
    StrategyPreview out;
    out.request = r;
    out.pipeline = p.value();
    out.result = res.value();
    const PipelineLayer* layer = out.result.layer(kPreviewStage);
    out.notes = layer->notes;
    out.role = layer->role;
    out.type = layer->type;
    out.fingerprint = catalogFingerprint(out.notes);
    return out;
}

// MG-3024: the strategy response (see the header).
std::string strategyResponseVerdict(const std::vector<ResponseLine>& lines) {
    bool failed = false;
    for (const auto& l : lines) {
        if (l.outcome == "changed") return "responsive";
        if (l.outcome == "failed") failed = true;
    }
    return failed ? "unknown" : "flat";
}

Result<StrategyResponse> strategyResponse(const std::string& id, const Context& ctx, int bars, const GeneratorRegistry& reg) {
    using R = Result<StrategyResponse>;
    PreviewRequest base;
    base.strategy = id;
    base.bars = bars;
    if (auto p = previewPipeline(base, reg); !p) return R(p.error());  // unknown or disabled id, bad bars: refused
    auto info = reg.info(id);
    if (!info) return R(info.error());
    StrategyResponse out;
    out.strategy = id;
    out.version = info.value().version;
    out.bars = bars;
    auto def = previewStrategy(base, ctx, reg);
    if (!def) {  // the default run itself fails on the fixture: one failed line, verdict unknown (FR-004, FR-005)
        out.role = info.value().roles.empty() ? TrackRole::Lead : info.value().roles.front();
        ResponseLine line;
        line.name = "default";
        line.outcome = "failed";
        line.code = def.error().code;
        out.lines.push_back(line);
        out.verdict = strategyResponseVerdict(out.lines);
        return out;
    }
    out.role = def.value().role;
    // One run against the default run: "changed", "unchanged" or the failure's code.
    const auto compare = [&](const PreviewRequest& r, ResponseLine& line) {
        if (line.outcome == "failed" || line.outcome == "changed") return;
        auto run = previewStrategy(r, ctx, reg);
        if (!run) {
            line.outcome = "failed";
            line.code = run.error().code;
        } else if (run.value().fingerprint != def.value().fingerprint) {
            line.outcome = "changed";
        }
    };
    for (const ParamSpec& p : info.value().params) {
        ResponseLine line;
        line.name = p.name;
        const auto value = [&](double v) { return p.integer ? std::round(v) : v; };
        if (p.optIn) line.tried = {value(p.max)};
        else if (p.min == p.max) line.tried = {};
        else line.tried = {value(p.min), value(p.max)};
        line.tried.erase(std::remove(line.tried.begin(), line.tried.end(), p.def), line.tried.end());
        if (line.tried.empty()) {
            line.outcome = "single_value";
            out.lines.push_back(line);
            continue;
        }
        line.outcome = "unchanged";
        for (double v : line.tried) {
            PreviewRequest r = base;
            r.params[p.name] = v;
            compare(r, line);
        }
        out.lines.push_back(line);
    }
    ResponseLine seed;
    seed.name = "seed";
    seed.tried = {2, 3, 4};
    if (info.value().seedPolicy == SeedPolicy::Independent) {
        seed.outcome = "by_design";
    } else {
        seed.outcome = "unchanged";
        for (std::uint64_t k : {2u, 3u, 4u}) {
            PreviewRequest r = base;
            r.seed = k;
            compare(r, seed);
        }
    }
    out.lines.push_back(seed);
    out.verdict = strategyResponseVerdict(out.lines);
    return out;
}

Json strategyResponseJson(const StrategyResponse& r) {
    Json j = Json::object();
    j["schema"] = kStrategyResponseSchema;
    j["strategy"] = r.strategy;
    j["version"] = r.version;
    j["role"] = roleName(r.role);
    j["bars"] = r.bars;
    j["start_bar"] = 0;
    j["verdict"] = r.verdict;
    Json lines = Json::array();
    for (const auto& l : r.lines) {
        Json x = Json::object();
        x["name"] = l.name;
        Json tried = Json::array();
        for (double v : l.tried) tried.push(v == std::floor(v) && std::abs(v) < 1e15 ? Json(static_cast<std::int64_t>(v)) : Json(v));
        x["tried"] = tried;
        x["outcome"] = l.outcome;
        if (!l.code.empty()) x["code"] = l.code;
        lines.push(x);
    }
    j["lines"] = lines;
    return j;
}

Status validateStrategyResponse(const StrategyResponse& r, const GeneratorRegistry& reg) {
    auto fresh = strategyResponse(r.strategy, catalogFixtureContext(), r.bars, reg);
    if (!fresh) return fresh.error();
    const StrategyResponse& f = fresh.value();
    if (r.verdict != f.verdict) return Status::fail("response.mismatch", r.strategy + ": verdict " + r.verdict + ", measured " + f.verdict);
    if (r.lines.size() != f.lines.size())
        return Status::fail("response.mismatch", r.strategy + ": " + std::to_string(r.lines.size()) + " line(s), measured " + std::to_string(f.lines.size()));
    for (std::size_t i = 0; i < f.lines.size(); ++i)
        if (!(r.lines[i] == f.lines[i]))
            return Status::fail("response.mismatch", r.strategy + ": line " + f.lines[i].name + " is " + r.lines[i].name + " " + r.lines[i].outcome + ", measured " + f.lines[i].outcome);
    if (r.role != f.role || r.version != f.version) return Status::fail("response.mismatch", r.strategy + ": role or version differs");
    return okStatus();
}

Composition previewComposition(const StrategyPreview& p, const Composition& base) {
    Composition c;
    c.title = "Preview " + p.request.strategy;
    c.timeMap = base.timeMap;
    c.key = base.key;
    c.keyChanges = base.keyChanges;
    c.chords = base.chords;
    c.sections = base.sections;
    c.seed = p.request.seed;
    c.metadata["preview.strategy"] = p.request.strategy;
    c.metadata["preview.seed"] = std::to_string(p.request.seed);
    c.metadata["preview.fingerprint"] = p.fingerprint;
    Track t;
    t.id = c.allocateId();
    t.name = p.request.strategy;
    t.role = p.role;
    t.engine = p.request.strategy;
    const bool perc = p.type == LayerType::Percussion;
    t.channel = perc ? kPercussionChannel : 0;
    t.program = perc ? 0 : theory::defaultInstrumentFor(p.role).program;
    for (auto n : p.notes) { n.id = c.allocateId(); t.notes.push_back(n); }
    t.sortEvents();
    c.tracks.push_back(std::move(t));
    return c;
}

Result<std::map<std::string, std::uint64_t>> parsePins(const Json& doc, const GeneratorRegistry& reg) {
    using R = Result<std::map<std::string, std::uint64_t>>;
    if (!doc.isObject() || doc["schema"].asString() != kPinsSchema) return R(pinsErr("bad_schema", std::string("pins schema must be '") + kPinsSchema + "'"));
    if (!doc["version"].isInt() || doc["version"].asInt() != 1) return R(pinsErr("bad_version", "unsupported pins version (expected 1)"));
    for (const auto& [k, v] : doc.asObject())
        if (k != "schema" && k != "version" && k != "pins") return R(pinsErr("unknown_key", "unknown key '" + k + "'"));
    if (!doc["pins"].isObject()) return R(pinsErr("bad_schema", "'pins' must be an object of strategy id to seed"));
    std::map<std::string, std::uint64_t> out;
    for (const auto& [id, v] : doc["pins"].asObject()) {
        if (!reg.contains(id)) return R(pinsErr("unknown_strategy", "unknown strategy '" + id + "'"));
        if (!v.isInt() || v.asInt() < 0) return R(pinsErr("bad_seed", "seed of '" + id + "' must be a non-negative integer"));
        out[id] = static_cast<std::uint64_t>(v.asInt());
    }
    return out;
}

Result<std::map<std::string, std::uint64_t>> parsePinsText(std::string_view text, const GeneratorRegistry& reg) {
    Json::Limits lim;
    lim.maxBytes = 256 * 1024;
    lim.maxDepth = 8;
    lim.maxElements = 10000;
    auto j = Json::parse(text, lim);
    if (!j) return Result<std::map<std::string, std::uint64_t>>(pinsErr("bad_json", "pins file is not valid JSON: " + j.error().message));
    return parsePins(j.value(), reg);
}

Json pinsJson(const std::map<std::string, std::uint64_t>& pins) {
    Json j = Json::object();
    j["schema"] = kPinsSchema;
    j["version"] = 1;
    Json p = Json::object();
    for (const auto& [k, v] : pins) p[k] = v;
    j["pins"] = p;
    return j;
}

}  // namespace mg::gen
