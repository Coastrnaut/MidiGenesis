// MG-1069 core.recipe_lifecycle: Qt-free check of the recipe lifecycle rules (links mg_core only). Evidence is built
// in memory from real compositions of the built-in recipes (the kit's file reading is checked by
// evidence.r8_kit_recipe_*):
//   1. promotion of all five built-in recipes for their own use case, technical grade and fixed label (SC-001);
//   2. the planted refusal table: one defect gives exactly one code (SC-002);
//   3. status and staleness by the recipe document sha256 and strategy versions (SC-003);
//   4. automatic demotion on failing evidence, paired grade with a version-change pair, retirement with callers and an
//      approved migration (SC-004); the table parse and round trip; same inputs give the same bytes (determinism).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/recipe_lifecycle.h"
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

const std::string kHex(64, 'a');

EvidenceSong song(const Recipe& r, std::uint64_t seed, const std::string& tag = "") {
    RecipeComposeOptions o;
    o.seed = seed;
    auto res = composeRecipe(r, o);
    if (!res) throw std::runtime_error("compose failed: " + res.error().message);
    const auto bytes = midi::writeSmf(midi::compositionToSmf(res.value().composition));
    EvidenceSong s;
    s.doc = recipeComposeManifest(r, std::nullopt, o, res.value(), bytes);
    const std::string base = "artifacts/" + r.id + "-v" + std::to_string(r.version) + tag + "-" + std::to_string(seed);
    s.manifest = base + ".json";
    s.manifestSha256 = sha256Hex(s.doc.dump());
    s.midi = base + ".mid";
    s.midiSha256 = sha256Hex(bytes);
    for (const auto& t : res.value().composition.tracks) {
        if (t.notes.empty()) continue;
        RoleNotes n;
        n.lowest = 128;
        for (const auto& note : t.notes) {
            ++n.notes;
            n.lowest = std::min(n.lowest, static_cast<int>(note.pitch));
            n.highest = std::max(n.highest, static_cast<int>(note.pitch));
        }
        s.tracks[t.name] = n;
    }
    return s;
}

Evidence evidence(std::vector<EvidenceSong> songs) {
    Evidence ev;
    ev.listingSha256 = kHex;
    ev.indexSha256 = kHex;
    ev.indexRows = static_cast<std::int64_t>(songs.size() * 2);
    ev.songs = std::move(songs);
    return ev;
}

DecisionRequest request(const Recipe& r, const std::string& kind) {
    DecisionRequest q;
    q.kind = kind;
    q.recipe = r.id;
    q.version = r.version;
    q.useCase = r.id;
    for (const auto& x : r.roles) q.roles.push_back(roleName(x.role));
    q.reviewer = "lead";
    q.date = "2026-12-10";
    q.generator = "midigenesis test";
    return q;
}

const Recipe& builtin(const std::string& id) {
    for (const auto& r : RecipeCatalog::builtin().recipes())
        if (r.id == id) return r;
    throw std::runtime_error("no recipe " + id);
}

// The kit writes the record and then stores its sha256 in the entry; the rules leave it empty.
LifecycleTable recorded(LifecycleTable t) {
    for (auto& e : t.entries)
        if (e.decisionSha256.empty()) e.decisionSha256 = kHex;
    return t;
}

// A promoted pop entry for the transition tests.
LifecycleTable promotedPop(const Evidence& ev) {
    const Recipe& pop = builtin("pop_first_sketch");
    auto out = decide({}, RecipeCatalog::builtin(), ev, request(pop, "promote"), "pop-promote.json");
    if (!out) throw std::runtime_error(out.error().code);
    return recorded(out.value().table);
}

