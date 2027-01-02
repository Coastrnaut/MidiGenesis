// midigenesis recipes (MG-1068, Round 8 F19-a): list, show, validate and compose curated recipes; status (MG-1069,
// F19-b) reads a lifecycle table and never writes it (decisions go through `mg_evidence kit recipe-decide`).
// Contract: specs/1068-mg-1068-recipes-interface-validation-cli-mcp/contracts/recipes-cli.md. Offline: never contacts a
// provider or the network, needs no key or account. Exit codes (core/exit_codes.h): 0 ok, 2 usage, 3 I/O, 4 parse,
// 5 validation / unknown id / tempo outside the recipe range, 6 composition failure.
#include <cstdio>
#include <exception>
#include <iostream>
#include <map>
#include <stdexcept>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/recipe_lifecycle.h"
#include "midigenesis/generators/recipes.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;

void writeRecipesUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis recipes list [--json]\n"
                 "  midigenesis recipes show ID [--json]\n"
                 "  midigenesis recipes validate (ID | --file RECIPE.json) [--json]\n"
                 "  midigenesis recipes compose (ID | --file RECIPE.json) [--seed N] [--tempo BPM] [--title T] [--out FILE.mid] [--manifest FILE.json]\n"
                 "  midigenesis recipes status [--table FILE.json] [--use-case NAME] [--json]\n"
                 "  Recipes are curated combinations of existing strategies (mg.recipe/1). Offline; never contacts a model.\n";
}

