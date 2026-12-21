// MG-1068 (Round 8 F19-a) recipes: built-in first-sketch catalog, strict mg.recipe/1 reader and writer, validation with
// every finding in field order, stable-id resolution with explicit migrations, and composition through the song
// engine's opt-in roleSpecs seam. Contract: specs/1068-mg-1068-recipes-interface-validation-cli-mcp/contracts/recipes-api.md.
// Qt-free, no I/O, no network.
#include "midigenesis/generators/recipes.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <set>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {

using T = TrackRole;

bool pitchedRole(TrackRole r) { return r != T::Drums && r != T::Percussion; }

bool validRecipeId(std::string_view s) {
    if (s.size() < 3 || s.size() > 48) return false;
    if (s.front() < 'a' || s.front() > 'z') return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}

bool printable(std::string_view s) {
    for (char c : s)
        if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E) return false;
    return true;
}

std::string num(double v) {
    Json j(v);
    if (std::floor(v) == v && std::fabs(v) < 1e15) j = Json(static_cast<std::int64_t>(v));
    return j.dump();
}

// ---------------------------------------------------------------- built-in catalog (data-model.md table)

RecipeRole role(TrackRole r, const char* strategy, const char* instrument, int low, int high, double minEnergy) {
    RecipeRole x;
    x.role = r;
    x.strategy = strategy;
    x.instrument = instrument;
    if (low >= 0) x.range = RecipeRange{low, high};
    x.minEnergy = minEnergy;
    return x;
}

Recipe recipe(const char* id, const char* name, const char* useCase, const char* description, const char* preset, double tmin,
              double tdef, double tmax, int tonic, const char* scale, const char* form, std::vector<RecipeRole> roles) {
    Recipe r;
    r.id = id;
    r.version = 1;
    r.name = name;
    r.useCase = useCase;
    r.description = description;
    r.preset = preset;
    r.tempoMin = tmin;
    r.tempoDefault = tdef;
    r.tempoMax = tmax;
    r.key = KeySignature{tonic, scale};
    r.form = form;
    r.roles = std::move(roles);
    return r;
}