int promoteAll() {
    const auto& cat = RecipeCatalog::builtin();
    CHECK(cat.recipes().size() == 5);
    LifecycleTable table;
    for (const auto& r : cat.recipes()) {
        const Evidence ev = evidence({song(r, 1), song(r, 7), song(r, 42)});
        auto out = decide(table, cat, ev, request(r, "promote"), r.id + "-promote.json");
        if (!out) std::fprintf(stderr, "%s: %s %s\n", r.id.c_str(), out.error().code.c_str(), out.error().message.c_str());
        CHECK(out.ok());
        const Json& rec = out.value().record;
        CHECK(rec["schema"].asString() == kDecisionSchema);
        CHECK(rec["status"].asString() == "promoted" && rec["grade"].asString() == "technical");
        CHECK(rec["label"].asString() == "technical checks only; not listening-validated");
        CHECK(rec["checks"]["passed"].asBool() && rec["run"]["songs"].asInt() == 3);
        CHECK(!rec.contains("score") && !rec.contains("rank") && !rec.contains("best"));
        CHECK(rec["recipe_sha256"].asString() == recipeDocumentSha256(r));
        table = recorded(out.value().table);
        // Same inputs, same bytes.
        auto again = decide(LifecycleTable{}, cat, ev, request(r, "promote"), r.id + "-promote.json");
        CHECK(again.ok() && again.value().record["recipe_sha256"].dump() == rec["recipe_sha256"].dump());
    }
    CHECK(table.entries.size() == 5);
    for (std::size_t i = 1; i < table.entries.size(); ++i) CHECK(table.entries[i - 1].recipe < table.entries[i].recipe);
    // Round trip through JSON.
    auto back = parseLifecycleTable(lifecycleTableToJson(table));
    CHECK(back.ok() && lifecycleTableToJson(back.value()).dump() == lifecycleTableToJson(table).dump());
    // Status: every built-in recipe promoted, none stale.
    const Json st = recipeStatusJson(table, cat, "");
    CHECK(st["schema"].asString() == kRecipeStatusSchema && st["entries"].size() == 5);
    for (const auto& e : st["entries"].asArray()) CHECK(e["status"].asString() == "promoted" && !e.contains("score"));
    // Role-specific promotion: only the bass of pop.
    const Recipe& pop = builtin("pop_first_sketch");
    auto q = request(pop, "promote");
    q.useCase = "bass_only";
    q.roles = {"bass"};
    auto one = decide(table, cat, evidence({song(pop, 3)}), q, "pop-bass.json");
    CHECK(one.ok() && one.value().record["roles"].size() == 1 && one.value().table.entries.size() == 6);
    std::printf("promote: ok\n");
    return 0;
}

struct Plant {
    const char* name;
    std::function<void(LifecycleTable&, Evidence&, DecisionRequest&)> mutate;
    const char* code;
};

