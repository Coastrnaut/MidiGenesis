// MG-254 declarative generator pipelines. See midigenesis/generators/pipeline.h for the contract.
#include "midigenesis/generators/pipeline.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
using theory::pc;
using Notes = std::vector<Note>;

Error err(const std::string& code, const std::string& msg) { return Error{"pipeline." + code, msg}; }
Error stageErr(const std::string& code, const std::string& stage, const std::string& msg) { return err(code, "stage '" + stage + "': " + msg); }
Error restage(const Error& e, const std::string& stage) { return Error{e.code, "stage '" + stage + "': " + e.message}; }

bool isPercussionRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

void canonicalize(Notes& v) {
    for (auto& n : v) { n.id = 0; n.locked = false; }
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
}

std::string fmt(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", v);
    return b;
}

// ---------------- transform table ----------------
struct ArgSpec { const char* name; double min, max; bool integer, required; double def; };
struct TransformSpec { const char* name; bool pitchOnly; const char* text; std::vector<ArgSpec> args; };

const std::vector<TransformSpec>& transformSpecs() {
    static const std::vector<TransformSpec> t = {
        {"transpose", true, nullptr, {{"semitones", -48, 48, true, true, 0}}},
        {"transpose_degrees", true, nullptr, {{"steps", -21, 21, true, true, 0}}},
        {"invert", true, nullptr, {{"axis", 0, 127, true, true, 0}}},
        {"retrograde", false, nullptr, {}},
        {"augment", false, nullptr, {{"factor", 2, 4, true, true, 0}}},
        {"diminish", false, nullptr, {{"factor", 2, 4, true, true, 0}}},
        {"sequence", true, nullptr, {{"interval", -24, 24, true, true, 0}, {"repetitions", 1, kPipelineMaxRepetitions, true, true, 0}}},
        {"snap_chord", true, nullptr, {}},
        {"quantize", false, nullptr, {{"grid", 10, 1920, true, true, 0}}},
        {"groove", false, "template", {{"amount", 0, 1, false, true, 0}}},
        {"velocity", false, nullptr, {{"scale", 0, 4, false, false, 1}, {"offset", -127, 127, true, false, 0}}},
        {"humanize", false, nullptr, {{"amount", 0, 1, false, true, 0}}},
        {"articulation", false, "value", {}},
        {"double_octave", true, nullptr, {{"octaves", -3, 3, true, true, 0}}},
        {"clamp_range", true, nullptr, {{"low", 0, 127, true, true, 0}, {"high", 0, 127, true, true, 0}}},
    };
    return t;
}
const TransformSpec* findTransform(const std::string& n) {
    for (const auto& s : transformSpecs()) if (n == s.name) return &s;
    return nullptr;
}
const std::vector<std::pair<const char*, Articulation>>& articulations() {
    static const std::vector<std::pair<const char*, Articulation>> a = {{"normal", Articulation::Normal}, {"staccato", Articulation::Staccato},
        {"legato", Articulation::Legato}, {"accent", Articulation::Accent}, {"tenuto", Articulation::Tenuto}, {"marcato", Articulation::Marcato}};
    return a;
}

Status validateTransform(const PipelineTransform& t, LayerType type) {
    const TransformSpec* s = findTransform(t.name);
    if (!s) return err("unknown_transform", "unknown transform '" + t.name + "'");
    if (s->pitchOnly && type == LayerType::Percussion) return err("type_mismatch", "transform '" + t.name + "' changes pitch and needs a pitched layer");
    for (const auto& [k, v] : t.args) {
        auto it = std::find_if(s->args.begin(), s->args.end(), [&](const ArgSpec& a) { return k == a.name; });
        if (it == s->args.end()) return err("bad_param", "transform '" + t.name + "' has no argument '" + k + "'");
        if (!std::isfinite(v) || v < it->min || v > it->max) return err("bad_param", "argument '" + k + "' of '" + t.name + "' outside [" + fmt(it->min) + ", " + fmt(it->max) + "]");
        if (it->integer && v != std::floor(v)) return err("bad_param", "argument '" + k + "' of '" + t.name + "' must be an integer");
    }
    for (const auto& a : s->args)
        if (a.required && !t.args.count(a.name)) return err("bad_param", "transform '" + t.name + "' needs argument '" + a.name + "'");
    if (!s->text && !t.text.empty()) return err("bad_param", "transform '" + t.name + "' takes no text argument");
    if (t.name == "groove" && !findGroove(t.text)) return err("bad_param", "unknown groove template '" + t.text + "'");
    if (t.name == "articulation") {
        bool known = false;
        for (const auto& [n, a] : articulations()) known = known || t.text == n;
        if (!known) return err("bad_param", "unknown articulation '" + t.text + "'");
    }
    if (t.name == "double_octave" && t.args.at("octaves") == 0) return err("bad_param", "double_octave needs a non-zero octave offset");
    if (t.name == "clamp_range" && t.args.at("high") - t.args.at("low") < 11) return err("bad_param", "clamp_range needs high - low >= 11");
    return okStatus();
}

double arg(const PipelineTransform& t, const char* name) {
    auto it = t.args.find(name);
    if (it != t.args.end()) return it->second;
    for (const auto& a : findTransform(t.name)->args) if (std::string(a.name) == name) return a.def;
    return 0.0;
}
int iarg(const PipelineTransform& t, const char* name) { return static_cast<int>(std::lround(arg(t, name))); }

