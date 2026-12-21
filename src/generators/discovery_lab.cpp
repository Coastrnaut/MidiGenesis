// MG-255 generator discovery lab. See midigenesis/generators/discovery_lab.h for the contract.
#include "midigenesis/generators/discovery_lab.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/generators/semantic_diversity.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
Error err(const std::string& code, const std::string& msg) { return Error{"lab." + code, msg}; }

const std::set<std::string>& codeKeys() {
    static const std::set<std::string> k = {"code", "script", "command", "exec", "shell", "plugin", "url", "endpoint"};
    return k;
}
// Code-like keys anywhere in a document are refused before anything else is read.
Status scanCodeKeys(const Json& j, const std::string& where) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            std::string lower = k;
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (codeKeys().count(lower)) return err("code_field", where + ": key '" + k + "' is not accepted (lab inputs are data only; no code, commands or endpoints)");
            if (auto st = scanCodeKeys(v, where + "." + k); !st) return st;
        }
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (auto st = scanCodeKeys(v, where); !st) return st;
    }
    return okStatus();
}
Status closedKeys(const Json& j, const std::set<std::string>& allowed, const std::string& where) {
    for (const auto& [k, v] : j.asObject())
        if (!allowed.count(k)) return err("unknown_key", where + ": unknown key '" + k + "'");
    return okStatus();
}
bool validId(const std::string& id) {
    if (id.empty() || id.size() > 32) return false;
    for (char c : id) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}
Result<std::string> text(const Json& j, const char* key, const std::string& where, std::size_t maxLen = 400) {
    if (!j[key].isString() || j[key].asString().empty() || j[key].asString().size() > maxLen)
        return err("bad_brief", where + ": '" + key + "' must be a non-empty string of at most " + std::to_string(maxLen) + " characters");
    return j[key].asString();
}
std::optional<std::int64_t> integer(const Json& v) {
    if (!v.isNumber()) return std::nullopt;
    const double d = v.asDouble();
    if (!std::isfinite(d) || d != std::floor(d) || std::fabs(d) > 9.0e15) return std::nullopt;
    return static_cast<std::int64_t>(d);
}

const analysis::CalibrationProfile* calibration() {
    static const std::optional<analysis::CalibrationProfile> p = []() -> std::optional<analysis::CalibrationProfile> {
        auto r = analysis::calibrateMetrics(analysis::syntheticCalibrationSet());
        if (!r) return std::nullopt;
        return r.value();
    }();
    return p ? &*p : nullptr;
}

Result<LabTarget> explicitTarget(const Json& t, double weight) {
    if (!t["metric"].isString()) return err("bad_target", "target needs a 'metric'");
    const std::string id = t["metric"].asString();
    const analysis::MetricSpec* spec = analysis::findMetricSpec(id);
    if (!spec) return err("unknown_metric", "metric '" + id + "' is not registered");
    if (spec->family == "audio") return err("not_symbolic", "metric '" + id + "' is an audio preview descriptor, not a symbolic metric");
    if (!t["low"].isNumber() || !t["high"].isNumber()) return err("bad_target", "target '" + id + "' needs numeric 'low' and 'high'");
    const double lo = t["low"].asDouble(), hi = t["high"].asDouble();
    if (!std::isfinite(lo) || !std::isfinite(hi) || lo < 0.0 || hi > 1.0 || lo > hi) return err("bad_target", "target '" + id + "' needs 0 <= low <= high <= 1");
    return LabTarget{id, lo, hi, weight, "explicit"};
}
}  // namespace

std::string candidateStatusName(CandidateStatus s) {
    switch (s) {
        case CandidateStatus::Refused: return "refused";
        case CandidateStatus::Invalid: return "invalid";
        case CandidateStatus::Unstable: return "unstable";
        default: return "valid";
    }
}

const LabCandidate* LabReport::candidate(const std::string& id) const {
    for (const auto& c : candidates) {
        if (c.id == id) return &c;
        for (const auto& s : c.sameNotes) if (s.id == id) return &c;
    }
    return nullptr;
}

