// MG-1069 `kit recipe-decide` and `kit recipe-callers` (contract:
// specs/1069-mg-1069-recipe-lifecycle-promotion/contracts/kit-recipe-commands.md). The only writers of recipe lifecycle
// state: they read the MG-1044 run folder with the kit's own index, attempts and path-escape readers, check every listed
// file's size and sha256, re-read each composed MIDI with the core SMF reader, and hand an evidence summary to the
// Qt-free lifecycle rules (midigenesis/generators/recipe_lifecycle.h). The decision record is written with no
// overwrite, then the table is replaced atomically after re-checking that no other writer changed it. No clock, no user
// name, no network: the date and the reviewer are arguments. Refusals exit 5 with `[code] message` (path escape 7,
// usage 2, I/O 3, parse 4).
#include "recipes.h"

#include "midigenesis/core/project.h"
#include "midigenesis/generators/recipe_lifecycle.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <map>
#include <sstream>

namespace mgevidence::kit::recipes {

namespace {

constexpr int kExitParse = 4;

[[noreturn]] void refuse(const std::string& code, const std::string& message, int exit = kExitValidation) {
    const std::string full = code.rfind("recipe.", 0) == 0 ? code : "recipe.lifecycle." + code;
    throw EvidenceError(exit, full, "[" + full + "] " + message);
}

std::string needArg(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--" + name + " is required");
    return *v;
}

int intArg(const Args& a, const std::string& name) {
    const std::string s = needArg(a, name);
    if (s.empty() || s.size() > 3 || !std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; }))
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--" + name + " must be an integer 1..999");
    return std::stoi(s);
}

mg::Json readJsonFile(const fs::path& p, const std::string& what) {
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + what + " " + pathToUtf8(p));
    auto doc = mg::Json::parseStrict(*bytes);
    if (!doc.ok()) throw EvidenceError(kExitParse, "evidence.parse", what + " " + pathToUtf8(p) + " is not valid JSON: " + doc.error().message);
    return doc.value();
}

void writeNew(const fs::path& p, const std::string& text) {
    std::error_code ec;
    if (fs::exists(p, ec)) refuse("exists", pathToUtf8(p) + " already exists; outputs are never overwritten");
    if (!atomicWrite(p, text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
}

// The evidence summary of a run folder: index rows checked (escape first, then presence, size and sha256), attempts
// terminal, compose manifests parsed, their MIDI files re-read into per-track note facts.
mg::gen::Evidence readEvidence(const fs::path& dir) {
    mg::gen::Evidence ev;
    const fs::path indexFile = dir / "index.csv";
    const auto rows = rec::readIndex(indexFile);
    for (const auto& r : rows)
        if (rec::escapesRoot(r.path))
            throw EvidenceError(kExitRefused, "evidence.kit.path_escape",
                                "[evidence.kit.path_escape] index.csv line " + std::to_string(r.line) + ": '" + r.path + "' escapes the run folder");
    ev.indexRows = static_cast<std::int64_t>(rows.size());
    if (const auto ib = readBytes(indexFile)) ev.indexSha256 = sha256(*ib);
    ev.listingSha256 = rec::listingSha256(dir);
    const rec::Ledger L = rec::readLedger(dir);
    for (const auto& at : L.attempts)
        if (!at.terminal) ev.attemptsComplete = false;
    if (L.invalidLines.size() > 0) ev.attemptsComplete = false;
    std::map<std::string, std::string> shaByPath;
    for (const auto& r : rows) {
        const fs::path p = dir / pathFromUtf8(r.path);
        const auto bytes = readBytes(p);
        if (!bytes) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "missing: " + r.path;
            continue;
        }
        const std::string sha = sha256(*bytes);
        if (static_cast<std::int64_t>(bytes->size()) != r.bytes) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "size_mismatch: " + r.path;
            continue;
        }
        if (sha != r.sha256) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "sha256_mismatch: " + r.path;
            continue;
        }
        shaByPath[r.path] = sha;
    }
    for (const auto& r : rows) {
        if (r.path.size() < 5 || r.path.compare(r.path.size() - 5, 5, ".json") != 0 || !shaByPath.count(r.path)) continue;
        const auto bytes = readBytes(dir / pathFromUtf8(r.path));
        auto doc = mg::Json::parseStrict(*bytes);
        if (!doc.ok() || doc.value()["schema"].asString() != mg::gen::kRecipeComposeSchema) continue;
        mg::gen::EvidenceSong s;
        s.manifest = r.path;
        s.manifestSha256 = shaByPath[r.path];
        s.doc = doc.value();
        // The manifest's MIDI is the indexed .mid file whose sha256 the manifest names.
        const std::string want = s.doc["midi"]["sha256"].asString();
        for (const auto& [path, sha] : shaByPath)
            if (sha == want && path.size() > 4 && path.compare(path.size() - 4, 4, ".mid") == 0) {
                s.midi = path;
                s.midiSha256 = sha;
                break;
            }
        if (s.midi.empty()) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "manifest " + r.path + " names a MIDI sha256 that no indexed .mid file has";
            continue;
        }
        const auto midiBytes = readBytes(dir / pathFromUtf8(s.midi));
        const std::vector<std::uint8_t> v(midiBytes->begin(), midiBytes->end());
        auto smf = mg::midi::readSmf(v);
        if (!smf.ok()) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "parse_failed: " + s.midi + " (" + smf.error().code + ")";
            continue;
        }
        mg::midi::ImportReport report;
        auto comp = mg::midi::smfToComposition(smf.value(), report);
        if (!comp.ok()) {
            if (ev.integrityFinding.empty()) ev.integrityFinding = "parse_failed: " + s.midi + " (" + comp.error().code + ")";
            continue;
        }
        for (const auto& t : comp.value().tracks) {
            if (t.notes.empty()) continue;
            mg::gen::RoleNotes n;
            n.lowest = 128;
            for (const auto& note : t.notes) {
                ++n.notes;
                n.lowest = std::min(n.lowest, static_cast<int>(note.pitch));
                n.highest = std::max(n.highest, static_cast<int>(note.pitch));
            }
            auto& slot = s.tracks[t.name];
            if (slot.notes == 0) slot = n;
            else {
                slot.notes += n.notes;
                slot.lowest = std::min(slot.lowest, n.lowest);
                slot.highest = std::max(slot.highest, n.highest);
            }
        }
        ev.songs.push_back(std::move(s));
    }
    return ev;
}

