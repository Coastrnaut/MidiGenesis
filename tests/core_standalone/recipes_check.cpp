// MG-1068 core.recipes: Qt-free check of the recipes interface (links mg_core only).
//   1. planted single-defect table: every recipe.* finding code that applies to one document (spec SC-002) is reported
//      with exactly its code and field; a multi-defect document reports every finding in field order; JSON round trip;
//   2. the five built-in recipes are valid, compose for seeds 1, 7 and 42 with exactly the recipe's roles (tracks),
//      form (sections), default tempo, every pitched note inside its declared range, identical SMF bytes for the same
//      seed, and the recipe/strategy metadata (SC-001, SC-004); tempo overrides inside/outside the range;
//   3. stable ids: exact resolution, explicit migration reported, near misses refused, bad catalogs refused (SC-003).
// The independent check of written MIDI files is mg_oracle_recipe (cli.recipes_oracle_*).
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/recipes.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

Json popDoc() { return recipeToJson(RecipeCatalog::builtin().resolve("pop_first_sketch").value().recipe); }

struct Plant {
    const char* name;
    std::function<void(Json&)> mutate;
    const char* code;
    const char* field;
};

Json& roleAt(Json& d, std::size_t i) { return d.mutObject()["roles"].mutArray()[i]; }

int planted() {
    const std::vector<Plant> table = {
        {"schema", [](Json& d) { d["schema"] = Json("mg.recipe/2"); }, "recipe.bad_json", "schema"},
        {"unknown member", [](Json& d) { d["colour"] = Json("blue"); }, "recipe.bad_json", "colour"},
        {"missing member", [](Json& d) { d.mutObject().erase("form"); }, "recipe.bad_json", "form"},
        {"wrong type", [](Json& d) { d["version"] = Json("1"); }, "recipe.bad_json", "version"},
        {"bad meter text", [](Json& d) { d["meter"] = Json("four"); }, "recipe.bad_json", "meter"},
        {"bad id", [](Json& d) { d["id"] = Json("Pop"); }, "recipe.bad_id", "id"},
        {"bad version", [](Json& d) { d["version"] = Json(0); }, "recipe.bad_version", "version"},
        {"bad text", [](Json& d) { d["name"] = Json(""); }, "recipe.bad_text", "name"},
        {"non-printable", [](Json& d) { d["use_case"] = Json("tab\there"); }, "recipe.bad_text", "use_case"},
        {"unknown preset", [](Json& d) { d["preset"] = Json("polka"); }, "recipe.unknown_preset", "preset"},
        {"tempo reversed", [](Json& d) { d["tempo"]["min"] = Json(130); }, "recipe.tempo_range", "tempo"},
        {"tempo too fast", [](Json& d) { d["tempo"]["max"] = Json(250); }, "recipe.tempo_range", "tempo"},
        {"bad key", [](Json& d) { d["key"]["tonic"] = Json(12); }, "recipe.bad_key", "key"},
        {"bad scale", [](Json& d) { d["key"]["scale"] = Json("no_such_scale"); }, "recipe.bad_key", "key"},
        {"bad meter", [](Json& d) { d["meter"] = Json("4/3"); }, "recipe.bad_meter", "meter"},
        {"bad form", [](Json& d) { d["form"] = Json("no_such_form"); }, "recipe.bad_form", "form"},
        {"no roles", [](Json& d) { d["roles"] = Json::array(); }, "recipe.no_roles", "roles"},
        {"duplicate role", [](Json& d) { roleAt(d, 2)["role"] = Json("bass"); roleAt(d, 2)["strategy"] = Json("bass_root_fifth"); roleAt(d, 2)["range"]["low"] = Json(31); roleAt(d, 2)["range"]["high"] = Json(55); roleAt(d, 2)["instrument"] = Json("electric_bass"); }, "recipe.duplicate_role", "roles[2].role"},
        {"unknown role", [](Json& d) { roleAt(d, 1)["role"] = Json("kazoo"); }, "recipe.unknown_role", "roles[1].role"},
        {"unknown strategy", [](Json& d) { roleAt(d, 1)["strategy"] = Json("bass_no_such"); }, "recipe.unknown_strategy", "roles[1].strategy"},
        {"role pairing", [](Json& d) { roleAt(d, 1)["strategy"] = Json("drums_rock"); }, "recipe.role_pairing", "roles[1].strategy"},
        {"unknown instrument", [](Json& d) { roleAt(d, 1)["instrument"] = Json("theremin_x"); }, "recipe.unknown_instrument", "roles[1].instrument"},
        {"range reversed", [](Json& d) { roleAt(d, 1)["range"]["low"] = Json(60); }, "recipe.range", "roles[1].range"},
        {"range narrow", [](Json& d) { roleAt(d, 1)["range"]["low"] = Json(50); }, "recipe.range", "roles[1].range"},
        {"range outside lane", [](Json& d) { roleAt(d, 4)["range"]["low"] = Json(55); }, "recipe.range", "roles[4].range"},
        {"range outside instrument", [](Json& d) { roleAt(d, 1)["range"]["low"] = Json(20); }, "recipe.range", "roles[1].range"},
        {"range missing", [](Json& d) { roleAt(d, 1).mutObject().erase("range"); }, "recipe.range", "roles[1].range"},
        {"drum range", [](Json& d) { Json g = Json::object(); g["low"] = Json(35); g["high"] = Json(60); roleAt(d, 0)["range"] = g; }, "recipe.range", "roles[0].range"},
        {"unknown param", [](Json& d) { Json p = Json::object(); p["no_such_param"] = Json(1); roleAt(d, 4)["params"] = p; }, "recipe.bad_param", "roles[4].params.no_such_param"},
        {"min energy", [](Json& d) { roleAt(d, 4)["min_energy"] = Json(1.5); }, "recipe.bad_param", "roles[4].min_energy"},
        {"silent role", [](Json& d) { roleAt(d, 4)["min_energy"] = Json(0.9); }, "recipe.silent_role", "roles[4].min_energy"},
    };
    std::set<std::string> codes;
    for (const auto& p : table) {
        Json d = popDoc();
        p.mutate(d);
        const auto f = validateRecipeDocument(d);
        if (f.size() != 1 || f[0].code != p.code || f[0].field != p.field) {
            std::fprintf(stderr, "planted '%s': expected [%s] %s, got %zu findings", p.name, p.code, p.field, f.size());
            for (const auto& x : f) std::fprintf(stderr, " [%s] %s: %s;", x.code.c_str(), x.field.c_str(), x.message.c_str());
            std::fprintf(stderr, "\n");
            return 1;
        }
        codes.insert(p.code);
    }
    // Out-of-range parameter (a real declared parameter of motif_repetition, value past its maximum).
    {
        auto info = GeneratorRegistry::builtin().info("motif_repetition");
        CHECK(info && !info.value().params.empty());
        const auto& spec = info.value().params.front();
        Json d = popDoc();
        Json p = Json::object();
        p[spec.name] = Json(spec.max + 1000.0);
        roleAt(d, 4)["params"] = p;
        const auto f = validateRecipeDocument(d);
        CHECK(f.size() == 1 && f[0].code == "recipe.bad_param" && f[0].field == "roles[4].params." + spec.name);
        Json ok = popDoc();
        Json q = Json::object();
        q[spec.name] = Json(spec.def);
        roleAt(ok, 4)["params"] = q;
        CHECK(validateRecipeDocument(ok).empty());
    }
    // Disabled strategy: through a registry copy with the strategy disabled (the built-in registry enables all).
    {
        GeneratorRegistry reg;
        registerBuiltinStrategies(reg);
        CHECK(reg.setEnabled("bass_root_fifth", false));
        const Recipe pop = RecipeCatalog::builtin().resolve("pop_first_sketch").value().recipe;
        const auto f = validateRecipe(pop, reg);
        CHECK(f.size() == 1 && f[0].code == "recipe.disabled_strategy" && f[0].field == "roles[1].strategy");
        codes.insert(f[0].code);
    }
    const std::vector<std::string> expected = {"recipe.bad_json", "recipe.bad_id", "recipe.bad_version", "recipe.bad_text",
                                               "recipe.unknown_preset", "recipe.tempo_range", "recipe.bad_key", "recipe.bad_meter",
                                               "recipe.bad_form", "recipe.no_roles", "recipe.duplicate_role", "recipe.unknown_role",
                                               "recipe.unknown_strategy", "recipe.disabled_strategy", "recipe.role_pairing",
                                               "recipe.unknown_instrument", "recipe.range", "recipe.bad_param", "recipe.silent_role"};
    for (const auto& c : expected)
        if (!codes.count(c)) {
            std::fprintf(stderr, "no planted case for %s\n", c.c_str());
            return 1;
        }
    // Several defects: all reported, in field order.
    {
        Json d = popDoc();
        d["version"] = Json(0);
        d["preset"] = Json("polka");
        roleAt(d, 3)["strategy"] = Json("drums_rock");
        roleAt(d, 1)["range"]["low"] = Json(50);
        const auto f = validateRecipeDocument(d);
        CHECK(f.size() == 4);
        CHECK(f[0].field == "version" && f[1].field == "preset" && f[2].field == "roles[1].range" && f[3].field == "roles[3].strategy");
    }
    // Not an object.
    CHECK(validateRecipeDocument(Json("text")).size() == 1);
    // Round trip of every built-in.
    for (const auto& r : RecipeCatalog::builtin().recipes()) {
        const Json j = recipeToJson(r);
        auto back = parseRecipe(j);
        CHECK(back.findings.empty() && back.recipe);
        CHECK(recipeToJson(*back.recipe) == j);
        auto reparsed = Json::parseStrict(j.dump(2));
        CHECK(reparsed && reparsed.value() == j);
    }
    std::printf("planted: %zu cases, %zu codes\n", table.size() + 2, codes.size());
    return 0;
}

