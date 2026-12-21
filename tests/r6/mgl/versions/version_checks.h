#pragma once
// MG-727 (R6-171) MGL version corpus checks, shared by the two modes of r6_mgl_versions (core.r6_mgl_version_corpus and
// core.r6_mgl_migration_registry). Qt-free: mg_core only (parser, JSON loader, migration registry, compiler, SMF writer).
// Contract: docs/mgl/grammar/versioning.md; data model: specs/727-*/data-model.md.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/schema.h"

namespace r6v {

namespace fs = std::filesystem;
using mg::Json;

inline std::optional<std::string> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// Reads a corpus file by its manifest-relative path (planted cases substitute bytes).
using Reader = std::function<std::optional<std::string>(const std::string& rel)>;

inline Reader dirReader(const fs::path& dir) {
    return [dir](const std::string& rel) { return readBytes(dir / mg::pathFromUtf8(rel)); };
}

// The outcome of one document on the current build (data-model.md, `expect`).
struct Outcome {
    std::string outcome;  // accepted | migrated | refused
    std::optional<int> fromVersion;  // JSON documents only: the detected version (0 = round-1 plan)
    std::vector<std::string> migrations;  // applied step names, in order
    std::map<std::string, int> notes;  // mgl.migrate.* notes with counts
    std::vector<std::string> errors;  // sorted unique error codes
    std::string smf;  // SHA-256 of the SMF (export version 3) of the compiled plan; empty when refused

    Json toJson() const {
        Json j = Json::object();
        j["outcome"] = outcome;
        j["from_version"] = fromVersion ? Json(*fromVersion) : Json(nullptr);
        Json m = Json::array();
        for (const auto& s : migrations) m.push(s);
        j["migrations"] = m;
        Json n = Json::object();
        for (const auto& [k, v] : notes) n[k] = v;
        j["notes"] = n;
        Json e = Json::array();
        for (const auto& s : errors) e.push(s);
        j["errors"] = e;
        j["smf_sha256"] = smf.empty() ? Json(nullptr) : Json(smf);
        return j;
    }
};

inline std::vector<std::string> errorCodes(const std::vector<mg::mgl::Diagnostic>& ds) {
    std::set<std::string> s;
    for (const auto& d : ds)
        if (d.severity == mg::mgl::Severity::Error) s.insert(d.code);
    return {s.begin(), s.end()};
}

inline Outcome compute(const std::string& bytes, const std::string& form, std::uint64_t seed) {
    namespace mgl = mg::mgl;
    Outcome o;
    std::optional<mgl::Document> doc;
    if (form == "json") {
        auto j = Json::parse(bytes);
        if (!j.ok()) {
            o.outcome = "refused";
            o.errors = {"mgl.schema.json_parse"};
            return o;
        }
        auto m = mgl::migrateJson(j.value());
        if (m.fromVersion >= 0) o.fromVersion = m.fromVersion;
        o.migrations = m.applied;
        for (const auto& d : m.diagnostics)
            if (d.severity != mgl::Severity::Error && d.code.rfind("mgl.migrate.", 0) == 0) ++o.notes[d.code];
        if (!m.ok()) {
            o.outcome = "refused";
            o.errors = errorCodes(m.diagnostics);
            return o;
        }
        auto l = mgl::fromJson(*m.json);
        if (!l.ok()) {
            o.outcome = "refused";
            o.errors = errorCodes(l.diagnostics);
            return o;
        }
        doc = std::move(l.document);
    } else {
        auto p = mgl::parseText(bytes);
        if (!p.ok()) {
            o.outcome = "refused";
            o.errors = errorCodes(p.diagnostics);
            return o;
        }
        doc = std::move(p.document);
    }
    mgl::CompileOptions opts;
    opts.seed = seed;
    opts.soundRules = 1;  // the recorded files are from the rules before MG-3487 and MG-2796
    auto c = mgl::compile(*doc, opts);
    if (!c.ok()) {
        o.outcome = "refused";
        o.errors = errorCodes(c.diagnostics);
        return o;
    }
    o.outcome = o.migrations.empty() ? "accepted" : "migrated";
    o.smf = mg::sha256Hex(mg::midi::writeSmf(mg::midi::compositionToSmf(*c.composition, mg::midi::SmfExportVersion::V3)));
    return o;
}

// Computes outcomes once per (bytes, form, seed): planted cases reuse them.
class OutcomeCache {
public:
    const Outcome& get(const std::string& bytes, const std::string& form, std::uint64_t seed) {
        const std::string key = mg::sha256Hex(bytes) + "|" + form + "|" + std::to_string(seed);
        auto it = cache_.find(key);
        if (it == cache_.end()) it = cache_.emplace(key, compute(bytes, form, seed)).first;
        return it->second;
    }

private:
    std::map<std::string, Outcome> cache_;
};

inline std::string show(const Json& j) { return j.dump(); }

inline const std::set<std::string>& revisionLabels() {
    static const std::set<std::string> s = {"current", "legacy", "future"};
    return s;
}

// Ids named in the "## Known breaks" table of the contract document (first cell of each row, back-quoted).
inline std::set<std::string> knownBreaks(const std::string& md) {
    std::set<std::string> ids;
    const auto at = md.find("## Known breaks");
    if (at == std::string::npos) return ids;
    std::istringstream in(md.substr(at));
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.rfind("## ", 0) == 0) break;
        if (line.rfind("| `", 0) != 0) continue;
        const auto end = line.find('`', 3);
        if (end != std::string::npos) ids.insert(line.substr(3, end - 3));
    }
    return ids;
}