// ---------------- brief ----------------
Result<LabBrief> parseLabBrief(const Json& doc) {
    using R = Result<LabBrief>;
    if (!doc.isObject() || doc["schema"].asString() != kLabBriefSchema) return R(err("bad_schema", std::string("document schema must be '") + kLabBriefSchema + "'"));
    if (!doc["version"].isInt() || doc["version"].asInt() != kLabVersion) return R(err("bad_version", "unsupported brief version (expected 1)"));
    if (auto st = scanCodeKeys(doc, "brief"); !st) return R(st.error());
    if (auto st = closedKeys(doc, {"schema", "version", "id", "question", "hypothesis", "author", "seed", "bars", "targets", "space", "budget", "factor"}, "brief"); !st) return R(st.error());
    LabBrief b;
    if (!doc["id"].isString() || !validId(doc["id"].asString())) return R(err("bad_id", "brief id must match [a-z0-9_]{1,32}"));
    b.id = doc["id"].asString();
    for (auto [key, dst] : {std::pair{"question", &b.question}, std::pair{"hypothesis", &b.hypothesis}, std::pair{"author", &b.author}}) {
        auto t = text(doc, key, "brief '" + b.id + "'");
        if (!t) return R(t.error());
        *dst = t.value();
    }
    if (doc.contains("seed")) {
        auto s = integer(doc["seed"]);
        if (!s || *s < 0) return R(err("bad_brief", "'seed' must be a non-negative integer"));
        b.seed = static_cast<std::uint64_t>(*s);
    }
    if (doc.contains("bars")) {
        auto v = integer(doc["bars"]);
        if (!v || *v < 1 || *v > kLabMaxBars) return R(err("bad_bars", "'bars' must be 1..16"));
        b.bars = static_cast<int>(*v);
    }
    if (doc.contains("budget")) {
        auto v = integer(doc["budget"]);
        if (!v || *v < 1 || *v > kLabMaxBudget) return R(err("budget", "'budget' must be 1..256 evaluations"));
        b.budget = static_cast<int>(*v);
    }
    if (doc.contains("factor")) {  // MG-2138
        b.factor = doc["factor"].asString();
        const bool ok = !b.factor.empty() && b.factor.size() <= 64 && std::all_of(b.factor.begin(), b.factor.end(), [](char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_';
        });
        if (!ok) return R(err("bad_brief", "'factor' must be a parameter name (1 to 64 characters: a-z, 0-9, _)"));
    }
    // Targets.
    if (!doc["targets"].isArray() || doc["targets"].asArray().empty()) return R(err("bad_target", "at least one target is required"));
    if (doc["targets"].asArray().size() > kLabMaxTargets) return R(err("too_many_targets", "at most 6 targets"));
    for (const auto& t : doc["targets"].asArray()) {
        if (!t.isObject()) return R(err("bad_target", "every target must be an object"));
        double weight = 1.0;
        if (t.contains("weight")) {
            if (!t["weight"].isNumber() || !(t["weight"].asDouble() > 0.0) || !std::isfinite(t["weight"].asDouble())) return R(err("bad_target", "'weight' must be > 0"));
            weight = t["weight"].asDouble();
        }
        if (t.contains("calibratedStyle")) {
            if (auto st = closedKeys(t, {"calibratedStyle", "metrics", "weight"}, "target"); !st) return R(st.error());
            if (!t["calibratedStyle"].isString() || !t["metrics"].isArray() || t["metrics"].asArray().empty()) return R(err("bad_target", "a calibrated target needs 'calibratedStyle' and a non-empty 'metrics' list"));
            const std::string style = t["calibratedStyle"].asString();
            for (const auto& m : t["metrics"].asArray()) {
                if (!m.isString()) return R(err("bad_target", "calibrated metrics must be metric ids"));
                const analysis::MetricSpec* spec = analysis::findMetricSpec(m.asString());
                if (!spec) return R(err("unknown_metric", "metric '" + m.asString() + "' is not registered"));
                if (spec->family == "audio") return R(err("not_symbolic", "metric '" + m.asString() + "' is not symbolic"));
                const analysis::CalibrationProfile* p = calibration();
                const analysis::TargetDistribution* td = p ? analysis::findTarget(*p, style, m.asString()) : nullptr;
                if (!td || !td->sufficient)
                    return R(err("insufficient_calibration", "no sufficient MG-273 calibrated band for style '" + style + "' and metric '" + m.asString() + "'"));
                b.targets.push_back({m.asString(), td->low, td->high, weight, "calibrated:" + style});
            }
        } else {
            if (auto st = closedKeys(t, {"metric", "low", "high", "weight"}, "target"); !st) return R(st.error());
            auto e = explicitTarget(t, weight);
            if (!e) return R(e.error());
            b.targets.push_back(e.value());
        }
    }
    if (b.targets.size() > kLabMaxTargets) return R(err("too_many_targets", "at most 6 targets after expanding calibrated entries"));
    // Space.
    const Json& sp = doc["space"];
    if (!sp.isObject()) return R(err("bad_brief", "'space' must be an object"));
    if (auto st = closedKeys(sp, {"strategies", "category", "role", "maxStrategies", "samples", "seeds"}, "space"); !st) return R(st.error());
    if (sp.contains("strategies")) {
        if (!sp["strategies"].isArray()) return R(err("bad_brief", "'space.strategies' must be an array of ids"));
        for (const auto& s : sp["strategies"].asArray()) {
            if (!s.isString()) return R(err("bad_brief", "'space.strategies' must be an array of ids"));
            b.space.strategies.push_back(s.asString());
        }
        if (b.space.strategies.size() > static_cast<std::size_t>(kLabMaxStrategies)) return R(err("too_many_strategies", "at most 32 strategies"));
    }
    if (sp.contains("category")) {
        if (!sp["category"].isString()) return R(err("bad_brief", "'space.category' must be a string"));
        b.space.category = sp["category"].asString();
    }
    if (sp.contains("role")) {
        auto r = sp["role"].isString() ? roleFromName(sp["role"].asString()) : Result<TrackRole>::fail("x", "x");
        if (!r) return R(err("bad_brief", "'space.role' must be a role name"));
        b.space.role = r.value();
    }
    if (b.space.strategies.empty() && b.space.category.empty() && !b.space.role) return R(err("bad_brief", "the space needs strategies, a category or a role"));
    if (sp.contains("maxStrategies")) {
        auto v = integer(sp["maxStrategies"]);
        if (!v || *v < 1) return R(err("bad_brief", "'space.maxStrategies' must be >= 1"));
        if (*v > kLabMaxStrategies) return R(err("too_many_strategies", "at most 32 strategies"));
        b.space.maxStrategies = static_cast<int>(*v);
    }
    if (sp.contains("samples")) {
        auto v = integer(sp["samples"]);
        if (!v || *v < 1) return R(err("bad_brief", "'space.samples' must be >= 1"));
        if (*v > kLabMaxSamples) return R(err("too_many_samples", "at most 8 parameter samples per strategy"));
        b.space.samples = static_cast<int>(*v);
    }
    if (!sp["seeds"].isArray() || sp["seeds"].asArray().empty()) return R(err("bad_brief", "'space.seeds' must list 1..8 seeds"));
    if (sp["seeds"].asArray().size() > kLabMaxSeeds) return R(err("too_many_seeds", "at most 8 seeds"));
    for (const auto& s : sp["seeds"].asArray()) {
        auto v = integer(s);
        if (!v || *v < 0) return R(err("bad_brief", "seeds must be non-negative integers"));
        b.space.seeds.push_back(static_cast<std::uint64_t>(*v));
    }
    return b;
}

Result<LabBrief> parseLabBriefText(std::string_view t) {
    Json::Limits lim;
    lim.maxBytes = 256 * 1024;
    lim.maxDepth = 16;
    lim.maxElements = 20000;
    auto j = Json::parse(t, lim);
    if (!j) return Result<LabBrief>(err("bad_json", "brief is not valid JSON: " + j.error().message));
    return parseLabBrief(j.value());
}

// ---------------- cycle ----------------
bool shortlistAdmits(const SemanticDescriptor& d, const std::vector<SemanticDescriptor>& kept, double threshold, double* nearest) {
    double best = 1.0;
    for (const auto& o : kept) best = std::min(best, semanticDistance(d, o));
    if (nearest) *nearest = best;
    return kept.empty() || best >= threshold;
}

StrategyInput labCandidateInput(const StrategyInfo& info, TrackRole role, int bars, const std::map<std::string, double>& params) {
    StrategyInfo tmp = info;
    tmp.roles = {role};
    StrategyInput in = catalogFixtureInput(tmp);
    in.bars = bars;
    in.params = params;
    return in;
}

LabBandScope labBandScope(const std::string& origin, std::optional<TrackRole> material) {
    LabBandScope out;
    out.scope = origin.rfind("calibrated:", 0) == 0 ? "whole_piece" : "as_stated";
    out.warn = out.scope == "whole_piece" && material.has_value();
    return out;
}

