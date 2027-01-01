// MG-286 comparative benchmark. See include/midigenesis/evolution/comparative_benchmark.h. Pure C++20, no Qt, no
// network: no provider is ever called here.
#include "midigenesis/evolution/comparative_benchmark.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <optional>
#include <set>
#include <sstream>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/midi/smf.h"

namespace mg::bench {

namespace {

double round6(double v) {
    if (!std::isfinite(v)) return v;
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    double r = std::strtod(b, nullptr);
    return r == 0.0 ? 0.0 : r;
}

Json num(double v) { return std::isfinite(v) ? Json(round6(v)) : Json(nullptr); }

// p-values keep 6 significant digits (tiny p must not print as 0).
Json numP(double v) {
    if (!std::isfinite(v)) return Json(nullptr);
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return Json(std::strtod(b, nullptr));
}

std::string pairKey(const std::string& prompt, std::uint64_t seed) { return prompt + "#" + std::to_string(seed); }

std::map<std::string, const analysis::MetricValue*> byId(const std::vector<analysis::MetricValue>& v) {
    std::map<std::string, const analysis::MetricValue*> m;
    for (const auto& x : v) m[x.id] = &x;
    return m;
}

double fitnessOf(const Composition& c) {
    const auto all = analysis::computeSymbolicMetrics(c);
    const auto m = byId(all);
    double sum = 0.0;
    int n = 0;
    for (const auto& id : fitnessMetrics()) {
        auto it = m.find(id);
        if (it == m.end() || it->second->unknown) continue;
        sum += it->second->value;
        ++n;
    }
    return n ? sum / n : 0.0;
}

// Identity fingerprint of a benchmark cell: SMF export version 1 bytes, so the committed comparative report stays
// comparable across the version 2 export change (owner 2026-12-01).
std::string midiHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1))); }

// The Round 2 comparative protocol is frozen: its prompts keep the genre reading they were run with (the 17-entry
// substring table that preceded the MG-634 alias table), so committed report cells stay reproducible.
std::optional<std::string> round2Genre(const std::string& text) {
    std::string s = text;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    static const std::vector<std::pair<std::string, std::string>> genres = {
        {"progressive trance", "progressive_trance"}, {"progressive rock", "progressive_rock"}, {"prog rock", "progressive_rock"}, {"piano solo", "piano_solo"},
        {"solo piano", "piano_solo"}, {"synthwave", "synthwave"}, {"retrowave", "synthwave"}, {"trance", "progressive_trance"}, {"techno", "techno"},
        {"ambient", "ambient"}, {"orchestral", "classical"}, {"classical", "classical"}, {"cinematic", "cinematic"}, {"film score", "cinematic"},
        {"jazz", "jazz"}, {"rock", "progressive_rock"}, {"experimental", "experimental"}};
    std::optional<std::string> out;
    std::size_t bestPos = std::string::npos;
    for (const auto& [kw, id] : genres) {
        auto pos = s.find(kw);
        if (pos != std::string::npos && (bestPos == std::string::npos || pos < bestPos)) { bestPos = pos; out = id; }
    }
    return out;
}

ai::ConstraintSet constraintsFor(const Prompt& p) {
    // MG-064 fix (2026-12-03): the MG-286 benchmark pins the Round 1 key grammar so its committed report and real-model
    // cells stay reproducible; the product (CLI, studio) uses the current grammar. The same holds for the tempo grammar.
    auto c = ai::compilePrompt(p.text, ai::PromptKeyGrammar::Round1, ai::PromptTempoGrammar::Round1);
    c.genre = round2Genre(p.text);
    if (!c.tempo && p.tempoHint) c.tempo = *p.tempoHint;
    if (!c.genre && p.genreHint && gen::findPreset(*p.genreHint)) c.genre = *p.genreHint;
    return c;
}

Result<Composition> viaMgl(const ai::SongPlan& plan, std::uint64_t seed) { return realisePlanThroughMgl(plan, seed); }

void refine(Composition& c, std::uint64_t seed, int budget, Cell* cell) {
    const evo::ScoreFn fit = [](const Composition& x) { return fitnessOf(x); };
    const double start = fitnessOf(c);
    if (cell) { cell->fitnessStart = round6(start); cell->fitnessEnd = round6(start); cell->evaluations = 1; }
    const auto critique = evo::offlineCritique(c);
    const auto plan = evo::critiqueToOperators(critique, c, 0);  // MG-5404: the frozen protocol goes by the start tick, so its cells stay as they are
    auto run = evo::critiqueGuidedSearch(c, plan, budget, seed, fit);
    if (!run) {
        if (cell) cell->note = "refinement skipped: " + run.error().code + " (" + run.error().message + ")";
        return;
    }
    c = run.value().best;
    if (cell) {
        cell->proposals = run.value().proposals;
        cell->accepted = run.value().accepted;
        cell->evaluations = run.value().evaluations;
        cell->fitnessEnd = round6(run.value().final);
    }
}

}  // namespace

// MG-720 (R6-011): the benchmark's own prompt compilation and fitness, unchanged, for `studio lab`.
ai::ConstraintSet constraintsForPrompt(const Prompt& p) { return constraintsFor(p); }
double offlineFitness(const Composition& c) { return fitnessOf(c); }

std::string promptSetSha256(std::string_view text) {
    std::string norm;
    norm.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        norm += text[i];
    }
    return sha256Hex(norm);
}

Result<PromptSet> loadPromptSet(std::string_view text, const std::string& expectedSha256, PromptMode mode) {
    using R = Result<PromptSet>;
    const auto sha = promptSetSha256(text);
    if (mode == PromptMode::FinalEvaluation && expectedSha256.empty())
        return R::fail("bench.sealed", "the final evaluation needs the holdout hash committed in a frozen preregistration");
    if (!expectedSha256.empty() && sha != expectedSha256)
        return R::fail("bench.hash_mismatch", "prompt file hash " + sha.substr(0, 12) + " does not match the expected " + expectedSha256.substr(0, 12) + "; not read");
    auto j = Json::parse(text);
    if (!j || !j.value().isObject()) return R::fail("bench.bad_prompts", "prompt file is not a JSON object");
    PromptSet s;
    s.sha256 = sha;
    s.set = j.value()["set"].asString();
    if (j.value()["schema"].asString() != "midigenesis.prompts" || (s.set != "tuning" && s.set != "holdout"))
        return R::fail("bench.bad_prompts", "not a midigenesis.prompts tuning or holdout set");
    if (mode == PromptMode::Development && s.set == "holdout")
        return R::fail("bench.sealed", "the holdout set is sealed; development runs use the tuning set only");
    if (mode == PromptMode::FinalEvaluation && s.set != "holdout")
        return R::fail("bench.sealed", "the final evaluation runs on the holdout set only");
    if (!j.value()["prompts"].isArray() || j.value()["prompts"].asArray().empty()) return R::fail("bench.bad_prompts", "no prompts");
    std::set<std::string> ids;
    for (const auto& p : j.value()["prompts"].asArray()) {
        Prompt q;
        q.id = p["id"].asString();
        q.text = p["text"].asString();
        if (q.id.empty() || q.text.empty() || !ids.insert(q.id).second) return R::fail("bench.bad_prompts", "prompt needs a unique id and text");
        const auto& h = p["hints"];
        if (h.isObject()) {
            if (h["genre"].isString()) q.genreHint = h["genre"].asString();
            if (h["tempo"].isNumber()) q.tempoHint = h["tempo"].asDouble();
        }
        s.prompts.push_back(q);
    }
    return s;
}