std::vector<Recipe> builtinRecipes() {
    std::vector<Recipe> v;
    v.push_back(recipe("pop_first_sketch", "Pop first sketch", "first audible pop sketch: verse and chorus with a repeated hook",
                       "Short verse-chorus pop sketch over the pop preset's engines: backbeat drums, root-fifth bass, broken piano "
                       "chords, a pad that joins in the louder sections and a repeated hook melody. It differs from the pop preset in a "
                       "shorter four-section form and a 100-120 BPM tempo range. Technical combination only; no listening claim.",
                       "pop", 100, 112, 120, 0, "major", "intro:4,verse:8,chorus:8,outro:4",
                       {role(T::Drums, "drums_rock", "", -1, -1, 0.3), role(T::Bass, "bass_root_fifth", "electric_bass", 31, 55, 0.0),
                        role(T::Piano, "comp_broken", "acoustic_piano", 48, 79, 0.0), role(T::Pad, "pad_voice_led", "synth_pad", 50, 72, 0.45),
                        role(T::Lead, "motif_repetition", "synth_lead", 67, 88, 0.0)}));
    v.push_back(recipe("rock_first_sketch", "Rock first sketch", "first audible rock sketch: verse, chorus and a short solo",
                       "Short guitar-band sketch based on the rock preset; the guitar differs (a voiced guitar part) to pass the role "
                       "pairing check: straight rock drums, octave bass, guitar voicings and a call-and-response lead that enters "
                       "after the intro. Technical combination only; no listening claim.",
                       "rock", 110, 120, 130, 4, "major", "intro:4,verse:8,chorus:8,solo:8",
                       {role(T::Drums, "drums_rock", "", -1, -1, 0.0), role(T::Bass, "bass_octave", "electric_bass", 31, 55, 0.0),
                        role(T::Guitar, "ii_guitar_voicing", "clean_guitar", 45, 76, 0.0), role(T::Lead, "call_response", "clean_guitar", 67, 86, 0.3)}));
    v.push_back(recipe("lofi_first_sketch", "Lo-fi first sketch", "first audible lo-fi hip-hop loop sketch",
                       "Short loop-based sketch based on the lo-fi hip-hop preset; the bass differs (root-fifth) to pass the role "
                       "pairing check: lightly swung breakbeat drums, a root-fifth bass, a seventh-chord electric piano loop and a "
                       "sparse falling melody in the loops. Technical combination only; no listening claim.",
                       "lofi_hiphop", 70, 74, 84, 5, "major", "intro:4,loop1:8,break:4,loop2:8,outro:4",
                       {role(T::Drums, "drums_breakbeat", "", -1, -1, 0.3), role(T::Bass, "bass_root_fifth", "electric_bass", 31, 55, 0.0),
                        role(T::Piano, "comp_comping", "electric_piano", 48, 79, 0.0), role(T::Lead, "contour_descending", "clean_guitar", 67, 86, 0.5)}));
    v.push_back(recipe("rnb_first_sketch", "R&B first sketch", "first audible R&B sketch: verse and chorus groove",
                       "Short slow-groove sketch based on the R&B preset; the strings play as a pad role to pass the role pairing "
                       "check: laid-back drums, an anticipating bass, ghost-note electric piano, a string pad in the louder "
                       "sections and an ornamented lead. Technical combination only; no listening claim.",
                       "rnb", 70, 80, 90, 3, "major", "intro:4,verse:8,chorus:8,outro:4",
                       {role(T::Drums, "drums_broken_beat", "", -1, -1, 0.0),
                        role(T::Bass, "bi_syncopated_anticipation", "electric_bass", 31, 55, 0.0),
                        role(T::Piano, "gv_ghost_variation", "electric_piano", 48, 79, 0.0), role(T::Pad, "pad_voice_led", "strings", 55, 72, 0.45),
                        role(T::Lead, "ornamented_phrase", "synth_lead", 67, 88, 0.0)}));
    v.push_back(recipe("trap_first_sketch", "Trap first sketch", "first audible trap sketch: hook and verse at half-time feel",
                       "Short half-time sketch over the trap preset's engines: half-time drums, a triplet percussion layer, long "
                       "pedal bass, a minor electric piano ostinato and a short lead. It differs from the trap preset in a shorter "
                       "four-section form and a 130-150 BPM tempo range. Technical combination only; no listening claim.",
                       "trap", 130, 140, 150, 1, "minor", "intro:4,hook1:8,verse:8,hook2:8",
                       {role(T::Drums, "drums_half_time", "", -1, -1, 0.0), role(T::Percussion, "rg_hemiola", "", -1, -1, 0.3),
                        role(T::Bass, "bass_pedal", "synth_bass", 30, 55, 0.0), role(T::Chords, "comp_ostinato", "electric_piano", 48, 76, 0.0),
                        role(T::Lead, "contour_inverted_arch", "synth_lead", 67, 88, 0.4)}));
    return v;
}

// ---------------------------------------------------------------- parsing helpers

struct Reader {
    std::vector<RecipeFinding>& out;
    void bad(const std::string& field, const std::string& message) { out.push_back({"recipe.bad_json", field, message}); }
    // Closed object: every member must be in `allowed`; every name in `required` must be present.
    bool closed(const Json& o, const std::string& path, std::initializer_list<const char*> allowed, std::initializer_list<const char*> required) {
        if (!o.isObject()) {
            bad(path.empty() ? "$" : path, "must be an object");
            return false;
        }
        bool ok = true;
        for (const char* r : required)
            if (!o.contains(r)) {
                bad(path.empty() ? r : path + "." + r, "missing member");
                ok = false;
            }
        for (const auto& [k, v] : o.asObject()) {
            (void)v;
            if (std::none_of(allowed.begin(), allowed.end(), [&](const char* a) { return k == a; })) {
                bad(path.empty() ? k : path + "." + k, "unknown member");
                ok = false;
            }
        }
        return ok;
    }
    std::optional<std::string> str(const Json& o, const char* key, const std::string& path) {
        const Json& v = o[key];
        if (!v.isString()) {
            bad(path, "must be a string");
            return std::nullopt;
        }
        return v.asString();
    }
    std::optional<double> number(const Json& o, const char* key, const std::string& path) {
        const Json& v = o[key];
        if (!v.isNumber()) {
            bad(path, "must be a number");
            return std::nullopt;
        }
        return v.asDouble();
    }
    std::optional<int> integer(const Json& o, const char* key, const std::string& path) {
        const Json& v = o[key];
        auto x = v.isInt() ? v.asIntExact() : Result<std::int64_t>::fail("json.not_int", "");
        if (!x || x.value() < -1000000 || x.value() > 1000000) {
            bad(path, "must be an integer");
            return std::nullopt;
        }
        return static_cast<int>(x.value());
    }
};