std::vector<int> tonicTriad(const Context& ctx) {
    Scale s = ctx.scale();
    std::vector<int> pcs = {pc(ctx.key.tonic)};
    if (s.intervals.size() >= 5) { pcs.push_back(pc(ctx.key.tonic + s.intervals[2])); pcs.push_back(pc(ctx.key.tonic + s.intervals[4])); }
    else pcs.push_back(pc(ctx.key.tonic + 7));
    return pcs;
}
std::vector<int> chordTonesAt(const Context& ctx, Tick t, bool* fallback) {
    const ChordEvent* ch = ctx.chordAt(t);
    if (ch && !ch->pitchClasses.empty()) {
        std::vector<int> v;
        for (int p : ch->pitchClasses) v.push_back(pc(p));
        return v;
    }
    if (fallback) *fallback = true;
    return tonicTriad(ctx);
}
bool hasPc(const std::vector<int>& pcs, int p) { return std::find(pcs.begin(), pcs.end(), pc(p)) != pcs.end(); }

Status checkPitch(int p, const std::string& what) {
    if (p < 0 || p > 127) return err("pitch_out_of_range", what + " would move a note to pitch " + std::to_string(p) + " (outside 0..127)");
    return okStatus();
}
Status checkCap(const Notes& v) {
    if (v.size() > kPipelineMaxNotes) return err("too_many_notes", "layer has " + std::to_string(v.size()) + " notes (limit " + std::to_string(kPipelineMaxNotes) + ")");
    return okStatus();
}

std::string transformLabel(const PipelineTransform& t) {
    std::string s = t.name;
    std::string inner;
    for (const auto& [k, v] : t.args) inner += (inner.empty() ? "" : ",") + k + "=" + fmt(v);
    if (!t.text.empty()) inner += (inner.empty() ? "" : ",") + t.text;
    return inner.empty() ? s : s + "(" + inner + ")";
}

// ---------------- JSON helpers ----------------
Result<int> intField(const Json& j, const std::string& key, const std::string& where) {
    const Json& v = j[key];
    if (!v.isNumber() || !std::isfinite(v.asDouble()) || v.asDouble() != std::floor(v.asDouble()) || std::fabs(v.asDouble()) > 1e9)
        return err("bad_param", where + ": '" + key + "' must be an integer");
    return static_cast<int>(v.asInt(static_cast<std::int64_t>(v.asDouble())));
}
Result<TrackRole> roleField(const Json& v, const std::string& where) {
    if (!v.isString()) return err("bad_param", where + ": 'role' must be a role name");
    auto r = roleFromName(v.asString());
    if (!r) return err("bad_param", where + ": unknown role '" + v.asString() + "'");
    return r.value();
}
Result<std::map<std::string, double>> numberMap(const Json& v, const std::string& where) {
    if (!v.isObject()) return err("bad_param", where + " must be an object of numbers");
    std::map<std::string, double> m;
    for (const auto& [k, x] : v.asObject()) {
        if (!x.isNumber()) return err("bad_param", where + ": '" + k + "' must be a number");
        m[k] = x.asDouble();
    }
    return m;
}
Result<std::string> stringField(const Json& v, const std::string& where) {
    if (!v.isString()) return err("bad_param", where + " must be a string");
    return v.asString();
}
}  // namespace

std::string layerTypeName(LayerType t) { return t == LayerType::Percussion ? "percussion" : "pitched"; }

const PipelineLayer* PipelineResult::layer(const std::string& id) const {
    for (const auto& l : layers) if (l.id == id) return &l;
    return nullptr;
}