namespace {

int recipesUsage() {
    writeRecipesUsage(std::cout);
    return exitcode::kUsage;
}

int recipesFail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

std::string rolesList(const gen::Recipe& r) {
    std::string s;
    for (const auto& x : r.roles) s += (s.empty() ? "" : ",") + roleName(x.role);
    return s;
}

void printMigration(const std::optional<gen::RecipeMigration>& m, std::ostream& out) {
    if (m) out << "migration: " << m->from << " -> " << m->to << " (" << m->reason << ")\n";
}

struct Loaded {
    std::optional<gen::Recipe> recipe;
    std::optional<gen::RecipeMigration> migration;
    std::vector<gen::RecipeFinding> findings;  // document findings (file input)
};

// Loads ID or --file. Returns an exit code on failure (with the message printed), 0 otherwise.
int load(const cli::ParsedOptions& p, Loaded& out) {
    const bool hasFile = p.values.count("file") > 0;
    if (hasFile == (p.positional.size() == 1) || p.positional.size() > 1) return recipesFail(exitcode::kUsage, "give exactly one of ID or --file PATH");
    if (!hasFile) {
        auto r = gen::RecipeCatalog::builtin().resolve(p.positional[0]);
        if (!r) return recipesFail(exitcode::kValidation, "[" + r.error().code + "] " + r.error().message);
        out.recipe = r.value().recipe;
        out.migration = r.value().migration;
        return 0;
    }
    auto text = readText(p.values.at("file"), gen::kMaxRecipeDocumentBytes);
    if (!text) {
        const bool tooLarge = text.error().code == "io.too_large" || text.error().message.find("large") != std::string::npos;
        return recipesFail(tooLarge ? exitcode::kParse : exitcode::kIo, text.error().message);
    }
    auto json = Json::parseStrict(text.value());
    if (!json) return recipesFail(exitcode::kParse, "[" + json.error().code + "] " + json.error().message);
    auto parsed = gen::parseRecipe(json.value());
    out.findings = parsed.findings;
    if (parsed.recipe) {
        out.recipe = parsed.recipe;
        out.findings = gen::validateRecipe(*parsed.recipe);
    }
    return 0;
}

int printFindings(const std::vector<gen::RecipeFinding>& f, const gen::Recipe* r, bool json) {
    if (json) {
        Json o = Json::object();
        o["schema"] = Json("mg.recipe.validation/1");
        o["valid"] = Json(f.empty());
        o["findings"] = gen::recipeFindingsJson(f);
        std::cout << o.dump(2) << "\n";
    } else if (f.empty()) {
        std::cout << "valid " << r->id << " v" << r->version << "\n";
    } else {
        for (const auto& x : f) std::cout << "[" << x.code << "] " << x.field << ": " << x.message << "\n";
        std::cout << "invalid: " << f.size() << " findings\n";
    }
    return f.empty() ? exitcode::kOk : exitcode::kValidation;
}

int cmdList(const cli::ParsedOptions& p) {
    if (!p.positional.empty()) return recipesFail(exitcode::kUsage, "list takes no argument");
    const auto& cat = gen::RecipeCatalog::builtin();
    if (p.flags.count("json")) {
        Json o = Json::object();
        o["schema"] = Json("mg.recipe.list/1");
        Json a = Json::array();
        for (const auto& r : cat.recipes()) {
            Json x = Json::object();
            x["id"] = Json(r.id);
            x["version"] = Json(r.version);
            x["name"] = Json(r.name);
            x["use_case"] = Json(r.useCase);
            Json roles = Json::array();
            for (const auto& rr : r.roles) roles.push(Json(roleName(rr.role)));
            x["roles"] = std::move(roles);
            a.push(std::move(x));
        }
        o["recipes"] = std::move(a);
        std::cout << o.dump(2) << "\n";
        return exitcode::kOk;
    }
    for (const auto& r : cat.recipes()) std::cout << r.id << "\tv" << r.version << "\t" << r.name << "\t" << rolesList(r) << "\t" << r.useCase << "\n";
    std::cout << cat.recipes().size() << " recipes\n";
    return exitcode::kOk;
}

int cmdShow(const cli::ParsedOptions& p) {
    if (p.positional.size() != 1) return recipesFail(exitcode::kUsage, "show needs one recipe ID");
    auto r = gen::RecipeCatalog::builtin().resolve(p.positional[0]);
    if (!r) return recipesFail(exitcode::kValidation, "[" + r.error().code + "] " + r.error().message);
    const gen::Recipe& x = r.value().recipe;
    if (p.flags.count("json")) {
        printMigration(r.value().migration, std::cerr);
        std::cout << gen::recipeToJson(x).dump(2) << "\n";
        return exitcode::kOk;
    }
    printMigration(r.value().migration, std::cout);
    std::cout << x.id << "\tv" << x.version << "\t" << x.name << "\t" << rolesList(x) << "\t" << x.useCase << "\n";
    std::cout << "tempo " << num(x.tempoMin) << "/" << num(x.tempoDefault) << "/" << num(x.tempoMax) << " key "
              << theory::spellPitchClass(x.key.tonic, theory::keyPrefersFlats(x.key.tonic, x.key.scale)) << " " << x.key.scale  // MG-5358: by name
              << " meter " << x.meterNumerator << "/" << x.meterDenominator << " form " << x.form << "\n";
    for (const auto& rr : x.roles) {
        std::cout << "role " << roleName(rr.role) << " strategy=" << rr.strategy << " instrument=" << (rr.instrument.empty() ? "default" : rr.instrument)
                  << " range=" << (rr.range ? std::to_string(rr.range->low) + ".." + std::to_string(rr.range->high) : std::string("-"))
                  << " min_energy=" << num(rr.minEnergy) << "\n";
    }
    return exitcode::kOk;
}

int cmdValidate(const cli::ParsedOptions& p) {
    Loaded l;
    if (int rc = load(p, l)) return rc;
    if (!p.values.count("file")) {
        printMigration(l.migration, p.flags.count("json") ? std::cerr : std::cout);
        l.findings = gen::validateRecipe(*l.recipe);
    }
    return printFindings(l.findings, l.recipe ? &*l.recipe : nullptr, p.flags.count("json") > 0);
}

int cmdCompose(const cli::ParsedOptions& p) {
    const auto given = [&p](const char* name) { return p.values.count(name) ? p.values.at(name) : std::string(); };
    if (const auto clash = outputClash({{"--out", given("out")}, {"--manifest", given("manifest")}}, {{"the --file recipe", given("file")}}); !clash.empty())
        return recipesFail(exitcode::kUsage, clash);  // MG-4755: before anything is read
    if (const auto why = midiOverSong({"--out", given("out")}); !why.empty()) return recipesFail(exitcode::kUsage, why);  // MG-5327
    Loaded l;
    if (int rc = load(p, l)) return rc;
    printMigration(l.migration, std::cout);
    if (!l.findings.empty() || !l.recipe) return printFindings(l.findings, nullptr, false);
    gen::RecipeComposeOptions o;
    if (p.values.count("seed")) {
        const std::string& s = p.values.at("seed");
        if (s.empty() || s.size() > 20 || s.find_first_not_of("0123456789") != std::string::npos)
            return recipesFail(exitcode::kUsage, "--seed needs a non-negative whole number");
        try {
            o.seed = std::stoull(s);
        } catch (const std::exception&) {
            return recipesFail(exitcode::kUsage, "--seed is out of range");
        }
    }
    if (p.values.count("tempo")) {
        const auto tempo = readNumber("--tempo", p.values.at("tempo"));  // MG-4870
        if (!tempo.ok()) return recipesFail(exitcode::kUsage, tempo.error().message);
        o.tempo = tempo.value();
    }
    // MG-1544: a new song has the pad and bass guard (owner 2026-12-21).
    if (p.flags.count("guard-pad-bass") && p.flags.count("no-guard-pad-bass"))
        return recipesFail(exitcode::kUsage, "give --guard-pad-bass or --no-guard-pad-bass, not both");
    o.guardPadBass = p.flags.count("no-guard-pad-bass") == 0;
    if (p.values.count("one-note-riff")) {
        if (!o.guardPadBass) return recipesFail(exitcode::kUsage, "--one-note-riff needs the pad and bass guard, which is off here");
        std::stringstream roles(p.values.at("one-note-riff"));
        for (std::string name; std::getline(roles, name, ',');) {
            auto role = roleFromName(name);
            if (!role.ok()) return recipesFail(exitcode::kUsage, "--one-note-riff names an unknown role '" + name + "'");
            o.oneNoteRiff.push_back(role.value());
        }
    }
    if (p.values.count("title")) o.title = p.values.at("title");
    if (p.values.count("manifest") && !p.values.count("out")) return recipesFail(exitcode::kUsage, "--manifest needs --out");
    auto res = gen::composeRecipe(*l.recipe, o);
    if (!res) {
        const bool refused = res.error().code == "recipe.tempo_range" || res.error().code == "recipe.invalid";
        return recipesFail(refused ? exitcode::kValidation : exitcode::kExport, "[" + res.error().code + "] " + res.error().message);
    }
    const auto& c = res.value().composition;
    const gen::Recipe& r = *l.recipe;
    std::cout << "recipe " << r.id << " v" << r.version << " seed=" << o.seed << " tempo=" << num(res.value().tempo) << " bars=" << c.totalBars()
              << " tracks=" << c.tracks.size() << "\n";
    midi::SmfExportReport midiReport;
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, &midiReport));
    const Json manifest = gen::recipeComposeManifest(r, l.migration, o, res.value(), bytes);
    for (const auto& x : manifest["roles"].asArray()) {
        std::cout << "role " << x["role"].asString() << " strategy=" << x["strategy"].asString() << " notes=" << x["notes"].asInt();
        if (x["range"].isObject())
            std::cout << " range=" << x["range"]["low"].asInt() << ".." << x["range"]["high"].asInt() << " actual=" << x["lowest"].asInt() << ".."
                      << x["highest"].asInt() << " moves=" << x["range_moves"].asInt();
        std::cout << "\n";
    }
    for (const auto& f : manifest["fallbacks"].asArray()) std::cout << "fallback: " << f.asString() << "\n";
    for (const auto& repair : res.value().report.padBassRepairs) std::cout << gen::padBassRepairText(repair) << "\n";
    if (p.values.count("out")) {
        std::vector<FileToWrite> files{{p.values.at("out"), std::string(bytes.begin(), bytes.end())}};  // MG-4846: written together or not at all
        if (p.values.count("manifest")) files.push_back({p.values.at("manifest"), manifest.dump(2) + "\n"});
        if (const auto st = writeFilesTogether(files); !st) return recipesFail(exitcode::kIo, withFileNames(st.error(), files));
        std::cout << "wrote " << p.values.at("out") << "\n";
        if (p.values.count("manifest")) std::cout << "manifest " << p.values.at("manifest") << "\n";
        exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(p.values.at("out")).filename()), midiReport);  // MG-4193: after the lines about the files
    }
    return exitcode::kOk;
}