const std::vector<Outcome>& outcomes() {
    static const std::vector<Outcome> o = {{"O1", "harmony.cadence_coverage", true},
                                           {"O2", "longform.final_resolution", false},
                                           {"O3", "longform.energy_arc_fit", true},
                                           {"O4", "melody.phrase_development", false},
                                           {"O5", "interval.gap_fill", false}};
    return o;
}

const std::vector<std::string>& offlineArms() {
    static const std::vector<std::string> a = {"A0", "A1", "A2", "A3"};
    return a;
}

std::vector<std::string> fitnessMetrics() {
    std::vector<std::string> out;
    for (const auto& id : evo::defaultOfflineCriticMetrics()) {
        const auto* s = analysis::findMetricSpec(id);
        if (s && s->kind == analysis::MetricKind::Conformance) out.push_back(id);
    }
    return out;
}

const std::vector<BlockedArm>& blockedArms() {
    static const std::vector<BlockedArm> b = {
        {"local-llm", "Local Qwen model through an LM Studio endpoint planning MGL", "blocked",
         "no owner-enabled local endpoint or model in this run; no call was made"},
        {"claude-direct-mgl", "Claude writing MGL directly (official API)", "blocked",
         "no owner consent, credentials or budget (MG-167..181); no call was made"},
        {"claude-tools", "Claude orchestrating the MCP musical tools", "blocked",
         "no owner consent, credentials or budget (MG-167..181); no call was made"},
        {"A4", "Preregistered arm A4: A1 with the optional Claude planner", "blocked",
         "no owner consent, credentials or budget; comparison A4 vs A1 not run and counted as p = 1 in the Holm family"}};
    return b;
}

Status validateConfig(const BenchConfig& c) {
    auto bad = [](const std::string& m) { return Status::fail("bench.bad_config", m); };
    if (c.seeds.empty() || c.seeds.size() > 10) return bad("1..10 seeds");
    if (c.arms.empty()) return bad("no arms");
    for (const auto& a : c.arms)
        if (std::find(offlineArms().begin(), offlineArms().end(), a) == offlineArms().end()) return bad("unknown offline arm " + a);
    if (c.critiqueBudget < 1 || c.critiqueBudget > 10000) return bad("critique budget must be 1..10000");
    if (c.maxPrompts < 0) return bad("maxPrompts must be >= 0");
    if (c.resamples < 1 || c.resamples > 1000000) return bad("resamples must be 1..1000000");
    if (!(c.alpha > 0 && c.alpha < 1)) return bad("alpha must be in (0, 1)");
    return okStatus();
}

// MG-2939: the A2 realisation, callable for a plan (moved unchanged from viaMgl).
Result<Composition> realisePlanThroughMgl(const ai::SongPlan& plan, std::uint64_t seed) {
    using R = Result<Composition>;
    auto mig = mgl::migrateJson(ai::planToJson(plan));
    if (!mig.ok()) return R::fail("bench.generation_failed", "MGL migration of the plan failed" + (mig.diagnostics.empty() ? std::string() : ": " + mig.diagnostics.front().message));
    auto doc = mgl::fromJson(*mig.json);
    if (!doc.ok()) return R::fail("bench.generation_failed", "MGL load failed" + (doc.diagnostics.empty() ? std::string() : ": " + doc.diagnostics.front().message));
    mgl::CompileOptions opt;
    opt.seed = seed;
    opt.engineFallback = false;  // MG-636: the benchmark measures raw plan validity, so an engine refusal still fails the cell
    auto res = mgl::compile(*doc.document, opt);
    if (!res.ok()) return R::fail("bench.generation_failed", "MGL compile failed" + (res.diagnostics.empty() ? std::string() : ": " + res.diagnostics.front().message));
    return *res.composition;
}