// ---------------- parsing ----------------
Result<Pipeline> parsePipeline(const Json& doc) {
    using R = Result<Pipeline>;
    if (!doc.isObject() || doc["schema"].asString() != kPipelineSchema) return R(err("bad_schema", std::string("document schema must be '") + kPipelineSchema + "'"));
    if (!doc["version"].isInt() || doc["version"].asInt() != kPipelineVersion) return R(err("bad_version", "unsupported pipeline version (expected 1)"));
    static const std::set<std::string> top = {"schema", "version", "seed", "startBar", "bars", "stages", "outputs", "description", "guardPadBass", "oneNoteRiff"};
    for (const auto& [k, v] : doc.asObject()) if (!top.count(k)) return R(err("bad_param", "unknown document key '" + k + "'"));
    Pipeline p;
    if (doc.contains("seed")) {
        const Json& s = doc["seed"];
        if (!s.isInt() || s.asInt() < 0) return R(err("bad_param", "'seed' must be a non-negative integer"));
        p.seed = static_cast<std::uint64_t>(s.asInt());
    }
    if (doc.contains("startBar")) { auto v = intField(doc, "startBar", "document"); if (!v) return R(v.error()); p.startBar = v.value(); }
    if (doc.contains("bars")) { auto v = intField(doc, "bars", "document"); if (!v) return R(v.error()); p.bars = v.value(); }
    if (doc.contains("guardPadBass")) {  // MG-1544
        if (!doc["guardPadBass"].isBool()) return R(err("bad_param", "'guardPadBass' must be true or false"));
        p.guardPadBass = doc["guardPadBass"].asBool();
    }
    if (doc.contains("oneNoteRiff")) {
        if (!doc["oneNoteRiff"].isArray() || !p.guardPadBass.value_or(false)) return R(err("bad_param", "'oneNoteRiff' is a list of roles and needs 'guardPadBass': true"));
        for (const auto& x : doc["oneNoteRiff"].asArray()) { auto v = roleField(x, "document 'oneNoteRiff'"); if (!v) return R(v.error()); p.oneNoteRiff.push_back(v.value()); }
    }
    if (doc.contains("description") && !doc["description"].isString()) return R(err("bad_param", "'description' must be a string"));
    if (doc.contains("stages")) {
        if (!doc["stages"].isArray()) return R(err("bad_param", "'stages' must be an array"));
        static const std::set<std::string> keys = {"id", "op", "input", "inputs", "rhythm", "pitch", "strategy", "role", "low", "high", "params", "transforms", "every"};
        std::size_t idx = 0;
        for (const auto& js : doc["stages"].asArray()) {
            std::string where = "stage #" + std::to_string(idx++);
            if (!js.isObject()) return R(err("bad_param", where + " must be an object"));
            for (const auto& [k, v] : js.asObject()) if (!keys.count(k)) return R(err("bad_param", where + ": unknown key '" + k + "'"));
            PipelineStage s;
            auto id = stringField(js["id"], where + " 'id'");
            if (!id) return R(id.error());
            s.id = id.value();
            where = "stage '" + s.id + "'";
            auto op = stringField(js["op"], where + " 'op'");
            if (!op) return R(op.error());
            s.op = op.value();
            if (js.contains("input")) { auto v = stringField(js["input"], where + " 'input'"); if (!v) return R(v.error()); s.inputs.push_back(v.value()); }
            if (js.contains("rhythm") || js.contains("pitch")) {
                auto a = stringField(js["rhythm"], where + " 'rhythm'");
                if (!a) return R(a.error());
                auto b = stringField(js["pitch"], where + " 'pitch'");
                if (!b) return R(b.error());
                s.inputs.push_back(a.value());
                s.inputs.push_back(b.value());
            }
            if (js.contains("inputs")) {
                if (!js["inputs"].isArray()) return R(err("bad_param", where + ": 'inputs' must be an array"));
                for (const auto& x : js["inputs"].asArray()) { auto v = stringField(x, where + " input"); if (!v) return R(v.error()); s.inputs.push_back(v.value()); }
            }
            if (js.contains("strategy")) { auto v = stringField(js["strategy"], where + " 'strategy'"); if (!v) return R(v.error()); s.strategy = v.value(); }
            if (js.contains("role")) { auto v = roleField(js["role"], where); if (!v) return R(v.error()); s.role = v.value(); }
            if (js.contains("low")) { auto v = intField(js, "low", where); if (!v) return R(v.error()); s.low = v.value(); }
            if (js.contains("high")) { auto v = intField(js, "high", where); if (!v) return R(v.error()); s.high = v.value(); }
            if (js.contains("every")) { auto v = intField(js, "every", where); if (!v) return R(v.error()); s.every = v.value(); }
            if (js.contains("params")) { auto v = numberMap(js["params"], where + " 'params'"); if (!v) return R(v.error()); s.params = v.value(); }
            if (js.contains("transforms")) {
                if (!js["transforms"].isArray()) return R(err("bad_param", where + ": 'transforms' must be an array"));
                for (const auto& jt : js["transforms"].asArray()) {
                    if (!jt.isObject() || !jt["name"].isString()) return R(err("bad_param", where + ": every transform needs a 'name'"));
                    PipelineTransform t;
                    t.name = jt["name"].asString();
                    for (const auto& [k, v] : jt.asObject()) {
                        if (k == "name") continue;
                        if (k == "template" || k == "value") {
                            if (!v.isString()) return R(err("bad_param", where + ": '" + k + "' must be a string"));
                            t.text = v.asString();
                        } else if (v.isNumber()) t.args[k] = v.asDouble();
                        else return R(err("bad_param", where + ": transform argument '" + k + "' must be a number"));
                    }
                    s.transforms.push_back(std::move(t));
                }
            }
            p.stages.push_back(std::move(s));
        }
    }
    if (doc.contains("outputs")) {
        if (!doc["outputs"].isArray()) return R(err("bad_param", "'outputs' must be an array"));
        for (const auto& jo : doc["outputs"].asArray()) {
            if (!jo.isObject()) return R(err("bad_param", "every output must be an object"));
            for (const auto& [k, v] : jo.asObject()) if (k != "layer" && k != "role" && k != "track") return R(err("bad_param", "output: unknown key '" + k + "'"));
            PipelineOutput o;
            auto l = stringField(jo["layer"], "output 'layer'");
            if (!l) return R(l.error());
            o.layer = l.value();
            auto r = roleField(jo["role"], "output '" + o.layer + "'");
            if (!r) return R(r.error());
            o.role = r.value();
            if (jo.contains("track")) {
                if (!jo["track"].isInt() || jo["track"].asInt() <= 0) return R(err("bad_param", "output '" + o.layer + "': 'track' must be a positive integer"));
                o.track = static_cast<StableId>(jo["track"].asInt());
            }
            p.outputs.push_back(std::move(o));
        }
    }
    return p;
}

Result<Pipeline> parsePipelineText(std::string_view text) {
    Json::Limits lim;
    lim.maxBytes = 1024 * 1024;
    lim.maxDepth = 32;
    lim.maxElements = 100000;
    auto j = Json::parse(text, lim);
    if (!j) return Result<Pipeline>(err("bad_json", "pipeline document is not valid JSON: " + j.error().message));
    return parsePipeline(j.value());
}