int cmdStatus(const cli::ParsedOptions& p) {
    if (!p.positional.empty()) return recipesFail(exitcode::kUsage, "recipes status takes no positional argument");
    const std::string useCase = p.values.count("use-case") ? p.values.at("use-case") : std::string();
    if (!useCase.empty() && !gen::validUseCase(useCase)) return recipesFail(exitcode::kUsage, "--use-case must match [a-z][a-z0-9_]*, 3..48");
    gen::LifecycleTable table;
    if (p.values.count("table")) {
        auto text = readText(p.values.at("table"), 64u * 1024u * 1024u);
        if (!text) return recipesFail(exitcode::kIo, text.error().message);
        auto json = Json::parseStrict(text.value());
        if (!json) return recipesFail(exitcode::kParse, "[" + json.error().code + "] " + json.error().message);
        auto t = gen::parseLifecycleTable(json.value());
        if (!t) return recipesFail(exitcode::kValidation, "[" + t.error().code + "] " + t.error().message);
        table = t.value();
    }
    const Json doc = gen::recipeStatusJson(table, gen::RecipeCatalog::builtin(), useCase);
    if (p.flags.count("json")) {
        std::cout << doc.dump(2) << "\n";
        return 0;
    }
    for (const auto& e : doc["entries"].asArray()) {
        std::cout << e["recipe"].asString() << " v" << e["version"].asInt();
        if (e["status"].asString() == "no decision") {
            std::cout << " no decision\n";
            continue;
        }
        std::string roles;
        for (const auto& r : e["roles"].asArray()) roles += (roles.empty() ? "" : ",") + r.asString();
        std::cout << " use_case=" << e["use_case"].asString() << " status=" << e["status"].asString();
        if (e["status"].asString() == "stale") std::cout << " (was " << e["stored_status"].asString() << ": " << e["reason"].asString() << ")";
        std::cout << " grade=" << e["grade"].asString() << " roles=" << roles << " label=\"" << e["label"].asString() << "\"\n";
    }
    return 0;
}

}  // namespace

