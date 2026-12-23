// MG-1410 (AC-5, specs/1410-mg-1410-mgl-plan-and-diagnostics-musician-persist-part-5) mgl.load.version_migration:
// a version 1 plan loads unchanged today (identity migration, same canonical text); with a synthetic version 1 -> 2
// step it migrates to version 2 with every written note (PATCH NOTE operation) kept in order; unknown versions are
// refused with the supported versions named and never read as version 1. Planted faults: a step that drops a note,
// and a version check that reads version 2 as version 1. Reads tests/fixtures/mgl/patch/patches.mgl (unchanged).
// Qt-free, offline; no product change.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::mgl;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
    }
}

bool hasDiag(const std::vector<Diagnostic>& ds, const std::string& code, const std::string& text) {
    for (const auto& d : ds)
        if (d.code == code && d.message.find(text) != std::string::npos) return true;
    return false;
}

// The written notes of a document: every patches[].ops[] element with op "note", with its patch's track, in order.
std::vector<std::string> writtenNotes(const Json& doc) {
    std::vector<std::string> out;
    if (!doc["patches"].isArray()) return out;
    for (const auto& p : doc["patches"].asArray()) {
        if (!p["ops"].isArray()) continue;
        for (const auto& op : p["ops"].asArray())
            if (op["op"].asString() == "note") out.push_back(p["track"].dump() + " " + op.dump());
    }
    return out;
}

MigrationStep toV2(bool dropFirstNote) {
    return MigrationStep{1, dropFirstNote ? "synthetic_mgl1_to_mgl2_drops_a_note" : "synthetic_mgl1_to_mgl2",
                         [dropFirstNote](const Json& in, std::vector<Diagnostic>&) -> Result<Json> {
                             Json out = in;
                             out["mgl_version"] = Json(static_cast<std::int64_t>(2));
                             if (dropFirstNote) {
                                 JsonArray patches;
                                 bool dropped = false;
                                 for (const auto& p : in["patches"].asArray()) {
                                     Json q = p;
                                     JsonArray ops;
                                     for (const auto& op : p["ops"].asArray()) {
                                         if (!dropped && op["op"].asString() == "note") { dropped = true; continue; }
                                         ops.push_back(op);
                                     }
                                     q["ops"] = Json(std::move(ops));
                                     patches.push_back(q);
                                 }
                                 out["patches"] = Json(std::move(patches));
                             }
                             return Result<Json>(std::move(out));
                         }};
}

MigrationRegistry withV2(bool dropFirstNote) {
    MigrationRegistry r = MigrationRegistry::builtin();
    r.steps.push_back(toV2(dropFirstNote));
    return r;
}

Json withVersion(Json doc, Json version) {
    doc["mgl_version"] = std::move(version);
    return doc;
}

// A refusal: the route must fail with the code and text, and return no document.
struct Refusal {
    std::string what, code, text;
    std::function<std::pair<bool, std::vector<Diagnostic>>()> run;  // {returned a document, diagnostics}
};