namespace {
Result<Composition> generateArmImpl(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, Cell* cell) {
    using R = Result<Composition>;
    if (arm != "A0" && arm != "A1" && arm != "A2" && arm != "A3") return R::fail("bench.unknown_arm", "no offline generator for arm " + arm);
    const auto t0 = std::chrono::steady_clock::now();
    if (cell) { *cell = Cell{}; cell->arm = arm; cell->promptId = p.id; cell->seed = seed; cell->status = "failed"; }
    const auto c = constraintsFor(p);
    Result<Composition> comp = R::fail("bench.generation_failed", "not generated");
    gen::ComposeReport made;  // MG-4274; A1 and A2 refuse a swap, so only A0 and A3 can have one
    if (arm == "A3") {
        gen::ComposeRequest req;
        req.preset = c.genre.value_or("progressive_trance");
        req.tempo = c.tempo;
        req.key = c.key;
        if (c.meter) { req.meterNumerator = c.meter->first; req.meterDenominator = c.meter->second; }
        req.seed = seed;
        req.themeBelowEntryEnergy = cfg.themeBelowEntryEnergy;
        comp = gen::composeSong(req, &made);
    } else {
        auto plan = ai::planFromConstraints(c, seed);
        if (!plan) comp = R::fail("bench.generation_failed", "planner: " + plan.error().message);
        else if (arm == "A0") {
            auto req = ai::requestFromPlan(plan.value(), seed);
            req.themeBelowEntryEnergy = cfg.themeBelowEntryEnergy;
            comp = gen::composeSong(req, &made);
        } else comp = viaMgl(plan.value(), seed);
    }
    if (!comp) {
        if (cell) { cell->error = comp.error().code + ": " + comp.error().message; cell->millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
        return comp;
    }
    Composition out = comp.value();
    if (cell) cell->evaluations = 1;
    if (arm == "A1" || arm == "A3") refine(out, seed, cfg.critiqueBudget, cell);
    if (cell) {
        const auto all = analysis::computeSymbolicMetrics(out);
        const auto m = byId(all);
        for (const auto& o : outcomes()) {
            auto it = m.find(o.metric);
            if (it == m.end() || it->second->unknown) cell->outcomes[o.id] = std::nullopt;
            else cell->outcomes[o.id] = round6(it->second->value);
        }
        cell->midiSha256 = midiHash(out);
        cell->status = "ok";
        cell->engineSwaps = gen::engineSwaps(made);
        cell->millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
    return out;
}
}  // namespace

Result<Composition> generateArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, Cell* cell) {
    // An exception from an engine is recorded as a failed cell with its message (never dropped, never fatal).
    try {
        return generateArmImpl(arm, p, seed, cfg, cell);
    } catch (const std::exception& e) {
        if (cell) { cell->status = "failed"; cell->error = std::string("bench.engine_exception: ") + e.what(); cell->outcomes.clear(); cell->midiSha256.clear(); }
        return Result<Composition>::fail("bench.engine_exception", e.what());
    }
}

// ---------------- real-model arms ----------------
namespace {

void finishCell(const Composition& out, Cell* cell) {
    if (!cell) return;
    const auto all = analysis::computeSymbolicMetrics(out);
    const auto m = byId(all);
    for (const auto& o : outcomes()) {
        auto it = m.find(o.metric);
        if (it == m.end() || it->second->unknown) cell->outcomes[o.id] = std::nullopt;
        else cell->outcomes[o.id] = round6(it->second->value);
    }
    cell->midiSha256 = midiHash(out);
    cell->flags = mgl::songFlags(out);  // MG-1982
    cell->status = "ok";
}

struct PlanCheck {
    std::optional<Composition> composition;
    std::vector<std::string> diagnostics;   // formatted errors first, at most `cap` (20 by default)
    int total = 0;                          // MG-1255: every error found, before the cap
    int bars = 0;
};

PlanCheck checkPlan(const std::string& text, std::uint64_t seed, std::size_t cap = 20) {
    PlanCheck out;
    auto add = [&out, cap](const std::vector<mgl::Diagnostic>& ds) {
        for (const auto& d : ds)
            if (d.severity == mgl::Severity::Error) {
                ++out.total;
                if (out.diagnostics.size() < cap) out.diagnostics.push_back(mgl::formatDiagnostic(d));
            }
    };
    auto note = [&out](std::string line) {
        ++out.total;
        out.diagnostics.push_back(std::move(line));
    };
    if (text.empty()) {
        note("no MGL document found in the answer (it must start with 'MGL 1')");
        return out;
    }
    auto parsed = mgl::parseAny(text);
    if (!parsed.ok()) {
        add(parsed.diagnostics);
        if (out.diagnostics.empty()) note("the plan did not parse");
        return out;
    }
    mgl::CompileOptions opt;
    opt.seed = seed;
    opt.engineFallback = false;  // MG-636: the benchmark measures raw plan validity, so an engine refusal still fails the cell
    try {
        auto res = mgl::compile(*parsed.document, opt);
        if (!res.ok()) {
            add(res.diagnostics);
            if (out.diagnostics.empty()) note("the plan did not compile");
            return out;
        }
        out.bars = res.composition->totalBars();
        out.composition = std::move(res.composition);
    } catch (const std::exception& e) {
        note(std::string("compiler exception: ") + e.what());
    }
    return out;
}

// Counts every provider answer of one cell (both modes, every iteration of a tool loop).
class CellCounter : public ai::ModelProvider {
public:
    CellCounter(ai::ModelProvider& inner, Cell& cell) : inner_(inner), cell_(cell) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = inner_.send(req);
        if (!r.ok && ai::failedBeforeSending(r.failure)) {
            lastFailure = r.failure;
            return r;
        }
        ++cell_.requests;
        cell_.inputTokens += r.usage.inputTokens;
        cell_.outputTokens += r.usage.outputTokens;
        cell_.reasoningTokens += r.usage.reasoningTokens;
        cell_.cacheWriteTokens += r.usage.cacheCreationInputTokens;
        cell_.cacheReadTokens += r.usage.cacheReadInputTokens;
        if (!r.usage.reported) cell_.usageComplete = false;
        if (!r.model.empty()) cell_.model = r.model;
        cell_.stopReasons.push_back(r.ok ? (r.stopReasonRaw.empty() ? std::string("none") : r.stopReasonRaw) : r.failure.code);
        if (!r.ok) lastFailure = r.failure;
        return r;
    }
    ai::ProviderFailure lastFailure;

private:
    ai::ModelProvider& inner_;
    Cell& cell_;
};

Json strictStringSchema(const char* name, const char* description) {
    Json prop = Json::object();
    prop["type"] = "string";
    prop["description"] = description;
    Json props = Json::object();
    props[name] = prop;
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = props;
    s["required"] = Json(JsonArray{Json(name)});
    s["additionalProperties"] = false;
    return s;
}

}  // namespace

const std::vector<RealArm>& realArms() {
    static const std::vector<RealArm> a = {
        {"local-llm", "local", RealArmMode::DirectMgl, "Local Qwen model (LM Studio, loopback) writing an MGL plan directly"},
        {"local-llm-tools", "local", RealArmMode::ToolLoop, "Local Qwen model writing an MGL plan with the two read-only MGL tools"},
        {"claude-direct-mgl", "claude", RealArmMode::DirectMgl, "Claude writing an MGL plan directly (official API)"},
        {"claude-tools", "claude", RealArmMode::ToolLoop, "Claude writing an MGL plan with the two read-only MGL tools (official API)"}};
    return a;
}

const RealArm* findRealArm(const std::string& id) {
    for (const auto& a : realArms())
        if (a.id == id) return &a;
    return nullptr;
}

Status validateRealBudget(const RealArmBudget& b) {
    if (b.maxTokens < 256 || b.maxTokens > 64000) return Status::fail("bench.bad_config", "max tokens must be 256..64000");
    if (b.maxRepairs < 0 || b.maxRepairs > 4) return Status::fail("bench.bad_config", "repairs must be 0..4");
    if (b.maxToolIterations < 1 || b.maxToolIterations > 32) return Status::fail("bench.bad_config", "tool iterations must be 1..32");
    return okStatus();
}

std::string realArmSystemPrompt() {
    std::string s =
        "You are a composer working in MidiGenesis. Write a plan in MGL 1, the MidiGenesis plan language, for the person's prompt; "
        "the MidiGenesis compiler turns the plan into an original multi-track MIDI piece with the cell's seed. Write a complete piece "
        "(typically 32 to 128 bars) with several sections, a harmony and three to six tracks that use registered engines or themes. "
        "Your final answer must be exactly one MGL 1 document as plain text starting with the line `MGL 1`, with no prose and no code "
        "fences. Do not imitate any artist and do not copy existing music. The engines named in the examples are registered; "
        "the catalog holds " + std::to_string(gen::GeneratorRegistry::builtin().list().size()) +
        " registered engines in all, and the compiler names the nearest registered id for an unknown one. If tools are offered "
        "you may use them before answering.\n\n";
    // The catalog itself is not listed: it would triple the prompt (measured: about 5,700 input tokens with the list), and
    // the local model's 8,192-token context window then left too little room for the answer.
    s += mgl::modelReference();
    return s;
}

std::string realArmUserText(const Prompt& p) {
    Json j = Json::object();
    j["prompt"] = p.text;
    Json h = Json::object();
    if (p.genreHint) h["genre"] = *p.genreHint;
    if (p.tempoHint) h["tempo"] = *p.tempoHint;
    j["hints"] = h;
    j["instruction"] = "Write the MGL 1 plan for this prompt. Hints only fill what the prompt text leaves open.";
    return j.dump();
}