int runRecipesCommand(int argc, char** argv) {
    if (argc < 3) return recipesUsage();
    const std::string sub = argv[2];
    static const std::map<std::string, cli::OptionTable> tables = {
        {"list", {{}, {"json"}}},
        {"show", {{}, {"json"}}},
        {"validate", {{"file"}, {"json"}}},
        {"compose", {{"file", "seed", "tempo", "title", "out", "manifest", "one-note-riff"}, {"guard-pad-bass", "no-guard-pad-bass"}}},
        {"status", {{"table", "use-case"}, {"json"}}},
    };
    const auto t = tables.find(sub);
    if (t == tables.end()) return sub == "--help" || sub == "help" ? recipesUsage() : recipesFail(exitcode::kUsage, "unknown recipes subcommand '" + sub + "' (list, show, validate, compose, status)");
    const auto p = cli::parseOptions(std::vector<std::string>(argv, argv + argc), 3, t->second, "recipes " + sub);
    if (!p.error.empty()) return recipesFail(exitcode::kUsage, p.error + " (run midigenesis recipes for the usage)");
    if (p.help) return recipesUsage();
    if (sub == "list") return cmdList(p);
    if (sub == "show") return cmdShow(p);
    if (sub == "validate") return cmdValidate(p);
    if (sub == "status") return cmdStatus(p);
    return cmdCompose(p);
}
