// MGL JSON form (MG-147): strict closed-schema loader with bounded deterministic diagnostics and a canonical
// serializer. Contract: specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md.
#include <array>
#include <initializer_list>
#include <limits>
#include <set>
#include <string>
#include <type_traits>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/core/text.h"

namespace mg::mgl {

// MG-147 single-score-model guarantees: MGL time values are the core exact rational type.
static_assert(std::is_same_v<decltype(BeatPosition{}.beat), Rational>, "MGL beats must be mg::Rational");
static_assert(std::is_same_v<decltype(Duration{}.value()), Rational>, "MGL durations must be mg::Rational");

namespace {

constexpr std::array<const char*, 8> kDevelopments = {
    "none", "sequential", "inversion", "retrograde", "retrograde_inversion", "augmentation", "diminution", "fragmentation"};
const std::vector<const char*> kVoicings = {"close", "open", "drop2", "drop3", "spread"};      // MG-152
const std::vector<const char*> kCadences = {"authentic", "half", "plagal", "deceptive"};       // MG-152
const std::vector<const char*> kTransformOps = {"transpose", "invert", "retrograde", "augment", "diminish", "fragment", "diatonic"};  // MG-153, MG-1409
const std::vector<const char*> kPatchOps = {"clear", "note", "velocity", "articulation", "cc", "bend", "pressure"};     // MG-155, MG-1393
const std::vector<const char*> kClearTargets = {"notes", "controls", "all"};                                            // MG-155
const std::vector<const char*> kArticulations = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};        // MG-155

std::string escapePointer(std::string_view key) {
    std::string out;
    for (char c : key) {
        if (c == '~') out += "~0";
        else if (c == '/') out += "~1";
        else out.push_back(c);
    }
    return out;
}
std::string at(const std::string& path, std::string_view key) { return path + "/" + escapePointer(key); }
std::string at(const std::string& path, std::size_t index) { return path + "/" + std::to_string(index); }

std::string typeName(const Json& j) {
    switch (j.type()) {
        case Json::Type::Null: return "null";
        case Json::Type::Bool: return "boolean";
        case Json::Type::Int: return "integer";
        case Json::Type::Double: return "number";
        case Json::Type::String: return "string";
        case Json::Type::Array: return "array";
        case Json::Type::Object: return "object";
    }
    return "value";
}

class Loader {
public:
    Loader(DiagnosticSink& sink, const LoadLimits& limits) : sink_(sink), limits_(limits) {}

    // Reports unknown fields (sorted order) and missing required fields. Returns false if not an object.
    bool object(const Json& j, const std::string& path, const char* what, std::initializer_list<const char*> allowed,
                std::initializer_list<const char*> required) {
        if (!j.isObject()) {
            typeError(path, std::string(what) + " must be an object", j);
            return false;
        }
        for (const auto& [k, v] : j.asObject()) {
            bool known = false;
            for (const char* a : allowed) known = known || k == a;
            if (!known) {
                std::string list;
                for (const char* a : allowed) { if (!list.empty()) list += ", "; list += a; }
                sink_.error("mgl.schema.unknown_field", "unknown field '" + k + "' in " + what, at(path, k), {},
                            "allowed fields: " + list);
            }
        }
        for (const char* r : required) {
            if (!j.contains(r)) sink_.error("mgl.schema.missing_field", std::string("missing required field '") + r + "' in " + what, at(path, r));
        }
        return true;
    }

    // Returns the field or nullptr when absent; explicit null is reported and treated as absent.
    const Json* field(const Json& obj, const char* key, const std::string& path) {
        if (!obj.contains(key)) return nullptr;
        const Json& v = obj[key];
        if (v.isNull()) {
            sink_.error("mgl.schema.null_value", std::string("field '") + key + "' must be omitted instead of null", at(path, key));
            return nullptr;
        }
        return &v;
    }

    void typeError(const std::string& path, const std::string& expected, const Json& got) {
        sink_.error("mgl.schema.type", expected + ", got " + typeName(got), path);
    }

    std::optional<std::string> string(const Json& obj, const char* key, const std::string& path) {
        const Json* v = field(obj, key, path);
        if (!v) return std::nullopt;
        if (!v->isString()) { typeError(at(path, key), std::string("'") + key + "' must be a string", *v); return std::nullopt; }
        return v->asString();
    }

    std::optional<std::string> identifier(const Json& obj, const char* key, const std::string& path) {
        auto s = string(obj, key, path);
        if (s && !isIdentifier(*s)) {
            sink_.error("mgl.schema.identifier", "invalid identifier '" + clip(*s) + "' for '" + key + "'", at(path, key), {},
                        "use 1..64 ASCII letters, digits or '_', starting with a letter or '_'");
            return std::nullopt;
        }
        return s;
    }

    std::optional<std::string> enumWord(const Json& obj, const char* key, const std::string& path) {
        auto s = string(obj, key, path);
        if (s && !isEnumWord(*s)) {
            sink_.error("mgl.schema.enum", "invalid value '" + clip(*s) + "' for '" + key + "'", at(path, key), {},
                        "enumerated values are lowercase identifiers");
            return std::nullopt;
        }
        return s;
    }

    std::optional<std::string> pitch(const Json& obj, const char* key, const std::string& path) {
        auto s = string(obj, key, path);
        if (s && !isPitchName(*s)) {
            sink_.error("mgl.schema.pitch", "invalid pitch '" + clip(*s) + "'", at(path, key), {}, "use scientific pitch notation, e.g. D5, F#3, Bb-1");
            return std::nullopt;
        }
        return s;
    }

    std::optional<int> integer(const Json& obj, const char* key, const std::string& path) {
        const Json* v = field(obj, key, path);
        if (!v) return std::nullopt;
        if (!v->isInt()) { typeError(at(path, key), std::string("'") + key + "' must be an integer", *v); return std::nullopt; }
        const std::int64_t i = v->asInt();
        if (i < std::numeric_limits<int>::min() || i > std::numeric_limits<int>::max()) {
            sink_.error("mgl.schema.type", std::string("'") + key + "' is outside the 32-bit integer range", at(path, key));
            return std::nullopt;
        }
        return static_cast<int>(i);
    }

    std::optional<double> number(const Json& obj, const char* key, const std::string& path) {
        const Json* v = field(obj, key, path);
        if (!v) return std::nullopt;
        if (!v->isNumber()) { typeError(at(path, key), std::string("'") + key + "' must be a number", *v); return std::nullopt; }
        return v->asDouble();
    }

    const JsonArray* array(const Json& obj, const char* key, const std::string& path, bool nonEmpty) {
        const Json* v = field(obj, key, path);
        if (!v) return nullptr;
        if (!v->isArray()) { typeError(at(path, key), std::string("'") + key + "' must be an array", *v); return nullptr; }
        if (nonEmpty && v->asArray().empty()) {
            sink_.error("mgl.schema.empty", std::string("'") + key + "' must not be empty (omit it instead)", at(path, key));
            return nullptr;
        }
        return &v->asArray();
    }