// ---------------- validation ----------------
namespace {
struct LayerSig { LayerType type; TrackRole role; };
struct Resolved { LayerSig sig; int low = 0, high = 0; };

bool validId(const std::string& id) {
    if (id.empty() || id.size() > 32) return false;
    for (char ch : id) if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_')) return false;
    return true;
}

Result<Resolved> resolveStage(const PipelineStage& s, const std::map<std::string, LayerSig>& known, const GeneratorRegistry& reg) {
    using R = Result<Resolved>;
    auto ref = [&](const std::string& id) -> Result<LayerSig> {
        auto it = known.find(id);
        if (it == known.end()) return stageErr("unknown_layer", s.id, "layer '" + id + "' is not defined by an earlier stage");
        return it->second;
    };
    auto range = [&](int defLow, int defHigh, Resolved& out) -> Status {
        out.low = s.low.value_or(defLow);
        out.high = s.high.value_or(defHigh);
        if (out.low < 0 || out.high > 127 || out.low >= out.high) return stageErr("bad_param", s.id, "range must satisfy 0 <= low < high <= 127");
        return okStatus();
    };
    const bool isGen = s.op == "generate";
    if (!isGen && (!s.strategy.empty() || !s.params.empty())) return R(stageErr("bad_param", s.id, "'strategy' and 'params' apply to generate stages only"));
    if (s.op != "transform" && !s.transforms.empty()) return R(stageErr("bad_param", s.id, "'transforms' apply to transform stages only"));
    Resolved out;
    if (isGen) {
        if (!s.inputs.empty()) return R(stageErr("bad_param", s.id, "generate stages take no input layers"));
        auto info = reg.info(s.strategy);
        if (!info) return R(stageErr("unknown_strategy", s.id, "unknown strategy '" + s.strategy + "'"));
        if (!reg.enabled(s.strategy)) return R(stageErr("disabled_strategy", s.id, "strategy '" + s.strategy + "' is disabled"));
        const auto& roles = info.value().roles;
        TrackRole role = s.role.value_or(roles.empty() ? TrackRole::Lead : roles.front());
        if (!roles.empty() && std::find(roles.begin(), roles.end(), role) == roles.end())
            return R(stageErr("role_mismatch", s.id, "strategy '" + s.strategy + "' does not support role '" + roleName(role) + "'"));
        for (const auto& [k, v] : s.params) {
            auto it = std::find_if(info.value().params.begin(), info.value().params.end(), [&](const ParamSpec& p) { return p.name == k; });
            if (it == info.value().params.end()) return R(stageErr("bad_param", s.id, "strategy '" + s.strategy + "' has no parameter '" + k + "'"));
            if (!std::isfinite(v) || v < it->min || v > it->max) return R(stageErr("bad_param", s.id, "parameter '" + k + "' outside [" + fmt(it->min) + ", " + fmt(it->max) + "]"));
        }
        StrategyInfo tmp = info.value();
        tmp.roles = {role};
        StrategyInput def = catalogFixtureInput(tmp);
        if (auto st = range(def.low, def.high, out); !st) return R(st.error());
        out.sig = {isPercussionRole(role) ? LayerType::Percussion : LayerType::Pitched, role};
        return out;
    }
    if (s.op == "transform") {
        if (s.inputs.size() != 1) return R(stageErr("bad_param", s.id, "transform stages take exactly one input"));
        auto in = ref(s.inputs[0]);
        if (!in) return R(in.error());
        if (s.transforms.size() > kPipelineMaxTransforms) return R(stageErr("too_many_transforms", s.id, std::to_string(s.transforms.size()) + " transforms (limit " + std::to_string(kPipelineMaxTransforms) + ")"));
        for (const auto& t : s.transforms)
            if (auto st = validateTransform(t, in.value().type); !st) return R(restage(st.error(), s.id));
        out.sig = in.value();
        return out;
    }
    if (s.op == "follow") {
        if (s.inputs.size() != 1) return R(stageErr("bad_param", s.id, "follow stages take exactly one source layer"));
        auto in = ref(s.inputs[0]);
        if (!in) return R(in.error());
        if (in.value().type != LayerType::Pitched) return R(stageErr("type_mismatch", s.id, "follow needs a pitched source layer"));
        TrackRole role = s.role.value_or(TrackRole::Bass);
        if (isPercussionRole(role)) return R(stageErr("type_mismatch", s.id, "a follow layer is pitched; role '" + roleName(role) + "' is percussion"));
        if (s.every < 1 || s.every > 8) return R(stageErr("bad_param", s.id, "'every' must be 1..8 beats"));
        if (auto st = range(28, 55, out); !st) return R(st.error());
        out.sig = {LayerType::Pitched, role};
        return out;
    }
    if (s.op == "rhythm_pitch") {
        if (s.inputs.size() != 2) return R(stageErr("bad_param", s.id, "rhythm_pitch needs 'rhythm' and 'pitch' layers"));
        auto a = ref(s.inputs[0]);
        if (!a) return R(a.error());
        auto b = ref(s.inputs[1]);
        if (!b) return R(b.error());
        if (b.value().type != LayerType::Pitched) return R(stageErr("type_mismatch", s.id, "the pitch source must be a pitched layer"));
        if (s.role) return R(stageErr("bad_param", s.id, "rhythm_pitch takes the role of its pitch layer"));
        out.sig = {LayerType::Pitched, b.value().role};
        return out;
    }
    if (s.op == "merge") {
        if (s.inputs.empty() || s.inputs.size() > kPipelineMaxMergeInputs) return R(stageErr("bad_param", s.id, "merge takes 1..8 layers"));
        std::optional<LayerSig> first;
        for (const auto& id : s.inputs) {
            auto in = ref(id);
            if (!in) return R(in.error());
            if (first && first->type != in.value().type) return R(stageErr("type_mismatch", s.id, "merge needs layers of one type (pitched or percussion)"));
            if (!first) first = in.value();
        }
        if (s.role) return R(stageErr("bad_param", s.id, "merge takes the role of its first layer"));
        out.sig = *first;
        return out;
    }
    return R(stageErr("unknown_op", s.id, "unknown operation '" + s.op + "'"));
}

Result<std::map<std::string, LayerSig>> validateAll(const Pipeline& p, const GeneratorRegistry& reg, std::vector<Resolved>* resolved) {
    using R = Result<std::map<std::string, LayerSig>>;
    if (p.stages.empty()) return R(err("empty", "a pipeline needs at least one stage"));
    if (p.stages.size() > kPipelineMaxStages) return R(err("too_many_stages", std::to_string(p.stages.size()) + " stages (limit " + std::to_string(kPipelineMaxStages) + ")"));
    if (p.outputs.size() > kPipelineMaxOutputs) return R(err("too_many_outputs", std::to_string(p.outputs.size()) + " outputs (limit " + std::to_string(kPipelineMaxOutputs) + ")"));
    if (p.startBar < 0 || p.startBar > kPipelineMaxStartBar || p.bars < 1 || p.bars > kPipelineMaxBars)
        return R(err("bad_region", "region must satisfy 0 <= startBar <= 1023 and 1 <= bars <= 64"));
    std::map<std::string, LayerSig> known;
    for (const auto& s : p.stages) {
        if (!validId(s.id)) return R(err("bad_id", "stage id '" + s.id + "' must match [a-z0-9_]{1,32}"));
        if (known.count(s.id)) return R(stageErr("duplicate_layer", s.id, "layer id defined twice"));
        auto r = resolveStage(s, known, reg);
        if (!r) return R(r.error());
        known[s.id] = r.value().sig;
        if (resolved) resolved->push_back(r.value());
    }
    std::set<std::pair<int, StableId>> targets;
    for (const auto& o : p.outputs) {
        auto it = known.find(o.layer);
        if (it == known.end()) return R(err("unknown_layer", "output refers to unknown layer '" + o.layer + "'"));
        if ((it->second.type == LayerType::Percussion) != isPercussionRole(o.role))
            return R(err("type_mismatch", "output '" + o.layer + "': a " + layerTypeName(it->second.type) + " layer cannot target role '" + roleName(o.role) + "'"));
        auto key = o.track ? std::make_pair(-1, o.track) : std::make_pair(static_cast<int>(o.role), StableId{0});
        if (!targets.insert(key).second) return R(err("duplicate_target", "two outputs target the same track (output '" + o.layer + "')"));
    }
    return known;
}
}  // namespace