std::vector<ai::ClientTool> realArmTools(std::uint64_t seed) {
    std::vector<ai::ClientTool> tools;
    tools.push_back(ai::ClientTool{
        {"mgl_check", "Parse and compile an MGL 1 plan with the benchmark seed (read only). Returns the error diagnostics or a short summary "
                      "of the compiled piece (tracks with note counts, bars, sections). No metric values.",
         strictStringSchema("mgl", "the complete MGL 1 plan text"), true},
        [seed](const Json& in) {
            const PlanCheck pc = checkPlan(extractMgl(in["mgl"].asString()), seed);
            Json j = Json::object();
            j["ok"] = pc.composition.has_value();
            Json ds = Json::array();
            for (const auto& d : pc.diagnostics) ds.push(Json(d));
            j["diagnostics"] = ds;
            if (pc.composition) {
                Json tracks = Json::array();
                for (const auto& t : pc.composition->tracks) {
                    Json x = Json::object();
                    x["name"] = t.name;
                    x["notes"] = static_cast<std::int64_t>(t.notes.size());
                    tracks.push(x);
                }
                j["tracks"] = tracks;
                j["bars"] = pc.bars;
                j["sections"] = static_cast<std::int64_t>(pc.composition->sections.size());
            }
            return ai::ToolOutcome{true, j.dump()};
        }});
    tools.push_back(ai::ClientTool{
        {"mgl_engines", "List the registered engines for one track role (read only): id, name, description and parameters.",
         strictStringSchema("role", "track role, e.g. bass, lead, drums, pad, piano, arpeggio, strings"), true},
        [](const Json& in) {
            std::string role = in["role"].asString();
            std::transform(role.begin(), role.end(), role.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            Json items = Json::array();
            for (const auto& info : gen::GeneratorRegistry::builtin().list()) {
                bool match = false;
                for (auto r : info.roles) match = match || roleName(r) == role;
                if (!match) continue;
                Json x = Json::object();
                x["id"] = info.id;
                x["name"] = info.name;
                x["description"] = info.description;
                Json ps = Json::array();
                for (const auto& p : info.params) {
                    Json q = Json::object();
                    q["name"] = p.name;
                    q["min"] = p.min;
                    q["max"] = p.max;
                    q["default"] = p.def;
                    ps.push(q);
                }
                x["params"] = ps;
                items.push(x);
            }
            Json j = Json::object();
            j["role"] = role;
            j["engines"] = items;
            return ai::ToolOutcome{true, j.dump()};
        }});
    return tools;
}

std::string extractMgl(const std::string& answer) {
    std::string t = answer;
    // JSON plan
    const auto first = t.find_first_not_of(" \t\r\n");
    if (first != std::string::npos && t[first] == '{') return t.substr(first);
    // text plan: from the first line that starts with "MGL 1"
    std::size_t pos = std::string::npos;
    if (t.rfind("MGL 1", 0) == 0) pos = 0;
    else if (auto p = t.find("\nMGL 1"); p != std::string::npos) pos = p + 1;
    if (pos == std::string::npos) return {};
    t = t.substr(pos);
    // up to a closing code fence, if any
    if (auto f = t.find("\n```"); f != std::string::npos) t = t.substr(0, f + 1);
    if (t.empty() || t.back() != '\n') t += '\n';
    return t;
}

Result<Composition> generateRealArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, const RealArmBudget& b,
                                    ai::ModelProvider& provider, Cell* cellOut, std::string* mglOut) {
    using R = Result<Composition>;
    const RealArm* ra = findRealArm(arm);
    if (!ra) return R::fail("bench.unknown_arm", "no real-model arm " + arm);
    if (auto st = validateRealBudget(b); !st) return R::fail(st.error().code, st.error().message);
    Cell local;
    Cell& cell = cellOut ? *cellOut : local;
    cell = Cell{};
    cell.arm = arm;
    cell.promptId = p.id;
    cell.seed = seed;
    cell.status = "failed";
    cell.real = true;
    cell.mock = provider.isMock();
    const auto t0 = std::chrono::steady_clock::now();
    auto done = [&]() { cell.millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
    if (provider.isMock() && !b.allowMock) {
        cell.error = "bench.mock_refused: a scripted mock is never a benchmark result";
        done();
        return R::fail("bench.mock_refused", "a scripted mock is never a benchmark result");
    }
    if (cell.mock) cell.note = "scripted mock (protocol test): not a result";
    CellCounter counter(provider, cell);
    ai::StructuredRequest req;
    req.system = realArmSystemPrompt();
    req.turns = {{"user", realArmUserText(p), {}, {}}};
    req.maxTokens = b.maxTokens;
    const auto tools = ra->mode == RealArmMode::ToolLoop ? realArmTools(seed) : std::vector<ai::ClientTool>{};
    std::vector<std::string> lastDiagnostics;
    for (int attempt = 0; attempt <= b.maxRepairs; ++attempt) {
        if (attempt > 0) ++cell.repairs;
        std::string text;
        if (ra->mode == RealArmMode::DirectMgl) {
            auto r = counter.send(req);
            if (!r.ok && r.failure.code != "response.truncated") {
                cell.error = r.failure.code;
                done();
                return R::fail(r.failure.code, "the provider request failed");
            }
            text = r.text;
            req.turns.push_back({"assistant", text.empty() ? std::string("(no answer text)") : text, {}, {}});
        } else {
            ai::ToolLoopOptions lo;
            lo.maxIterations = b.maxToolIterations;
            auto lr = ai::runToolLoop(counter, req, tools, lo);
            cell.toolCalls += lr.toolCallsExecuted;
            if (!lr.ok) {
                // a provider failure stops the arm; a tool-protocol outcome of the model (loop limit, truncation, unknown
                // tool) ends this cell without a further request
                cell.error = lr.failure.code;
                done();
                return R::fail(lr.failure.code.empty() ? std::string("bench.real.tool_loop") : lr.failure.code, "the tool loop failed");
            }
            text = lr.text;
            req.turns = lr.transcript;
            if (req.turns.empty() || req.turns.back().role != "assistant" || !req.turns.back().toolCalls.empty())
                req.turns.push_back({"assistant", text.empty() ? std::string("(no answer text)") : text, {}, {}});
        }
        const std::string mgl = extractMgl(text);
        PlanCheck pc = checkPlan(mgl, seed, std::numeric_limits<std::size_t>::max());  // MG-3103: the full list
        {  // MG-1255: every checked answer is one turn of the cell record, with its own errors
            TurnRecord t;
            t.turn = attempt + 1;
            t.kind = attempt == 0 ? "first" : "repair";
            t.accepted = pc.composition.has_value();
            t.diagnostics = pc.diagnostics;
            t.diagnosticCount = pc.total;
            cell.turns.push_back(std::move(t));
        }
        if (pc.composition) {
            cell.evaluations = 1;
            cell.mglSha256 = sha256Hex(mgl);
            if (mglOut) *mglOut = mgl;
            finishCell(*pc.composition, &cell);
            done();
            return *pc.composition;
        }
        lastDiagnostics = pc.diagnostics;
        if (attempt == b.maxRepairs) break;
        std::string msg = "The plan was not accepted by the MGL compiler. Diagnostics:\n";
        // The repair text is unchanged: it lists the first 20 errors (the turn record keeps all of them, MG-3103).
        const std::vector<std::string> shown(pc.diagnostics.begin(), pc.diagnostics.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(20, pc.diagnostics.size())));
        for (const auto& d : shown) msg += "- " + d + "\n";
        msg += "Answer again with the complete corrected MGL 1 document only.";
        req.turns.push_back({"user", msg, {}, {}});
    }
    cell.error = "bench.real.invalid_plan: " + (lastDiagnostics.empty() ? std::string("no accepted plan") : lastDiagnostics.front());
    done();
    (void)cfg;
    return R::fail("bench.real.invalid_plan", "no accepted plan after the repairs");
}