std::optional<std::pair<int, int>> parseMeter(const std::string& s) {
    const auto slash = s.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= s.size() || s.size() > 7) return std::nullopt;
    auto digits = [](std::string_view t) -> std::optional<int> {
        if (t.empty() || t.size() > 3) return std::nullopt;
        int v = 0;
        for (char c : t) {
            if (c < '0' || c > '9') return std::nullopt;
            v = v * 10 + (c - '0');
        }
        return v;
    };
    auto n = digits(std::string_view(s).substr(0, slash));
    auto d = digits(std::string_view(s).substr(slash + 1));
    if (!n || !d) return std::nullopt;
    return std::make_pair(*n, *d);
}

// The form exactly as the song engine resolves it: inline list, form template, else a non-historical arrangement template.
struct ResolvedForm {
    std::vector<FormSection> sections;
    std::optional<ArrangementTemplate> arrangement;
};
Result<ResolvedForm> resolveForm(const std::string& spec) {
    ResolvedForm f;
    auto form = spec.find(':') != std::string::npos ? parseForm(spec) : formTemplate(spec);
    if (!form && spec.find(':') == std::string::npos)
        if (auto t = findArrangementTemplate(spec); t && !t.value().historical) {
            f.arrangement = t.value();
            form = templateFormSections(*f.arrangement);
        }
    if (!form) return form.error();
    f.sections = form.value();
    return f;
}

void add(std::vector<RecipeFinding>& out, const char* code, std::string field, std::string message) {
    out.push_back({code, std::move(field), std::move(message)});
}

}  // namespace

// ---------------------------------------------------------------- catalog

const RecipeCatalog& RecipeCatalog::builtin() {
    static const RecipeCatalog c = [] {
        auto made = RecipeCatalog::make(builtinRecipes(), {});
        return made ? made.value() : RecipeCatalog{};
    }();
    return c;
}

Result<RecipeCatalog> RecipeCatalog::make(std::vector<Recipe> recipes, std::vector<RecipeMigration> migrations) {
    std::set<std::string> ids;
    for (const auto& r : recipes) {
        if (!validRecipeId(r.id)) return Result<RecipeCatalog>::fail("recipe.bad_id", "recipe id '" + r.id + "' is malformed");
        if (!ids.insert(r.id).second) return Result<RecipeCatalog>::fail("recipe.bad_id", "recipe id '" + r.id + "' appears twice");
    }
    std::set<std::string> sources;
    for (const auto& m : migrations) {
        if (!validRecipeId(m.from) || ids.count(m.from))
            return Result<RecipeCatalog>::fail("recipe.bad_migration", "migration source '" + m.from + "' is malformed or is a current recipe id");
        if (!ids.count(m.to)) return Result<RecipeCatalog>::fail("recipe.bad_migration", "migration target '" + m.to + "' is not a recipe");
        if (!sources.insert(m.from).second) return Result<RecipeCatalog>::fail("recipe.bad_migration", "migration source '" + m.from + "' appears twice");
        if (m.reason.empty() || !printable(m.reason)) return Result<RecipeCatalog>::fail("recipe.bad_migration", "migration '" + m.from + "' needs a reason");
    }
    RecipeCatalog c;
    c.recipes_ = std::move(recipes);
    c.migrations_ = std::move(migrations);
    return c;
}

Result<ResolvedRecipe> RecipeCatalog::resolve(std::string_view id) const {
    for (const auto& r : recipes_)
        if (r.id == id) return ResolvedRecipe{r, std::nullopt};
    for (const auto& m : migrations_)
        if (m.from == id)
            for (const auto& r : recipes_)
                if (r.id == m.to) return ResolvedRecipe{r, m};
    std::string shown;
    for (char c : id) shown += printable(std::string_view(&c, 1)) ? c : '?';
    return Result<ResolvedRecipe>::fail("recipe.unknown", "unknown recipe id '" + shown + "'");
}

// ---------------------------------------------------------------- document

