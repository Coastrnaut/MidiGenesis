// MG-727 (R6-171) Qt-free program of core.r6_mgl_version_corpus and core.r6_mgl_migration_registry. Modes:
//   r6_mgl_versions corpus <versions dir> <versioning.md>    every corpus document gives its recorded outcome
//   r6_mgl_versions registry <versions dir> <versioning.md>  migration chain, contract names, no silent migration
//   r6_mgl_versions record <versions dir>                    rewrites file_sha256 and expect of manifest.json from the
//                                                            current build (update procedure; never run by a test)
// Planted cases run on in-memory copies of the manifest (re-parsed per case) and substituted file bytes.
#include <cstdio>
#include <string>

#include "mg_test_main.h"
#include "version_checks.h"

namespace {

using r6v::Json;

std::optional<Json> loadManifest(const r6v::fs::path& dir, std::string* text) {
    auto bytes = r6v::readBytes(dir / "manifest.json");
    if (!bytes) return std::nullopt;
    auto j = Json::parse(*bytes);
    if (!j.ok()) return std::nullopt;
    if (text) *text = *bytes;
    return j.value();
}

Json reparse(const std::string& text) { return Json::parse(text).value(); }

// Index of the first entry with the given revision label and recorded outcome ("" = any).
std::size_t findEntry(const Json& m, const std::string& rev, const std::string& outcome) {
    const auto& es = m["entries"].asArray();
    for (std::size_t i = 0; i < es.size(); ++i)
        if ((rev.empty() || es[i]["revision"].asString() == rev) &&
            (outcome.empty() || es[i]["expect"]["outcome"].asString() == outcome))
            return i;
    return es.size();
}

bool mentions(const std::vector<std::string>& problems, const std::string& needle) {
    for (const auto& p : problems)
        if (p.find(needle) != std::string::npos) return true;
    return false;
}

int report(const char* label, const std::vector<std::string>& problems) {
    for (const auto& p : problems) std::printf("%s\n", p.c_str());
    if (!problems.empty()) std::printf("%s: %zu problem(s)\n", label, problems.size());
    return problems.empty() ? 0 : 1;
}

int corpusMode(const r6v::fs::path& dir, const std::string& md) {
    std::string text;
    auto m = loadManifest(dir, &text);
    if (!m) {
        std::printf("r6_mgl_version_corpus: cannot read %s/manifest.json\n", mg::pathToUtf8(dir).c_str());
        return 2;
    }
    r6v::OutcomeCache cache;
    const auto read = r6v::dirReader(dir);
    const auto problems = r6v::corpusProblems(*m, read, md, cache);
    if (report("r6_mgl_version_corpus", problems) != 0) return 1;

    // Planted differences (spec US1 AS2-AS4): each must be reported and name its entry or rule.
    int planted = 0, detected = 0;
    auto plant = [&](const char* name, Json pm, const r6v::Reader& rd, const std::string& needle) {
        ++planted;
        const auto ps = r6v::corpusProblems(pm, rd, md, cache);
        if (mentions(ps, needle)) ++detected;
        else std::printf("PLANTED NOT DETECTED %s (expected '%s')\n", name, needle.c_str());
    };
    {
        Json pm = reparse(text);
        auto& e = pm["entries"].mutArray()[findEntry(pm, "1", "accepted")];
        e["expect"]["smf_sha256"] = std::string(64, '0');
        plant("changed smf_sha256", pm, read, "MISMATCH " + e["id"].asString() + " smf_sha256");
    }
    {
        Json pm = reparse(text);
        auto& e = pm["entries"].mutArray()[findEntry(pm, "legacy", "migrated")];
        e["expect"]["migrations"] = Json(mg::JsonArray{Json("renamed_step")});
        plant("changed migrations", pm, read, "MISMATCH " + e["id"].asString() + " migrations");
    }
    {
        Json pm = reparse(text);
        auto& e = pm["entries"].mutArray()[findEntry(pm, "future", "refused")];
        e["expect"]["errors"] = Json(mg::JsonArray{Json("mgl.parse.other")});
        plant("changed refusal code", pm, read, "MISMATCH " + e["id"].asString() + " errors");
    }
    {
        Json pm = reparse(text);
        const auto& e = pm["entries"].asArray()[findEntry(pm, "2", "")];
        const std::string file = e["file"].asString();
        const r6v::Reader changed = [&](const std::string& rel) -> std::optional<std::string> {
            auto b = read(rel);
            if (b && rel == file) b->append("\n");
            return b;
        };
        plant("changed file bytes", pm, changed, "MISMATCH " + e["id"].asString() + " file_sha256");
    }
    {
        Json pm = reparse(text);
        auto& es = pm["entries"].mutArray();
        es.erase(std::remove_if(es.begin(), es.end(), [](const Json& e) { return e["revision"].asString() == "3"; }), es.end());
        plant("current revision without documents", pm, read, "no corpus document for schema revision 3");
    }
    {
        Json pm = reparse(text);
        auto& e = pm["entries"].mutArray()[findEntry(pm, "1", "accepted")];
        e["expect"]["outcome"] = "refused";
        e["expect"]["errors"] = Json(mg::JsonArray{Json("mgl.parse.expected")});
        plant("historical document refused", pm, read, "MISMATCH " + e["id"].asString() + " outcome");
    }
    if (detected != planted) {
        std::printf("r6_mgl_version_corpus: %d of %d planted differences detected\n", detected, planted);
        return 1;
    }
    std::printf("r6_mgl_version_corpus: OK entries=%zu revisions=1..%lld planted=%d\n", (*m)["entries"].size(),
                static_cast<long long>((*m)["schema_revision"].asInt()), planted);
    return 0;
}

int registryMode(const r6v::fs::path& dir, const std::string& md) {
    namespace mgl = mg::mgl;
    std::string text;
    auto m = loadManifest(dir, &text);
    if (!m) {
        std::printf("r6_mgl_migration_registry: cannot read %s/manifest.json\n", mg::pathToUtf8(dir).c_str());
        return 2;
    }
    r6v::OutcomeCache cache;
    const auto read = r6v::dirReader(dir);
    const auto& reg = mgl::MigrationRegistry::builtin();
    const auto problems = r6v::registryProblems(reg, *m, read, md, cache);
    if (report("r6_mgl_migration_registry", problems) != 0) return 1;

    int planted = 0, detected = 0;
    auto expect = [&](const char* name, bool ok) {
        ++planted;
        if (ok) ++detected;
        else std::printf("PLANTED NOT DETECTED %s\n", name);
    };
    // A migrated entry that records no step is a silent migration (US3 AS3).
    {
        Json pm = reparse(text);
        auto& e = pm["entries"].mutArray()[findEntry(pm, "legacy", "migrated")];
        e["expect"]["migrations"] = Json::array();
        expect("silent migration", mentions(r6v::registryProblems(reg, pm, read, md, cache), "SILENT " + e["id"].asString()));
    }
    // A step missing from the contract document.
    {
        mgl::MigrationRegistry renamed = reg;
        renamed.steps.front().name = "undocumented_step";
        expect("undocumented step", mentions(r6v::registryProblems(renamed, *m, read, md, cache), "undocumented_step"));
    }
    // A gap in the chain: the document is refused (no path), never passed through unchanged (US3 AS4).
    const auto& legacy = (*m)["entries"].asArray()[findEntry(*m, "legacy", "")];
    const auto legacyJson = Json::parse(*read(legacy["file"].asString())).value();
    {
        mgl::MigrationRegistry gap;
        const auto r = mgl::migrateJson(legacyJson, gap);
        bool noPath = false;
        for (const auto& d : r.diagnostics) noPath = noPath || d.code == "mgl.migrate.no_path";
        expect("registry gap refuses", !r.ok() && noPath);
        expect("registry gap reported", mentions(r6v::registryProblems(gap, *m, read, md, cache), "steps from version 0"));
    }
    // A newer major version is refused.
    {
        const auto r = mgl::migrateJson(Json::parse(R"({"mgl_version": 2, "title": "x"})").value());
        bool newer = false;
        for (const auto& d : r.diagnostics) newer = newer || d.code == "mgl.migrate.newer_version";
        expect("newer version refused", !r.ok() && newer);
    }
    // Every applied step is reported by the result (the registry's record of the migration).
    {
        const auto r = mgl::migrateJson(legacyJson);
        expect("legacy migration reports its steps",
               r.ok() && r.fromVersion == mgl::kLegacyPlanVersion &&
                   static_cast<int>(r.applied.size()) == mgl::kMglVersion - mgl::kLegacyPlanVersion);
    }
    if (detected != planted) {
        std::printf("r6_mgl_migration_registry: %d of %d planted cases detected\n", detected, planted);
        return 1;
    }
    int migrated = 0;
    for (const auto& e : (*m)["entries"].asArray()) migrated += e["expect"]["outcome"].asString() == "migrated";
    std::printf("r6_mgl_migration_registry: OK steps=%zu migrated=%d planted=%d\n", reg.steps.size(), migrated, planted);
    return 0;
}

int recordMode(const r6v::fs::path& dir) {
    auto m = loadManifest(dir, nullptr);
    if (!m) return 2;
    for (auto& e : (*m)["entries"].mutArray()) {
        const auto bytes = r6v::readBytes(dir / mg::pathFromUtf8(e["file"].asString()));
        if (!bytes) {
            std::printf("record: cannot read %s\n", e["file"].asString().c_str());
            return 2;
        }
        e["file_sha256"] = mg::sha256Hex(*bytes);
        e["expect"] = r6v::compute(*bytes, e["form"].asString(), static_cast<std::uint64_t>(e["seed"].asInt(1))).toJson();
        std::printf("%s: %s\n", e["id"].asString().c_str(), e["expect"].dump().c_str());
    }
    const std::string out = m->dump(2) + "\n";
    std::ofstream f(dir / "manifest.json", std::ios::binary | std::ios::trunc);
    f << out;
    return f ? 0 : 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_versions, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if ((mode == "corpus" || mode == "registry") && argc == 4) {
        const auto md = r6v::readBytes(mg::pathFromUtf8(argv[3]));
        if (!md) {
            std::printf("r6_mgl_versions: cannot read the contract document %s\n", argv[3]);
            return 2;
        }
        return mode == "corpus" ? corpusMode(mg::pathFromUtf8(argv[2]), *md) : registryMode(mg::pathFromUtf8(argv[2]), *md);
    }
    if (mode == "record" && argc == 3) return recordMode(mg::pathFromUtf8(argv[2]));
    std::fprintf(stderr, "usage: r6_mgl_versions corpus|registry <versions dir> <versioning.md> | record <versions dir>\n");
    return 2;
}