void refineToA4(Composition piece, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, const Cell& source, Cell* cell) {
    if (!cell) return;
    const auto t0 = std::chrono::steady_clock::now();
    *cell = Cell{};
    cell->arm = "A4";
    cell->promptId = p.id;
    cell->seed = seed;
    cell->status = "failed";
    cell->real = true;
    cell->mock = source.mock;
    cell->model = source.model;
    cell->mglSha256 = source.mglSha256;
    cell->evaluations = 1;
    refine(piece, seed, cfg.critiqueBudget, cell);
    const std::string skipped = cell->note;
    cell->note = "claude-direct-mgl plan of the same prompt and seed followed by the A1 refinement (no further request)" +
                 (skipped.empty() ? std::string() : "; " + skipped) + (source.mock ? "; scripted mock (protocol test): not a result" : "");
    finishCell(piece, cell);
    cell->millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

void computeComparisons(BenchReport& r) {
    r.comparisons.clear();
    std::map<std::string, std::map<std::string, const Cell*>> byArm;   // arm -> prompt#seed -> cell
    for (const auto& c : r.cells) byArm[c.arm][pairKey(c.promptId, c.seed)] = &c;
    static const std::vector<std::pair<std::string, std::pair<std::string, std::string>>> cmps = {
        {"A1 vs A0", {"A1", "A0"}}, {"A2 vs A1", {"A2", "A1"}}, {"A3 vs A1", {"A3", "A1"}}, {"A4 vs A1", {"A4", "A1"}}};
    // Exploratory real-model comparisons (not preregistered, never in the Holm family): only when both arms have cells.
    static const std::vector<std::pair<std::string, std::pair<std::string, std::string>>> realCmps = {
        {"local-llm vs A1", {"local-llm", "A1"}},
        {"local-llm-tools vs A1", {"local-llm-tools", "A1"}},
        {"claude-direct-mgl vs A1", {"claude-direct-mgl", "A1"}},
        {"claude-tools vs A1", {"claude-tools", "A1"}},
        {"local-llm-tools vs local-llm", {"local-llm-tools", "local-llm"}},
        {"claude-tools vs claude-direct-mgl", {"claude-tools", "claude-direct-mgl"}},
        {"claude-direct-mgl vs local-llm", {"claude-direct-mgl", "local-llm"}},
        {"claude-tools vs local-llm-tools", {"claude-tools", "local-llm-tools"}}};
    auto all = cmps;
    for (const auto& c : realCmps)
        if (byArm.count(c.second.first) && byArm.count(c.second.second)) all.push_back(c);
    const bool anyReal = std::any_of(r.cells.begin(), r.cells.end(), [](const Cell& c) { return c.real; });
    for (const auto& [id, arms] : all) {
        for (const auto& o : outcomes()) {
            ComparisonResult res;
            res.comparison = id;
            res.outcome = o.id;
            res.metric = o.metric;
            const bool prereg = std::any_of(cmps.begin(), cmps.end(), [&id = id](const auto& c) { return c.first == id; });
            res.primary = o.primary && prereg;
            auto t = byArm.find(arms.first), ref = byArm.find(arms.second);
            if (t == byArm.end() || ref == byArm.end()) {
                res.note = "arm " + (t == byArm.end() ? arms.first : arms.second) + " not run (blocked or absent)";
                r.comparisons.push_back(res);
                continue;
            }
            std::set<std::string> keys;
            for (const auto& [k, v] : t->second) keys.insert(k);
            for (const auto& [k, v] : ref->second) keys.insert(k);
            std::vector<double> diffs;
            for (const auto& k : keys) {
                auto a = t->second.find(k), b = ref->second.find(k);
                if (a == t->second.end() || b == ref->second.end() || a->second->status != "ok" || b->second->status != "ok" ||
                    a->second->mock || b->second->mock) { ++res.excluded; continue; }
                auto va = a->second->outcomes.find(o.id), vb = b->second->outcomes.find(o.id);
                if (va == a->second->outcomes.end() || vb == b->second->outcomes.end() || !va->second || !vb->second) { ++res.excluded; continue; }
                diffs.push_back(*va->second - *vb->second);
            }
            res.pairs = static_cast<int>(diffs.size());
            if (diffs.empty()) { res.note = "no complete pair: all " + std::to_string(res.excluded) + " pairs excluded (unknown value or failed cell)"; r.comparisons.push_back(res); continue; }
            res.run = true;
            res.meanDifference = stats::mean(diffs);
            res.test = stats::wilcoxonSignedRank(diffs);
            res.r = stats::rankBiserial(res.test);
            res.ci = stats::bootstrapRankBiserial(diffs, r.config.resamples, r.config.bootstrapSeed);
            if (res.test.n == 0) res.note = "no non-zero differences";
            r.comparisons.push_back(res);
        }
    }
    // Holm over the 12 preregistered primary cells: O1, O3 (here) and O6 (human study, owner-blocked: not run)
    std::vector<stats::FamilyCell> cells;
    for (const char* oid : {"O1", "O3", "O6"})
        for (const auto& [id, arms] : cmps) {
            stats::FamilyCell f;
            f.id = std::string(oid) + ":" + id;
            for (const auto& c : r.comparisons)
                if (c.outcome == oid && c.comparison == id && c.run) f.p = c.test.pTwoSided;
            cells.push_back(f);
        }
    r.family = stats::holm(cells, r.config.alpha);
    for (auto& c : r.comparisons)
        for (const auto& h : r.family)
            if (h.id == c.outcome + ":" + c.comparison) { c.holmAdjustedP = h.adjustedP; c.holmRejected = h.rejected; }
    r.limitations = {
        "Tuning-set (development) results: exploratory. The preregistered confirmatory analysis runs on the sealed holdout in the owner-run final evaluation, which has not been run.",
        "Outcomes are registered conformance metrics (estimates of conventional stylistic properties); a difference is not a difference in musical quality.",
        "Critique refinement (A1, A3) maximises the mean of " + std::to_string(fitnessMetrics().size()) +
            " conformance metrics that include interval.gap_fill (O5); A1/A3 gains on O5 are partly by construction. No primary outcome is in the fitness.",
        "Arm mapping operationalises the preregistration v1 arm descriptions with the current code; A0 runs today's round-1 code path, not the frozen round-1 binary.",
        "Human outcome O6 (owner-blocked study, MG-285) and arm A4 (no consent, credentials or budget) are not run and count as p = 1 in the Holm family.",
        "Real-model arms (local LLM, Claude direct MGL, Claude tools) are blocked; no provider was called; mocks are not results.",
        "Wall time is measured on one development machine and reported separately from the deterministic results."};
    if (anyReal) {
        r.limitations[4] =
            "Human outcome O6 (owner-blocked study, MG-285) is not run and counts as p = 1 in the Holm family; A4 vs A1 enters the family only "
            "when A4 cells exist, on the pairs where both arms have a value.";
        r.limitations[5] =
            "Real-model arms ran against real providers (owner, 2026-12-01: \"Build + Qwen + Claude\"); their cells are single samples of "
            "non-deterministic models, are not regenerable and are not part of any byte-identical check. Each real arm may cover a subset of "
            "the prompts and seeds; comparisons use only pairs present in both arms.";
        r.limitations.push_back(
            "Every real arm used the same system prompt, user text, max_tokens and repair count; the tool arms additionally had the two "
            "read-only MGL tools and up to the stated tool-loop iterations per attempt. The real-model comparisons are exploratory and "
            "outside the preregistered Holm family.");
    }
    std::map<std::string, std::pair<int, std::string>> failed;
    for (const auto& c : r.cells)
        if (c.status != "ok") { auto& f = failed[c.arm]; if (f.first++ == 0) f.second = c.error; }
    std::map<std::string, std::pair<int, std::string>> flagged;  // MG-1982
    for (const auto& c : r.cells)
        if (c.status == "ok" && mgl::countsApart(c.flags)) { auto& f = flagged[c.arm]; if (f.first++ == 0) f.second = c.promptId + ": " + mgl::songFlagsText(c.flags); }
    for (const auto& [arm, f] : flagged)
        r.limitations.push_back(std::to_string(f.first) + " cell(s) of arm " + arm + " gave a valid song that is flagged and not counted as a success (first: " + f.second +
                                "). They are kept, and the comparisons use the values they have. No flag is no proof of a good song.");
    for (const auto& [arm, f] : failed)
        r.limitations.push_back(std::to_string(f.first) + " cell(s) of arm " + arm + " failed and are excluded from every pair (first error: " + f.second +
                                "); the errors are recorded per cell.");
    std::map<std::string, std::map<std::string, int>> unknown;
    for (const auto& c : r.cells)
        for (const auto& o : outcomes()) {
            auto it = c.outcomes.find(o.id);
            if (c.status == "ok" && (it == c.outcomes.end() || !it->second)) ++unknown[c.arm][o.id];
        }
    for (const auto& [arm, byOutcome] : unknown)
        for (const auto& [oid, n] : byOutcome)
            r.limitations.push_back("Outcome " + oid + " is unknown for arm " + arm + " in " + std::to_string(n) +
                                    " cell(s) (the metric reports insufficient input, e.g. no chord map); those pairs are excluded and counted.");
}

Result<BenchReport> runBenchmark(const PromptSet& set, const BenchConfig& cfg, const std::atomic<bool>* cancel) {
    using R = Result<BenchReport>;
    if (auto st = validateConfig(cfg); !st) return R::fail(st.error().code, st.error().message);
    BenchReport r;
    r.config = cfg;
    r.promptSet = set.set;
    r.promptSha256 = set.sha256;
    r.catalogVersion = evo::kMutationCatalogVersion;
    const std::size_t n = cfg.maxPrompts > 0 ? std::min<std::size_t>(static_cast<std::size_t>(cfg.maxPrompts), set.prompts.size()) : set.prompts.size();
    r.prompts = static_cast<int>(n);
    for (std::size_t i = 0; i < n; ++i)
        for (auto seed : cfg.seeds)
            for (const auto& arm : cfg.arms) {
                if (cancel && cancel->load()) return R::fail("bench.cancelled", "benchmark cancelled");
                Cell c;
                (void)generateArm(arm, set.prompts[i], seed, cfg, &c);
                r.cells.push_back(c);
            }
    computeComparisons(r);
    return r;
}

Json reportToJson(const BenchReport& r) {
    Json j = Json::object();
    j["schema"] = kReportSchema;
    j["version"] = kReportVersion;
    j["disclaimer"] = kDisclaimer;
    j["preregistration_version"] = 1;
    Json cfg = Json::object();
    Json seeds = Json::array();
    for (auto s : r.config.seeds) seeds.push(static_cast<std::int64_t>(s));
    cfg["seeds"] = seeds;
    Json armList = Json::array();
    for (const auto& a : r.config.arms) armList.push(a);
    cfg["arms"] = armList;
    cfg["critique_budget"] = r.config.critiqueBudget;
    cfg["max_prompts"] = r.config.maxPrompts;
    cfg["resamples"] = r.config.resamples;
    cfg["bootstrap_seed"] = static_cast<std::int64_t>(r.config.bootstrapSeed);
    cfg["alpha"] = r.config.alpha;
    j["config"] = cfg;
    Json ps = Json::object();
    ps["set"] = r.promptSet;
    ps["sha256"] = r.promptSha256;
    ps["prompts"] = r.prompts;
    j["prompt_set"] = ps;
    if (!r.catalogVersion.empty()) j["catalog_version"] = r.catalogVersion;
    Json arms = Json::object();
    arms["A0"] = "round-1 path: prompt compiler -> algorithmic planner -> song request -> composeSong";
    arms["A1"] = "A2 followed by offline critique-guided refinement (MG-281) with the shared proposal budget";
    arms["A2"] = "same plan as round-1 plan JSON -> MGL migration 0 -> 1 -> MGL compiler (round-2 path), no critique";
    arms["A3"] = "direct preset request (no plan sections) followed by the same refinement and budget";
    j["arms"] = arms;
    Json fit = Json::object();
    Json fm = Json::array();
    Json overlap = Json::array();
    for (const auto& m : fitnessMetrics()) {
        fm.push(m);
        for (const auto& o : outcomes()) if (o.metric == m) overlap.push(o.id);
    }
    fit["metrics"] = fm;
    fit["definition"] = "mean normalised value of the listed metrics, unknown values skipped";
    fit["overlap_with_outcomes"] = overlap;
    fit["budget_per_cell"] = r.config.critiqueBudget;
    j["fitness"] = fit;
    Json oc = Json::array();
    for (const auto& o : outcomes()) {
        Json x = Json::object();
        x["id"] = o.id;
        x["metric"] = o.metric;
        x["primary"] = o.primary;
        oc.push(x);
    }
    j["outcomes"] = oc;
    Json cells = Json::array();
    for (const auto& c : r.cells) {
        Json x = Json::object();
        x["arm"] = c.arm;
        x["prompt"] = c.promptId;
        x["seed"] = static_cast<std::int64_t>(c.seed);
        x["status"] = c.status;
        if (!c.error.empty()) x["error"] = c.error;
        Json ov = Json::object();
        for (const auto& [k, v] : c.outcomes) ov[k] = v ? num(*v) : Json(nullptr);
        x["outcomes"] = ov;
        x["midi_sha256"] = c.midiSha256;
        x["evaluations"] = c.evaluations;
        x["proposals"] = c.proposals;
        x["accepted"] = c.accepted;
        x["fitness_start"] = num(c.fitnessStart);
        x["fitness_end"] = num(c.fitnessEnd);
        if (!c.note.empty()) x["note"] = c.note;
        gen::addEngineSwapList(x, c.engineSwaps);
        if (c.real) {
            x["real"] = true;
            x["mock"] = c.mock;
            x["model"] = c.model;
            x["requests"] = c.requests;
            x["repairs"] = c.repairs;
            x["tool_calls"] = c.toolCalls;
            x["input_tokens"] = c.inputTokens;
            x["output_tokens"] = c.outputTokens;
            x["reasoning_tokens"] = c.reasoningTokens;
            x["cache_write_tokens"] = c.cacheWriteTokens;
            x["cache_read_tokens"] = c.cacheReadTokens;
            x["usage_complete"] = c.usageComplete;
            x["usd"] = num(c.usd);
            x["mgl_sha256"] = c.mglSha256;
            if (!c.flags.empty()) x["flags"] = mgl::songFlagsJson(c.flags);  // MG-1982
            Json sr = Json::array();
            for (const auto& s : c.stopReasons) sr.push(Json(s));
            x["stop_reasons"] = sr;
            if (!c.turns.empty()) {  // MG-1255: written only when there are turns (older records stay byte-identical)
                Json ts = Json::array();
                for (const auto& t : c.turns) {
                    Json tj = Json::object();
                    tj["turn"] = t.turn;
                    tj["kind"] = t.kind;
                    tj["accepted"] = t.accepted;
                    Json ds = Json::array();
                    for (const auto& d : t.diagnostics) ds.push(Json(d));
                    tj["diagnostics"] = ds;
                    tj["diagnostic_count"] = t.diagnosticCount;
                    ts.push(tj);
                }
                x["turns"] = ts;
            }
        }
        cells.push(x);
    }
    j["cells"] = cells;
    Json cmp = Json::array();
    for (const auto& c : r.comparisons) {
        Json x = Json::object();
        x["comparison"] = c.comparison;
        x["outcome"] = c.outcome;
        x["metric"] = c.metric;
        x["primary"] = c.primary;
        x["run"] = c.run;
        x["note"] = c.note;
        x["pairs"] = c.pairs;
        x["excluded_pairs"] = c.excluded;
        if (c.run) {
            x["mean_difference"] = num(c.meanDifference);
            x["zeros"] = c.test.zeros;
            x["n_nonzero"] = c.test.n;
            x["w_plus"] = num(c.test.wPlus);
            x["w_minus"] = num(c.test.wMinus);
            x["p"] = numP(c.test.pTwoSided);
            x["exact"] = c.test.exact;
            x["rank_biserial"] = num(c.r);
            x["ci95"] = Json(JsonArray{num(c.ci.low), num(c.ci.high)});
        }
        if (c.primary) {
            x["holm_adjusted_p"] = numP(c.holmAdjustedP);
            x["holm_rejected"] = c.holmRejected;
        }
        cmp.push(x);
    }
    j["comparisons"] = cmp;
    Json fam = Json::array();
    for (const auto& h : r.family) {
        Json x = Json::object();
        x["cell"] = h.id;
        x["run"] = h.run;
        x["p"] = numP(h.p);
        x["adjusted_p"] = numP(h.adjustedP);
        x["rejected"] = h.rejected;
        fam.push(x);
    }
    j["holm_family"] = fam;
    // real-model arm summaries (measured usage; mock cells are never counted)
    std::map<std::string, Json> realSummary;
    double usdTotal = 0.0;
    std::int64_t tokTotal = 0, reqTotal = 0;
    {
        std::vector<std::string> order;
        for (const auto& c : r.cells) {
            if (!c.real || c.mock) continue;
            if (!realSummary.count(c.arm)) {
                Json s = Json::object();
                s["arm"] = c.arm;
                s["cells"] = 0;
                s["ok"] = 0;
                s["failed"] = 0;
                s["requests"] = 0;
                s["repairs"] = 0;
                s["tool_calls"] = 0;
                s["input_tokens"] = 0;
                s["output_tokens"] = 0;
                s["reasoning_tokens"] = 0;
                s["usd"] = 0.0;
                s["usage_complete"] = true;
                realSummary[c.arm] = s;
            }
            Json& s = realSummary[c.arm];
            s["cells"] = s["cells"].asInt() + 1;
            // MG-1982: "flagged" is written only when it is not 0, so reports without flagged cells keep their bytes.
            const char* outcome = c.status != "ok" ? "failed" : mgl::countsApart(c.flags) ? "flagged" : "ok";
            s[outcome] = s[outcome].asInt() + 1;
            s["requests"] = s["requests"].asInt() + c.requests;
            s["repairs"] = s["repairs"].asInt() + c.repairs;
            s["tool_calls"] = s["tool_calls"].asInt() + c.toolCalls;
            s["input_tokens"] = s["input_tokens"].asInt() + c.inputTokens;
            s["output_tokens"] = s["output_tokens"].asInt() + c.outputTokens;
            s["reasoning_tokens"] = s["reasoning_tokens"].asInt() + c.reasoningTokens;
            s["usd"] = num(s["usd"].asDouble() + c.usd);
            if (!c.usageComplete) s["usage_complete"] = false;
            usdTotal += c.usd;
            tokTotal += c.inputTokens + c.outputTokens;
            reqTotal += c.requests;
        }
    }
    Json blocked = Json::array();
    for (const auto& b : blockedArms()) {
        Json x = Json::object();
        x["id"] = b.id;
        x["description"] = b.description;
        if (auto it = realSummary.find(b.id); it != realSummary.end()) {
            x["status"] = "run";
            x["reason"] = "real-model run (owner, 2026-12-01: \"Build + Qwen + Claude\"); cells are in this report";
            x["results"] = it->second;
        } else {
            x["status"] = b.status;
            x["reason"] = realSummary.empty() ? b.reason : std::string("not run in this real-model run");
            x["results"] = Json(nullptr);
        }
        blocked.push(x);
    }
    j["blocked_arms"] = blocked;
    if (!realSummary.empty()) {
        Json ra = Json::array();
        for (const auto& [id, s] : realSummary) ra.push(s);
        j["real_arms"] = ra;
    }
    Json cost = Json::object();
    if (realSummary.empty()) {
        cost["usd"] = 0.0;
        cost["tokens"] = 0;
        cost["network_calls"] = 0;
        cost["note"] = "offline arms only; no provider was called";
    } else {
        cost["usd"] = num(usdTotal);
        cost["tokens"] = tokTotal;
        cost["network_calls"] = reqTotal;
        cost["note"] = "offline arms cost 0; real-model arms: measured provider usage (input + output tokens, provider requests), USD from "
                       "the official price for Claude and 0 for the local model";
    }
    j["cost"] = cost;
    if (!r.realRun.isNull()) j["real_run"] = r.realRun;
    Json lim = Json::array();
    for (const auto& l : r.limitations) lim.push(l);
    j["limitations"] = lim;
    return j;
}

Json timingToJson(const BenchReport& r) {
    Json j = Json::object();
    j["schema"] = "midigenesis.comparative-benchmark-timing";
    j["note"] = "Wall-clock milliseconds per cell on the machine that ran the benchmark; indicative only, not deterministic.";
    Json arms = Json::object();
    for (const auto& arm : offlineArms()) {
        std::vector<double> ms;
        int evals = 0;
        for (const auto& c : r.cells) if (c.arm == arm) { ms.push_back(c.millis); evals += c.evaluations; }
        Json x = Json::object();
        x["cells"] = static_cast<std::int64_t>(ms.size());
        double total = 0.0;
        for (double v : ms) total += v;
        x["total_ms"] = std::round(total);
        x["median_ms"] = ms.empty() ? 0.0 : std::round(stats::median(ms) * 10.0) / 10.0;
        x["evaluations"] = evals;
        arms[arm] = x;
    }
    j["arms"] = arms;
    return j;
}

std::vector<std::string> turnRecordDefects(const Cell& c) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < c.turns.size(); ++i) {
        const TurnRecord& t = c.turns[i];
        const std::string at = "cell " + c.arm + " " + c.promptId + " seed " + std::to_string(c.seed) + " turn " + std::to_string(i + 1) + ": ";
        if (t.diagnostics.size() != static_cast<std::size_t>(std::max(t.diagnosticCount, 0)) || t.diagnosticCount < 0)
            out.push_back(at + std::to_string(t.diagnostics.size()) + " diagnostics listed, " + std::to_string(t.diagnosticCount) + " counted");
        if (t.turn != static_cast<int>(i + 1)) out.push_back(at + "numbered " + std::to_string(t.turn));
        if (t.kind != (i == 0 ? "first" : "repair")) out.push_back(at + "kind '" + t.kind + "', want '" + (i == 0 ? "first" : "repair") + "'");
        if (t.accepted && i + 1 != c.turns.size()) out.push_back(at + "accepted, but a later turn follows");
        if (t.accepted && t.diagnosticCount != 0) out.push_back(at + "accepted with diagnostics");
        if (!t.accepted && t.diagnosticCount < 1) out.push_back(at + "not accepted and no diagnostics");
    }
    return out;
}