    std::optional<BeatPosition> position(const Json& j, const std::string& path) {
        if (!object(j, path, "position", {"bar", "beat"}, {"bar"})) return std::nullopt;
        BeatPosition p;
        auto bar = integer(j, "bar", path);
        if (bar) p.bar = *bar;
        if (auto beat = string(j, "beat", path)) {
            auto r = parseBeat(*beat);
            if (!r.ok()) sink_.error("mgl.schema.beat", r.error().message, at(path, "beat"));
            else p.beat = r.value();
        }
        return p;
    }

    std::optional<Duration> duration(const Json& j, const std::string& path) {
        if (!j.isString()) { typeError(path, "duration must be a string such as \"1/4\"", j); return std::nullopt; }
        auto d = Duration::parse(j.asString());
        if (!d.ok()) { sink_.error("mgl.schema.duration", d.error().message, path); return std::nullopt; }
        return d.value();
    }

    void harmonyBars(const JsonArray& arr, const std::string& path, std::vector<HarmonyBar>& out, int depth) {
        if (depth > limits_.maxDepth) {
            sink_.error("mgl.schema.too_deep", "harmony groups nested deeper than " + std::to_string(limits_.maxDepth), path);
            return;
        }
        for (std::size_t i = 0; i < arr.size() && !sink_.full(); ++i) {
            const Json& e = arr[i];
            const std::string p = at(path, i);
            HarmonyBar bar;
            if (e.isArray()) {
                if (e.asArray().empty()) { sink_.error("mgl.schema.empty", "a harmony bar needs at least one chord", p); continue; }
                for (std::size_t c = 0; c < e.asArray().size(); ++c) {
                    const Json& ch = e.asArray()[c];
                    if (!ch.isString()) { typeError(at(p, c), "chord must be a string", ch); continue; }
                    if (!isChordSymbol(ch.asString()) && !isRomanNumeral(ch.asString())) {
                        sink_.error("mgl.schema.chord", "invalid chord symbol '" + clip(ch.asString()) + "'", at(p, c), {},
                                    "use a root A-G with optional #/b, a quality suffix and optional /bass, e.g. Dm7, Bb/D");
                        continue;
                    }
                    bar.chords.push_back(ch.asString());
                }
            } else if (e.isObject()) {
                if (!object(e, p, "harmony group", {"bars", "repeat"}, {"bars", "repeat"})) continue;
                if (auto rep = integer(e, "repeat", p)) bar.repeat = *rep;
                if (const JsonArray* inner = array(e, "bars", p, true)) harmonyBars(*inner, at(p, "bars"), bar.group, depth + 1);
            } else {
                typeError(p, "harmony bar must be an array of chords or a repeat group object", e);
                continue;
            }
            out.push_back(std::move(bar));
        }
    }

    std::optional<std::string> oneOf(const Json& obj, const char* key, const std::string& path, const std::vector<const char*>& allowed) {
        auto s = enumWord(obj, key, path);
        if (!s) return std::nullopt;
        std::string list;
        for (const char* a : allowed) {
            if (*s == a) return s;
            list += (list.empty() ? "" : ", ") + std::string(a);
        }
        sink_.error("mgl.schema.enum", "unknown " + std::string(key) + " '" + *s + "'", at(path, key), {}, "use " + list);
        return std::nullopt;
    }

    // MG-153 transforms array (non-empty when present). MG-2370: `key` theme_transforms for a section override.
    std::vector<MotifTransform> transforms(const Json& obj, const std::string& p, const char* key = "transforms") {
        std::vector<MotifTransform> out;
        const JsonArray* a = array(obj, key, p, true);
        if (!a) return out;
        for (std::size_t k = 0; k < a->size(); ++k) {
            const std::string tp = at(at(p, key), k);
            const Json& e = (*a)[k];
            if (!object(e, tp, "transform", {"axis", "factor", "from", "op", "semitones", "steps", "to"}, {"op"})) continue;
            MotifTransform t;
            if (auto o = oneOf(e, "op", tp, kTransformOps)) t.op = *o;
            t.semitones = integer(e, "semitones", tp);
            t.axis = pitch(e, "axis", tp);
            if (auto f = string(e, "factor", tp)) {
                auto r = parseBeat(*f);
                if (r.ok()) t.factor = r.value();
                else sink_.error("mgl.schema.beat", r.error().message, at(tp, "factor"), {}, "factors are positive integers or fractions, e.g. \"2\" or \"3/2\"");
            }
            t.from = integer(e, "from", tp);
            t.to = integer(e, "to", tp);
            t.steps = integer(e, "steps", tp);
            out.push_back(std::move(t));
        }
        return out;
    }

    // MG-153 interval motif.
    std::optional<IntervalMotif> intervals(const Json& obj, const std::string& p) {
        const Json* v = field(obj, "intervals", p);
        if (!v) return std::nullopt;
        const std::string ip = at(p, "intervals");
        if (!object(*v, ip, "intervals", {"start", "steps"}, {"start", "steps"})) return std::nullopt;
        IntervalMotif m;
        if (auto s = pitch(*v, "start", ip)) m.start = *s;
        if (const JsonArray* steps = array(*v, "steps", ip, true)) {
            for (std::size_t k = 0; k < steps->size(); ++k) {
                const Json& s = (*steps)[k];
                if (s.isString() && s.asString() == kRest) { m.steps.emplace_back(std::nullopt); continue; }
                if (!s.isInt() || s.asInt() < -127 || s.asInt() > 127) {
                    typeError(at(at(ip, "steps"), k), "interval step must be an integer -127..127 or \"r\"", s);
                    continue;
                }
                m.steps.emplace_back(static_cast<int>(s.asInt()));
            }
        }
        return m;
    }

    void phrases(const Json& j, Document& d) {
        const JsonArray* a = array(j, "phrases", "", false);
        if (!a) return;
        for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
            const std::string p = at("/phrases", i);
            const Json& e = (*a)[i];
            if (!object(e, p, "phrase", {"items", "name"}, {"items", "name"})) continue;
            PhraseStmt ph;
            if (auto v = identifier(e, "name", p)) ph.name = *v;
            if (const JsonArray* items = array(e, "items", p, true)) {
                for (std::size_t k = 0; k < items->size(); ++k) {
                    const std::string ip = at(at(p, "items"), k);
                    const Json& it = (*items)[k];
                    if (!object(it, ip, "phrase item", {"ref", "rest", "transforms"}, {})) continue;
                    PhraseItem item;
                    item.ref = identifier(it, "ref", ip);
                    if (const Json* r = field(it, "rest", ip)) item.rest = duration(*r, at(ip, "rest"));
                    item.transforms = transforms(it, ip);
                    const bool hasRef = it.contains("ref"), hasRest = it.contains("rest");
                    if (hasRef == hasRest || (hasRest && it.contains("transforms"))) {
                        sink_.error("mgl.schema.type", "a phrase item needs exactly one of 'ref' or 'rest' (transforms only with 'ref')", ip, {},
                                    "write {\"ref\": \"MAIN\"} or {\"rest\": \"1/4\"}");
                        continue;
                    }
                    ph.items.push_back(std::move(item));
                }
            }
            d.phrases.push_back(std::move(ph));
        }
    }