RecipeParse parseRecipe(const Json& doc) {
    RecipeParse out;
    Reader rd{out.findings};
    if (!rd.closed(doc, "", {"schema", "id", "version", "name", "use_case", "description", "preset", "tempo", "key", "meter", "form", "roles"},
                   {"schema", "id", "version", "name", "use_case", "description", "preset", "tempo", "key", "meter", "form", "roles"}) &&
        !doc.isObject())
        return out;
    Recipe r;
    if (doc.contains("schema"))
        if (auto s = rd.str(doc, "schema", "schema"); s && *s != kRecipeSchema) rd.bad("schema", std::string("must be ") + kRecipeSchema);
    if (doc.contains("id"))
        if (auto s = rd.str(doc, "id", "id")) r.id = *s;
    if (doc.contains("version"))
        if (auto v = rd.integer(doc, "version", "version")) r.version = *v;
    if (doc.contains("name"))
        if (auto s = rd.str(doc, "name", "name")) r.name = *s;
    if (doc.contains("use_case"))
        if (auto s = rd.str(doc, "use_case", "use_case")) r.useCase = *s;
    if (doc.contains("description"))
        if (auto s = rd.str(doc, "description", "description")) r.description = *s;
    if (doc.contains("preset"))
        if (auto s = rd.str(doc, "preset", "preset")) r.preset = *s;
    if (doc.contains("tempo") && rd.closed(doc["tempo"], "tempo", {"min", "max", "default"}, {"min", "max", "default"})) {
        if (auto v = rd.number(doc["tempo"], "min", "tempo.min")) r.tempoMin = *v;
        if (auto v = rd.number(doc["tempo"], "max", "tempo.max")) r.tempoMax = *v;
        if (auto v = rd.number(doc["tempo"], "default", "tempo.default")) r.tempoDefault = *v;
    }
    if (doc.contains("key") && rd.closed(doc["key"], "key", {"tonic", "scale"}, {"tonic", "scale"})) {
        if (auto v = rd.integer(doc["key"], "tonic", "key.tonic")) r.key.tonic = *v;
        if (auto s = rd.str(doc["key"], "scale", "key.scale")) r.key.scale = *s;
    }
    if (doc.contains("meter"))
        if (auto s = rd.str(doc, "meter", "meter")) {
            if (auto m = parseMeter(*s)) {
                r.meterNumerator = m->first;
                r.meterDenominator = m->second;
            } else
                rd.bad("meter", "must be N/D, for example 4/4");
        }
    if (doc.contains("form"))
        if (auto s = rd.str(doc, "form", "form")) r.form = *s;
    if (doc.contains("roles")) {
        const Json& roles = doc["roles"];
        if (!roles.isArray()) rd.bad("roles", "must be an array");
        else if (roles.size() > kMaxRecipeRoles) rd.bad("roles", "at most " + std::to_string(kMaxRecipeRoles) + " roles");
        else
            for (std::size_t i = 0; i < roles.size(); ++i) {
                const Json& x = roles.asArray()[i];
                const std::string p = "roles[" + std::to_string(i) + "]";
                if (!rd.closed(x, p, {"role", "strategy", "instrument", "range", "min_energy", "params"}, {"role", "strategy", "min_energy"})) continue;
                RecipeRole rr;
                if (auto s = rd.str(x, "role", p + ".role")) {
                    if (auto tr = roleFromName(*s)) rr.role = tr.value();
                    else out.findings.push_back({"recipe.unknown_role", p + ".role", "unknown role '" + *s + "'"});
                }
                if (auto s = rd.str(x, "strategy", p + ".strategy")) rr.strategy = *s;
                if (x.contains("instrument"))
                    if (auto s = rd.str(x, "instrument", p + ".instrument")) rr.instrument = *s;
                if (x.contains("range") && rd.closed(x["range"], p + ".range", {"low", "high"}, {"low", "high"})) {
                    auto lo = rd.integer(x["range"], "low", p + ".range.low");
                    auto hi = rd.integer(x["range"], "high", p + ".range.high");
                    if (lo && hi) rr.range = RecipeRange{*lo, *hi};
                }
                if (auto v = rd.number(x, "min_energy", p + ".min_energy")) rr.minEnergy = *v;
                if (x.contains("params")) {
                    const Json& ps = x["params"];
                    if (!ps.isObject()) rd.bad(p + ".params", "must be an object");
                    else if (ps.size() > kMaxRecipeParams) rd.bad(p + ".params", "at most " + std::to_string(kMaxRecipeParams) + " parameters");
                    else
                        for (const auto& [k, v] : ps.asObject()) {
                            if (!v.isNumber()) rd.bad(p + ".params." + k, "must be a number");
                            else rr.params[k] = v.asDouble();
                        }
                }
                r.roles.push_back(std::move(rr));
            }
    }
    if (out.findings.empty()) out.recipe = std::move(r);
    return out;
}