namespace {
struct Pick { std::string strategy; StrategyInfo info; TrackRole role; };

// MG-1265: raw units and scale of a target's metric from the registry ("semitones"; formula "min(1, raw / N)").
void annotateRaw(LabTarget& t) {
    const analysis::MetricSpec* spec = analysis::findMetricSpec(t.metric);
    if (!spec || spec->units.rfind("semitones", 0) != 0) return;
    t.units = spec->units;
    const std::string key = "min(1, raw / ";
    const auto at = spec->formula.find(key);
    if (at == std::string::npos) return;
    const double n = std::atof(spec->formula.c_str() + at + key.size());
    if (n > 0.0 && std::isfinite(n)) t.rawScale = n;
}

Result<std::vector<Pick>> resolveSpace(const LabBrief& b, const GeneratorRegistry& reg) {
    using R = Result<std::vector<Pick>>;
    std::vector<StrategyInfo> pool;
    if (!b.space.strategies.empty()) {
        for (const auto& id : b.space.strategies) {
            auto info = reg.info(id);
            if (!info) return R(err("unknown_strategy", "unknown strategy '" + id + "'"));
            if (!reg.enabled(id)) return R(err("disabled_strategy", "strategy '" + id + "' is disabled"));
            pool.push_back(info.value());
        }
    } else {
        for (const auto& s : reg.list(false)) pool.push_back(s);
    }
    std::vector<Pick> out;
    std::set<std::string> seen;
    for (const auto& s : pool) {
        if (!seen.insert(s.id).second) continue;
        if (!b.space.category.empty() && s.category != b.space.category) {
            if (!b.space.strategies.empty()) return R(err("role_mismatch", "strategy '" + s.id + "' is not in category '" + b.space.category + "'"));
            continue;
        }
        const bool supports = !b.space.role || std::find(s.roles.begin(), s.roles.end(), *b.space.role) != s.roles.end();
        if (!supports) {
            if (!b.space.strategies.empty()) return R(err("role_mismatch", "strategy '" + s.id + "' does not support role '" + roleName(*b.space.role) + "'"));
            continue;
        }
        out.push_back({s.id, s, b.space.role.value_or(s.roles.empty() ? TrackRole::Lead : s.roles.front())});
    }
    std::sort(out.begin(), out.end(), [](const Pick& x, const Pick& y) { return x.strategy < y.strategy; });
    if (out.size() > static_cast<std::size_t>(b.space.maxStrategies)) out.resize(static_cast<std::size_t>(b.space.maxStrategies));
    if (out.empty()) return R(err("empty_space", "no registered, enabled strategy matches the search space"));
    return out;
}

std::map<std::string, double> sampleParams(const LabBrief& b, const StrategyInfo& info, int k) {
    std::map<std::string, double> p;
    for (const auto& s : info.params) if (!s.optIn) p[s.name] = s.def;  // opt-in switches keep their default (MG-621)
    if (k == 0) return p;
    RandomStream rng = RandomStream(b.seed).substream("lab:" + b.id + ":" + info.id + ":" + std::to_string(k));
    for (const auto& s : info.params) {
        if (s.optIn) continue;
        double v = s.min + rng.uniform() * (s.max - s.min);
        const bool integral = s.min == std::floor(s.min) && s.max == std::floor(s.max) && s.def == std::floor(s.def);
        if (integral) v = std::clamp(std::round(v), s.min, s.max);
        p[s.name] = v;
    }
    return p;
}

Composition labComposition(const std::vector<Note>& notes, TrackRole role, int bars) {
    const Context ctx = catalogFixtureContext();
    Composition c;
    c.title = "lab candidate";
    c.timeMap = ctx.timeMap;
    c.key = ctx.key;
    const Tick end = ctx.timeMap.barToTick(bars);
    for (const auto& ch : ctx.chords)
        if (ch.start < end) c.chords.push_back(ch);
    c.sections = {{"lab", "custom", 0, bars, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = roleName(role);
    t.role = role;
    const bool perc = role == TrackRole::Drums || role == TrackRole::Percussion;
    t.channel = perc ? kPercussionChannel : 0;
    t.program = perc ? 0 : theory::defaultInstrumentFor(role).program;
    for (auto n : notes) { n.id = c.allocateId(); t.notes.push_back(n); }
    t.sortEvents();
    c.tracks.push_back(std::move(t));
    return c;
}

std::string validity(const std::vector<Note>& notes, Tick end) {
    for (const auto& n : notes) {
        if (n.duration <= 0) return "note with non-positive duration";
        if (n.pitch < 0 || n.pitch > 127) return "pitch outside 0..127";
        if (n.velocity < 1 || n.velocity > 127) return "velocity outside 1..127";
        if (n.start < 0 || n.end() > end) return "note outside the span";
    }
    return {};
}
}  // namespace

Result<LabReport> runLabCycle(const LabBrief& b, const GeneratorRegistry& reg) {
    using R = Result<LabReport>;
    auto picks = resolveSpace(b, reg);
    if (!picks) return R(picks.error());
    LabReport rep;
    rep.brief = b.id; rep.question = b.question; rep.hypothesis = b.hypothesis; rep.author = b.author;
    rep.seed = b.seed; rep.bars = b.bars; rep.budget = b.budget; rep.targets = b.targets;
    rep.strategies = picks.value().size();
    // MG-1272: the material is always one track of one role; the roles are the space role or the picks' roles.
    std::set<TrackRole> roles;
    for (const auto& pick : picks.value()) roles.insert(pick.role);
    for (auto& t : rep.targets) {
        annotateRaw(t);
        const LabBandScope sc = labBandScope(t.origin, roles.empty() ? std::nullopt : std::optional<TrackRole>(*roles.begin()));
        t.scope = sc.scope;
        if (sc.warn)
            for (TrackRole role : roles) rep.scopeWarnings.push_back({t.metric, t.origin, t.scope, role});
    }
    std::vector<analysis::Objective> objectives;
    for (const auto& t : b.targets) objectives.push_back({t.metric, analysis::ObjectiveSense::Target, t.weight, t.low, t.high});
    const Context ctx = catalogFixtureContext();
    const Tick end = ctx.timeMap.barToTick(b.bars);
    std::vector<std::vector<Note>> material;  // per candidate (valid ones only are used)
    std::vector<analysis::RankCandidate> rankIn;
    std::vector<std::size_t> rankIndex;  // rankIn position -> candidate index
    std::size_t enumerated = 0;          // generated combinations, skipped duplicates included (ids and budget)
    for (const auto& pick : picks.value()) {
        const bool sampled = std::any_of(pick.info.params.begin(), pick.info.params.end(), [](const ParamSpec& s) { return !s.optIn; });
        const int samples = sampled ? b.space.samples : 1;  // no (non-opt-in) parameters: defaults only
        // MG-1262: does the seed change the notes with default parameters (seeds 1 and 2)?
        rep.seedSensitivity[pick.strategy] = measureSeedSensitivity(reg, pick.strategy, labCandidateInput(pick.info, pick.role, b.bars, sampleParams(b, pick.info, 0)));
        for (int k = 0; k < samples; ++k) {
            const auto params = sampleParams(b, pick.info, k);
            for (std::uint64_t seed : b.space.seeds) {
                ++rep.combinations;
                if (enumerated >= static_cast<std::size_t>(b.budget)) continue;
                LabCandidate c;
                char idbuf[32];  // room for any size_t
                std::snprintf(idbuf, sizeof idbuf, "%03zu", enumerated);
                c.id = b.id + "-" + idbuf;
                c.strategy = pick.strategy;
                c.version = pick.info.version;
                c.role = pick.role;
                c.params = params;
                c.seed = seed;
                c.sample = k;
                ++enumerated;
                const StrategyInput in = labCandidateInput(pick.info, pick.role, b.bars, params);
                auto first = reg.run(pick.strategy, in, RandomStream(seed));
                std::vector<Note> notes;
                if (!first) {
                    c.status = CandidateStatus::Refused;
                    c.reason = first.error().code;
                    ++rep.refused;
                } else {
                    notes = first.value();
                    c.fingerprint = catalogFingerprint(notes);
                    c.notes = notes.size();
                    auto second = reg.run(pick.strategy, in, RandomStream(seed));
                    const std::string bad = validity(notes, end);
                    if (!second || catalogFingerprint(second.value()) != c.fingerprint) {
                        c.status = CandidateStatus::Unstable;
                        c.reason = "a second run with the same input and seed differed";
                        ++rep.unstable;
                    } else if (!bad.empty()) {
                        c.status = CandidateStatus::Invalid;
                        c.reason = bad;
                        ++rep.invalid;
                    } else if (c.strategy.empty() || c.version < 1 || c.params.size() != static_cast<std::size_t>(std::count_if(pick.info.params.begin(), pick.info.params.end(), [](const ParamSpec& s) { return !s.optIn; })) || c.fingerprint.empty()) {
                        c.status = CandidateStatus::Invalid;
                        c.reason = "incomplete provenance";
                        ++rep.invalid;
                    }
                }
                if (c.status == CandidateStatus::Valid) {
                    // MG-2138: the same strategy, role and values with another seed gave the same notes: listed once.
                    auto same = std::find_if(rep.candidates.begin(), rep.candidates.end(), [&](const LabCandidate& o) {
                        return o.status == CandidateStatus::Valid && o.strategy == c.strategy && o.role == c.role && o.params == c.params &&
                               o.seed != c.seed && o.fingerprint == c.fingerprint;
                    });
                    if (same != rep.candidates.end()) {
                        same->sameNotes.push_back({c.id, c.seed});
                        ++rep.duplicates;
                        continue;
                    }
                    ++rep.valid;
                    const auto metrics = analysis::computeSymbolicMetrics(labComposition(notes, pick.role, b.bars));
                    analysis::RankCandidate rc;
                    rc.id = c.id;
                    for (std::size_t t = 0; t < b.targets.size(); ++t) {
                        const analysis::MetricValue* mv = nullptr;
                        for (const auto& m : metrics) if (m.id == b.targets[t].metric) { mv = &m; break; }
                        c.metricValues.push_back(mv && !mv->unknown ? std::optional<double>(mv->value) : std::nullopt);
                        c.objectiveValues.push_back(analysis::objectiveValue(objectives[t], mv));
                        c.rawValues.push_back(mv && !mv->unknown ? std::optional<double>(mv->raw) : std::nullopt);
                        if (mv) rc.metrics.push_back(*mv);
                    }
                    c.insideAll = std::all_of(c.objectiveValues.begin(), c.objectiveValues.end(), [](const std::optional<double>& v) { return v && *v == 1.0; });
                    rep.successful = rep.successful || c.insideAll;
                    rankIn.push_back(std::move(rc));
                    rankIndex.push_back(rep.candidates.size());
                }
                material.push_back(std::move(notes));
                rep.candidates.push_back(std::move(c));
            }
        }
    }
    rep.evaluated = enumerated - rep.duplicates;
    rep.notEvaluated = rep.combinations - enumerated;
    // MG-2138: a band with one score for all candidates has no influence on their order.
    for (std::size_t t = 0; t < b.targets.size(); ++t) {
        std::vector<double> scores;
        for (const auto& c : rep.candidates)
            if (t < c.objectiveValues.size() && c.objectiveValues[t]) scores.push_back(*c.objectiveValues[t]);
        if (scores.size() < 2 || std::any_of(scores.begin(), scores.end(), [&](double s) { return s != scores.front(); })) continue;
        rep.bandWarnings.push_back({b.targets[t].metric, b.targets[t].low, b.targets[t].high, scores.size(), scores.front()});
    }
    // MG-2138: the factor must change within one strategy; otherwise the strategy changed with it.
    if (!b.factor.empty()) {
        std::map<std::string, std::set<double>> values;
        for (const auto& c : rep.candidates) {
            const auto it = c.params.find(b.factor);
            if (c.status == CandidateStatus::Valid && it != c.params.end()) values[c.strategy].insert(it->second);
        }
        const bool known = std::any_of(picks.value().begin(), picks.value().end(), [&](const Pick& pick) {
            return std::any_of(pick.info.params.begin(), pick.info.params.end(), [&](const ParamSpec& s) { return s.name == b.factor; });
        });
        const bool varied = std::any_of(values.begin(), values.end(), [](const auto& v) { return v.second.size() > 1; });
        if (!varied) rep.factorWarning = LabReport::FactorWarning{b.factor, known ? "unvaried" : "not_a_parameter"};
    }
    // Two candidates of one strategy and role share a seed when one of them ran, or stands for, a seed of the other.
    const auto hasSeed = [](const LabCandidate& c, std::uint64_t seed) {
        return c.seed == seed || std::any_of(c.sameNotes.begin(), c.sameNotes.end(), [&](const auto& s) { return s.seed == seed; });
    };
    // MG-1261: a sampled candidate with the same notes as the default candidate (same strategy, role and seed) shows
    // that the sampled values had no effect. A flag only: status, values, rank, shortlist and promotion are unchanged.
    for (auto& c : rep.candidates) {
        if (c.status != CandidateStatus::Valid || c.sample == 0) continue;
        for (const auto& d : rep.candidates)
            if (d.status == CandidateStatus::Valid && d.sample == 0 && d.strategy == c.strategy && d.role == c.role && hasSeed(d, c.seed)) {
                if (d.fingerprint == c.fingerprint) { c.noEffectOf = d.id; ++rep.noEffect; }
                break;
            }
    }
    // MG-2132: dead zones. Valid candidates of one strategy, role and seed with one fingerprint but different
    // parameter values: the values in that range give the same output. Enumeration order; a report entry only.
    {
        std::vector<bool> used(rep.candidates.size(), false);
        for (std::size_t i = 0; i < rep.candidates.size(); ++i) {
            const LabCandidate& a = rep.candidates[i];
            if (used[i] || a.status != CandidateStatus::Valid) continue;
            std::vector<std::size_t> group{i};
            for (std::size_t j = i + 1; j < rep.candidates.size(); ++j) {
                const LabCandidate& o = rep.candidates[j];
                if (!used[j] && o.status == CandidateStatus::Valid && o.strategy == a.strategy && o.role == a.role && o.seed == a.seed &&
                    o.fingerprint == a.fingerprint)
                    group.push_back(j);
            }
            for (std::size_t g : group) used[g] = true;
            if (group.size() < 2) continue;
            LabReport::DeadZone z;
            z.strategy = a.strategy;
            z.role = a.role;
            z.seed = a.seed;
            for (std::size_t g : group) z.candidates.push_back(rep.candidates[g].id);
            for (const auto& [name, value] : a.params) {
                double lo = value, hi = value;
                for (std::size_t g : group) {
                    auto it = rep.candidates[g].params.find(name);
                    if (it == rep.candidates[g].params.end()) continue;
                    lo = std::min(lo, it->second);
                    hi = std::max(hi, it->second);
                }
                if (lo != hi) z.params[name] = {lo, hi};
            }
            if (!z.params.empty()) rep.deadZones.push_back(std::move(z));
        }
    }
    if (!rankIn.empty()) {
        // MG-2132: drum fills are ranked only against fills. When the cycle holds drum candidates of both kinds, each
        // kind (and the non-drum candidates) is its own rank class with its own ranking; otherwise one ranking as before.
        auto isFill = [](const std::string& id) {
            std::size_t a = 0;
            while (a <= id.size()) {
                std::size_t b = id.find('_', a);
                if (b == std::string::npos) b = id.size();
                const std::string w = id.substr(a, b - a);
                if (w == "fill" || w == "fills") return true;
                a = b + 1;
            }
            return false;
        };
        bool fills = false, grooves = false;
        for (std::size_t ri : rankIndex) {
            const LabCandidate& c = rep.candidates[ri];
            if (c.role != TrackRole::Drums) continue;
            (isFill(c.strategy) ? fills : grooves) = true;
        }
        const bool classes = fills && grooves;
        auto classOf = [&](const LabCandidate& c) -> int {  // 0 non-drum, 1 drum_groove, 2 drum_fill
            if (!classes || c.role != TrackRole::Drums) return 0;
            return isFill(c.strategy) ? 2 : 1;
        };
        struct Placed { std::size_t rank, cls, order, pos; };  // pos: rankIn position
        std::vector<Placed> order;
        for (int cls = 0; cls < 3; ++cls) {
            std::vector<analysis::RankCandidate> sub;
            std::vector<std::size_t> subPos;
            for (std::size_t q = 0; q < rankIn.size(); ++q)
                if (classOf(rep.candidates[rankIndex[q]]) == cls) { sub.push_back(rankIn[q]); subPos.push_back(q); }
            if (sub.empty()) continue;
            analysis::RankingOptions opt;
            opt.objectives = objectives;
            opt.unknownPolicy = analysis::UnknownPolicy::Incomparable;
            auto ranked = analysis::rankCandidates(sub, opt);
            if (!ranked) return R(err("bad_target", "ranking failed: [" + ranked.error().code + "] " + ranked.error().message));
            std::size_t k = 0;
            for (const auto& rc : ranked.value().ranked) {
                LabCandidate& c = rep.candidates[rankIndex[subPos[rc.index]]];
                c.front = rc.front;
                c.rank = rc.rank + 1;
                if (classes && c.role == TrackRole::Drums) c.rankClass = cls == 2 ? "drum_fill" : "drum_groove";
                order.push_back({c.rank, static_cast<std::size_t>(cls), k++, subPos[rc.index]});
            }
        }
        // One class keeps its ranking order; several classes are interleaved by rank (class order on a tie).
        std::stable_sort(order.begin(), order.end(), [](const Placed& x, const Placed& y) {
            if (x.cls == y.cls) return x.order < y.order;
            if (x.rank != y.rank) return x.rank < y.rank;
            return x.cls < y.cls;
        });
        std::vector<SemanticDescriptor> chosen;
        std::vector<const LabCandidate*> kept;
        for (const auto& pl : order) {
            if (rep.shortlist.size() >= kLabShortlist) break;
            const LabCandidate& c = rep.candidates[rankIndex[pl.pos]];
            // MG-2132: at most one entry per strategy unless their measured values differ.
            const bool sameValues = std::any_of(kept.begin(), kept.end(), [&](const LabCandidate* k) {
                return k->strategy == c.strategy && k->metricValues == c.metricValues;
            });
            if (sameValues) continue;
            const SemanticDescriptor d = semanticDescriptor(material[rankIndex[pl.pos]], ctx);
            if (!shortlistAdmits(d, chosen)) continue;
            chosen.push_back(d);
            kept.push_back(&c);
            rep.shortlist.push_back(c.id);
        }
    }
    return rep;
}

// ---------------- report ----------------
namespace {
Json optNum(const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); }
std::string f4(const std::optional<double>& v) {
    if (!v) return "unknown";
    char b[32];
    std::snprintf(b, sizeof b, "%.4f", *v);
    return b;
}
std::string gText(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", v);
    return b;
}
double rawBound(double v, double scale) { return std::round(v * scale * 1e9) / 1e9; }
bool hasSemitoneTarget(const LabReport& r) {
    return std::any_of(r.targets.begin(), r.targets.end(), [](const LabTarget& t) { return !t.units.empty(); });
}
std::string paramText(const std::map<std::string, double>& p) {
    if (p.empty()) return "-";
    std::string s;
    for (const auto& [k, v] : p) {
        char b[48];
        std::snprintf(b, sizeof b, "%g", v);
        s += (s.empty() ? "" : ", ") + k + "=" + b;
    }
    return s;
}
}  // namespace

Json labReportJson(const LabReport& r) {
    Json j = Json::object();
    j["schema"] = kLabReportSchema;
    j["version"] = kLabVersion;
    j["brief"] = r.brief;
    j["question"] = r.question;
    j["hypothesis"] = r.hypothesis;
    j["author"] = r.author;
    j["seed"] = r.seed;
    j["bars"] = r.bars;
    j["budget"] = r.budget;
    j["context"] = "catalog fixture context: D minor, 128 BPM, 4/4, i-VI-III-VII; one track of the candidate's role";
    Json targets = Json::array();
    for (const auto& t : r.targets) {
        Json o = Json::object();
        o["metric"] = t.metric; o["low"] = t.low; o["high"] = t.high; o["weight"] = t.weight; o["origin"] = t.origin;
        if (!t.units.empty()) o["units"] = t.units;
        if (t.rawScale > 0.0) { o["rawLow"] = rawBound(t.low, t.rawScale); o["rawHigh"] = rawBound(t.high, t.rawScale); }
        o["scope"] = t.scope;
        targets.push(o);
    }
    j["targets"] = targets;
    Json counts = Json::object();
    counts["strategies"] = static_cast<std::uint64_t>(r.strategies);
    counts["combinations"] = static_cast<std::uint64_t>(r.combinations);
    counts["evaluated"] = static_cast<std::uint64_t>(r.evaluated);
    counts["notEvaluated"] = static_cast<std::uint64_t>(r.notEvaluated);
    counts["valid"] = static_cast<std::uint64_t>(r.valid);
    counts["refused"] = static_cast<std::uint64_t>(r.refused);
    counts["invalid"] = static_cast<std::uint64_t>(r.invalid);
    counts["unstable"] = static_cast<std::uint64_t>(r.unstable);
    counts["noEffect"] = static_cast<std::uint64_t>(r.noEffect);
    if (r.duplicates > 0) counts["duplicates"] = static_cast<std::uint64_t>(r.duplicates);  // MG-2138
    j["counts"] = counts;
    Json sens = Json::object();
    for (const auto& [id, v] : r.seedSensitivity) sens[id] = v ? Json(*v) : Json(std::string("unknown"));
    j["seedSensitivity"] = sens;
    Json warns = Json::array();
    for (const auto& w : r.scopeWarnings) {
        Json o = Json::object();
        o["metric"] = w.metric; o["origin"] = w.origin; o["scope"] = w.scope; o["role"] = roleName(w.role);
        warns.push(o);
    }
    j["scopeWarnings"] = warns;
    if (!r.bandWarnings.empty()) {  // MG-2138
        Json bands = Json::array();
        for (const auto& w : r.bandWarnings) {
            Json o = Json::object();
            o["metric"] = w.metric; o["low"] = w.low; o["high"] = w.high;
            o["candidates"] = static_cast<std::uint64_t>(w.candidates);
            o["score"] = w.score;
            bands.push(o);
        }
        j["bandWarnings"] = bands;
    }
    if (r.factorWarning) {  // MG-2138
        Json o = Json::object();
        o["factor"] = r.factorWarning->factor;
        o["reason"] = r.factorWarning->reason;
        j["factorWarning"] = o;
    }
    j["successful"] = r.successful;
    Json sl = Json::array();
    for (const auto& id : r.shortlist) sl.push(Json(id));
    j["shortlist"] = sl;
    Json cands = Json::array();
    for (const auto& c : r.candidates) {
        Json o = Json::object();
        o["id"] = c.id; o["strategy"] = c.strategy; o["version"] = c.version; o["role"] = roleName(c.role);
        Json p = Json::object();
        for (const auto& [k, v] : c.params) p[k] = v;
        o["params"] = p;
        o["seed"] = c.seed;
        if (!c.sameNotes.empty()) {  // MG-2138
            Json seeds = Json::array();
            for (const auto& s : c.sameNotes) seeds.push(Json(s.seed));
            o["sameNotesSeeds"] = seeds;
        }
        o["status"] = candidateStatusName(c.status);
        if (!c.reason.empty()) o["reason"] = c.reason;
        o["fingerprint"] = c.fingerprint;
        o["notes"] = static_cast<std::uint64_t>(c.notes);
        if (c.status == CandidateStatus::Valid) {
            Json mv = Json::array(), ov = Json::array();
            for (const auto& v : c.metricValues) mv.push(optNum(v));
            for (const auto& v : c.objectiveValues) ov.push(optNum(v));
            o["values"] = mv;
            o["objectives"] = ov;
            if (hasSemitoneTarget(r)) {
                Json rv = Json::array();
                for (std::size_t t = 0; t < r.targets.size(); ++t)
                    rv.push(!r.targets[t].units.empty() && t < c.rawValues.size() ? optNum(c.rawValues[t]) : Json(nullptr));
                o["raw"] = rv;
            }
            o["front"] = c.front;
            o["rank"] = static_cast<std::uint64_t>(c.rank);
            o["insideAll"] = c.insideAll;
            if (!c.noEffectOf.empty()) { o["flag"] = "no_effect"; o["sameAs"] = c.noEffectOf; }
            if (!c.rankClass.empty()) o["rankClass"] = c.rankClass;  // MG-2132
        }
        cands.push(o);
    }
    j["candidates"] = cands;
    if (!r.deadZones.empty()) {  // MG-2132
        Json zones = Json::array();
        for (const auto& z : r.deadZones) {
            Json o = Json::object();
            o["strategy"] = z.strategy;
            o["role"] = roleName(z.role);
            o["seed"] = z.seed;
            Json ids = Json::array();
            for (const auto& id : z.candidates) ids.push(Json(id));
            o["candidates"] = ids;
            Json ps = Json::object();
            for (const auto& [name, range] : z.params) {
                Json pr = Json::object();
                pr["low"] = range.first;
                pr["high"] = range.second;
                ps[name] = pr;
            }
            o["params"] = ps;
            zones.push(o);
        }
        j["deadZones"] = zones;
    }
    j["disclaimer"] = kLabDisclaimer;
    return j;
}

std::string labReportMarkdown(const LabReport& r) {
    std::string s;
    auto line = [&](const std::string& x) { s += x + "\n"; };
    line("# Lab cycle `" + r.brief + "`");
    line("");
    line("Generated by `lab_tool run` from `brief.json` (MG-255); regenerated and compared byte for byte by CTest `catalog.discovery_lab`.");
    line("");
    line("- **Question:** " + r.question);
    line("- **Hypothesis:** " + r.hypothesis);
    line("- **Author:** " + r.author);
    line("- **Context:** catalog fixture context (D minor, 128 BPM, 4/4, i-VI-III-VII), " + std::to_string(r.bars) + " bars, one track of the candidate's role");
    line("- **Result:** " + std::string(r.successful ? "successful (at least one valid candidate inside every band)" : "not successful (no valid candidate inside every band)"));
    line("");
    line("## Targets");
    line("");
    line("| Metric | Band (normalized) | Weight | Origin | Scope |");
    line("|---|---|---|---|---|");
    for (const auto& t : r.targets) {
        std::string band = f4(t.low) + " .. " + f4(t.high);
        if (t.rawScale > 0.0) band += " (" + gText(rawBound(t.low, t.rawScale)) + " .. " + gText(rawBound(t.high, t.rawScale)) + " " + t.units + ")";
        line("| `" + t.metric + "` | " + band + " | " + f4(t.weight) + " | " + t.origin + " | scope=" + t.scope + " |");
    }
    line("");
    for (const auto& w : r.scopeWarnings) {
        const std::string role = roleName(w.role);
        line("Warning: `" + w.metric + "` uses a whole-piece band (" + w.origin + ", scope=" + w.scope + ") on single-role material (" + role +
             "); the band was measured on whole pieces, not on one " + role + " track.");
        line("");
    }
    for (const auto& w : r.bandWarnings) {  // MG-2138
        line("Warning: the band " + f4(w.low) + " .. " + f4(w.high) + " of `" + w.metric + "` does not separate the candidates: all " +
             std::to_string(w.candidates) + " with a known value get the score " + f4(w.score) + ", so this target has no influence on the order.");
        line("");
    }
    if (r.factorWarning) {  // MG-2138
        line("Warning: the factor of the hypothesis, `" + r.factorWarning->factor + "`, " +
             (r.factorWarning->reason == "unvaried" ? "was not varied: every strategy has valid candidates with one value of it only"
                                                    : "is not a parameter of any strategy in this cycle") +
             "; this cycle cannot answer the question about it.");
        line("");
    }
    line("## Batch");
    line("");
    line("| Strategies | Combinations | Evaluated | Not evaluated (budget) | Valid | Refused | Invalid | Unstable |");
    line("|---|---|---|---|---|---|---|---|");
    line("| " + std::to_string(r.strategies) + " | " + std::to_string(r.combinations) + " | " + std::to_string(r.evaluated) + " | " + std::to_string(r.notEvaluated) + " | " +
         std::to_string(r.valid) + " | " + std::to_string(r.refused) + " | " + std::to_string(r.invalid) + " | " + std::to_string(r.unstable) + " |");
    line("");
    if (r.duplicates > 0) {  // MG-2138
        line("Skipped duplicates: " + std::to_string(r.duplicates) + " (same strategy and values, another seed, the same notes; listed once)");
        line("");
        for (const auto& c : r.candidates) {
            if (c.sameNotes.empty()) continue;
            std::string seeds;
            for (const auto& skipped : c.sameNotes) seeds += (seeds.empty() ? "" : ", ") + std::to_string(skipped.seed);
            line("- " + c.id + " `" + c.strategy + "` seed " + std::to_string(c.seed) + " stands for seed " + seeds);
        }
        line("");
    }
    {
        std::string blind;
        for (const auto& [id, v] : r.seedSensitivity)
            if (v && !*v) blind += (blind.empty() ? "" : ", ") + std::string("`") + id + "`";
        line("Seed-insensitive strategies (seeds 1 and 2 give the same notes with default parameters): " + (blind.empty() ? std::string("none") : blind));
        line("");
    }
    auto table = [&](const std::vector<const LabCandidate*>& rows) {
        std::string head = "| Candidate | Strategy (version) | Params | Seed | Rank | Front | In all bands |";
        std::string sep = "|---|---|---|---|---|---|---|";
        for (const auto& t : r.targets) { head += " `" + t.metric + "` |"; sep += "---|"; }
        line(head);
        line(sep);
        for (const auto* c : rows) {
            std::string row = "| " + c->id + " | `" + c->strategy + "` (v" + std::to_string(c->version) + (c->rankClass.empty() ? std::string() : ", " + c->rankClass) + ") | " + paramText(c->params) + " | " + std::to_string(c->seed) + " | " +
                              std::to_string(c->rank) + " | " + std::to_string(c->front) + " | " + (c->insideAll ? "yes" : "no") + " |";
            for (std::size_t t = 0; t < c->metricValues.size(); ++t) {
                row += " " + f4(c->metricValues[t]);
                if (t < r.targets.size() && !r.targets[t].units.empty() && t < c->rawValues.size() && c->rawValues[t])
                    row += " (" + gText(*c->rawValues[t]) + " " + r.targets[t].units + ")";
                row += " |";
            }
            line(row);
        }
    };
    line(std::string("## Shortlist (rank order, semantic near-duplicates skipped") + (std::any_of(r.candidates.begin(), r.candidates.end(), [](const LabCandidate& c) { return !c.rankClass.empty(); }) ? "; drum fills and grooves ranked separately, interleaved by rank)" : ")"));
    line("");
    std::vector<const LabCandidate*> rows;
    for (const auto& id : r.shortlist) rows.push_back(r.candidate(id));
    if (rows.empty()) line("No valid candidate.");
    else table(rows);
    line("");
    line("## Top ranked candidates (up to 10)");
    line("");
    std::vector<const LabCandidate*> ranked;
    for (const auto& c : r.candidates) if (c.status == CandidateStatus::Valid) ranked.push_back(&c);
    // MG-2132 ranks fills only against fills, so two candidates can share a rank: the candidate id decides last.
    std::sort(ranked.begin(), ranked.end(), [](const LabCandidate* a, const LabCandidate* b) {
        return a->rank != b->rank ? a->rank < b->rank : a->id < b->id;
    });
    if (ranked.size() > 10) ranked.resize(10);
    if (ranked.empty()) line("No valid candidate.");
    else table(ranked);
    line("");
    std::vector<const LabCandidate*> failed;
    for (const auto& c : r.candidates) if (c.status != CandidateStatus::Valid) failed.push_back(&c);
    line("## Candidates that failed a check");
    line("");
    if (failed.empty()) line("None.");
    else
        for (const auto* c : failed) line("- " + c->id + " `" + c->strategy + "` seed " + std::to_string(c->seed) + ": " + candidateStatusName(c->status) + " (" + c->reason + ")");
    line("");
    line("## Sampled values with no effect");
    line("");
    if (r.noEffect == 0) line("None.");
    else
        for (const auto& c : r.candidates)
            if (!c.noEffectOf.empty())
                line("- " + c.id + " `" + c.strategy + "` " + paramText(c.params) + " seed " + std::to_string(c.seed) + ": no_effect (same fingerprint " +
                     c.fingerprint.substr(0, 8) + " as the defaults, " + c.noEffectOf + ")");
    line("");
    if (!r.deadZones.empty()) {  // MG-2132
        line("## Parameter dead zones");
        line("");
        for (const auto& z : r.deadZones) {
            std::string ranges;
            for (const auto& [name, range] : z.params)
                ranges += (ranges.empty() ? "" : ", ") + name + " " + gText(range.first) + " .. " + gText(range.second);
            std::string ids;
            for (const auto& id : z.candidates) ids += (ids.empty() ? "" : ", ") + id;
            line("- `" + z.strategy + "` " + roleName(z.role) + " seed " + std::to_string(z.seed) + ": " + ranges + " give the same output (" + ids + ")");
        }
        line("");
    }
    line("All candidates with their parameters, fingerprints and values are listed in `report.json`.");
    line("");
    line("_" + std::string(kLabDisclaimer) + "_");
    return s;
}

// ---------------- review and promotion ----------------
Result<LabReview> parseLabReview(const Json& doc) {
    using R = Result<LabReview>;
    if (!doc.isObject() || doc["schema"].asString() != kLabReviewSchema) return R(err("bad_schema", std::string("review schema must be '") + kLabReviewSchema + "'"));
    if (!doc["version"].isInt() || doc["version"].asInt() != kLabVersion) return R(err("bad_version", "unsupported review version (expected 1)"));
    if (auto st = scanCodeKeys(doc, "review"); !st) return R(st.error());
    if (auto st = closedKeys(doc, {"schema", "version", "cycle", "reviewer", "decisions"}, "review"); !st) return R(st.error());
    LabReview rv;
    if (!doc["cycle"].isString() || !doc["reviewer"].isString() || doc["reviewer"].asString().empty() || !doc["decisions"].isArray())
        return R(err("bad_review", "a review needs 'cycle', a non-empty 'reviewer' and a 'decisions' list"));
    rv.cycle = doc["cycle"].asString();
    rv.reviewer = doc["reviewer"].asString();
    for (const auto& d : doc["decisions"].asArray()) {
        if (!d.isObject()) return R(err("bad_review", "every decision must be an object"));
        if (auto st = closedKeys(d, {"candidate", "decision", "note"}, "decision"); !st) return R(st.error());
        const std::string dec = d["decision"].asString();
        if (!d["candidate"].isString() || (dec != "promote" && dec != "reject") || !d["note"].isString() || d["note"].asString().empty())
            return R(err("bad_review", "a decision needs 'candidate', 'decision' (promote | reject) and a non-empty 'note'"));
        rv.decisions.push_back({d["candidate"].asString(), dec == "promote", d["note"].asString()});
    }
    return rv;
}

Result<std::vector<PromotedPreset>> promoteCandidates(const LabReport& r, const LabReview& review) {
    using R = Result<std::vector<PromotedPreset>>;
    if (review.cycle != r.brief) return R(err("review_mismatch", "review is for cycle '" + review.cycle + "', report is '" + r.brief + "'"));
    std::vector<PromotedPreset> out;
    for (const auto& d : review.decisions) {
        const LabCandidate* c = r.candidate(d.candidate);
        if (!c) return R(err("unknown_candidate", "candidate '" + d.candidate + "' is not in the report"));
        if (!d.promote) continue;
        if (!r.successful) return R(err("cycle_unsuccessful", "cycle '" + r.brief + "' was not successful; nothing can be promoted"));
        if (c->status != CandidateStatus::Valid) return R(err("failed_checks", "candidate '" + c->id + "' failed a check (" + candidateStatusName(c->status) + ")"));
        if (std::find(r.shortlist.begin(), r.shortlist.end(), c->id) == r.shortlist.end()) return R(err("not_shortlisted", "candidate '" + c->id + "' is not in the shortlist"));
        if (!c->insideAll) return R(err("outside_targets", "candidate '" + c->id + "' is not inside every target band"));
        out.push_back({r.brief, c->id, c->strategy, c->version, c->role, c->params, c->seed, r.bars, c->fingerprint, review.reviewer, d.note});
    }
    return out;
}

Json promotedJson(const std::vector<PromotedPreset>& presets) {
    Json j = Json::object();
    j["schema"] = kLabPromotedSchema;
    j["version"] = kLabVersion;
    j["note"] = "Lab presets promoted after review (MG-255). Data only: nothing in the product loads this file implicitly; the catalog, registry, defaults and fixtures are unchanged.";
    Json arr = Json::array();
    for (const auto& p : presets) {
        Json o = Json::object();
        o["cycle"] = p.cycle; o["candidate"] = p.candidate; o["strategy"] = p.strategy; o["version"] = p.version; o["role"] = roleName(p.role);
        Json prm = Json::object();
        for (const auto& [k, v] : p.params) prm[k] = v;
        o["params"] = prm;
        o["seed"] = p.seed; o["bars"] = p.bars; o["fingerprint"] = p.fingerprint; o["reviewer"] = p.reviewer; o["note"] = p.note;
        arr.push(o);
    }
    j["presets"] = arr;
    return j;
}

Result<std::vector<PromotedPreset>> parsePromoted(const Json& doc) {
    using R = Result<std::vector<PromotedPreset>>;
    if (!doc.isObject() || doc["schema"].asString() != kLabPromotedSchema) return R(err("bad_schema", std::string("schema must be '") + kLabPromotedSchema + "'"));
    if (!doc["version"].isInt() || doc["version"].asInt() != kLabVersion) return R(err("bad_version", "unsupported version (expected 1)"));
    if (auto st = scanCodeKeys(doc, "promoted"); !st) return R(st.error());
    if (auto st = closedKeys(doc, {"schema", "version", "note", "presets"}, "promoted"); !st) return R(st.error());
    if (!doc["presets"].isArray()) return R(err("bad_promoted", "'presets' must be an array"));
    std::vector<PromotedPreset> out;
    for (const auto& o : doc["presets"].asArray()) {
        if (!o.isObject()) return R(err("bad_promoted", "every preset must be an object"));
        if (auto st = closedKeys(o, {"cycle", "candidate", "strategy", "version", "role", "params", "seed", "bars", "fingerprint", "reviewer", "note"}, "preset"); !st) return R(st.error());
        PromotedPreset p;
        auto role = roleFromName(o["role"].asString());
        auto version = integer(o["version"]), seed = integer(o["seed"]), bars = integer(o["bars"]);
        if (!role || !version || !seed || *seed < 0 || !bars || *bars < 1 || *bars > kLabMaxBars || !o["params"].isObject() || !o["strategy"].isString() || !o["fingerprint"].isString())
            return R(err("bad_promoted", "malformed preset entry"));
        p.cycle = o["cycle"].asString(); p.candidate = o["candidate"].asString(); p.strategy = o["strategy"].asString();
        p.version = static_cast<int>(*version); p.role = role.value(); p.seed = static_cast<std::uint64_t>(*seed); p.bars = static_cast<int>(*bars);
        for (const auto& [k, v] : o["params"].asObject()) {
            if (!v.isNumber()) return R(err("bad_promoted", "preset parameters must be numbers"));
            p.params[k] = v.asDouble();
        }
        p.fingerprint = o["fingerprint"].asString(); p.reviewer = o["reviewer"].asString(); p.note = o["note"].asString();
        out.push_back(std::move(p));
    }
    return out;
}

Status reproducePreset(const PromotedPreset& p, const GeneratorRegistry& reg) {
    auto info = reg.info(p.strategy);
    if (!info) return Status(err("unknown_strategy", "unknown strategy '" + p.strategy + "'"));
    if (info.value().version != p.version) return Status(err("not_reproduced", "strategy '" + p.strategy + "' is now version " + std::to_string(info.value().version)));
    auto out = reg.run(p.strategy, labCandidateInput(info.value(), p.role, p.bars, p.params), RandomStream(p.seed));
    if (!out) return Status(err("not_reproduced", "strategy '" + p.strategy + "' failed: [" + out.error().code + "] " + out.error().message));
    if (catalogFingerprint(out.value()) != p.fingerprint) return Status(err("not_reproduced", "preset '" + p.candidate + "' no longer reproduces its fingerprint"));
    return okStatus();
}

}  // namespace mg::gen