Result<BenchReport> reportFromJson(const Json& j) {
    using R = Result<BenchReport>;
    auto bad = [](const std::string& m) { return R::fail("bench.bad_report", m); };
    if (!j.isObject() || j["schema"].asString() != kReportSchema || j["version"].asInt() != kReportVersion) return bad("not a comparative benchmark report v1");
    BenchReport r;
    const auto& cfg = j["config"];
    r.config.seeds.clear();
    for (const auto& s : cfg["seeds"].asArray()) r.config.seeds.push_back(static_cast<std::uint64_t>(s.asInt()));
    r.config.arms.clear();
    for (const auto& a : cfg["arms"].asArray()) r.config.arms.push_back(a.asString());
    r.config.critiqueBudget = static_cast<int>(cfg["critique_budget"].asInt());
    r.config.maxPrompts = static_cast<int>(cfg["max_prompts"].asInt());
    r.config.resamples = static_cast<int>(cfg["resamples"].asInt());
    r.config.bootstrapSeed = static_cast<std::uint64_t>(cfg["bootstrap_seed"].asInt());
    r.config.alpha = cfg["alpha"].asDouble();
    if (auto st = validateConfig(r.config); !st) return bad(st.error().message);
    r.promptSet = j["prompt_set"]["set"].asString();
    r.promptSha256 = j["prompt_set"]["sha256"].asString();
    r.catalogVersion = j["catalog_version"].asString();
    r.prompts = static_cast<int>(j["prompt_set"]["prompts"].asInt());
    if (r.promptSet != "tuning" && r.promptSet != "holdout") return bad("unknown prompt set");
    if (!j["cells"].isArray()) return bad("cells missing");
    for (const auto& x : j["cells"].asArray()) {
        Cell c;
        c.arm = x["arm"].asString();
        c.promptId = x["prompt"].asString();
        c.seed = static_cast<std::uint64_t>(x["seed"].asInt());
        c.status = x["status"].asString();
        c.error = x["error"].asString();
        if (c.arm.empty() || c.promptId.empty() || (c.status != "ok" && c.status != "failed")) return bad("cell needs arm, prompt and status");
        if (!x["real"].asBool() && std::find(offlineArms().begin(), offlineArms().end(), c.arm) == offlineArms().end())
            return bad("cell of arm " + c.arm + " is neither an offline arm nor a real-model cell");
        for (const auto& [k, v] : x["outcomes"].asObject()) c.outcomes[k] = v.isNull() ? std::nullopt : std::optional<double>(v.asDouble());
        c.midiSha256 = x["midi_sha256"].asString();
        c.evaluations = static_cast<int>(x["evaluations"].asInt());
        c.proposals = static_cast<int>(x["proposals"].asInt());
        c.accepted = static_cast<int>(x["accepted"].asInt());
        c.fitnessStart = x["fitness_start"].asDouble();
        c.fitnessEnd = x["fitness_end"].asDouble();
        c.note = x["note"].asString();
        c.flags = mgl::songFlagsFromJson(x["flags"]);
        c.engineSwaps = gen::engineSwapsFromJson(x["engine_swaps"]);
        if (x["real"].asBool()) {
            c.real = true;
            c.mock = x["mock"].asBool();
            c.model = x["model"].asString();
            c.requests = static_cast<int>(x["requests"].asInt());
            c.repairs = static_cast<int>(x["repairs"].asInt());
            c.toolCalls = static_cast<int>(x["tool_calls"].asInt());
            c.inputTokens = x["input_tokens"].asInt();
            c.outputTokens = x["output_tokens"].asInt();
            c.reasoningTokens = x["reasoning_tokens"].asInt();
            c.cacheWriteTokens = x["cache_write_tokens"].asInt();
            c.cacheReadTokens = x["cache_read_tokens"].asInt();
            c.usageComplete = x["usage_complete"].asBool(true);
            c.usd = x["usd"].asDouble();
            c.mglSha256 = x["mgl_sha256"].asString();
            for (const auto& s : x["stop_reasons"].asArray()) c.stopReasons.push_back(s.asString());
            for (const auto& tj : x["turns"].asArray()) {  // MG-1255: absent in older reports (no turns)
                TurnRecord t;
                t.turn = static_cast<int>(tj["turn"].asInt());
                t.kind = tj["kind"].asString();
                t.accepted = tj["accepted"].asBool();
                for (const auto& d : tj["diagnostics"].asArray()) t.diagnostics.push_back(d.asString());
                t.diagnosticCount = static_cast<int>(tj["diagnostic_count"].asInt());
                c.turns.push_back(std::move(t));
            }
        }
        if (const auto defects = turnRecordDefects(c); !defects.empty())  // MG-3103: a cut or broken turn list is refused
            return R::fail("bench.turns_incomplete", defects.front());
        r.cells.push_back(c);
    }
    if (j["real_run"].isObject()) r.realRun = j["real_run"];
    computeComparisons(r);
    return r;
}

}  // namespace mg::bench