// The decision's catalog: the built-in recipes, with a recipe document given by --recipe-file added (replacing a
// built-in recipe of the same id, which is how a new version is decided before it is built in).
mg::gen::RecipeCatalog decisionCatalog(const Args& a) {
    const auto& builtin = mg::gen::RecipeCatalog::builtin();
    const auto file = a.value("recipe-file");
    if (!file) return builtin;
    const mg::Json doc = readJsonFile(pathFromUtf8(*file), "recipe file");
    const auto parsed = mg::gen::parseRecipe(doc);
    if (!parsed.recipe || !parsed.findings.empty() || !mg::gen::validateRecipe(*parsed.recipe).empty())
        refuse("recipe.invalid", "the recipe file is not a valid mg.recipe/1 document (run `midigenesis recipes validate --file`)");
    std::vector<mg::gen::Recipe> all;
    for (const auto& r : builtin.recipes())
        if (r.id != parsed.recipe->id) all.push_back(r);
    all.push_back(*parsed.recipe);
    auto cat = mg::gen::RecipeCatalog::make(all, {});
    if (!cat.ok()) refuse("recipe.invalid", cat.error().message);
    return cat.value();
}

Command decideCommand() {
    Command c;
    c.name = "kit recipe-decide";
    c.summary = "MG-1069: record a recipe lifecycle decision (candidate, promote, demote, retire) from a kit run folder's evidence";
    c.schema = "mg.recipe.decision/1";
    c.usage = "--table FILE --run-dir DIR --kind K --recipe ID --version N --use-case ID --roles R1,R2 --reviewer ID --date YYYY-MM-DD --out FILE";
    c.valueOptions = {"table", "run-dir", "kind", "recipe", "version", "use-case", "roles", "reviewer", "date", "out", "grade", "pair-with",
                      "differences", "limitations", "reason", "callers", "migration", "score", "recipe-file"};
    c.flagOptions = {"delete"};
    c.run = [](const Args& a) {
        mg::gen::DecisionRequest req;
        req.hasDelete = a.flag("delete");
        req.hasScore = a.value("score").has_value();
        req.kind = needArg(a, "kind");
        req.recipe = needArg(a, "recipe");
        req.version = intArg(a, "version");
        req.useCase = needArg(a, "use-case");
        {
            std::stringstream ss(needArg(a, "roles"));
            for (std::string r; std::getline(ss, r, ',');) req.roles.push_back(r);
        }
        req.reviewer = needArg(a, "reviewer");
        req.date = needArg(a, "date");
        req.grade = a.value("grade").value_or("technical");
        req.reason = a.value("reason").value_or("");
        req.differences = a.value("differences").value_or("");
        req.limitations = a.value("limitations").value_or("");
        req.generator = std::string("midigenesis ") + MIDIGENESIS_VERSION;
        if (const auto p = a.value("pair-with")) {
            const auto at = p->find('@');
            if (at == std::string::npos || at == 0 || at + 1 >= p->size() ||
                !std::all_of(p->begin() + static_cast<std::ptrdiff_t>(at) + 1, p->end(), [](char ch) { return ch >= '0' && ch <= '9'; }) ||
                p->size() - at - 1 > 3)
                throw EvidenceError(kExitUsage, "evidence.usage.argument", "--pair-with must be ID@VERSION");
            req.pairWith = std::make_pair(p->substr(0, at), std::stoi(p->substr(at + 1)));
        }
        const fs::path tablePath = pathFromUtf8(needArg(a, "table"));
        const fs::path outPath = pathFromUtf8(needArg(a, "out"));
        const fs::path runDir = pathFromUtf8(needArg(a, "run-dir"));
        const auto cat = decisionCatalog(a);
        if (const auto f = a.value("callers")) {
            req.callers = readJsonFile(pathFromUtf8(*f), "caller map");
            req.callersFile = pathFromUtf8(*f).filename().generic_string();
            req.callersSha256 = *fileSha256(pathFromUtf8(*f));
        }
        if (const auto f = a.value("migration")) {
            auto m = mg::gen::parseMigrationApproval(readJsonFile(pathFromUtf8(*f), "migration approval"), cat);
            if (!m.ok()) refuse(m.error().code, m.error().message);
            req.migration = m.value();
            req.migrationFile = pathFromUtf8(*f).filename().generic_string();
            req.migrationSha256 = *fileSha256(pathFromUtf8(*f));
        }
        // The table: missing = empty; its sha256 is re-checked before the replace.
        std::error_code ec;
        const bool hadTable = fs::exists(tablePath, ec);
        std::string tableSha;
        mg::gen::LifecycleTable table;
        if (hadTable) {
            const auto bytes = readBytes(tablePath);
            if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the table " + pathToUtf8(tablePath));
            tableSha = sha256(*bytes);
            auto doc = mg::Json::parseStrict(*bytes);
            if (!doc.ok()) refuse("bad_table", "the table is not valid JSON: " + doc.error().message);
            auto t = mg::gen::parseLifecycleTable(doc.value());
            if (!t.ok()) refuse(t.error().code, t.error().message);
            table = t.value();
        }
        if (fs::exists(outPath, ec)) refuse("exists", pathToUtf8(outPath) + " already exists; decision records are never overwritten");
        const mg::gen::Evidence ev = readEvidence(runDir);
        const std::string recordName = outPath.filename().generic_string();
        auto outcome = mg::gen::decide(table, cat, ev, req, recordName);
        if (!outcome.ok()) refuse(outcome.error().code, outcome.error().message);
        auto result = outcome.value();
        // Re-check the table before anything is written.
        const bool hasNow = fs::exists(tablePath, ec);
        const std::string nowSha = hasNow ? sha256(readBytes(tablePath).value_or("")) : std::string();
        if (hasNow != hadTable || nowSha != tableSha) refuse("table_changed", "the table changed while the decision was prepared; run it again");
        const std::string recordText = result.record.dump(2) + "\n";
        writeNew(outPath, recordText);
        const std::string recordSha = sha256(recordText);
        for (auto& e : result.table.entries)
            if (e.recipe == req.recipe && e.version == req.version && e.useCase == req.useCase) e.decisionSha256 = recordSha;
        const std::string tableText = mg::gen::lifecycleTableToJson(result.table).dump(2) + "\n";
        if (!atomicWrite(tablePath, tableText))
            throw EvidenceError(kExitIo, "evidence.io.write",
                                "cannot replace the table " + pathToUtf8(tablePath) + "; the table is unchanged and the record " + pathToUtf8(outPath) +
                                    " is an orphan");
        mg::Json r = mg::Json::object();
        r["kind"] = mg::Json(result.kind);
        r["recipe"] = mg::Json(req.recipe);
        r["version"] = mg::Json(req.version);
        r["use_case"] = mg::Json(req.useCase);
        r["status"] = result.record["status"];
        r["grade"] = result.record["grade"];
        r["songs"] = result.record["run"]["songs"];
        r["record"] = mg::Json(recordName);
        r["record_sha256"] = mg::Json(recordSha);
        Outcome o = Outcome::ok(r);
        o.text = "decision " + result.kind + " " + req.recipe + "@" + std::to_string(req.version) + " use_case=" + req.useCase +
                 " status=" + result.record["status"].asString() + " grade=" + result.record["grade"].asString() +
                 " songs=" + result.record["run"]["songs"].dump() + " record=" + recordName + "\n";
        return o;
    };
    return c;
}

