// Round 7 group G5a: `studio theory fixtures ...`, the MG-725 theory fixture generator ported from
// scripts/experiments/validity.py into src/theory (midigenesis/theory/fixtures.h).
//  - MG-924 generate --split dev|test --out DIR [--definitions FILE] [--overwrite]: the version 1 split written under
//    DIR/<split>/, byte-identical to validity.py `theory generate`. Contract:
//    specs/924-mg-924-studio-theory-fixtures-generate/contracts/theory-fixtures-generate.md.
//  - MG-925 generate --version 2 [--split dev] --root REPO --out DIR: the version 2 set (MG-874 relabel, amendments A1
//    and A2, new passages, manifest) written under DIR/fixtures-v2/, byte-identical to validity.py `theory write-v2`;
//    reads the committed inputs under REPO. Contract:
//    specs/925-mg-925-theory-fixtures-v2-relabel/contracts/theory-fixtures-generate-v2.md.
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

// MG-925: reads the version 2 inputs under --root (repository-relative paths; the error names the path, never the
// absolute location).
Result<fx::V2Inputs> readV2Inputs(const std::string& root) {
    fx::V2Inputs in;
    std::error_code ec;
    const fs::path base = pathFromUtf8(root);
    const fs::path dev = base / pathFromUtf8(fx::kV1FixturesDir) / "dev";
    if (!fs::is_directory(dev, ec))
        return Result<fx::V2Inputs>::fail("studio.io.inputs", std::string("the input folder ") + fx::kV1FixturesDir + "/dev is missing under --root");
    for (const auto& e : fs::directory_iterator(dev, ec)) {
        if (!e.is_regular_file()) continue;
        auto b = readBytes(pathToUtf8(e.path()), "studio.io.inputs", "version 1 fixture");
        if (!b.ok()) return Result<fx::V2Inputs>(b.error());
        in.v1Dev[pathToUtf8(e.path().filename())] = b.value();
    }
    const std::pair<const char*, std::string*> shas[] = {{fx::kV2DefinitionsPath, &in.definitionsV2Sha256},
                                                         {fx::kV2Amendment1Path, &in.amendment1Sha256},
                                                         {fx::kV2Amendment2Path, &in.amendment2Sha256}};
    for (const auto& [rel, out] : shas) {
        std::ifstream f(base / pathFromUtf8(rel), std::ios::binary);
        if (!f) return Result<fx::V2Inputs>::fail("studio.io.inputs", std::string("the input file ") + rel + " is missing under --root");
        std::ostringstream ss;
        ss << f.rdbuf();
        *out = sha256Hex(ss.str());
    }
    return in;
}

Result<Json> cmdGenerateV2(Invocation& inv) {
    if (inv.params["split"].asString() != "dev")
        return Result<Json>::fail("studio.usage.params", "version 2 has only the development set; use --split dev");
    if (inv.params["definitions"].isString())
        return Result<Json>::fail("studio.usage.params", "--definitions is version 1 only; version 2 reads its definitions under --root");
    auto in = readV2Inputs(inv.params["root"].isString() ? inv.params["root"].asString() : std::string("."));
    if (!in.ok()) return Result<Json>(in.error());
    auto gen = fx::generateV2(in.value());
    if (!gen.ok()) return Result<Json>::fail("studio.io.inputs", gen.error().message + "; nothing was written");
    const fx::FileMap& files = gen.value();
    std::map<std::string, std::string> all, dev;
    for (const auto& [p, b] : files) {
        all[p] = sha256Hex(b);
        if (p != "manifest.json") dev[p] = all[p];
    }
    auto written = writeFiles(inv, inv.params["out"].asString(), "fixtures-v2", files);
    if (!written.ok()) return written;
    Json group = Json::object();
    group["files"] = Json(static_cast<std::int64_t>(files.size()));
    group["sha256"] = fx::setHash(all);
    Json groups = Json::object();
    groups["v2"] = group;
    Json j = Json::object();
    j["schema"] = kGenerateSchema;
    j["version"] = Json(static_cast<std::int64_t>(2));
    j["split"] = "dev";
    j["definitions_sha256"] = in.value().definitionsV2Sha256;
    j["files"] = Json(static_cast<std::int64_t>(files.size()));
    j["groups"] = groups;
    j["set_sha256"] = fx::setHash(dev);  // as the version 2 manifest records it: the dev files only
    j["manifest_sha256"] = all.at("manifest.json");
    j["output"] = written.value();
    j["outcome"] = "generated";
    return j;
}

Result<Json> cmdGenerate(Invocation& inv) {
    const std::int64_t version = inv.params["version"].isNull() ? 1 : inv.params["version"].asInt();
    if (version == 2) return cmdGenerateV2(inv);
    if (version != 1) return Result<Json>::fail("studio.usage.params", "--version is 1 or 2");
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
        "overwrite": {"type": "boolean", "description": "write into a non-empty <out>/<split>/ (same-named files are replaced, others left alone)"},
        "version": {"type": "integer", "enum": [1, 2], "description": "1 (default): the MG-725 split; 2: the MG-874/882/887 version 2 set (dev only) under <out>/fixtures-v2/"},
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "version 2: the repository root holding the committed inputs (default: the working directory)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "version", "split", "definitions_sha256", "files", "groups", "set_sha256", "output", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_fixtures_generate/1"]},
        "version": {"type": "integer", "enum": [1, 2]},
        "manifest_sha256": {"type": "string", "description": "version 2: sha256 of the regenerated manifest.json"},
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
                   "a missing output folder is studio.io.output"},
                  {{"studio", "theory", "fixtures", "generate", "--version", "2", "--split", "test", "--out", "{outdir}", "--json"}, 2,
                   "version 2 has only the development set"}};
    return c;
}

}  // namespace

void addTheoryFixturesCommands(Registry& r) {
    CommandRow gen{"theory fixtures generate", "the MG-725 theory fixture split (--split dev|test) or the version 2 set (--version 2 --root REPO) from C++, byte-identical to validity.py",
                   nullptr, false, {0, 1, 2, 3, 7}, cmdGenerate};
    gen.catalog = generateCatalog();
    gen.songOptional = true;
    r.add(std::move(gen));
}

}  // namespace mg::studio