Json recipeToJson(const Recipe& r) {
    Json j = Json::object();
    j["schema"] = Json(kRecipeSchema);
    j["id"] = Json(r.id);
    j["version"] = Json(r.version);
    j["name"] = Json(r.name);
    j["use_case"] = Json(r.useCase);
    j["description"] = Json(r.description);
    j["preset"] = Json(r.preset);
    Json t = Json::object();
    t["min"] = Json::parse(num(r.tempoMin)).value();
    t["max"] = Json::parse(num(r.tempoMax)).value();
    t["default"] = Json::parse(num(r.tempoDefault)).value();
    j["tempo"] = std::move(t);
    Json k = Json::object();
    k["tonic"] = Json(r.key.tonic);
    k["scale"] = Json(r.key.scale);
    j["key"] = std::move(k);
    j["meter"] = Json(std::to_string(r.meterNumerator) + "/" + std::to_string(r.meterDenominator));
    j["form"] = Json(r.form);
    Json roles = Json::array();
    for (const auto& x : r.roles) {
        Json o = Json::object();
        o["role"] = Json(roleName(x.role));
        o["strategy"] = Json(x.strategy);
        if (!x.instrument.empty()) o["instrument"] = Json(x.instrument);
        if (x.range) {
            Json rg = Json::object();
            rg["low"] = Json(x.range->low);
            rg["high"] = Json(x.range->high);
            o["range"] = std::move(rg);
        }
        o["min_energy"] = Json::parse(num(x.minEnergy)).value();
        if (!x.params.empty()) {
            Json ps = Json::object();
            for (const auto& [name, value] : x.params) ps[name] = Json::parse(num(value)).value();
            o["params"] = std::move(ps);
        }
        roles.push(std::move(o));
    }
    j["roles"] = std::move(roles);
    return j;
}

// ---------------------------------------------------------------- validation