int checkRefusals(const std::vector<Refusal>& rs, bool report) {
    int refused = 0;
    for (const auto& r : rs) {
        const auto [doc, ds] = r.run();
        const bool ok = !doc && hasDiag(ds, r.code, r.text);
        if (ok) ++refused;
        if (report) expect(ok, "refusal " + r.what + ": expected " + r.code + " naming '" + r.text + "'");
    }
    return refused;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_version_migration_mg1410_check, int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    std::ifstream in(root + "/tests/fixtures/mgl/patch/patches.mgl", std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string source = ss.str();
    expect(!source.empty(), "fixture not read");
    const auto parsed = parseText(source);
    expect(parsed.ok(), "the version 1 fixture does not parse");
    if (!parsed.ok()) return 1;
    const Json v1 = toJson(*parsed.document);
    const auto canonical = formatText(*parsed.document);
    expect(canonical.ok(), "the fixture does not format");
    const auto notes = writtenNotes(v1);
    expect(notes.size() == 3, "the fixture has " + std::to_string(notes.size()) + " written notes, expected 3");

    // US1 a: today's identity migration.
    const auto same = migrateJson(v1);
    expect(same.ok() && same.fromVersion == 1 && same.applied.empty() && *same.json == v1, "version 1 is not migrated as the identity");
    if (same.ok()) {
        const auto loaded = fromJson(*same.json);
        expect(loaded.ok(), "the migrated version 1 document does not load");
        if (loaded.ok()) {
            const auto again = formatText(*loaded.document);
            expect(again.ok() && canonical.ok() && *again.text == *canonical.text, "the migrated document prints different canonical text");
        }
    }
    // US1 b: a synthetic version 2 keeps every written note, in order.
    const auto v2 = migrateJson(v1, withV2(false), 2);
    expect(v2.ok() && v2.fromVersion == 1 && !v2.applied.empty() && v2.applied.back() == "synthetic_mgl1_to_mgl2", "the 1 -> 2 step did not run");
    if (v2.ok()) {
        expect((*v2.json)["mgl_version"].asInt() == 2, "the migrated document is not version 2");
        expect(writtenNotes(*v2.json) == notes, "a written note changed or was lost in the 1 -> 2 migration");
    }
    // Planted fault 1: a step that drops a note must be caught by the note comparison.
    const auto lossy = migrateJson(v1, withV2(true), 2);
    expect(lossy.ok() && writtenNotes(*lossy.json) != notes, "planted fault not caught: a step that drops a note passes the note check");

    // US2: refusals (contracts/version-refusals.md).
    const std::vector<Refusal> refusals = {
        {"text MGL 2", "mgl.parse.unsupported_version", "supports MGL 1",
         [] { auto r = parseText("MGL 2\nTEMPO 120\n"); return std::make_pair(r.ok(), r.diagnostics); }},
        {"JSON version 2 (loader)", "mgl.schema.unsupported_version", "supports version 1",
         [&] { auto r = fromJson(withVersion(v1, Json(static_cast<std::int64_t>(2)))); return std::make_pair(r.ok(), r.diagnostics); }},
        {"JSON version 2, target 1", "mgl.migrate.newer_version", "up to MGL 1",
         [&] { auto r = migrateJson(withVersion(v1, Json(static_cast<std::int64_t>(2)))); return std::make_pair(r.ok(), r.diagnostics); }},
        {"JSON version 3, target 2", "mgl.migrate.newer_version", "up to MGL 2",
         [&] { auto r = migrateJson(withVersion(v1, Json(static_cast<std::int64_t>(3))), withV2(false), 2); return std::make_pair(r.ok(), r.diagnostics); }},
        {"JSON version 0", "mgl.migrate.unsupported_version", "never released",
         [&] { auto r = migrateJson(withVersion(v1, Json(static_cast<std::int64_t>(0)))); return std::make_pair(r.ok(), r.diagnostics); }},
        {"JSON version \"1\"", "mgl.migrate.bad_version", "integer",
         [&] { auto r = migrateJson(withVersion(v1, Json(std::string("1")))); return std::make_pair(r.ok(), r.diagnostics); }},
        {"version 1, target 3, steps only to 2", "mgl.migrate.no_path", "from version 2",
         [&] { auto r = migrateJson(v1, withV2(false), 3); return std::make_pair(r.ok(), r.diagnostics); }},
    };
    const int refused = checkRefusals(refusals, true);

    // Planted fault 2: a version check that reads version 2 as version 1 (the stand-in strips the version before
    // loading) must fail the refusal check.
    const std::vector<Refusal> planted = {
        {"JSON version 2 read as 1", "mgl.schema.unsupported_version", "supports version 1",
         [&] { auto r = fromJson(withVersion(withVersion(v1, Json(static_cast<std::int64_t>(2))), Json(static_cast<std::int64_t>(1)))); return std::make_pair(r.ok(), r.diagnostics); }},
    };
    expect(checkRefusals(planted, false) == 0, "planted fault not caught: reading version 2 as version 1 passes the refusal check");

    if (g_failures) return 1;
    std::printf("mgl_version_migration_mg1410_check: OK (%zu notes kept, %d refusals, 2 planted faults caught)\n", notes.size(), refused);
    return 0;
}