Status validatePipeline(const Pipeline& p, const GeneratorRegistry& reg) {
    auto r = validateAll(p, reg, nullptr);
    if (!r) return Status(r.error());
    return okStatus();
}

// ---------------- operations ----------------
Result<std::vector<Note>> applyPipelineTransform(const std::vector<Note>& notes, LayerType type, const PipelineTransform& t, const Context& ctx,
                                                 int startBar, int bars, RandomStream& rng) {
    using R = Result<Notes>;
    if (auto st = validateTransform(t, type); !st) return R(st.error());
    const Tick S = ctx.timeMap.barToTick(startBar), E = ctx.timeMap.barToTick(startBar + bars);
    Notes v = notes;
    const std::string& n = t.name;
    if (n == "transpose" || n == "invert" || n == "double_octave") {
        Notes extra;
        for (auto& x : v) {
            int p = n == "transpose" ? x.pitch + iarg(t, "semitones") : n == "invert" ? 2 * iarg(t, "axis") - x.pitch : x.pitch + 12 * iarg(t, "octaves");
            if (auto st = checkPitch(p, n); !st) return R(st.error());
            if (n == "double_octave") { Note c = x; c.pitch = p; extra.push_back(c); }
            else x.pitch = p;
        }
        v.insert(v.end(), extra.begin(), extra.end());
    } else if (n == "transpose_degrees") {
        Scale sc = ctx.scale();
        std::vector<int> ladder;
        for (int p = 0; p <= 127; ++p) if (theory::inScale(p, ctx.key.tonic, sc)) ladder.push_back(p);
        if (ladder.empty()) return R(err("bad_param", "the key scale has no pitches"));
        const int steps = iarg(t, "steps");
        for (auto& x : v) {
            auto it = std::upper_bound(ladder.begin(), ladder.end(), x.pitch);
            std::ptrdiff_t idx = it == ladder.begin() ? 0 : (it - ladder.begin()) - 1;
            int off = x.pitch - ladder[static_cast<std::size_t>(idx)];
            std::ptrdiff_t j = idx + steps;
            if (j < 0 || j >= static_cast<std::ptrdiff_t>(ladder.size())) return R(err("pitch_out_of_range", "transpose_degrees leaves the MIDI range"));
            int p = ladder[static_cast<std::size_t>(j)] + off;
            if (auto st = checkPitch(p, n); !st) return R(st.error());
            x.pitch = p;
        }
    } else if (n == "retrograde") {
        for (auto& x : v) {
            Tick s = S + E - x.end();
            if (s < 0) return R(err("time_out_of_range", "retrograde would move a note before tick 0"));
            x.start = s;
        }
    } else if (n == "augment") {
        const Tick k = iarg(t, "factor");
        for (auto& x : v) {
            Tick s = S + (x.start - S) * k;
            if (s < 0) return R(err("time_out_of_range", "augment would move a note before tick 0"));
            x.start = s;
            x.duration *= k;
        }
    } else if (n == "diminish") {
        const Tick k = iarg(t, "factor");
        for (auto& x : v) {
            if (x.start < S) return R(err("time_out_of_range", "diminish needs notes at or after the region start"));
            if (x.duration / k < 1) return R(err("bad_param", "diminish would shorten a note below one tick"));
            x.start = S + (x.start - S) / k;
            x.duration /= k;
        }
    } else if (n == "sequence") {
        const int interval = iarg(t, "interval"), reps = iarg(t, "repetitions");
        const Notes base = v;
        for (int k = 1; k <= reps; ++k)
            for (auto x : base) {
                x.start += static_cast<Tick>(k) * (E - S);
                x.pitch += k * interval;
                if (auto st = checkPitch(x.pitch, n); !st) return R(st.error());
                v.push_back(x);
                if (v.size() > kPipelineMaxNotes) return R(checkCap(v).error());
            }
    } else if (n == "snap_chord") {
        for (auto& x : v) {
            auto pcs = chordTonesAt(ctx, x.start, nullptr);
            for (int d = 0; d <= 6; ++d) {
                if (x.pitch - d >= 0 && hasPc(pcs, x.pitch - d)) { x.pitch -= d; break; }
                if (x.pitch + d <= 127 && hasPc(pcs, x.pitch + d)) { x.pitch += d; break; }
            }
        }
    } else if (n == "quantize") {
        const Tick g = iarg(t, "grid");
        for (auto& x : v) x.start = ((x.start + g / 2) / g) * g;
    } else if (n == "groove") {
        v = applyGroove(v, findGroove(t.text).value(), arg(t, "amount"), ctx);
    } else if (n == "velocity") {
        const double scale = arg(t, "scale");
        const int offset = iarg(t, "offset");
        for (auto& x : v) x.velocity = std::clamp(static_cast<int>(std::lround(x.velocity * scale)) + offset, 1, 127);
    } else if (n == "humanize") {
        const double a = arg(t, "amount");
        HumanizeOptions o;
        o.timing = a;
        o.velocity = a;
        o.gate = a * 0.6;
        o.phraseArc = a * 0.5;
        canonicalize(v);
        v = humanize(v, o, ctx.timeMap, rng);
    } else if (n == "articulation") {
        Articulation art = Articulation::Normal;
        for (const auto& [nm, a] : articulations()) if (t.text == nm) art = a;
        for (auto& x : v) x.articulation = art;
    } else if (n == "clamp_range") {
        const int lo = iarg(t, "low"), hi = iarg(t, "high");
        for (auto& x : v) {
            while (x.pitch < lo) x.pitch += 12;
            while (x.pitch > hi) x.pitch -= 12;
        }
    }
    canonicalize(v);
    if (auto st = checkCap(v); !st) return R(st.error());
    return v;
}