    // MG-155 exact note directives.
    void patches(const Json& j, Document& d) {
        const JsonArray* a = array(j, "patches", "", false);
        if (!a) return;
        for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
            const std::string p = at("/patches", i);
            const Json& e = (*a)[i];
            if (!object(e, p, "patch", {"from", "ops", "to", "track"}, {"from", "ops", "to", "track"})) continue;
            PatchStmt ps;
            if (auto v = identifier(e, "track", p)) ps.track = *v;
            if (auto v = integer(e, "from", p)) ps.from = *v;
            if (auto v = integer(e, "to", p)) ps.to = *v;
            if (const JsonArray* ops = array(e, "ops", p, true)) {
                for (std::size_t k = 0; k < ops->size(); ++k) {
                    const std::string op = at(at(p, "ops"), k);
                    const Json& o = (*ops)[k];
                    if (!object(o, op, "patch operation",
                                {"articulation", "at", "controller", "length", "op", "pitch", "target", "value", "velocity"}, {"op"}))
                        continue;
                    PatchOp po;
                    if (auto v = oneOf(o, "op", op, kPatchOps)) po.op = *v;
                    po.target = oneOf(o, "target", op, kClearTargets);
                    if (po.op == "clear" && !o.contains("target")) po.target = "all";  // MG-156: one canonical form (text CLEAR = all)
                    po.pitch = pitch(o, "pitch", op);
                    if (const Json* pos = field(o, "at", op)) po.at = position(*pos, at(op, "at"));
                    if (const Json* len = field(o, "length", op)) po.length = duration(*len, at(op, "length"));
                    po.velocity = integer(o, "velocity", op);
                    po.articulation = oneOf(o, "articulation", op, kArticulations);
                    po.controller = integer(o, "controller", op);
                    po.value = integer(o, "value", op);
                    ps.ops.push_back(std::move(po));
                }
            }
            d.patches.push_back(std::move(ps));
        }
    }

    // MG-152 harmony intent fields: voicing, cadences, modulations, locks.
    void harmonyIntent(const Json& e, const std::string& p, HarmonyStmt& h) {
        h.voicing = oneOf(e, "voicing", p, kVoicings);
        if (const JsonArray* a = array(e, "cadences", p, true)) {
            for (std::size_t k = 0; k < a->size(); ++k) {
                const std::string cp = at(at(p, "cadences"), k);
                if (!object((*a)[k], cp, "cadence", {"bar", "type"}, {"type"})) continue;
                CadenceGoal g;
                if (auto t = oneOf((*a)[k], "type", cp, kCadences)) g.type = *t;
                g.bar = integer((*a)[k], "bar", cp);
                h.cadences.push_back(g);
            }
        }
        if (const JsonArray* a = array(e, "modulations", p, true)) {
            for (std::size_t k = 0; k < a->size(); ++k) {
                const std::string mp = at(at(p, "modulations"), k);
                if (!object((*a)[k], mp, "modulation", {"bar", "key"}, {"bar", "key"})) continue;
                Modulation m;
                if (auto bar = integer((*a)[k], "bar", mp)) m.bar = *bar;
                if (const Json* key = field((*a)[k], "key", mp)) {
                    const std::string kp = at(mp, "key");
                    if (object(*key, kp, "key", {"mode", "tonic"}, {"mode", "tonic"})) {
                        if (auto tonic = string(*key, "tonic", kp)) {
                            if (isPitchClassName(*tonic)) m.tonic = *tonic;
                            else sink_.error("mgl.schema.pitch", "invalid key tonic '" + clip(*tonic) + "'", at(kp, "tonic"), {}, "use A-G with optional # or b");
                        }
                        if (auto mode = enumWord(*key, "mode", kp)) m.mode = *mode;
                    }
                }
                h.modulations.push_back(m);
            }
        }
        if (const JsonArray* a = array(e, "locks", p, true)) {
            for (std::size_t k = 0; k < a->size(); ++k) {
                const std::string lp = at(at(p, "locks"), k);
                if (!object((*a)[k], lp, "lock", {"from", "to"}, {"from", "to"})) continue;
                LockRange l;
                if (auto v = integer((*a)[k], "from", lp)) l.from = *v;
                if (auto v = integer((*a)[k], "to", lp)) l.to = *v;
                h.locks.push_back(l);
            }
        }
    }

    Document document(const Json& j) {
        Document d;
        const std::string root;
        object(j, root, "document",
               {"arrange", "channels", "cue_seconds", "genre", "harmonies", "key", "meters", "mgl_version", "patches", "phrases", "pickup", "ppq", "scale", "sections", "style", "tempos", "themes", "title", "tracks", "tuning"},
               {"mgl_version"});
        if (auto t = string(j, "title", root)) {
            if (t->empty() || t->size() > kMaxTitleBytes) {
                sink_.error("mgl.schema.string_length", "title must be 1.." + std::to_string(kMaxTitleBytes) + " bytes", "/title");
            } else if (!isValidUtf8(*t)) {
                sink_.error("mgl.schema.encoding", "title is not valid UTF-8", "/title");
            } else {
                d.title = *t;
            }
        }
        d.genre = enumWord(j, "genre", root);
        d.style = enumWord(j, "style", root);  // MG-1959
        d.scale = enumWord(j, "scale", root);  // MG-1404
        if (const Json* t = field(j, "tuning", root); t && object(*t, "/tuning", "tuning", {"cents", "name"}, {"cents", "name"})) {  // MG-1424
            TuningStmt tuning;
            if (auto name = enumWord(*t, "name", "/tuning")) tuning.name = *name;
            if (const JsonArray* cents = array(*t, "cents", "/tuning", true))
                for (std::size_t i = 0; i < cents->size(); ++i) {
                    const Json& v = (*cents)[i];
                    if (v.isNumber()) tuning.cents.push_back(v.asDouble());
                    else typeError(at("/tuning/cents", i), "the cents of a degree must be a number", v);
                }
            d.tuning = std::move(tuning);
        }
        d.repeatChannels = oneOf(j, "channels", root, {"repeat"}).has_value();  // MG-3546
        d.arrangeEnergy = oneOf(j, "arrange", root, {"energy"}).has_value();  // MG-3756
        d.cueSeconds = number(j, "cue_seconds", root);  // MG-2339
        d.ppq = integer(j, "ppq", root);
        if (const Json* p = field(j, "pickup", root)) d.pickup = duration(*p, "/pickup");
        if (const Json* k = field(j, "key", root)) {
            if (object(*k, "/key", "key", {"mode", "tonic"}, {"mode", "tonic"})) {
                KeySpec ks;
                if (auto tonic = string(*k, "tonic", "/key")) {
                    if (isPitchClassName(*tonic)) ks.tonic = *tonic;
                    else sink_.error("mgl.schema.pitch", "invalid key tonic '" + clip(*tonic) + "'", "/key/tonic", {}, "use A-G with optional # or b");
                }
                if (auto mode = enumWord(*k, "mode", "/key")) ks.mode = *mode;
                d.key = ks;
            }
        }
        if (const JsonArray* a = array(j, "tempos", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
                const std::string p = at("/tempos", i);
                if (!object((*a)[i], p, "tempo", {"at", "bpm"}, {"bpm"})) continue;
                TempoStmt t;
                if (auto bpm = number((*a)[i], "bpm", p)) t.bpm = *bpm;
                if (const Json* pos = field((*a)[i], "at", p)) t.at = position(*pos, at(p, "at"));
                d.tempos.push_back(t);
            }
        }
        if (const JsonArray* a = array(j, "meters", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
                const std::string p = at("/meters", i);
                if (!object((*a)[i], p, "meter", {"bar", "denominator", "numerator"}, {"denominator", "numerator"})) continue;
                MeterStmt m;
                if (auto v = integer((*a)[i], "numerator", p)) m.numerator = *v;
                if (auto v = integer((*a)[i], "denominator", p)) m.denominator = *v;
                m.bar = integer((*a)[i], "bar", p);
                d.meters.push_back(m);
            }
        }
        if (const JsonArray* a = array(j, "sections", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
                const std::string p = at("/sections", i);
                const Json& e = (*a)[i];
                if (!object(e, p, "section", {"bars", "ending", "ending_bars", "ending_beat", "energy", "energy_to", "harmony", "levels", "name", "tension", "type", "velocity", "velocity_to"}, {"bars", "name"})) continue;
                SectionStmt s;
                if (auto v = identifier(e, "name", p)) s.name = *v;
                if (auto v = integer(e, "bars", p)) s.bars = *v;
                s.type = enumWord(e, "type", p);
                s.energy = number(e, "energy", p);
                s.tension = number(e, "tension", p);
                s.harmony = identifier(e, "harmony", p);
                s.energyTo = number(e, "energy_to", p);  // MG-154
                s.velocity = integer(e, "velocity", p);  // MG-1519
                s.velocityTo = integer(e, "velocity_to", p);
                s.ending = oneOf(e, "ending", p, {"hit", "fade"});  // MG-3759
                if (auto beat = string(e, "ending_beat", p)) {
                    auto r = parseBeat(*beat);
                    if (!r.ok()) sink_.error("mgl.schema.beat", r.error().message, at(p, "ending_beat"));
                    else s.endingBeat = r.value();
                }
                s.endingBars = integer(e, "ending_bars", p);
                if (const JsonArray* ls = array(e, "levels", p, true))  // MG-1404
                    for (std::size_t k = 0; k < ls->size(); ++k) {
                        const std::string lp = at(at(p, "levels"), k);
                        const Json& le = (*ls)[k];
                        if (!object(le, lp, "bar level", {"from", "intensity", "polyphony", "to"}, {"from", "to"})) continue;
                        BarLevel l;
                        if (auto v = integer(le, "from", lp)) l.from = *v;
                        if (auto v = integer(le, "to", lp)) l.to = *v;
                        l.intensity = number(le, "intensity", lp);
                        l.polyphony = integer(le, "polyphony", lp);
                        s.levels.push_back(l);
                    }
                d.sections.push_back(s);
            }
        }
        if (const JsonArray* a = array(j, "harmonies", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
                const std::string p = at("/harmonies", i);
                const Json& e = (*a)[i];
                if (!object(e, p, "harmony", {"bars", "cadences", "locks", "modulations", "name", "voicing"}, {"bars", "name"})) continue;
                HarmonyStmt h;
                if (auto v = identifier(e, "name", p)) h.name = *v;
                if (const JsonArray* bars = array(e, "bars", p, true)) harmonyBars(*bars, at(p, "bars"), h.bars, 1);
                harmonyIntent(e, p, h);
                d.harmonies.push_back(std::move(h));
            }
        }
        if (const JsonArray* a = array(j, "themes", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) {
                const std::string p = at("/themes", i);
                const Json& e = (*a)[i];
                if (!object(e, p, "theme", {"development", "from", "intervals", "meter", "motif", "name", "pickup", "rhythm", "transforms"}, {"name"})) continue;
                ThemeStmt t;
                if (auto v = identifier(e, "name", p)) t.name = *v;
                t.from = identifier(e, "from", p);
                if (const JsonArray* m = array(e, "motif", p, true)) {
                    for (std::size_t k = 0; k < m->size(); ++k) {
                        const Json& item = (*m)[k];
                        const std::string ip = at(at(p, "motif"), k);
                        if (!item.isString()) { typeError(ip, "motif item must be a pitch string or \"r\"", item); continue; }
                        if (item.asString() != kRest && !isPitchName(item.asString())) {
                            sink_.error("mgl.schema.pitch", "invalid motif pitch '" + clip(item.asString()) + "'", ip, {},
                                        "use scientific pitch notation (D5) or \"r\" for a rest");
                            continue;
                        }
                        t.motif.push_back(item.asString());
                    }
                }
                if (const JsonArray* r = array(e, "rhythm", p, true)) {
                    for (std::size_t k = 0; k < r->size(); ++k) {
                        if (auto dur = duration((*r)[k], at(at(p, "rhythm"), k))) t.rhythm.push_back(*dur);
                    }
                }
                if (auto dev = enumWord(e, "development", p)) {
                    bool known = false;
                    for (const char* k : kDevelopments) known = known || *dev == k;
                    if (known) t.development = *dev;
                    else sink_.error("mgl.schema.enum", "unknown development '" + *dev + "'", at(p, "development"), {},
                                     "use none, sequential, inversion, retrograde, retrograde_inversion, augmentation, diminution or fragmentation");
                }
                t.intervals = intervals(e, p);
                t.transforms = transforms(e, p);
                if (const Json* tm = field(e, "meter", p); tm && object(*tm, at(p, "meter"), "theme meter", {"denominator", "numerator"}, {"denominator", "numerator"})) {
                    MeterStmt meter;  // MG-1400
                    if (auto v = integer(*tm, "numerator", at(p, "meter"))) meter.numerator = *v;
                    if (auto v = integer(*tm, "denominator", at(p, "meter"))) meter.denominator = *v;
                    t.meter = meter;
                }
                if (const Json* up = field(e, "pickup", p)) t.pickup = duration(*up, at(p, "pickup"));  // MG-1478
                d.themes.push_back(std::move(t));
            }
        }
        phrases(j, d);
        if (const JsonArray* a = array(j, "tracks", root, false)) {
            for (std::size_t i = 0; i < a->size() && !sink_.full(); ++i) track((*a)[i], at("/tracks", i), d);
        }
        patches(j, d);  // MG-155
        return d;
    }

    void track(const Json& e, const std::string& p, Document& d) {
        if (!object(e, p, "track",
                    {"channel", "density", "drum_map", "engine", "follow", "instrument", "key_change", "max_leap", "name", "overrides", "params", "program", "register", "role", "sections",
                     "theme", "variation"},
                    {"name"}))
            return;
        TrackStmt t;
        if (auto v = identifier(e, "name", p)) t.name = *v;
        t.maxLeap = integer(e, "max_leap", p);  // MG-1404
        t.keyChange = oneOf(e, "key_change", p, {"follow", "keep"});  // MG-3760
        if (const JsonArray* notes = array(e, "drum_map", p, true))
            for (std::size_t k = 0; k < notes->size(); ++k) {
                const Json& n = (*notes)[k];
                // the range 0..127 is a semantic rule (mgl.sem.range at the note, MG-1404 spec); here only the type
                if (n.isInt() && n.asInt() >= std::numeric_limits<int>::min() && n.asInt() <= std::numeric_limits<int>::max()) t.drumMap.push_back(static_cast<int>(n.asInt()));
                else typeError(at(at(p, "drum_map"), k), "a drum note must be an integer", n);
            }
        // MG-154 arrangement fields.
        t.instrument = identifier(e, "instrument", p);
        t.density = number(e, "density", p);
        if (const JsonArray* ov = array(e, "overrides", p, true)) {
            for (std::size_t k = 0; k < ov->size(); ++k) {
                const std::string op = at(at(p, "overrides"), k);
                const Json& o = (*ov)[k];
                if (!object(o, op, "override", {"anchors", "controllers", "density", "engine", "mute", "params", "section", "theme", "theme_transforms", "variation"}, {"section"})) continue;
                SectionOverride so;
                if (auto v = identifier(o, "section", op)) so.section = *v;
                so.engine = identifier(o, "engine", op);
                so.theme = identifier(o, "theme", op);  // MG-617
                if (o.contains("theme_transforms")) {  // MG-2370: only with a theme
                    if (!o.contains("theme")) typeError(at(op, "theme_transforms"), "theme_transforms needs a theme", o["theme_transforms"]);
                    else so.themeTransforms = transforms(o, op, "theme_transforms");
                }
                so.density = number(o, "density", op);
                so.variation = number(o, "variation", op);
                if (const Json* m = field(o, "mute", op)) {
                    if (!m->isBool() || !m->asBool()) typeError(at(op, "mute"), "'mute' must be true (omit it otherwise)", *m);
                    else so.mute = true;
                }
                params(o, op, so.params);
                if (const JsonArray* cs = array(o, "controllers", op, true))  // MG-1465
                    for (std::size_t c = 0; c < cs->size(); ++c) {
                        const std::string cp = at(at(op, "controllers"), c);
                        if (!object((*cs)[c], cp, "controller curve", {"controller", "from", "to"}, {"controller", "from"})) continue;
                        ControllerCurve curve;
                        if (auto v = integer((*cs)[c], "controller", cp)) curve.controller = *v;
                        if (auto v = integer((*cs)[c], "from", cp)) curve.from = *v;
                        curve.to = integer((*cs)[c], "to", cp);
                        so.controllers.push_back(curve);
                    }
                if (const JsonArray* as = array(o, "anchors", op, true))  // MG-3812
                    for (std::size_t n = 0; n < as->size(); ++n) {
                        const std::string ap = at(at(op, "anchors"), n);
                        const Json& item = (*as)[n];
                        if (!object(item, ap, "anchor", {"at", "length", "pitch", "velocity"}, {"at", "length", "pitch"})) continue;
                        AnchorStmt anchor;
                        if (auto v = pitch(item, "pitch", ap)) anchor.pitch = *v;
                        if (const Json* v = field(item, "at", ap))
                            if (auto place = position(*v, at(ap, "at"))) anchor.at = *place;
                        if (const Json* v = field(item, "length", ap))
                            if (auto length = duration(*v, at(ap, "length"))) anchor.length = *length;
                        anchor.velocity = integer(item, "velocity", ap);
                        so.anchors.push_back(std::move(anchor));
                    }
                t.overrides.push_back(std::move(so));
            }
        }
        t.engine = identifier(e, "engine", p);
        t.role = enumWord(e, "role", p);
        if (const Json* f = field(e, "follow", p)) {
            const std::string fp = at(p, "follow");
            if (object(*f, fp, "follow", {"kind", "mode", "target"}, {"kind", "target"})) {
                FollowSpec fs;
                bool okKind = false;
                if (auto kind = enumWord(*f, "kind", fp)) {
                    if (*kind == "harmony") { fs.kind = FollowKind::Harmony; okKind = true; }
                    else if (*kind == "track") { fs.kind = FollowKind::Track; okKind = true; }
                    else sink_.error("mgl.schema.enum", "unknown follow kind '" + *kind + "'", at(fp, "kind"), {}, "use harmony or track");
                }
                auto target = identifier(*f, "target", fp);
                bool okMode = true;  // MG-620: optional realization mode, only for a harmony follow
                if (auto mode = enumWord(*f, "mode", fp)) {
                    if (okKind && fs.kind != FollowKind::Harmony) {
                        sink_.error("mgl.schema.enum", "follow mode '" + *mode + "' is only allowed with kind harmony", at(fp, "mode"), {}, "remove mode");
                        okMode = false;
                    } else if (*mode == "snap") fs.mode = FollowMode::Snap;
                    else if (*mode == "transpose") fs.mode = FollowMode::Transpose;
                    else if (*mode == "relative") fs.mode = FollowMode::Relative;  // MG-2592
                    else {
                        sink_.error("mgl.schema.enum", "unknown follow mode '" + *mode + "'", at(fp, "mode"), {}, "use snap, transpose or relative");
                        okMode = false;
                    }
                }
                if (okKind && okMode && target) { fs.target = *target; t.follow = fs; }
            }
        }
        if (const Json* r = field(e, "register", p)) {
            const std::string rp = at(p, "register");
            if (object(*r, rp, "register", {"high", "low"}, {"high", "low"})) {
                t.registerLow = pitch(*r, "low", rp);
                t.registerHigh = pitch(*r, "high", rp);
            }
        }
        t.theme = identifier(e, "theme", p);
        t.variation = number(e, "variation", p);
        params(e, p, t.params);
        if (const JsonArray* s = array(e, "sections", p, true)) {
            for (std::size_t k = 0; k < s->size(); ++k) {
                const Json& item = (*s)[k];
                const std::string ip = at(at(p, "sections"), k);
                if (!item.isString()) { typeError(ip, "section reference must be a string", item); continue; }
                if (!isIdentifier(item.asString())) { sink_.error("mgl.schema.identifier", "invalid section reference '" + clip(item.asString()) + "'", ip); continue; }
                t.sections.push_back(item.asString());
            }
        }
        t.channel = integer(e, "channel", p);
        t.program = integer(e, "program", p);
        d.tracks.push_back(std::move(t));
    }

    // "params": object id -> number (tracks and MG-154 overrides).
    void params(const Json& e, const std::string& p, std::map<std::string, double>& out) {
        const Json* ps = field(e, "params", p);
        if (!ps) return;
        const std::string pp = at(p, "params");
        if (!ps->isObject()) {
            typeError(pp, "'params' must be an object of numbers", *ps);
            return;
        }
        for (const auto& [k, v] : ps->asObject()) {
            if (!isIdentifier(k)) {
                sink_.error("mgl.schema.identifier", "invalid parameter name '" + clip(k) + "'", at(pp, k));
                continue;
            }
            if (!v.isNumber()) { typeError(at(pp, k), "parameter value must be a number", v); continue; }
            out[k] = v.asDouble();
        }
    }

    static std::string clip(const std::string& s) { return s.size() > 40 ? s.substr(0, 40) + "..." : s; }