std::vector<RecipeFinding> validateRecipe(const Recipe& r, const GeneratorRegistry& reg) {
    std::vector<RecipeFinding> f;
    if (!validRecipeId(r.id)) add(f, "recipe.bad_id", "id", "id must be 3..48 characters of a-z, 0-9 and _, starting with a letter");
    if (r.version < 1 || r.version > 999) add(f, "recipe.bad_version", "version", "version must be 1..999");
    auto text = [&](const std::string& v, const char* field, std::size_t maxLen) {
        if (v.empty() || v.size() > maxLen || !printable(v))
            add(f, "recipe.bad_text", field, std::string(field) + " must be 1.." + std::to_string(maxLen) + " printable ASCII characters");
    };
    text(r.name, "name", 80);
    text(r.useCase, "use_case", 160);
    text(r.description, "description", 512);
    if (!findPreset(r.preset)) add(f, "recipe.unknown_preset", "preset", "unknown genre preset '" + r.preset + "'");
    const bool tempoOk = std::isfinite(r.tempoMin) && std::isfinite(r.tempoMax) && std::isfinite(r.tempoDefault) && r.tempoMin >= 40 &&
                         r.tempoMin <= r.tempoDefault && r.tempoDefault <= r.tempoMax && r.tempoMax <= 200;
    if (!tempoOk) add(f, "recipe.tempo_range", "tempo", "tempo needs 40 <= min <= default <= max <= 200 BPM");
    if (r.key.tonic < 0 || r.key.tonic > 11 || !theory::findScale(r.key.scale))
        add(f, "recipe.bad_key", "key", "key needs a tonic 0..11 and a known scale");
    bool meterOk = r.meterNumerator >= 1 && r.meterNumerator <= 32;
    static const int dens[] = {1, 2, 4, 8, 16, 32};
    meterOk = meterOk && std::find(std::begin(dens), std::end(dens), r.meterDenominator) != std::end(dens);
    if (meterOk) {
        try {  // the same check the song engine makes
            TimeMap tm(480);
            tm.setMeter(0, r.meterNumerator, r.meterDenominator);
        } catch (const std::exception&) {
            meterOk = false;
        }
    }
    if (!meterOk) add(f, "recipe.bad_meter", "meter", "meter needs a numerator 1..32 over 1, 2, 4, 8, 16 or 32");
    auto form = resolveForm(r.form);
    if (!form) add(f, "recipe.bad_form", "form", form.error().message);
    if (r.roles.empty()) add(f, "recipe.no_roles", "roles", "a recipe needs at least one role");
    if (r.roles.size() > kMaxRecipeRoles) add(f, "recipe.no_roles", "roles", "at most " + std::to_string(kMaxRecipeRoles) + " roles");
    const auto lanes = defaultLanes();
    std::set<TrackRole> seen;
    for (std::size_t i = 0; i < r.roles.size(); ++i) {
        const RecipeRole& x = r.roles[i];
        const std::string p = "roles[" + std::to_string(i) + "]";
        if (!seen.insert(x.role).second) add(f, "recipe.duplicate_role", p + ".role", "role '" + roleName(x.role) + "' appears twice");
        auto info = reg.info(x.strategy);
        if (!info) add(f, "recipe.unknown_strategy", p + ".strategy", "unknown strategy '" + x.strategy + "'");
        else if (!reg.enabled(x.strategy)) add(f, "recipe.disabled_strategy", p + ".strategy", "strategy '" + x.strategy + "' is disabled");
        else if (std::find(info.value().roles.begin(), info.value().roles.end(), x.role) == info.value().roles.end())
            add(f, "recipe.role_pairing", p + ".strategy", "strategy '" + x.strategy + "' does not serve role '" + roleName(x.role) + "'");
        std::optional<theory::InstrumentProfile> inst;
        if (x.instrument.empty()) inst = theory::defaultInstrumentFor(x.role);
        else if (auto fi = theory::findInstrument(x.instrument)) inst = fi.value();
        else add(f, "recipe.unknown_instrument", p + ".instrument", "unknown instrument '" + x.instrument + "'");
        if (!pitchedRole(x.role)) {
            if (x.range) add(f, "recipe.range", p + ".range", "a drum or percussion role takes no pitch range");
        } else if (!x.range) {
            add(f, "recipe.range", p + ".range", "a pitched role needs a range");
        } else {
            const RecipeRange& g = *x.range;
            std::string why;
            if (g.low < 0 || g.high > 127 || g.low > g.high) why = "needs 0 <= low <= high <= 127";
            else if (g.high - g.low < 12) why = "must span at least an octave (12 semitones)";
            else if (inst && (g.low < inst->low || g.high > inst->high))
                why = "must lie inside the instrument range " + std::to_string(inst->low) + ".." + std::to_string(inst->high);
            else
                for (const auto& l : lanes)
                    if (l.role == x.role && (g.low < l.low || g.high > l.high))
                        why = "must lie inside the " + roleName(x.role) + " lane " + std::to_string(l.low) + ".." + std::to_string(l.high);
            if (!why.empty()) add(f, "recipe.range", p + ".range", "range " + std::to_string(g.low) + ".." + std::to_string(g.high) + " " + why);
        }
        if (!(std::isfinite(x.minEnergy) && x.minEnergy >= 0.0 && x.minEnergy <= 1.0))
            add(f, "recipe.bad_param", p + ".min_energy", "min_energy must be 0..1");
        else if (form) {
            bool plays = false;
            const auto& secs = form.value().sections;
            for (std::size_t si = 0; si < secs.size(); ++si) {
                if (secs[si].energy < x.minEnergy) continue;
                const auto& arr = form.value().arrangement;
                if (arr && si < arr->sections.size() && !templateSectionHasRole(arr->sections[si], x.role)) continue;
                plays = true;
            }
            if (!plays) add(f, "recipe.silent_role", p + ".min_energy", "role '" + roleName(x.role) + "' plays in no section of the form");
        }
        if (info)
            for (const auto& [name, value] : x.params) {
                const std::string pp = p + ".params." + name;
                auto spec = std::find_if(info.value().params.begin(), info.value().params.end(), [&](const ParamSpec& s) { return s.name == name; });
                if (spec == info.value().params.end()) add(f, "recipe.bad_param", pp, "strategy '" + x.strategy + "' declares no parameter '" + name + "'");
                else if (auto st = checkParamValue(*spec, value); !st) add(f, "recipe.bad_param", pp, st.error().message);
            }
    }
    return f;
}

std::vector<RecipeFinding> validateRecipeDocument(const Json& document) {
    auto parsed = parseRecipe(document);
    if (!parsed.recipe) return parsed.findings;
    return validateRecipe(*parsed.recipe);
}

Json recipeFindingsJson(const std::vector<RecipeFinding>& findings) {
    Json a = Json::array();
    for (const auto& x : findings) {
        Json o = Json::object();
        o["code"] = Json(x.code);
        o["field"] = Json(x.field);
        o["message"] = Json(x.message);
        a.push(std::move(o));
    }
    return a;
}

// ---------------------------------------------------------------- composition