Result<FollowResult> followLayer(const std::vector<Note>& source, const Context& ctx, int startBar, int bars, int low, int high, int every) {
    using R = Result<FollowResult>;
    if (bars < 1 || startBar < 0 || low < 0 || high > 127 || low >= high || every < 1 || every > 8) return R(err("bad_param", "follow needs bars >= 1, 0 <= low < high <= 127, every 1..8"));
    const Tick S = ctx.timeMap.barToTick(startBar), E = ctx.timeMap.barToTick(startBar + bars);
    std::vector<Tick> grid;
    int beat = 0;
    for (Tick t = S; t < E; ++beat) {
        if (beat % every == 0) grid.push_back(t);
        Tick step = ctx.timeMap.ticksPerBeat(ctx.timeMap.tickToBar(t).bar);
        if (step <= 0) break;
        t += step;
    }
    Notes src = source;
    canonicalize(src);
    struct Pick { Tick at; int pitch; int velocity; };
    std::vector<Pick> picks;
    for (std::size_t g = 0; g < grid.size(); ++g) {
        const Tick a = grid[g], b = g + 1 < grid.size() ? grid[g + 1] : E;
        auto it = std::find_if(src.begin(), src.end(), [&](const Note& n) { return n.start >= a && n.start < b; });
        if (it == src.end()) continue;
        Pick p{it->start, it->pitch, it->velocity};
        for (auto j = it; j != src.end() && j->start == p.at; ++j)
            if (j->pitch >= p.pitch) { p.pitch = j->pitch; p.velocity = j->velocity; }
        picks.push_back(p);
    }
    FollowResult out;
    for (std::size_t i = 0; i < picks.size(); ++i) {
        const Tick end = i + 1 < picks.size() ? picks[i + 1].at : E;
        auto pcs = chordTonesAt(ctx, picks[i].at, &out.tonicFallback);
        int chosen = -1;
        for (int p = std::min(high, picks[i].pitch - 1); p >= low; --p)
            if (hasPc(pcs, p)) { chosen = p; break; }
        if (chosen < 0) { ++out.skipped; continue; }
        Note n;
        n.start = picks[i].at;
        n.duration = std::max<Tick>(1, end - picks[i].at);
        n.pitch = chosen;
        n.velocity = picks[i].velocity;
        out.notes.push_back(n);
    }
    canonicalize(out.notes);
    return out;
}

Result<std::vector<Note>> combineRhythmPitch(const std::vector<Note>& rhythm, const std::vector<Note>& pitch) {
    Notes r = rhythm, p = pitch;
    canonicalize(r);
    canonicalize(p);
    Notes out;
    if (p.empty()) return out;
    for (std::size_t i = 0; i < r.size(); ++i) {
        Note n = r[i];
        n.pitch = p[i % p.size()].pitch;
        out.push_back(n);
    }
    canonicalize(out);
    if (auto st = checkCap(out); !st) return Result<Notes>(st.error());
    return out;
}