private:
    DiagnosticSink& sink_;
    const LoadLimits& limits_;
};

Json positionJson(const BeatPosition& p) {
    JsonObject o;
    o["bar"] = Json(p.bar);
    if (!(p.beat == Rational(1))) o["beat"] = Json(beatToString(p.beat));
    return Json(std::move(o));
}

Json transformsJson(const std::vector<MotifTransform>& ts) {
    JsonArray out;
    for (const auto& t : ts) {
        JsonObject o;
        o["op"] = Json(t.op);
        if (t.semitones) o["semitones"] = Json(*t.semitones);
        if (t.axis) o["axis"] = Json(*t.axis);
        if (t.factor) o["factor"] = Json(beatToString(*t.factor));
        if (t.from) o["from"] = Json(*t.from);
        if (t.to) o["to"] = Json(*t.to);
        if (t.steps) o["steps"] = Json(*t.steps);
        out.emplace_back(std::move(o));
    }
    return Json(std::move(out));
}

Json harmonyBarsJson(const std::vector<HarmonyBar>& bars) {
    JsonArray out;
    for (const auto& b : bars) {
        if (b.isGroup()) {
            JsonObject g;
            g["repeat"] = Json(b.repeat);
            g["bars"] = harmonyBarsJson(b.group);
            out.emplace_back(std::move(g));
        } else {
            JsonArray chords;
            for (const auto& c : b.chords) chords.emplace_back(c);
            out.emplace_back(std::move(chords));
        }
    }
    return Json(std::move(out));
}

