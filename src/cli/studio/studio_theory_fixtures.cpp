// Round 7 group G5a: `studio theory fixtures ...`, the MG-725 theory fixture generator ported from
// scripts/experiments/validity.py into src/theory (midigenesis/theory/fixtures.h).
//  - MG-924 generate --split dev|test --out DIR [--definitions FILE] [--overwrite]: the version 1 split written under
//    DIR/<split>/, byte-identical to validity.py `theory generate`. Contract:
//    specs/924-mg-924-studio-theory-fixtures-generate/contracts/theory-fixtures-generate.md.
//  - MG-925 generate --version 2 [--split dev] --root REPO --out DIR: the version 2 set (MG-874 relabel, amendments A1
//    and A2, new passages, manifest) written under DIR/fixtures-v2/, byte-identical to validity.py `theory write-v2`;
//    reads the committed inputs under REPO. Contract:
//    specs/925-mg-925-theory-fixtures-v2-relabel/contracts/theory-fixtures-generate-v2.md.
//  - MG-926 check | check-definitions | write-manifest --definitions FILE [--root REPO] (MG-1022: required): validity.py `theory check`, `check-definitions` and
//    `write-manifest` with the same problem strings; verdicts in result.outcome (exit 0). Contract:
//    specs/926-mg-926-studio-theory-fixtures-check/contracts/theory-fixtures-check.md.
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
#include "midigenesis/core/platform.h"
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

// Writes `files` under DIR/<sub>/ and then `beside` under DIR: DIR must exist; a non-empty DIR/<sub> or an existing file of
// `beside` needs --overwrite (same-named files are replaced, others left alone); never inside the project directory; nothing
// is written in a dry run. MG-5064: a file with the same content is left alone, a file that the command reads is never
// replaced, and every refusal comes before the first write.
Result<Json> writeFiles(Invocation& inv, const std::string& outDir, const std::string& sub, const fx::FileMap& files, const fx::FileMap& beside = {}) {
    std::error_code ec;
    const fs::path out = pathFromUtf8(outDir);
    if (!inv.projectDir.empty() && inside(out, pathFromUtf8(inv.projectDir)))
        return Result<Json>::fail("studio.output.inside_project", "fixtures are never written inside the project directory; choose a folder outside it");
    if (!fs::is_directory(out, ec)) return Result<Json>::fail("studio.io.output", "the --out folder does not exist; create it first");
    const fs::path target = out / sub;
    struct Pending {
        fs::path path;
        const std::string* bytes;
        bool replaces;
    };
    std::vector<Pending> pending;
    std::vector<std::string> replaced;
    const auto plan = [&](const fs::path& dir, const fx::FileMap& set) {
        for (const auto& [rel, bytes] : set) {
            const fs::path p = dir / pathFromUtf8(rel);
            const bool there = fs::exists(p, ec);
            if (there) {
                if (auto now = readBytes(pathToUtf8(p), "studio.io.output", "existing"); now.ok() && now.value() == bytes) continue;
                replaced.push_back(pathToUtf8(p));
            }
            pending.push_back({p, &bytes, there});
        }
    };
    plan(target, files);
    plan(out, beside);
    if (auto kept = inv.keepInputs(replaced); !kept.ok()) return Result<Json>(kept.error());
    if (!inv.params["overwrite"].asBool()) {
        for (const auto& [rel, bytes] : beside)
            // MG-4755; MG-4782: also when the system can't tell whether it is there
            if (fs::symlink_status(out / pathFromUtf8(rel), ec).type() != fs::file_type::not_found)
                return Result<Json>::fail("studio.output.exists", rel + " under --out already exists and was not changed; pass --overwrite");
        if (fs::is_directory(target, ec) && !fs::is_empty(target, ec))
            return Result<Json>::fail("studio.output.exists", "the " + sub + " folder under --out already holds files and was not changed; pass --overwrite");
    }
    bool written = false;
    if (!inv.dryRun) {
        fs::create_directories(target, ec);
        platform::SaveOptions whole;  // MG-4760: each file is complete, or not there
        whole.clearStopped = pending.size() < 5000;
        whole.keepUnconfirmed = true;
        for (const auto& file : pending) {
            fs::create_directories(file.path.parent_path(), ec);
            // A file that was not there at the look above never replaces one that another program made since.
            const Status st = file.replaces ? platform::saveAtomic(file.path, *file.bytes, whole) : platform::saveNew(file.path, *file.bytes, whole);
            if (st.ok()) continue;
            if (st.error().code == "io.exists")
                return Result<Json>::fail("studio.output.exists", pathToUtf8(file.path.filename()) +
                                                                     " under --out already exists and was not changed; files written so far are left in place");
            if (st.error().code == "io.folder_flush") inv.warnFolderNotFlushed(st.error().message);  // the file is in place
            else return Result<Json>::fail("studio.io.output", pathToUtf8(file.path.filename()) + " could not be written; files written so far are left in place");
        }
        written = true;
    }
    Json j = Json::object();
    j["written"] = written;
    j["files"] = Json(static_cast<std::int64_t>(files.size()));
    return j;
}