Result<RecipeComposeResult> composeRecipe(const Recipe& r, const RecipeComposeOptions& options) {
    using R = Result<RecipeComposeResult>;
    const auto findings = validateRecipe(r);
    if (!findings.empty())
        return R::fail("recipe.invalid", "[" + findings.front().code + "] " + findings.front().field + ": " + findings.front().message);
    const double tempo = options.tempo.value_or(r.tempoDefault);
    if (!(tempo >= r.tempoMin && tempo <= r.tempoMax))
        return R::fail("recipe.tempo_range", "tempo " + num(tempo) + " is outside the recipe range " + num(r.tempoMin) + ".." + num(r.tempoMax));
    ComposeRequest req;
    req.title = options.title.empty() ? r.name : options.title;
    req.preset = r.preset;
    req.tempo = tempo;
    req.key = r.key;
    req.meterNumerator = r.meterNumerator;
    req.meterDenominator = r.meterDenominator;
    req.form = r.form;
    req.seed = options.seed;
    req.guardPadBass = options.guardPadBass;  // MG-1544
    req.oneNoteRiff = options.oneNoteRiff;
    for (const auto& x : r.roles) {
        RoleSpec rs;
        rs.role = x.role;
        rs.strategy = x.strategy;
        rs.instrument = x.instrument;
        rs.minEnergy = x.minEnergy;
        if (x.range) {
            rs.low = x.range->low;
            rs.high = x.range->high;
        }
        req.roleSpecs.push_back(rs);
        if (!x.params.empty()) req.roleParams[x.role] = x.params;
    }
    RecipeComposeResult out;
    auto c = composeSong(req, &out.report);
    if (!c) return c.error();
    out.composition = std::move(c.value());
    out.composition.metadata["recipe"] = r.id + "@" + std::to_string(r.version);
    out.tempo = tempo;
    return out;
}

Json recipeComposeManifest(const Recipe& r, const std::optional<RecipeMigration>& migration, const RecipeComposeOptions& options,
                           const RecipeComposeResult& result, const std::vector<std::uint8_t>& midiBytes) {
    const Composition& c = result.composition;
    Json m = Json::object();
    m["schema"] = Json(kRecipeComposeSchema);
    auto gen = c.metadata.find("generator");
    m["generator"] = Json(gen == c.metadata.end() ? std::string() : gen->second);
    Json rid = Json::object();
    rid["id"] = Json(r.id);
    rid["version"] = Json(r.version);
    m["recipe"] = std::move(rid);
    if (migration) {
        Json mg = Json::object();
        mg["from"] = Json(migration->from);
        mg["to"] = Json(migration->to);
        mg["reason"] = Json(migration->reason);
        m["migration"] = std::move(mg);
    } else
        m["migration"] = Json(nullptr);
    m["seed"] = Json(std::to_string(options.seed));
    m["tempo"] = Json::parse(num(result.tempo)).value();
    Json k = Json::object();
    k["tonic"] = Json(r.key.tonic);
    k["scale"] = Json(r.key.scale);
    m["key"] = std::move(k);
    m["meter"] = Json(std::to_string(r.meterNumerator) + "/" + std::to_string(r.meterDenominator));
    m["form"] = Json(r.form);
    Json secs = Json::array();
    for (const auto& s : c.sections) {
        Json o = Json::object();
        o["label"] = Json(s.label);
        o["start_bar"] = Json(s.startBar);
        o["bars"] = Json(s.bars);
        secs.push(std::move(o));
    }
    m["sections"] = std::move(secs);
    Json roles = Json::array();
    for (std::size_t i = 0; i < r.roles.size() && i < c.tracks.size(); ++i) {
        const RecipeRole& x = r.roles[i];
        const Track& t = c.tracks[i];
        Json o = Json::object();
        o["role"] = Json(roleName(x.role));
        o["track"] = Json(t.name);
        o["strategy"] = Json(t.engine);
        o["instrument"] = Json(x.instrument.empty() ? theory::defaultInstrumentFor(x.role).name : x.instrument);
        if (x.range) {
            Json rg = Json::object();
            rg["low"] = Json(x.range->low);
            rg["high"] = Json(x.range->high);
            o["range"] = std::move(rg);
        } else
            o["range"] = Json(nullptr);
        int lo = 128, hi = -1;
        for (const auto& n : t.notes) {
            lo = std::min(lo, static_cast<int>(n.pitch));
            hi = std::max(hi, static_cast<int>(n.pitch));
        }
        o["lowest"] = t.notes.empty() ? Json(nullptr) : Json(lo);
        o["highest"] = t.notes.empty() ? Json(nullptr) : Json(hi);
        o["notes"] = Json(static_cast<std::int64_t>(t.notes.size()));
        auto mv = result.report.rangeMoves.find(t.name);
        o["range_moves"] = Json(mv == result.report.rangeMoves.end() ? 0 : mv->second);
        roles.push(std::move(o));
    }
    m["roles"] = std::move(roles);
    Json fb = Json::array();
    for (const auto& f : result.report.fallbacks) fb.push(Json(describeFallback(f.detail, f.track, f.section)));
    m["fallbacks"] = std::move(fb);
    if (options.guardPadBass) {  // MG-1544: written only when on, so other manifests keep their bytes
        m["guard_pad_bass"] = Json(true);
        if (!options.oneNoteRiff.empty()) {
            Json riff = Json::array();
            for (auto role : options.oneNoteRiff) riff.push(Json(roleName(role)));
            m["one_note_riff"] = std::move(riff);
        }
        m["pad_bass_repairs"] = padBassRepairsJson(result.report.padBassRepairs);
    }
    Json midi = Json::object();
    midi["bytes"] = Json(static_cast<std::int64_t>(midiBytes.size()));
    midi["sha256"] = Json(sha256Hex(midiBytes));
    m["midi"] = std::move(midi);
    return m;
}