int refusals() {
    const auto& cat = RecipeCatalog::builtin();
    const Recipe& pop = builtin("pop_first_sketch");
    const Evidence base = evidence({song(pop, 1), song(pop, 7)});
    const LifecycleTable promoted = promotedPop(base);
    const std::vector<Plant> plants = {
        {"score", [](auto&, auto&, auto& q) { q.hasScore = true; }, "recipe.lifecycle.bad_request"},
        {"delete", [](auto&, auto&, auto& q) { q.hasDelete = true; }, "recipe.lifecycle.no_delete"},
        {"listening", [](auto&, auto&, auto& q) { q.grade = "listening"; }, "recipe.lifecycle.no_listening_evidence"},
        {"bad kind", [](auto&, auto&, auto& q) { q.kind = "rank"; }, "recipe.lifecycle.bad_request"},
        {"bad use case", [](auto&, auto&, auto& q) { q.useCase = "X"; }, "recipe.lifecycle.bad_request"},
        {"bad reviewer", [](auto&, auto&, auto& q) { q.reviewer = "Lead Person"; }, "recipe.lifecycle.bad_request"},
        {"bad date", [](auto&, auto&, auto& q) { q.date = "2026-13-01"; }, "recipe.lifecycle.bad_request"},
        {"unknown recipe", [](auto&, auto&, auto& q) { q.recipe = "jazz_sketch"; }, "recipe.unknown"},
        {"unknown version", [](auto&, auto&, auto& q) { q.version = 2; }, "recipe.unknown"},
        {"unknown role", [](auto&, auto&, auto& q) { q.roles = {"strings"}; }, "recipe.lifecycle.bad_request"},
        {"demote without entry", [](auto&, auto&, auto& q) { q.kind = "demote"; q.reason = "r"; }, "recipe.lifecycle.no_entry"},
        {"retire without entry", [](auto&, auto&, auto& q) { q.kind = "retire"; q.reason = "r"; }, "recipe.lifecycle.no_entry"},
        {"demote without reason", [&](auto& t, auto&, auto& q) { t = promoted; q.kind = "demote"; }, "recipe.lifecycle.missing_rationale"},
        {"retired", [&](auto& t, auto&, auto&) { t = promoted; t.entries[0].status = "retired"; }, "recipe.lifecycle.retired"},
        {"document changed", [&](auto& t, auto&, auto&) { t = promoted; t.entries[0].recipeSha256 = kHex; }, "recipe.lifecycle.version_unchanged"},
        {"no songs", [](auto&, auto& e, auto&) { e.songs.clear(); e.indexRows = 0; }, "recipe.lifecycle.no_evidence"},
        {"integrity", [](auto&, auto& e, auto&) { e.integrityFinding = "sha256_mismatch: artifacts/x.mid"; }, "recipe.lifecycle.evidence_integrity"},
        {"attempts open", [](auto&, auto& e, auto&) { e.attemptsComplete = false; }, "recipe.lifecycle.evidence_integrity"},
        {"midi sha", [](auto&, auto& e, auto&) { e.songs[0].midiSha256 = kHex; }, "recipe.lifecycle.evidence_integrity"},
        {"other version", [](auto&, auto& e, auto&) { e.songs[0].doc["recipe"]["version"] = Json(3); }, "recipe.lifecycle.stale_evidence"},
        {"other strategy", [](auto&, auto& e, auto&) { e.songs[0].doc["roles"].mutArray()[0]["strategy"] = Json("bass_pedal_x"); }, "recipe.lifecycle.stale_evidence"},
        {"other form", [](auto&, auto& e, auto&) { e.songs[0].doc["form"] = Json("verse:8"); }, "recipe.lifecycle.stale_evidence"},
        {"missing track", [](auto&, auto& e, auto&) { e.songs[0].tracks.erase("bass"); }, "recipe.lifecycle.checks_failed"},
        {"out of range", [](auto&, auto& e, auto&) { e.songs[0].tracks["bass"].highest = 127; }, "recipe.lifecycle.checks_failed"},
        {"paired without pair", [](auto&, auto&, auto& q) { q.grade = "paired"; }, "recipe.lifecycle.unpaired"},
        {"pair missing side", [](auto&, auto&, auto& q) { q.pairWith = std::make_pair(std::string("pop_first_sketch_old"), 1); }, "recipe.lifecycle.unpaired"},
        {"retire no callers", [&](auto& t, auto&, auto& q) { t = promoted; q.kind = "retire"; q.reason = "r"; }, "recipe.lifecycle.callers_unmigrated"},
        {"retire callers unmigrated", [&](auto& t, auto&, auto& q) {
             t = promoted;
             q.kind = "retire";
             q.reason = "r";
             Json c = Json::object();
             c["schema"] = Json(kCallersSchema);
             c["recipe"] = Json("pop_first_sketch");
             c["version"] = Json(1);
             Json one = Json::object();
             one["path"] = Json("songs/a.json");
             Json arr = Json::array();
             arr.push(one);
             c["callers"] = arr;
             q.callers = c;
         },
         "recipe.lifecycle.callers_unmigrated"},
    };
    int n = 0;
    for (const auto& p : plants) {
        LifecycleTable t;
        Evidence e = base;
        DecisionRequest q = request(pop, "promote");
        p.mutate(t, e, q);
        auto out = decide(t, cat, e, q, "x.json");
        if (out.ok() || out.error().code != p.code) {
            std::fprintf(stderr, "plant '%s': got %s (%s), want %s\n", p.name, out.ok() ? "ok" : out.error().code.c_str(),
                         out.ok() ? "" : out.error().message.c_str(), p.code);
            return 1;
        }
        ++n;
    }
    // The table parse: one defect, one bad_table.
    const Json good = lifecycleTableToJson(promoted);
    const std::vector<std::function<void(Json&)>> tablePlants = {
        [](Json& d) { d["schema"] = Json("mg.recipe.lifecycle/9"); },
        [](Json& d) { d["extra"] = Json(1); },
        [](Json& d) { d["entries"].mutArray()[0]["status"] = Json("best"); },
        [](Json& d) { d["entries"].mutArray()[0]["label"] = Json("listening-validated"); },
        [](Json& d) { d["entries"].mutArray()[0]["score"] = Json(1); },
        [](Json& d) { d["entries"].mutArray()[0]["recipe_sha256"] = Json("ABC"); },
        [](Json& d) { d["entries"].push(d["entries"].asArray()[0]); },
        [](Json& d) { d["entries"].mutArray()[0]["roles"].mutArray()[0] = Json("kazoo"); },
    };
    for (const auto& m : tablePlants) {
        Json d = good;
        m(d);
        auto t = parseLifecycleTable(d);
        CHECK(!t && t.error().code == "recipe.lifecycle.bad_table");
        ++n;
    }
    std::printf("refusals: ok (%d planted)\n", n);
    return 0;
}