// MG-925: reads the version 2 inputs under --root (repository-relative paths; the error names the path, never the
// absolute location). Each file is added to `reads`.
Result<fx::V2Inputs> readV2Inputs(const std::string& root, std::vector<std::string>& reads) {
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
        reads.push_back(pathToUtf8(e.path()));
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
        reads.push_back(pathToUtf8(base / pathFromUtf8(rel)));
    }
    return in;
}

Result<Json> cmdGenerateV2(Invocation& inv) {
    if (inv.params["split"].asString() != "dev")
        return Result<Json>::fail("studio.usage.params", "version 2 has only the development set; use --split dev");
    if (inv.params["definitions"].isString())
        return Result<Json>::fail("studio.usage.params", "--definitions is version 1 only; version 2 reads its definitions under --root");
    auto in = readV2Inputs(inv.params["root"].isString() ? inv.params["root"].asString() : std::string("."), inv.alsoReads);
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

// ---------------------------------------------------------------- MG-926: check, check-definitions, write-manifest

constexpr const char* kCheckSchema = "mg.studio.theory_fixtures_check/1";

std::string rootOf(const Invocation& inv) { return inv.params["root"].isString() ? inv.params["root"].asString() : std::string("."); }

// The committed version 1 inputs under --root: dev files by name, the manifest, the definitions bytes.
struct V1Tree {
    fx::FileMap dev;
    Json manifest;
    std::string definitions;
};

// MG-1022: the frozen definitions file is a research input the caller names (--definitions FILE, no docs default).
Result<V1Tree> readV1Tree(const std::string& root, const std::string& definitionsPath, bool needDev) {
    V1Tree t;
    std::error_code ec;
    const fs::path fixtures = pathFromUtf8(root) / pathFromUtf8(fx::kV1FixturesDir);
    auto man = readBytes(pathToUtf8(fixtures / "manifest.json"), "studio.io.inputs", std::string(fx::kV1FixturesDir) + "/manifest.json");
    if (!man.ok()) return Result<V1Tree>(man.error());
    auto parsed = Json::parse(man.value());
    if (!parsed.ok()) return Result<V1Tree>::fail("studio.io.inputs", std::string(fx::kV1FixturesDir) + "/manifest.json does not parse");
    t.manifest = parsed.value();
    auto defs = readBytes(definitionsPath, "studio.io.inputs", "definitions");
    if (!defs.ok()) return Result<V1Tree>(defs.error());
    t.definitions = defs.value();
    if (needDev && fs::is_directory(fixtures / "dev", ec))  // a missing dev folder is reported by the check itself
        for (const auto& e : fs::directory_iterator(fixtures / "dev", ec)) {
            if (!e.is_regular_file()) continue;
            auto b = readBytes(pathToUtf8(e.path()), "studio.io.inputs", "fixture");
            if (!b.ok()) return Result<V1Tree>(b.error());
            t.dev[pathToUtf8(e.path().filename())] = b.value();
        }
    return t;
}

Json problemsJson(const std::vector<std::string>& probs) {
    JsonArray a;
    for (const auto& p : probs) a.push_back(Json(p));
    return Json(std::move(a));
}

Json checkResult(const char* action, const std::vector<std::string>& probs, const std::string& defs) {
    Json j = Json::object();
    j["schema"] = kCheckSchema;
    j["action"] = action;
    j["outcome"] = probs.empty() ? "pass" : "fail";
    j["problems"] = problemsJson(probs);
    j["problem_count"] = Json(static_cast<std::int64_t>(probs.size()));
    j["definitions_sha256"] = defs;
    return j;
}

std::optional<Error> missingDefinitions(const Invocation& inv) {
    return missingInputs(inv.params, {{"definitions", "frozen theory definitions"}});
}

Result<Json> cmdCheck(Invocation& inv) {
    if (auto m = missingDefinitions(inv)) return Result<Json>(*m);
    auto tree = readV1Tree(rootOf(inv), inv.params["definitions"].asString(), true);
    if (!tree.ok()) return Result<Json>(tree.error());
    const V1Tree& t = tree.value();
    const std::string defs = sha256Hex(t.definitions);
    const bool regenerate = !inv.params["no_regenerate"].asBool();
    const bool selfTest = inv.params["self_test"].asBool();
    std::vector<std::string> probs;
    try {
        if (selfTest)
            for (auto& p : fx::selfTestCheck(t.dev, t.manifest, defs)) probs.push_back(std::move(p));
        for (auto& p : fx::checkV1(t.dev, t.manifest, defs, regenerate, 4)) probs.push_back(std::move(p));
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.internal", std::string("the fixture check stopped: ") + e.what());
    }
    Json j = checkResult("check", probs, defs);
    j["regenerated"] = regenerate;
    j["self_test"] = selfTest;
    return j;
}

Result<Json> cmdCheckDefinitions(Invocation& inv) {
    if (auto m = missingDefinitions(inv)) return Result<Json>(*m);
    auto tree = readV1Tree(rootOf(inv), inv.params["definitions"].asString(), false);
    if (!tree.ok()) return Result<Json>(tree.error());
    const V1Tree& t = tree.value();
    const std::string manifestSha = t.manifest["definitions"]["sha256"].asString();
    const std::string defs = sha256Hex(t.definitions);
    std::vector<std::string> probs = fx::definitionsProblems(t.definitions, manifestSha, defs);
    const bool selfTest = inv.params["self_test"].asBool();
    if (selfTest)
        for (auto& p : fx::selfTestDefinitions(t.definitions, manifestSha)) probs.push_back(std::move(p));
    Json j = checkResult("check-definitions", probs, defs);
    j["self_test"] = selfTest;
    return j;
}

Result<Json> cmdWriteManifest(Invocation& inv) {
    if (auto m = missingDefinitions(inv)) return Result<Json>(*m);
    auto tree = readV1Tree(rootOf(inv), inv.params["definitions"].asString(), false);
    if (!tree.ok()) return Result<Json>(tree.error());
    const V1Tree& t = tree.value();
    const std::string defs = sha256Hex(t.definitions);
    auto files = fx::writeManifestV1(t.manifest, defs, 4);
    if (!files.ok()) {
        if (files.error().code == "theory.fixtures.refused")
            return Result<Json>::fail("studio.validation.fixtures", files.error().message + "; nothing was written");
        return Result<Json>::fail("studio.internal", files.error().message + "; nothing was written");
    }
    // the dev files go under DIR/dev/, the manifest next to them as DIR/manifest.json, which may be the one read above
    inv.alsoReads.push_back(pathToUtf8(pathFromUtf8(rootOf(inv)) / pathFromUtf8(fx::kV1FixturesDir) / "manifest.json"));
    fx::FileMap dev;
    for (const auto& [p, b] : files.value())
        if (p.rfind("dev/", 0) == 0) dev[p.substr(4)] = b;
    auto written = writeFiles(inv, inv.params["out"].asString(), "dev", dev, {{"manifest.json", files.value().at("manifest.json")}});
    if (!written.ok()) return written;
    Json out = written.value();
    out["files"] = Json(static_cast<std::int64_t>(files.value().size()));
    Json j = Json::object();
    j["schema"] = kCheckSchema;
    j["action"] = "write-manifest";
    j["outcome"] = "written";
    j["problems"] = Json::array();
    j["problem_count"] = Json(static_cast<std::int64_t>(0));
    j["definitions_sha256"] = defs;
    j["files"] = Json(static_cast<std::int64_t>(files.value().size()));
    j["manifest_sha256"] = sha256Hex(files.value().at("manifest.json"));
    j["output"] = out;
    return j;
}

const char* kCheckOutputSchema = R"json({"type": "object", "required": ["schema", "action", "outcome", "problems", "problem_count", "definitions_sha256"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_fixtures_check/1"]},
        "action": {"type": "string", "enum": ["check", "check-definitions", "write-manifest"]},
        "outcome": {"type": "string", "enum": ["pass", "fail", "written"]},
        "problems": {"type": "array", "items": {"type": "string"}, "description": "validity.py problem strings, in its order"},
        "problem_count": {"type": "integer", "minimum": 0},
        "definitions_sha256": {"type": "string"},
        "regenerated": {"type": "boolean"},
        "self_test": {"type": "boolean"},
        "files": {"type": "integer", "minimum": 0},
        "manifest_sha256": {"type": "string"},
        "output": {"type": "object"}}})json";

CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "repository root holding tests/r6/theory/fixtures (default: the working directory)"},
        "definitions": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required (--definitions FILE): the frozen version 1 theory definitions"},
        "no_regenerate": {"type": "boolean", "description": "check the committed files only (no regeneration of the dev and test splits)"},
        "self_test": {"type": "boolean", "description": "also plant validity.py's seven defects in memory copies and require each to be reported"}}})json");
    c.output = schemaOf(kCheckOutputSchema);
    c.outcomes = {"pass", "fail"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "fixtures", "check", "--root", "{outdir}/missing", "--definitions", "{outdir}/definitions.md", "--json"}, 3,
                   "a root without the committed fixtures is studio.io.inputs"}};
    return c;
}

CatalogInfo checkDefinitionsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "repository root holding the version 1 manifest (default: the working directory)"},
        "definitions": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required (--definitions FILE): the frozen version 1 theory definitions"},
        "self_test": {"type": "boolean", "description": "also check validity.py's three planted definitions defects"}}})json");
    c.output = schemaOf(kCheckOutputSchema);
    c.outcomes = {"pass", "fail"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "fixtures", "check-definitions", "--root", "{outdir}/missing", "--definitions", "{outdir}/definitions.md", "--json"}, 3,
                   "a root without the version 1 manifest is studio.io.inputs"}};
    return c;
}