Result<PipelineResult> runPipeline(const Pipeline& p, const Context& ctx, const GeneratorRegistry& reg) {
    using R = Result<PipelineResult>;
    std::vector<Resolved> resolved;
    auto known = validateAll(p, reg, &resolved);
    if (!known) return R(known.error());
    const RandomStream root(p.seed);
    PipelineResult res;
    std::string concat;
    for (std::size_t i = 0; i < p.stages.size(); ++i) {
        const PipelineStage& s = p.stages[i];
        const Resolved& rv = resolved[i];
        StageRecord rec;
        rec.stage = s.id;
        rec.op = s.op;
        rec.inputs = s.inputs;
        rec.stream = "pipeline:" + s.id;
        auto layerOf = [&](const std::string& id) { return res.layer(id); };
        Notes notes;
        if (s.op == "generate") {
            auto info = reg.info(s.strategy).value();
            StrategyInfo tmp = info;
            tmp.roles = {rv.sig.role};
            StrategyInput in = catalogFixtureInput(tmp);
            in.ctx = ctx;
            in.startBar = p.startBar;
            in.bars = p.bars;
            in.low = rv.low;
            in.high = rv.high;
            in.params = s.params;
            auto out = reg.run(s.strategy, in, root.substream(rec.stream));
            if (!out) return R(stageErr("stage_failed", s.id, "strategy '" + s.strategy + "' failed [" + out.error().code + "] " + out.error().message));
            notes = out.value();
            rec.strategy = s.strategy;
            rec.strategyVersion = info.version;
            for (const auto& prm : info.params) rec.params[prm.name] = prm.def;
            for (const auto& [k, v] : s.params) rec.params[k] = v;
            rec.stream += "/" + s.strategy;
            rec.note = "role=" + roleName(rv.sig.role) + " range=" + std::to_string(rv.low) + ".." + std::to_string(rv.high);
        } else if (s.op == "transform") {
            notes = layerOf(s.inputs[0])->notes;
            rec.notesIn = notes.size();
            std::string chain;
            for (std::size_t k = 0; k < s.transforms.size(); ++k) {
                RandomStream rng = root.substream(rec.stream + ":" + std::to_string(k));
                auto out = applyPipelineTransform(notes, rv.sig.type, s.transforms[k], ctx, p.startBar, p.bars, rng);
                if (!out) return R(restage(out.error(), s.id));
                notes = out.value();
                chain += (chain.empty() ? "" : " > ") + transformLabel(s.transforms[k]);
            }
            rec.note = chain.empty() ? "identity" : chain;
        } else if (s.op == "follow") {
            const auto& srcNotes = layerOf(s.inputs[0])->notes;
            rec.notesIn = srcNotes.size();
            auto out = followLayer(srcNotes, ctx, p.startBar, p.bars, rv.low, rv.high, s.every);
            if (!out) return R(restage(out.error(), s.id));
            notes = out.value().notes;
            rec.skipped = out.value().skipped;
            rec.note = "every=" + std::to_string(s.every) + " range=" + std::to_string(rv.low) + ".." + std::to_string(rv.high) +
                       (out.value().tonicFallback ? " (no harmony at some onsets: tonic triad used)" : "");
        } else if (s.op == "rhythm_pitch") {
            const auto& rh = layerOf(s.inputs[0])->notes;
            const auto& pt = layerOf(s.inputs[1])->notes;
            rec.notesIn = rh.size() + pt.size();
            auto out = combineRhythmPitch(rh, pt);
            if (!out) return R(restage(out.error(), s.id));
            notes = out.value();
            rec.note = pt.empty() ? "empty pitch source: empty layer" : "timing of '" + s.inputs[0] + "', pitches of '" + s.inputs[1] + "' cycled";
        } else if (s.op == "merge") {
            for (const auto& id : s.inputs) {
                const auto& src = layerOf(id)->notes;
                notes.insert(notes.end(), src.begin(), src.end());
            }
            rec.notesIn = notes.size();
        }
        canonicalize(notes);
        if (auto st = checkCap(notes); !st) return R(restage(st.error(), s.id));
        rec.notesOut = notes.size();
        rec.fingerprint = catalogFingerprint(notes);
        concat += s.id + ":" + rec.fingerprint + ";";
        res.layers.push_back({s.id, rv.sig.type, rv.sig.role, std::move(notes)});
        res.records.push_back(std::move(rec));
    }
    res.fingerprint = sha256Hex(concat);
    return res;
}

// ---------------- apply ----------------
Context contextFromComposition(const Composition& c, int bar) {
    Context ctx;
    ctx.timeMap = c.timeMap;
    ctx.key = edit::keyInBar(c, bar);
    ctx.chords = c.chords;
    const auto beats = c.metadata.find(kBeatsMetadata);
    ctx.compoundBeats = beats != c.metadata.end() && beats->second == kDottedBeats;  // MG-1645
    return ctx;
}

Result<ApplyReport> applyPipeline(Composition& c, const Pipeline& p, const PipelineResult& r) {
    using R = Result<ApplyReport>;
    if (p.startBar < 0 || p.startBar > kPipelineMaxStartBar || p.bars < 1 || p.bars > kPipelineMaxBars) return R(err("bad_region", "region must satisfy 0 <= startBar <= 1023 and 1 <= bars <= 64"));
    Composition w = c;  // transaction: commit only when every output succeeded
    const Tick S = w.timeMap.barToTick(p.startBar), E = w.timeMap.barToTick(p.startBar + p.bars);
    ApplyReport rep;
    std::set<StableId> used;
    const PadBassGuard guard = padBassGuardFor(&c, p.guardPadBass, p.oneNoteRiff);  // MG-1544
    if (p.guardPadBass) storePadBassGuard(w, guard);
    // The engine of a layer: its generate stage; a layer made from others is sustained when any engine under it is.
    std::function<std::string(const std::string&)> engineOf = [&](const std::string& id) -> std::string {
        std::string first;
        for (const auto& s : p.stages) {
            if (s.id != id) continue;
            if (!s.strategy.empty()) return s.strategy;
            for (const auto& input : s.inputs) {
                const std::string e = engineOf(input);
                const auto info = GeneratorRegistry::builtin().info(e);
                if (info.ok() && info.value().sustained) return e;
                if (first.empty()) first = e;
            }
        }
        return first;
    };
    for (const auto& o : p.outputs) {
        const PipelineLayer* layer = r.layer(o.layer);
        if (!layer) return R(err("unknown_layer", "output refers to unknown layer '" + o.layer + "'"));
        if ((layer->type == LayerType::Percussion) != isPercussionRole(o.role))
            return R(err("type_mismatch", "output '" + o.layer + "': a " + layerTypeName(layer->type) + " layer cannot target role '" + roleName(o.role) + "'"));
        ApplyOutputReport out;
        out.layer = o.layer;
        Track* t = nullptr;
        if (o.track) {
            t = w.findTrack(o.track);
            if (!t) return R(err("unknown_track", "output '" + o.layer + "': no track with id " + std::to_string(o.track)));
        } else {
            for (auto& tr : w.tracks) if (tr.role == o.role) { t = &tr; break; }
        }
        if (t && used.count(t->id)) return R(err("duplicate_target", "two outputs target track '" + t->name + "'"));
        if (t && t->locked) return R(err("locked_track", "output '" + o.layer + "': track '" + t->name + "' is locked"));
        if (!t) {
            Track nt;
            nt.id = w.allocateId();
            nt.name = "Pipeline " + o.layer;
            nt.role = o.role;
            nt.engine = "pipeline";
            if (isPercussionRole(o.role)) nt.channel = kPercussionChannel;
            else {
                std::set<int> chans;
                for (const auto& tr : w.tracks) chans.insert(tr.channel);
                nt.channel = 0;
                for (int ch = 0; ch < 16; ++ch) if (ch != kPercussionChannel && !chans.count(ch)) { nt.channel = ch; break; }
                nt.program = theory::defaultInstrumentFor(o.role).program;
            }
            w.tracks.push_back(nt);
            t = &w.tracks.back();
            out.created = true;
        }
        used.insert(t->id);
        out.track = t->id;
        out.regionStart = S;
        out.regionEnd = E;
        out.layerNotes = layer->notes.size();
        std::vector<Note> kept, written;
        const OwnedBars bars = ownedBars(w, S, E);  // MG-5404: the early first note of the next bar stays
        for (const auto& n : t->notes) {
            if (!n.locked && bars.contains(n)) { ++out.removed; continue; }
            kept.push_back(n);
        }
        for (auto n : layer->notes) {
            out.layerEnd = std::max(out.layerEnd, n.end());
            if (n.start < S || n.start >= E) {
                ++out.dropped;
                out.droppedNotes.push_back({n.start, n.pitch, n.start >= E});  // MG-2543
                continue;
            }
            if (n.end() > E) { n.duration = E - n.start; ++out.clipped; }
            out.writtenEnd = std::max(out.writtenEnd, n.end());
            n.locked = false;
            written.push_back(n);
            ++out.added;
        }
        fitBesideKept(written, kept, bars);
        if (guard.covers(t->role)) {  // MG-1544
            const auto inst = theory::defaultInstrumentFor(t->role);
            int low = inst.low, high = inst.high;
            for (const auto& s : p.stages)
                if (s.id == o.layer) { low = s.low.value_or(low); high = s.high.value_or(high); }
            written = guardPadBassTrack(std::move(written), kept, contextFromComposition(w, p.startBar),
                                        {t->name, t->role, low, high, {{"region", engineOf(o.layer), p.startBar, p.bars}}}, GeneratorRegistry::builtin(),
                                        rep.padBassRepairs);
        }
        for (auto& n : written) {
            n.id = w.allocateId();
            kept.push_back(n);
        }
        t->notes = std::move(kept);
        t->sortEvents();
        rep.outputs.push_back(out);
    }
    c = std::move(w);
    return rep;
}