int statusAndTransitions() {
    const auto& cat = RecipeCatalog::builtin();
    const Recipe& pop = builtin("pop_first_sketch");
    const Evidence ev = evidence({song(pop, 1), song(pop, 7)});
    LifecycleTable t = promotedPop(ev);
    // No decision for the others.
    const Json st = recipeStatusJson(t, cat, "pop_first_sketch");
    CHECK(st["entries"].size() == 5);
    int none = 0;
    for (const auto& e : st["entries"].asArray()) none += e["status"].asString() == "no decision";
    CHECK(none == 4);
    // Stale by strategy versions and by recipe document.
    LifecycleTable s1 = t;
    s1.entries[0].strategies[0] += "x";
    auto a = entryStatus(s1, cat, "pop_first_sketch", 1, "pop_first_sketch");
    CHECK(a.status == "stale" && a.stored == "promoted" && a.reason == "strategy versions changed since the decision");
    LifecycleTable s2 = t;
    s2.entries[0].recipeSha256 = kHex;
    auto b = entryStatus(s2, cat, "pop_first_sketch", 1, "pop_first_sketch");
    CHECK(b.status == "stale" && b.reason == "recipe document changed since the decision");
    CHECK(entryStatus(t, cat, "pop_first_sketch", 1, "pop_first_sketch").status == "promoted");
    CHECK(entryStatus(t, cat, "pop_first_sketch", 1, "other_use").status == "no decision");
    // A catalog whose pop recipe differs by one range value: the entry is stale and the same version is refused.
    {
        std::vector<Recipe> all = cat.recipes();
        for (auto& r : all)
            if (r.id == "pop_first_sketch")
                for (auto& x : r.roles)
                    if (x.range) {
                        x.range->high -= 1;
                        break;
                    }
        auto edited = RecipeCatalog::make(all, {});
        CHECK(edited.ok());
        auto s3 = entryStatus(t, edited.value(), "pop_first_sketch", 1, "pop_first_sketch");
        CHECK(s3.status == "stale" && s3.reason == "recipe document changed since the decision");
        auto same = decide(t, edited.value(), ev, request(pop, "promote"), "pop-edited.json");
        CHECK(!same && same.error().code == "recipe.lifecycle.version_unchanged");
    }
    // Automatic demotion: promoted, then evidence that fails a technical check.
    Evidence bad = ev;
    bad.songs[1].tracks.erase("lead");
    auto d = decide(t, cat, bad, request(pop, "promote"), "pop-auto.json");
    CHECK(d.ok() && d.value().kind == "demote" && d.value().record["requested_kind"].asString() == "promote");
    CHECK(d.value().record["status"].asString() == "demoted" && !d.value().record["checks"]["passed"].asBool());
    CHECK(d.value().record["reason"].asString().find("technical checks failed") == 0);
    CHECK(d.value().record["previous"]["status"].asString() == "promoted");
    // Explicit demotion with a reason, then promotion back.
    auto q = request(pop, "demote");
    q.reason = "too busy for the use case";
    auto d2 = decide(t, cat, ev, q, "pop-demote.json");
    CHECK(d2.ok() && d2.value().table.entries[0].status == "demoted");
    auto p2 = decide(d2.value().table, cat, ev, request(pop, "promote"), "pop-again.json");
    CHECK(p2.ok() && p2.value().table.entries[0].status == "promoted");
    // Retirement with zero callers is accepted, and it is final.
    auto r = request(pop, "retire");
    r.reason = "replaced";
    Json c = Json::object();
    c["schema"] = Json(kCallersSchema);
    c["recipe"] = Json("pop_first_sketch");
    c["version"] = Json(1);
    c["callers"] = Json::array();
    r.callers = c;
    r.callersFile = "callers.json";
    r.callersSha256 = kHex;
    auto ret = decide(t, cat, ev, r, "pop-retire.json");
    CHECK(ret.ok() && ret.value().table.entries[0].status == "retired" && ret.value().record["callers"]["count"].asInt() == 0);
    auto after = decide(ret.value().table, cat, ev, request(pop, "promote"), "pop-back.json");
    CHECK(!after && after.error().code == "recipe.lifecycle.retired");
    std::printf("status: ok\n");
    return 0;
}

