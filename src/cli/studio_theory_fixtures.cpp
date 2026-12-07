// Round 7 group G5a: `studio theory fixtures ...`, the MG-725 theory fixture generator ported from
// scripts/experiments/validity.py into src/theory (midigenesis/theory/fixtures.h).
//  - MG-924 generate --split dev|test --out DIR [--definitions FILE] [--overwrite]: the version 1 split written under
//    DIR/<split>/, byte-identical to validity.py `theory generate`. Contract:
//    specs/924-mg-924-studio-theory-fixtures-generate/contracts/theory-fixtures-generate.md.
// Needs no song. No clock, host or absolute path in the result; equal inputs give equal bytes. Qt-free, offline: no
// provider, no network, no process launch. The handler only parses options, calls the generator and writes files.
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/theory/fixtures.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;
namespace fx = theory::fixtures;

constexpr const char* kGenerateSchema = "mg.studio.theory_fixtures_generate/1";
// The frozen MG-725 version 1 definitions (theory-definitions.md); the labels carry this sha256 unless --definitions
// names a file, whose sha256 is then used (theory fixtures check-definitions, MG-926, checks the file against it).
constexpr const char* kV1DefinitionsSha256 = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<std::string> readBytes(const std::string& path, const std::string& code, const std::string& what) {
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    if (!in) return Result<std::string>::fail(code, "the " + what + " file is missing or unreadable");
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Result<std::string> definitionsSha(const Invocation& inv) {
    if (!inv.params["definitions"].isString()) return std::string(kV1DefinitionsSha256);
    auto data = readBytes(inv.params["definitions"].asString(), "studio.io.definitions", "definitions");
    if (!data.ok()) return Result<std::string>(data.error());
    return sha256Hex(data.value());
}

bool inside(const fs::path& target, const fs::path& dir) {
    std::error_code ec;
    const fs::path t = fs::weakly_canonical(fs::absolute(target, ec), ec);
    const fs::path d = fs::weakly_canonical(fs::absolute(dir, ec), ec);
    auto ti = t.begin();
    for (auto di = d.begin(); di != d.end(); ++di, ++ti)
        if (ti == t.end() || *ti != *di) return false;
    return true;
}

// Writes `files` under DIR/<sub>/: DIR must exist; a non-empty DIR/<sub> needs --overwrite (same-named files are
// replaced, others left alone); never inside the project directory; nothing is written in a dry run.
Result<Json> writeFiles(const Invocation& inv, const std::string& outDir, const std::string& sub, const fx::FileMap& files) {
    std::error_code ec;
    const fs::path out = pathFromUtf8(outDir);
    if (!inv.projectDir.empty() && inside(out, pathFromUtf8(inv.projectDir)))
        return Result<Json>::fail("studio.output.inside_project", "fixtures are never written inside the project directory; choose a folder outside it");
    if (!fs::is_directory(out, ec)) return Result<Json>::fail("studio.io.output", "the --out folder does not exist; create it first");
    const fs::path target = out / sub;
    if (fs::is_directory(target, ec) && !fs::is_empty(target, ec) && !inv.params["overwrite"].asBool())
        return Result<Json>::fail("studio.output.exists", "the " + sub + " folder under --out already holds files and was not changed; pass --overwrite");
    bool written = false;
    if (!inv.dryRun) {
        fs::create_directories(target, ec);
        for (const auto& [rel, bytes] : files) {
            const fs::path p = target / pathFromUtf8(rel);
            fs::create_directories(p.parent_path(), ec);
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            f.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            if (!f) return Result<Json>::fail("studio.io.output", "a fixture file could not be written; files written so far are left in place");
        }
        written = true;
    }
    Json j = Json::object();
    j["written"] = written;
    j["files"] = Json(static_cast<std::int64_t>(files.size()));
    return j;
}

Result<Json> cmdGenerate(Invocation& inv) {
    const std::string split = inv.params["split"].asString();
    auto defs = definitionsSha(inv);
    if (!defs.ok()) return Result<Json>(defs.error());
    auto gen = fx::generateV1(split, defs.value(), 4);
    if (!gen.ok()) {
        if (gen.error().code == "theory.fixtures.split") return Result<Json>::fail("studio.usage.params", gen.error().message);
        return Result<Json>::fail("studio.internal", gen.error().message + "; nothing was written");
    }
    const fx::Generated& g = gen.value();
    Json groups = Json::object();
    for (const auto& [name, paths] : g.groups) {
        std::map<std::string, std::string> h;
        for (const auto& p : paths) h[p] = sha256Hex(g.files.at(p));
        Json e = Json::object();
        e["files"] = Json(static_cast<std::int64_t>(paths.size()));
        e["sha256"] = fx::setHash(h);
        groups[name] = e;
    }
    // The set hash as the MG-725 manifest records it: dev paths carry the "dev/" prefix, test paths none.
    std::map<std::string, std::string> all;
    for (const auto& [p, b] : g.files) all[(split == "dev" ? "dev/" : "") + p] = sha256Hex(b);
    auto written = writeFiles(inv, inv.params["out"].asString(), split, g.files);
    if (!written.ok()) return written;
    Json j = Json::object();
    j["schema"] = kGenerateSchema;
    j["version"] = Json(static_cast<std::int64_t>(1));
    j["split"] = split;
    j["definitions_sha256"] = defs.value();
    j["files"] = Json(static_cast<std::int64_t>(g.files.size()));
    j["groups"] = groups;
    j["set_sha256"] = fx::setHash(all);
    j["output"] = written.value();
    j["outcome"] = "generated";
    return j;
}

CatalogInfo generateCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["split", "out"], "properties": {
        "split": {"type": "string", "enum": ["dev", "test"], "description": "the MG-725 split: dev (1,605 files, committed) or test (36,264 files, pinned by group hashes)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing folder; the files are written under <out>/<split>/"},
        "definitions": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "frozen definitions file whose sha256 the labels carry (default: the frozen version 1 sha256)"},
        "overwrite": {"type": "boolean", "description": "write into a non-empty <out>/<split>/ (same-named files are replaced, others left alone)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "version", "split", "definitions_sha256", "files", "groups", "set_sha256", "output", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_fixtures_generate/1"]},
        "version": {"type": "integer", "enum": [1]},
        "split": {"type": "string", "enum": ["dev", "test"]},
        "definitions_sha256": {"type": "string"},
        "files": {"type": "integer", "minimum": 0},
        "groups": {"type": "object", "description": "plan group -> {files, sha256 (set hash of the group's files)}"},
        "set_sha256": {"type": "string", "description": "set hash of every file, as the MG-725 manifest records it (dev paths prefixed dev/)"},
        "output": {"type": "object", "description": "{written, files}; written is false in a dry run"},
        "outcome": {"type": "string", "enum": ["generated"]}}})json");
    c.outcomes = {"generated"};
    c.sideEffect = "read";  // the fixtures are written outside any project; the song and workspace are never changed
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "fixtures", "generate", "--split", "dev", "--out", "{outdir}", "--json"}, 0,
                   "the MG-725 version 1 development split, byte-identical to tests/r6/theory/fixtures/dev"},
                  {{"studio", "theory", "fixtures", "generate", "--split", "train", "--out", "{outdir}", "--json"}, 2,
                   "an unknown split is refused with studio.usage.params"},
                  {{"studio", "theory", "fixtures", "generate", "--split", "dev", "--out", "{outdir}/missing", "--json"}, 3,
                   "a missing output folder is studio.io.output"}};
    return c;
}

}  // namespace

void addTheoryFixturesCommands(Registry& r) {
    CommandRow gen{"theory fixtures generate", "the MG-725 theory fixture split from C++ (--split dev|test --out DIR), byte-identical to validity.py",
                   nullptr, false, {0, 1, 2, 3, 7}, cmdGenerate};
    gen.catalog = generateCatalog();
    gen.songOptional = true;
    r.add(std::move(gen));
}

}  // namespace mg::studio