LoadResult finish(DiagnosticSink& sink, std::optional<Document> doc) {
    LoadResult r;
    if (!sink.hasErrors()) r.document = std::move(doc);
    r.diagnostics = sink.take();
    return r;
}

}  // namespace

bool isValidUtf8(std::string_view s) { return mg::text::isValidUtf8(s); }  // MG-1024: shared helper

LoadResult fromJson(const Json& j, const LoadLimits& limits) {
    DiagnosticSink sink(limits.maxDiagnostics);
    if (!j.isObject()) {
        sink.error("mgl.schema.not_object", "an MGL document must be a JSON object, got " + typeName(j), "", {},
                   "start with {\"mgl_version\": 1}");
        return finish(sink, std::nullopt);
    }
    if (!j.contains("mgl_version")) {
        sink.error("mgl.schema.missing_version", "missing 'mgl_version'", "/mgl_version", {}, "add \"mgl_version\": 1");
        return finish(sink, std::nullopt);
    }
    const Json& v = j["mgl_version"];
    if (!v.isInt() || v.asInt() != kMglVersion) {
        sink.error("mgl.schema.unsupported_version",
                   "unsupported MGL version " + (v.isInt() ? std::to_string(v.asInt()) : "(" + typeName(v) + ")") +
                       "; this build supports version " + std::to_string(kMglVersion),
                   "/mgl_version", {}, "documents are never silently migrated; convert to version 1");
        return finish(sink, std::nullopt);
    }
    Loader loader(sink, limits);
    Document d = loader.document(j);
    return finish(sink, std::move(d));
}