Json pipelineResultJson(const PipelineResult& r) {
    Json j = Json::object();
    j["schema"] = "midigenesis.pipeline.result";
    j["fingerprint"] = r.fingerprint;
    j["note"] = "Fingerprints identify note data structurally; they are not quality judgements.";
    Json stages = Json::array();
    for (std::size_t i = 0; i < r.records.size(); ++i) {
        const auto& rec = r.records[i];
        Json s = Json::object();
        s["stage"] = rec.stage;
        s["op"] = rec.op;
        if (!rec.strategy.empty()) { s["strategy"] = rec.strategy; s["strategyVersion"] = rec.strategyVersion; }
        Json prm = Json::object();
        for (const auto& [k, v] : rec.params) prm[k] = v;
        s["params"] = prm;
        s["stream"] = rec.stream;
        Json ins = Json::array();
        for (const auto& x : rec.inputs) ins.push(Json(x));
        s["inputs"] = ins;
        s["notesIn"] = static_cast<std::uint64_t>(rec.notesIn);
        s["notesOut"] = static_cast<std::uint64_t>(rec.notesOut);
        s["skipped"] = static_cast<std::uint64_t>(rec.skipped);
        s["fingerprint"] = rec.fingerprint;
        s["note"] = rec.note;
        if (i < r.layers.size()) { s["type"] = layerTypeName(r.layers[i].type); s["role"] = roleName(r.layers[i].role); }
        stages.push(s);
    }
    j["stages"] = stages;
    return j;
}

// MG-2543: the readable apply report of one output.
std::string applyReportText(const ApplyOutputReport& o, const TimeMap& tm) {
    auto at = [&](Tick t) { return formatPosition(tm.positionAt(std::max<Tick>(0, t))); };
    const int firstBar = tm.tickToBar(o.regionStart).bar + 1;
    const int lastBar = o.regionEnd > o.regionStart ? tm.tickToBar(o.regionEnd - 1).bar + 1 : firstBar;
    const std::string region = std::to_string(firstBar) + "-" + std::to_string(lastBar);
    std::string s = "lengths " + o.layer + ": layer " + std::to_string(o.layerNotes) + " notes to " +
                    (o.layerNotes ? at(o.layerEnd) : std::string("empty")) + ", written " + std::to_string(o.added) + " notes to " +
                    (o.added ? at(o.writtenEnd) : std::string("empty")) + ", region " + region + "\n";
    const std::size_t shown = std::min(o.droppedNotes.size(), kApplyReportMaxDroppedLines);
    for (std::size_t i = 0; i < shown; ++i) {
        const auto& d = o.droppedNotes[i];
        s += "dropped-addition " + o.layer + " at " + at(d.start) + " pitch " + theory::midiPitchName(d.pitch) + " (" + std::to_string(d.pitch) +
             ") " + (d.after ? "after" : "before") + " the applied region\n";
    }
    if (o.droppedNotes.size() > shown)
        s += "dropped-addition " + o.layer + " ... and " + std::to_string(o.droppedNotes.size() - shown) + " more\n";
    if (o.layerNotes > 0 && o.added == 0)
        s += "warning: output " + o.layer + ": none of its " + std::to_string(o.layerNotes) + " notes falls in the applied region (bars " + region +
             "); nothing was written\n";
    return s;
}

}  // namespace mg::gen