// core.r6_mgl_version_corpus: every problem as one line ("MISMATCH <id> <field>: ..." or a corpus rule).
inline std::vector<std::string> corpusProblems(const Json& m, const Reader& read, const std::string& contractMd,
                                               OutcomeCache& cache) {
    std::vector<std::string> out;
    if (m["schema"].asString() != "mg.mgl.versions/1") out.push_back("manifest schema is not mg.mgl.versions/1");
    if (m["major"].asInt(-1) != mg::mgl::kMglVersion)
        out.push_back("manifest major " + show(m["major"]) + " differs from the MGL header version " +
                      std::to_string(mg::mgl::kMglVersion) + ": a new major needs a migration step and corpus entries");
    const auto schemaRev = m["schema_revision"].asInt(-1);
    if (schemaRev != mg::mgl::kMglSchemaRevision)
        out.push_back("manifest schema_revision " + show(m["schema_revision"]) + " differs from the schema revision " +
                      std::to_string(mg::mgl::kMglSchemaRevision) + ": add corpus documents for the new revision");
    if (!m["entries"].isArray() || m["entries"].size() == 0) {
        out.push_back("manifest has no entries");
        return out;
    }
    const auto breaks = knownBreaks(contractMd);
    std::set<std::string> ids, revisions;
    for (const auto& e : m["entries"].asArray()) {
        const std::string id = e["id"].asString();
        if (id.empty() || !ids.insert(id).second) out.push_back("entry id '" + id + "' is empty or repeated");
        const std::string rev = e["revision"].asString();
        revisions.insert(rev);
        const auto bytes = read(e["file"].asString());
        if (!bytes) {
            out.push_back("MISMATCH " + id + " file: cannot read " + e["file"].asString());
            continue;
        }
        if (mg::sha256Hex(*bytes) != e["file_sha256"].asString()) {
            out.push_back("MISMATCH " + id + " file_sha256: recorded " + e["file_sha256"].asString() + " current " +
                          mg::sha256Hex(*bytes) + " (the corpus is frozen)");
            continue;
        }
        const Json& want = e["expect"];
        if (!want.isObject()) {
            out.push_back("MISMATCH " + id + " expect: no recorded outcome");
            continue;
        }
        const Json got = cache.get(*bytes, e["form"].asString(), static_cast<std::uint64_t>(e["seed"].asInt(1))).toJson();
        for (const char* field : {"outcome", "from_version", "migrations", "notes", "errors", "smf_sha256"})
            if (!(got[field] == want[field]))
                out.push_back("MISMATCH " + id + " " + field + ": recorded " + show(want[field]) + " current " +
                              show(got[field]));
        const std::string outcome = got["outcome"].asString();
        if (rev == "legacy" && outcome != "migrated") out.push_back("MISMATCH " + id + " outcome: a legacy plan must migrate");
        if (rev == "future" && outcome != "refused") out.push_back("MISMATCH " + id + " outcome: a future version must be refused");
        if (rev != "legacy" && rev != "future" && outcome == "refused" && !breaks.count(id))
            out.push_back("MISMATCH " + id + " outcome: refused on the current build without a migration and not in the "
                          "contract's Known breaks table (a silent break)");
    }
    for (long long r = 1; r <= schemaRev; ++r)
        if (!revisions.count(std::to_string(r)))
            out.push_back("no corpus document for schema revision " + std::to_string(r));
    for (const auto& label : revisionLabels())
        if (!revisions.count(label)) out.push_back("no corpus document labelled " + label);
    for (const auto& r : revisions)
        if (!revisionLabels().count(r) && (r.empty() || r.find_first_not_of("0123456789") != std::string::npos))
            out.push_back("unknown revision label '" + r + "'");
    return out;
}