int compose() {
    const auto& cat = RecipeCatalog::builtin();
    CHECK(cat.recipes().size() == 5);
    const std::vector<std::string> order = {"pop_first_sketch", "rock_first_sketch", "lofi_first_sketch", "rnb_first_sketch", "trap_first_sketch"};
    for (std::size_t i = 0; i < order.size(); ++i) CHECK(cat.recipes()[i].id == order[i] && cat.recipes()[i].version == 1);
    CHECK(cat.migrations().empty());
    // Research rulings 2026-12-10 section 21 (a7 item 3): the three recipes that depart from their preset for one role
    // say so; none claims the preset's engines, and the lo-fi bass text matches bass_root_fifth.
    for (const char* id : {"rock_first_sketch", "lofi_first_sketch", "rnb_first_sketch"}) {
        const std::string d = cat.resolve(id).value().recipe.description;
        CHECK(d.find("preset's engines") == std::string::npos && d.find("to pass the role pairing check") != std::string::npos);
    }
    CHECK(cat.resolve("lofi_first_sketch").value().recipe.description.find("laid-back bass") == std::string::npos);
    // MG-1443: the rock lead plays from the intro on (checked on the songs below), so its text must not say otherwise.
    CHECK(cat.resolve("rock_first_sketch").value().recipe.description.find("after the intro") == std::string::npos);
    int songs = 0;
    for (const auto& r : cat.recipes()) {
        const auto f = validateRecipe(r);
        if (!f.empty()) {
            std::fprintf(stderr, "%s: [%s] %s: %s\n", r.id.c_str(), f[0].code.c_str(), f[0].field.c_str(), f[0].message.c_str());
            return 1;
        }
        auto form = r.form;
        int formBars = 0;
        std::vector<std::string> labels;
        for (std::size_t at = 0; at < form.size();) {
            auto comma = form.find(',', at);
            auto item = form.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
            labels.push_back(item.substr(0, item.find(':')));
            formBars += std::stoi(item.substr(item.find(':') + 1));
            at = comma == std::string::npos ? form.size() : comma + 1;
        }
        CHECK(formBars >= 16 && formBars <= 32);
        for (std::uint64_t seed : {1ull, 7ull, 42ull}) {
            RecipeComposeOptions o;
            o.seed = seed;
            auto res = composeRecipe(r, o);
            if (!res) {
                std::fprintf(stderr, "%s seed %llu: %s\n", r.id.c_str(), static_cast<unsigned long long>(seed), res.error().message.c_str());
                return 1;
            }
            const Composition& c = res.value().composition;
            CHECK(c.tracks.size() == r.roles.size());
            CHECK(c.sections.size() == labels.size());
            for (std::size_t s = 0; s < labels.size(); ++s) CHECK(c.sections[s].label == labels[s]);
            CHECK(c.totalBars() == formBars);
            CHECK(std::abs(c.timeMap.bpmAt(0) - r.tempoDefault) < 0.01);
            CHECK(c.metadata.at("recipe") == r.id + "@1");
            for (std::size_t t = 0; t < r.roles.size(); ++t) {
                const auto& role = r.roles[t];
                const Track& tr = c.tracks[t];
                CHECK(tr.role == role.role);
                CHECK(tr.engine == role.strategy);
                CHECK(c.metadata.at("engine." + tr.name) == role.strategy);
                CHECK(!tr.notes.empty());
                if (role.range)
                    for (const auto& n : tr.notes)
                        if (n.pitch < role.range->low || n.pitch > role.range->high) {
                            std::fprintf(stderr, "%s %s pitch %d outside %d..%d\n", r.id.c_str(), tr.name.c_str(), n.pitch, role.range->low, role.range->high);
                            return 1;
                        }
            }
            if (r.id == "rock_first_sketch") {  // MG-1443: the lead has a note in bars 1-4, the intro
                const Tick introEnd = c.timeMap.barToTick(4);
                CHECK(labels[0] == "intro" && c.tracks.back().role == TrackRole::Lead);
                bool leadInIntro = false;
                for (const auto& n : c.tracks.back().notes) leadInIntro = leadInIntro || n.start < introEnd;
                CHECK(leadInIntro);
            }
            auto again = composeRecipe(r, o);
            CHECK(again);
            CHECK(midi::writeSmf(midi::compositionToSmf(c)) == midi::writeSmf(midi::compositionToSmf(again.value().composition)));
            const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
            const Json m = recipeComposeManifest(r, std::nullopt, o, res.value(), bytes);
            CHECK(m["schema"].asString() == kRecipeComposeSchema && m["roles"].size() == r.roles.size());
            CHECK(m["midi"]["sha256"].asString().size() == 64 && m["midi"]["bytes"].asInt() == static_cast<std::int64_t>(bytes.size()));
            ++songs;
        }
        RecipeComposeOptions in;
        in.tempo = r.tempoMax;
        auto inside = composeRecipe(r, in);
        CHECK(inside && std::abs(inside.value().composition.timeMap.bpmAt(0) - r.tempoMax) < 0.01);
        RecipeComposeOptions out;
        out.tempo = r.tempoMax + 1;
        auto refused = composeRecipe(r, out);
        CHECK(!refused && refused.error().code == "recipe.tempo_range");
    }
    // An invalid recipe is refused before composing.
    Recipe bad = cat.recipes().front();
    bad.roles[1].strategy = "drums_rock";
    auto refused = composeRecipe(bad, {});
    CHECK(!refused && refused.error().code == "recipe.invalid");
    std::printf("composed: %d songs\n", songs);
    return 0;
}