CatalogInfo writeManifestCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["out"], "properties": {
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "repository root holding the existing manifest (default: the working directory)"},
        "definitions": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required (--definitions FILE): the frozen version 1 theory definitions"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing folder; dev files under <out>/dev/, the manifest as <out>/manifest.json"},
        "overwrite": {"type": "boolean", "description": "write into a non-empty <out>/dev/ (same-named files are replaced, others left alone) and replace <out>/manifest.json"}}})json");
    c.output = schemaOf(kCheckOutputSchema);
    c.outcomes = {"written"};
    c.sideEffect = "read";  // writes outside any project; the song and workspace are never changed
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "fixtures", "write-manifest", "--root", "{outdir}/missing", "--definitions", "{outdir}/definitions.md", "--out", "{outdir}", "--json"}, 3,
                   "a root without the existing manifest is studio.io.inputs"}};
    return c;
}

}  // namespace

void addTheoryFixturesCommands(Registry& r) {
    CommandRow gen{"theory fixtures generate", "the MG-725 theory fixture split (--split dev|test) or the version 2 set (--version 2 --root REPO) from C++, byte-identical to validity.py",
                   nullptr, false, {0, 1, 2, 3, 7}, cmdGenerate};
    gen.catalog = generateCatalog();
    gen.songOptional = true;
    r.add(std::move(gen));
    CommandRow check{"theory fixtures check", "the MG-725 fixture manifest check from C++ (validity.py `theory check` problems; --no-regenerate, --self-test)",
                     nullptr, false, {0, 1, 2, 3}, cmdCheck};
    check.catalog = checkCatalog();
    check.songOptional = true;
    r.add(std::move(check));
    CommandRow defs{"theory fixtures check-definitions", "the frozen theory definitions check from C++ (validity.py `theory check-definitions`; --self-test)",
                    nullptr, false, {0, 1, 2, 3}, cmdCheckDefinitions};
    defs.catalog = checkDefinitionsCatalog();
    defs.songOptional = true;
    r.add(std::move(defs));
    CommandRow wm{"theory fixtures write-manifest", "the MG-725 version 1 dev files and manifest from C++ under --out (validity.py `theory write-manifest`)",
                  nullptr, false, {0, 1, 2, 3, 5, 7}, cmdWriteManifest};
    wm.catalog = writeManifestCatalog();
    wm.songOptional = true;
    r.add(std::move(wm));
}

}  // namespace mg::studio