PlanJson readPlanJson(std::string_view text, const LoadLimits& limits) {
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    PlanJson out;
    DiagnosticSink sink(limits.maxDiagnostics);
    if (text.size() > limits.maxBytes) {
        sink.error("mgl.schema.too_large", "document is " + std::to_string(text.size()) + " bytes; limit is " + std::to_string(limits.maxBytes));
        out.diagnostics = sink.take();
        return out;
    }
    Json::Limits jl;
    jl.maxBytes = limits.maxBytes;
    jl.maxDepth = limits.maxDepth;
    jl.maxElements = limits.maxElements;
    auto parsed = Json::parse(text, jl);
    if (!parsed.ok()) {
        const std::string& c = parsed.error().code;
        std::string code = "mgl.schema.json_parse";
        if (c == "json.too_deep") code = "mgl.schema.too_deep";
        else if (c == "json.too_many") code = "mgl.schema.too_many_elements";
        else if (c == "json.too_large") code = "mgl.schema.too_large";
        sink.error(code, parsed.error().message + " (" + c + ")", "", {}, "the document must be one well-formed JSON object");
        out.diagnostics = sink.take();
        return out;
    }
    out.json = std::move(parsed).take();
    return out;
}

LoadResult loadJson(std::string_view text, const LoadLimits& limits) {
    PlanJson read = readPlanJson(text, limits);
    if (!read.json) return {std::nullopt, std::move(read.diagnostics)};
    return fromJson(*read.json, limits);
}