int pairsAndMigration() {
    const Recipe& v1 = builtin("pop_first_sketch");
    Recipe v2 = v1;
    v2.version = 2;
    v2.description = v1.description + " Version 2 plays the bass in octaves.";
    for (auto& x : v2.roles)
        if (x.role == TrackRole::Bass) x.strategy = "bass_octave";
    std::vector<Recipe> all;
    for (const auto& r : RecipeCatalog::builtin().recipes())
        if (r.id != v1.id) all.push_back(r);
    all.push_back(v2);
    auto made = RecipeCatalog::make(all, {});
    CHECK(made.ok());
    const RecipeCatalog cat2 = made.value();
    Evidence ev = evidence({song(v1, 1), song(v1, 7), song(v2, 1, "b"), song(v2, 7, "b")});
    auto q = request(v2, "candidate");
    q.useCase = "pop_first_sketch";
    q.pairWith = std::make_pair(v1.id, 1);
    auto noWhy = decide({}, cat2, ev, q, "pair.json");
    CHECK(!noWhy && noWhy.error().code == "recipe.lifecycle.missing_rationale");
    q.differences = "bass in octaves instead of root and fifth";
    q.limitations = "two seeds; technical comparison only";
    auto pr = decide({}, cat2, ev, q, "pair.json");
    if (!pr) std::fprintf(stderr, "pair: %s %s\n", pr.error().code.c_str(), pr.error().message.c_str());
    CHECK(pr.ok());
    const Json& rec = pr.value().record;
    CHECK(rec["grade"].asString() == "paired" && rec["label"].asString() == "paired technical comparison; not listening-validated");
    CHECK(rec["pairs"]["items"].size() == 2 && rec["pairs"]["with"]["version"].asInt() == 1 && rec["run"]["songs"].asInt() == 4);
    {
        const Json& item = rec["pairs"]["items"].asArray()[0];
        CHECK(item["roles"].size() == v2.roles.size());
        std::int64_t sumB = 0;
        for (const auto& pe : item["roles"].asArray()) sumB += pe["b_notes"].asInt();
        CHECK(sumB == item["b_notes"].asInt() && item["roles"].asArray()[1]["role"].asString() == "bass");
    }
    // A seed with one side only.
    Evidence lop = ev;
    lop.songs.pop_back();
    auto un = decide({}, cat2, lop, q, "pair.json");
    CHECK(!un && un.error().code == "recipe.lifecycle.unpaired");
    // Unequal tempo.
    Evidence tempo = ev;
    tempo.songs[0].doc["tempo"] = Json(77);
    auto ut = decide({}, cat2, tempo, q, "pair.json");
    CHECK(!ut && ut.error().code == "recipe.lifecycle.unpaired");
    // Migration approval parse.
    Json m = Json::object();
    m["schema"] = Json(kMigrationSchema);
    m["from"] = Json("pop_first_sketch@1");
    m["to"] = Json("pop_first_sketch@2");
    m["reason"] = Json("v2 replaces v1");
    m["reviewer"] = Json("lead");
    m["date"] = Json("2026-12-10");
    CHECK(parseMigrationApproval(m, cat2).ok());
    Json badTo = m;
    badTo["to"] = Json("pop_first_sketch@9");
    CHECK(!parseMigrationApproval(badTo, cat2));
    // Callers referencing a version.
    std::string kind;
    CHECK(fileReferencesRecipe(ev.songs[0].doc, "pop_first_sketch", 1, &kind) && kind == "manifest");
    CHECK(!fileReferencesRecipe(ev.songs[0].doc, "pop_first_sketch", 2, nullptr));
    Json proj = Json::object();
    Json meta = Json::object();
    meta["recipe"] = Json("pop_first_sketch@1");
    proj["metadata"] = meta;
    CHECK(fileReferencesRecipe(proj, "pop_first_sketch", 1, &kind) && kind == "project");
    std::printf("pairs: ok\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(recipe_lifecycle_check) {
    try {
        CHECK(gradeLabel("technical") == "technical checks only; not listening-validated");
        CHECK(gradeLabel("listening").empty());
        if (promoteAll()) return 1;
        if (refusals()) return 1;
        if (statusAndTransitions()) return 1;
        if (pairsAndMigration()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("recipe_lifecycle_check: OK\n");
    return 0;
}