// core.r6_mgl_migration_registry: the registry chain, the contract document and every migrated corpus entry.
inline std::vector<std::string> registryProblems(const mg::mgl::MigrationRegistry& reg, const Json& m, const Reader& read,
                                                 const std::string& contractMd, OutcomeCache& cache) {
    namespace mgl = mg::mgl;
    std::vector<std::string> out;
    std::set<std::string> names;
    for (int v = mgl::kLegacyPlanVersion; v < mgl::kMglVersion; ++v) {
        const auto n = std::count_if(reg.steps.begin(), reg.steps.end(), [&](const auto& s) { return s.from == v; });
        if (n != 1) out.push_back("registry has " + std::to_string(n) + " steps from version " + std::to_string(v) + " (need 1)");
    }
    for (const auto& s : reg.steps) {
        if (s.from < mgl::kLegacyPlanVersion || s.from >= mgl::kMglVersion)
            out.push_back("registry step '" + s.name + "' starts outside the chain");
        if (s.name.empty() || !names.insert(s.name).second) out.push_back("registry step name '" + s.name + "' empty or repeated");
        if (contractMd.find("`" + s.name + "`") == std::string::npos)
            out.push_back("registry step '" + s.name + "' is not named in the contract document");
    }
    for (const auto& [marker, value] :
         {std::pair<std::string, long long>{"Current major version: ", mgl::kMglVersion},
          {"Current schema revision: ", mgl::kMglSchemaRevision},
          {"Current grammar revision: ", m["grammar_revision"].asInt(-1)}})
        if (contractMd.find(marker + std::to_string(value)) == std::string::npos)
            out.push_back("contract document does not state '" + marker + std::to_string(value) + "'");
    int migrated = 0;
    for (const auto& e : m["entries"].asArray()) {
        const auto bytes = read(e["file"].asString());
        if (!bytes || e["form"].asString() != "json") continue;
        const auto& got = cache.get(*bytes, "json", static_cast<std::uint64_t>(e["seed"].asInt(1)));
        if (got.migrations.empty()) continue;
        ++migrated;
        const std::string id = e["id"].asString();
        const Json& want = e["expect"];
        if (!want["migrations"].isArray() || want["migrations"].size() == 0)
            out.push_back("SILENT " + id + ": migrated by " + got.toJson()["migrations"].dump() +
                          " but the corpus records no migration step");
        else if (!(want["migrations"] == got.toJson()["migrations"]))
            out.push_back("MISMATCH " + id + " migrations: recorded " + want["migrations"].dump() + " current " +
                          got.toJson()["migrations"].dump());
        if (!got.fromVersion ||
            static_cast<int>(got.migrations.size()) != mgl::kMglVersion - *got.fromVersion)
            out.push_back("MISMATCH " + id + " migrations: " + std::to_string(got.migrations.size()) +
                          " steps do not cover the version distance");
    }
    if (migrated == 0) out.push_back("no corpus document is migrated (legacy plans missing)");
    // The contract's Known breaks table lists only corpus ids.
    std::set<std::string> ids;
    for (const auto& e : m["entries"].asArray()) ids.insert(e["id"].asString());
    for (const auto& id : knownBreaks(contractMd))
        if (!ids.count(id)) out.push_back("Known breaks names '" + id + "', which is not a corpus entry");
    return out;
}

}  // namespace r6v