Json toJson(const Document& d) {
    JsonObject o;
    o["mgl_version"] = Json(d.version);
    if (d.title) o["title"] = Json(*d.title);
    if (d.genre) o["genre"] = Json(*d.genre);
    if (d.style) o["style"] = Json(*d.style);  // MG-1959
    if (d.repeatChannels) o["channels"] = Json("repeat");
    if (d.arrangeEnergy) o["arrange"] = Json("energy");
    if (d.cueSeconds) o["cue_seconds"] = Json(*d.cueSeconds);  // MG-2339
    if (d.ppq) o["ppq"] = Json(*d.ppq);
    if (d.pickup) o["pickup"] = Json(d.pickup->toString());
    if (d.key) {
        JsonObject k;
        k["tonic"] = Json(d.key->tonic);
        k["mode"] = Json(d.key->mode);
        o["key"] = Json(std::move(k));
    }
    if (d.scale) o["scale"] = Json(*d.scale);
    if (d.tuning) {  // MG-1424
        JsonObject t;
        t["name"] = Json(d.tuning->name);
        JsonArray cents;
        for (const double v : d.tuning->cents) cents.emplace_back(v);
        t["cents"] = Json(std::move(cents));
        o["tuning"] = Json(std::move(t));
    }
    if (!d.tempos.empty()) {
        JsonArray a;
        for (const auto& t : d.tempos) {
            JsonObject e;
            e["bpm"] = Json(t.bpm);
            if (t.at) e["at"] = positionJson(*t.at);
            a.emplace_back(std::move(e));
        }
        o["tempos"] = Json(std::move(a));
    }
    if (!d.meters.empty()) {
        JsonArray a;
        for (const auto& m : d.meters) {
            JsonObject e;
            e["numerator"] = Json(m.numerator);
            e["denominator"] = Json(m.denominator);
            if (m.bar) e["bar"] = Json(*m.bar);
            a.emplace_back(std::move(e));
        }
        o["meters"] = Json(std::move(a));
    }
    if (!d.sections.empty()) {
        JsonArray a;
        for (const auto& s : d.sections) {
            JsonObject e;
            e["name"] = Json(s.name);
            e["bars"] = Json(s.bars);
            if (s.type) e["type"] = Json(*s.type);
            if (s.energy) e["energy"] = Json(*s.energy);
            if (s.tension) e["tension"] = Json(*s.tension);
            if (s.harmony) e["harmony"] = Json(*s.harmony);
            if (s.energyTo) e["energy_to"] = Json(*s.energyTo);
            if (s.velocity) e["velocity"] = Json(*s.velocity);
            if (s.velocityTo) e["velocity_to"] = Json(*s.velocityTo);
            if (s.ending) e["ending"] = Json(*s.ending);
            if (s.endingBeat) e["ending_beat"] = Json(beatToString(*s.endingBeat));
            if (s.endingBars) e["ending_bars"] = Json(*s.endingBars);
            if (!s.levels.empty()) {
                JsonArray ls;
                for (const auto& l : s.levels) {
                    JsonObject lo;
                    lo["from"] = Json(l.from);
                    lo["to"] = Json(l.to);
                    if (l.intensity) lo["intensity"] = Json(*l.intensity);
                    if (l.polyphony) lo["polyphony"] = Json(*l.polyphony);
                    ls.emplace_back(std::move(lo));
                }
                e["levels"] = Json(std::move(ls));
            }
            a.emplace_back(std::move(e));
        }
        o["sections"] = Json(std::move(a));
    }
    if (!d.harmonies.empty()) {
        JsonArray a;
        for (const auto& h : d.harmonies) {
            JsonObject e;
            e["name"] = Json(h.name);
            e["bars"] = harmonyBarsJson(h.bars);
            if (h.voicing) e["voicing"] = Json(*h.voicing);
            if (!h.cadences.empty()) {
                JsonArray cs;
                for (const auto& c : h.cadences) {
                    JsonObject co;
                    co["type"] = Json(c.type);
                    if (c.bar) co["bar"] = Json(*c.bar);
                    cs.emplace_back(std::move(co));
                }
                e["cadences"] = Json(std::move(cs));
            }
            if (!h.modulations.empty()) {
                JsonArray ms;
                for (const auto& m : h.modulations) {
                    JsonObject key;
                    key["tonic"] = Json(m.tonic);
                    key["mode"] = Json(m.mode);
                    JsonObject mo;
                    mo["key"] = Json(std::move(key));
                    mo["bar"] = Json(m.bar);
                    ms.emplace_back(std::move(mo));
                }
                e["modulations"] = Json(std::move(ms));
            }
            if (!h.locks.empty()) {
                JsonArray ls;
                for (const auto& l : h.locks) {
                    JsonObject lo;
                    lo["from"] = Json(l.from);
                    lo["to"] = Json(l.to);
                    ls.emplace_back(std::move(lo));
                }
                e["locks"] = Json(std::move(ls));
            }
            a.emplace_back(std::move(e));
        }
        o["harmonies"] = Json(std::move(a));
    }
    if (!d.themes.empty()) {
        JsonArray a;
        for (const auto& t : d.themes) {
            JsonObject e;
            e["name"] = Json(t.name);
            if (t.from) e["from"] = Json(*t.from);
            if (!t.motif.empty()) {
                JsonArray m;
                for (const auto& p : t.motif) m.emplace_back(p);
                e["motif"] = Json(std::move(m));
            }
            if (!t.rhythm.empty()) {
                JsonArray r;
                for (const auto& dur : t.rhythm) r.emplace_back(dur.toString());
                e["rhythm"] = Json(std::move(r));
            }
            if (t.development) e["development"] = Json(*t.development);
            if (t.intervals) {
                JsonObject iv;
                iv["start"] = Json(t.intervals->start);
                JsonArray steps;
                for (const auto& s : t.intervals->steps) steps.push_back(s ? Json(*s) : Json(kRest));
                iv["steps"] = Json(std::move(steps));
                e["intervals"] = Json(std::move(iv));
            }
            if (!t.transforms.empty()) e["transforms"] = transformsJson(t.transforms);
            if (t.meter) {
                JsonObject tm;
                tm["numerator"] = Json(t.meter->numerator);
                tm["denominator"] = Json(t.meter->denominator);
                e["meter"] = Json(std::move(tm));
            }
            if (t.pickup) e["pickup"] = Json(t.pickup->toString());
            a.emplace_back(std::move(e));
        }
        o["themes"] = Json(std::move(a));
    }
    if (!d.phrases.empty()) {
        JsonArray a;
        for (const auto& ph : d.phrases) {
            JsonObject e;
            e["name"] = Json(ph.name);
            JsonArray items;
            for (const auto& it : ph.items) {
                JsonObject io;
                if (it.ref) io["ref"] = Json(*it.ref);
                if (it.rest) io["rest"] = Json(it.rest->toString());
                if (!it.transforms.empty()) io["transforms"] = transformsJson(it.transforms);
                items.emplace_back(std::move(io));
            }
            e["items"] = Json(std::move(items));
            a.emplace_back(std::move(e));
        }
        o["phrases"] = Json(std::move(a));
    }
    if (!d.tracks.empty()) {
        JsonArray a;
        for (const auto& t : d.tracks) {
            JsonObject e;
            e["name"] = Json(t.name);
            if (t.engine) e["engine"] = Json(*t.engine);
            if (t.role) e["role"] = Json(*t.role);
            if (t.follow) {
                JsonObject f;
                f["kind"] = Json(t.follow->kind == FollowKind::Harmony ? "harmony" : "track");
                f["target"] = Json(t.follow->target);
                if (t.follow->mode)
                    f["mode"] = Json(*t.follow->mode == FollowMode::Transpose ? "transpose" : *t.follow->mode == FollowMode::Relative ? "relative" : "snap");
                e["follow"] = Json(std::move(f));
            }
            if (t.registerLow && t.registerHigh) {
                JsonObject r;
                r["low"] = Json(*t.registerLow);
                r["high"] = Json(*t.registerHigh);
                e["register"] = Json(std::move(r));
            }
            if (t.theme) e["theme"] = Json(*t.theme);
            if (t.variation) e["variation"] = Json(*t.variation);
            if (!t.params.empty()) {
                JsonObject p;
                for (const auto& [k, v] : t.params) p[k] = Json(v);
                e["params"] = Json(std::move(p));
            }
            if (!t.sections.empty()) {
                JsonArray s;
                for (const auto& n : t.sections) s.emplace_back(n);
                e["sections"] = Json(std::move(s));
            }
            if (t.channel) e["channel"] = Json(*t.channel);
            if (t.program) e["program"] = Json(*t.program);
            if (t.maxLeap) e["max_leap"] = Json(*t.maxLeap);
            if (t.keyChange) e["key_change"] = Json(*t.keyChange);
            if (!t.drumMap.empty()) {
                JsonArray notes;
                for (const int n : t.drumMap) notes.emplace_back(n);
                e["drum_map"] = Json(std::move(notes));
            }
            if (t.instrument) e["instrument"] = Json(*t.instrument);
            if (t.density) e["density"] = Json(*t.density);
            if (!t.overrides.empty()) {
                JsonArray ov;
                for (const auto& so : t.overrides) {
                    JsonObject oo;
                    oo["section"] = Json(so.section);
                    if (so.engine) oo["engine"] = Json(*so.engine);
                    if (so.theme) oo["theme"] = Json(*so.theme);  // MG-617
                    if (!so.themeTransforms.empty()) oo["theme_transforms"] = transformsJson(so.themeTransforms);  // MG-2370
                    if (so.density) oo["density"] = Json(*so.density);
                    if (!so.params.empty()) {
                        JsonObject ps;
                        for (const auto& [k, v] : so.params) ps[k] = Json(v);
                        oo["params"] = Json(std::move(ps));
                    }
                    if (so.variation) oo["variation"] = Json(*so.variation);
                    if (so.mute) oo["mute"] = Json(true);
                    if (!so.controllers.empty()) {
                        JsonArray cs;
                        for (const auto& curve : so.controllers) {
                            JsonObject co;
                            co["controller"] = Json(curve.controller);
                            co["from"] = Json(curve.from);
                            if (curve.to) co["to"] = Json(*curve.to);
                            cs.emplace_back(std::move(co));
                        }
                        oo["controllers"] = Json(std::move(cs));
                    }
                    if (!so.anchors.empty()) {  // MG-3812
                        JsonArray as;
                        for (const auto& anchor : so.anchors) {
                            JsonObject item;
                            item["pitch"] = Json(anchor.pitch);
                            item["at"] = positionJson(anchor.at);
                            item["length"] = Json(anchor.length.toString());
                            if (anchor.velocity) item["velocity"] = Json(*anchor.velocity);
                            as.emplace_back(std::move(item));
                        }
                        oo["anchors"] = Json(std::move(as));
                    }
                    ov.emplace_back(std::move(oo));
                }
                e["overrides"] = Json(std::move(ov));
            }
            a.emplace_back(std::move(e));
        }
        o["tracks"] = Json(std::move(a));
    }
    if (!d.patches.empty()) {  // MG-155
        JsonArray a;
        for (const auto& ps : d.patches) {
            JsonObject e;
            e["track"] = Json(ps.track);
            e["from"] = Json(ps.from);
            e["to"] = Json(ps.to);
            JsonArray ops;
            for (const auto& po : ps.ops) {
                JsonObject oo;
                oo["op"] = Json(po.op);
                if (po.target) oo["target"] = Json(*po.target);
                if (po.pitch) oo["pitch"] = Json(*po.pitch);
                if (po.at) oo["at"] = positionJson(*po.at);
                if (po.length) oo["length"] = Json(po.length->toString());
                if (po.velocity) oo["velocity"] = Json(*po.velocity);
                if (po.articulation) oo["articulation"] = Json(*po.articulation);
                if (po.controller) oo["controller"] = Json(*po.controller);
                if (po.value) oo["value"] = Json(*po.value);
                ops.emplace_back(std::move(oo));
            }
            e["ops"] = Json(std::move(ops));
            a.emplace_back(std::move(e));
        }
        o["patches"] = Json(std::move(a));
    }
    return Json(std::move(o));
}