Command callersCommand() {
    Command c;
    c.name = "kit recipe-callers";
    c.summary = "MG-1069: list the manifests and projects under a folder that reference a recipe version (caller map)";
    c.schema = "mg.recipe.callers/1";
    c.usage = "--root DIR --recipe ID --version N --out FILE";
    c.valueOptions = {"root", "recipe", "version", "out"};
    c.run = [](const Args& a) {
        const fs::path root = pathFromUtf8(needArg(a, "root"));
        const std::string recipe = needArg(a, "recipe");
        const int version = intArg(a, "version");
        const fs::path outPath = pathFromUtf8(needArg(a, "out"));
        std::error_code ec;
        if (!fs::is_directory(root, ec)) throw EvidenceError(kExitIo, "evidence.io.read", "--root " + pathToUtf8(root) + " is not a folder");
        if (fs::exists(outPath, ec)) refuse("exists", pathToUtf8(outPath) + " already exists; caller maps are never overwritten");
        std::vector<std::string> files;
        for (fs::recursive_directory_iterator it(root, fs::directory_options::none, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->is_symlink(ec)) {
                if (it->is_directory(ec)) it.disable_recursion_pending();
                continue;
            }
            if (!it->is_regular_file(ec)) continue;
            const std::string ext = it->path().extension().generic_string();
            if (ext != ".json" && ext != ".mgproj") continue;
            files.push_back(relativeUtf8(it->path(), root));
            if (files.size() > 10000) refuse("bad_request", "more than 10000 files under --root");
        }
        std::sort(files.begin(), files.end());
        mg::Json callers = mg::Json::array();
        for (const auto& f : files) {
            const fs::path p = root / pathFromUtf8(f);
            if (fs::file_size(p, ec) > 8u * 1024u * 1024u) continue;
            const auto bytes = readBytes(p);
            if (!bytes) continue;
            auto doc = mg::Json::parseStrict(*bytes);
            std::string kind;
            if (!doc.ok() || !mg::gen::fileReferencesRecipe(doc.value(), recipe, version, &kind)) continue;
            mg::Json e = mg::Json::object();
            e["path"] = mg::Json(f);
            e["sha256"] = mg::Json(sha256(*bytes));
            e["kind"] = mg::Json(kind);
            callers.push(std::move(e));
        }
        mg::Json doc = mg::Json::object();
        doc["schema"] = mg::Json(mg::gen::kCallersSchema);
        doc["recipe"] = mg::Json(recipe);
        doc["version"] = mg::Json(version);
        doc["root_listing_sha256"] = mg::Json(rec::listingSha256(root));
        doc["scanned"] = mg::Json(static_cast<std::int64_t>(files.size()));
        const std::int64_t n = static_cast<std::int64_t>(callers.size());
        doc["callers"] = std::move(callers);
        writeNew(outPath, doc.dump(2) + "\n");
        Outcome o = Outcome::ok(doc);
        o.text = "callers " + recipe + "@" + std::to_string(version) + " scanned=" + std::to_string(files.size()) + " callers=" + std::to_string(n) + "\n";
        return o;
    };
    return c;
}

}  // namespace

std::vector<Command> recipeCommands() { return {decideCommand(), callersCommand()}; }

}  // namespace mgevidence::kit::recipes