int ids() {
    const auto& cat = RecipeCatalog::builtin();
    auto exact = cat.resolve("pop_first_sketch");
    CHECK(exact && exact.value().recipe.id == "pop_first_sketch" && !exact.value().migration);
    for (const char* miss : {"Pop_first_sketch", "pop_first_sketch ", " pop_first_sketch", "pop_first", "pop_first_sketch_v2", ""}) {
        auto r = cat.resolve(miss);
        CHECK(!r && r.error().code == "recipe.unknown");
    }
    auto made = RecipeCatalog::make(cat.recipes(), {{"pop_sketch", "pop_first_sketch", "renamed in MG-1068 test"}});
    CHECK(made);
    auto migrated = made.value().resolve("pop_sketch");
    CHECK(migrated && migrated.value().recipe.id == "pop_first_sketch" && migrated.value().migration);
    CHECK(migrated.value().migration->from == "pop_sketch" && migrated.value().migration->reason == "renamed in MG-1068 test");
    CHECK(!made.value().resolve("pop_sketc"));
    // Bad catalogs.
    auto badTarget = RecipeCatalog::make(cat.recipes(), {{"old_one", "missing_recipe", "x"}});
    CHECK(!badTarget && badTarget.error().code == "recipe.bad_migration");
    auto shadow = RecipeCatalog::make(cat.recipes(), {{"rock_first_sketch", "pop_first_sketch", "x"}});
    CHECK(!shadow && shadow.error().code == "recipe.bad_migration");
    auto noReason = RecipeCatalog::make(cat.recipes(), {{"old_one", "pop_first_sketch", ""}});
    CHECK(!noReason && noReason.error().code == "recipe.bad_migration");
    auto twice = RecipeCatalog::make(cat.recipes(), {{"old_one", "pop_first_sketch", "a"}, {"old_one", "rock_first_sketch", "b"}});
    CHECK(!twice && twice.error().code == "recipe.bad_migration");
    auto dup = cat.recipes();
    dup.push_back(dup.front());
    auto dupMade = RecipeCatalog::make(dup, {});
    CHECK(!dupMade && dupMade.error().code == "recipe.bad_id");
    std::printf("ids: ok\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(recipes_check) {
    try {
        if (planted()) return 1;
        if (compose()) return 1;
        if (ids()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("recipes_check: OK\n");
    return 0;
}