std::string dumpCanonical(const Document& d) { return toJson(d).dump(2) + "\n"; }

bool sameAst(const Document& a, const Document& b) { return toJson(a) == toJson(b); }

// ---------------- MG-881 token locators ----------------
SourceLocation tokenSpan(const Document& d, std::string_view pointer, SourceLocation fallback) {
    if (d.spans.empty()) return fallback;
    std::string p(pointer);
    while (!p.empty()) {
        auto it = d.spans.find(p);
        if (it != d.spans.end() && it->second.known()) return it->second;
        const auto slash = p.rfind('/');
        if (slash == std::string::npos) break;
        p.resize(slash);
    }
    return fallback;
}

SourceLocation nameSpan(const Document& d, std::string_view pointer, SourceLocation fallback) {
    auto it = d.nameSpans.find(std::string(pointer));
    if (it != d.nameSpans.end() && it->second.known()) return it->second;
    return tokenSpan(d, pointer, fallback);
}

void locateAtTokens(const Document& d, std::vector<Diagnostic>& diagnostics) {
    if (d.spans.empty()) return;
    std::set<std::size_t> tokens;  // offsets of recorded tokens: a location already at one of them was chosen on purpose
    for (const auto& [p, loc] : d.spans) tokens.insert(loc.offset);
    for (const auto& [p, loc] : d.nameSpans) tokens.insert(loc.offset);
    for (auto& diag : diagnostics) {
        if (diag.path.empty() || diag.path[0] != '/') continue;
        if (diag.location.known() && tokens.count(diag.location.offset)) continue;
        diag.location = tokenSpan(d, diag.path, diag.location);
    }
}

}  // namespace mg::mgl