// ---------------------------------------------------------------- MG-1444 description check

namespace {

std::string lowerText(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

bool wordChar(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }

// `word` occurs in `text` (both lower case) with no word character on either side.
bool hasWord(const std::string& text, const std::string& word) {
    if (word.empty()) return false;
    for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
        const bool left = at == 0 || !wordChar(text[at - 1]);
        const bool right = at + word.size() >= text.size() || !wordChar(text[at + word.size()]);
        if (left && right) return true;
    }
    return false;
}

std::string shortNumber(double v) {
    if (std::floor(v) == v && std::fabs(v) < 1e9) return std::to_string(static_cast<long long>(v));
    std::string s = std::to_string(v);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

}  // namespace

std::vector<PresetDifference> recipePresetDifferences(const Recipe& r, const GenrePreset& preset) {
    std::vector<PresetDifference> out;
    auto presetRole = [&](TrackRole role) -> const RoleSpec* {
        for (const auto& p : preset.roles)
            if (p.role == role) return &p;
        return nullptr;
    };
    for (const auto& rr : r.roles) {
        const RoleSpec* p = presetRole(rr.role);
        const std::string name = lowerText(roleName(rr.role));
        if (!p) {
            out.push_back({"role_added", {name, lowerText(rr.strategy)}});
        } else if (p->strategy != rr.strategy) {
            out.push_back({"role_changed", {name, lowerText(rr.strategy)}});
        } else if (!rr.instrument.empty() && p->instrument != rr.instrument) {
            out.push_back({"role_changed", {name}});
        }
    }
    for (const auto& p : preset.roles) {
        const bool kept = std::any_of(r.roles.begin(), r.roles.end(), [&](const RecipeRole& rr) { return rr.role == p.role; });
        if (!kept) out.push_back({"role_dropped", {lowerText(roleName(p.role))}});
    }
    if (r.tempoMin != preset.tempoMin || r.tempoMax != preset.tempoMax)
        out.push_back({"tempo_range", {shortNumber(r.tempoMin) + "-" + shortNumber(r.tempoMax) + " bpm"}});
    return out;
}

std::vector<RecipeFinding> checkRecipeDescription(const Recipe& r) {
    std::vector<RecipeFinding> f;
    auto preset = findPreset(r.preset);
    if (!preset) return f;  // validateRecipe reports recipe.unknown_preset
    const std::string text = lowerText(r.description);
    const std::string presetText = lowerText(preset.value().description);
    if (!presetText.empty() && text.find(presetText) != std::string::npos)
        f.push_back({"recipe.description_copies_preset", "description",
                     "the description repeats the description of preset '" + r.preset + "' word for word"});
    bool named = false;
    for (const auto& d : recipePresetDifferences(r, preset.value()))
        for (const auto& t : d.tokens) {
            const bool phrase = t.find(' ') != std::string::npos || t.find('_') != std::string::npos;
            if (phrase ? text.find(t) != std::string::npos : hasWord(text, t)) named = true;
        }
    if (!named)
        f.push_back({"recipe.description_no_difference", "description",
                     "the description does not name a role, strategy or tempo range in which the recipe differs from preset '" + r.preset + "'"});
    return f;
}

std::vector<RecipeFinding> checkRecipeCatalogDescriptions(const RecipeCatalog& catalog) {
    std::vector<RecipeFinding> out;
    for (const auto& r : catalog.recipes())
        for (auto f : checkRecipeDescription(r)) {
            f.field = "recipes[" + r.id + "].description";
            out.push_back(std::move(f));
        }
    return out;
}

}  // namespace mg::gen
