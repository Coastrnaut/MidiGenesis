// MG-684: checks of the machine-readable studio command catalog. One Qt-free program (mg_core_tests runner),
// six modes, one named test each:
//   r6_studio_catalog_check schema      <studio-catalog.schema.json> <fixture-song> <scratch dir>   core.r6_studio_catalog_schema
//   r6_studio_catalog_check help_json   <midigenesis_ws> <midigenesis_studio_core> <work dir>        cli.r6_studio_help_json
//   r6_studio_catalog_check docs        <tests/resources/generated/reference/cli/command-catalog.md> [--write]                      governance.r6_studio_catalog_docs
//   r6_studio_catalog_check covers      <repo root> <planted dir> [--report FILE]                    governance.r6_studio_catalog_covers_entries
//   r6_studio_catalog_check practice <midigenesis_ws> <song> <work dir>             cli.practice_run_studio (MG-5008)
//   r6_studio_catalog_check sufficiency <midigenesis_ws> <midigenesis_studio_core> <song> <work dir> cli.r6_studio_catalog_sufficiency
//   r6_studio_catalog_check cli_reference <tests/resources/generated/reference/cli/cli-reference.md> [--write]
//                                       (MG-916: the current studio CLI reference; governance.r6_studio_cli_reference).
//                                       A file named cli.md gets the evidence pack's text (evidence.py bytes); --write
//                                       refuses a frozen path (tests/governance/frozen/frozen-paths.tsv): frozen.write_refused
// Prints "r6_studio_catalog_check: OK <mode>" on success. Offline: the only processes started are the two studio hosts
// (help_json, sufficiency); no network, no provider, 0 USD. Paths are never written into reports.
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/schema_validator.h"
#include "studio_catalog.h"
#include "../case_tally.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(x, msg)                                                                                            \
    do {                                                                                                          \
        if (!(x)) {                                                                                               \
            ++g_failures;                                                                                         \
            std::printf("r6_studio_catalog_check: FAIL %s [%s] (line %d)\n", #x, std::string(msg).c_str(), __LINE__); \
        }                                                                                                         \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string noCr(std::string s) {
    std::string o;
    o.reserve(s.size());
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}

bool writeFile(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary);
    out << text;
    return static_cast<bool>(out);
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text) {
        if (c == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::istringstream ss(s);
    for (std::string x; ss >> x;) w.push_back(x);
    return w;
}

// ---------------- in-process studio ----------------
struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
};

st::Host memoryHost() {
    st::Host h;
    h.program = "r6_studio_catalog_check";
    return h;
}

RunOut runStudio(const std::vector<std::string>& args, const st::Registry& reg = st::builtinRegistry()) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, memoryHost(), out, err, in, reg);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

// ---------------- processes (help_json, sufficiency) ----------------
std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"') o += "\\\"";
        else o += c;
    }
    return o + "\"";
}

struct Proc {
    int exit = -1;
    std::string out;
    Json env;
    bool parsed = false;
};

Proc runProc(const std::string& exe, const std::vector<std::string>& args) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    Proc r;
#ifdef _WIN32
    // cmd /c strips the outer quotes of a line that starts with a quote: wrap once more. stderr is discarded.
    FILE* p = _popen(("\"" + cmd + " 2>NUL\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>/dev/null").c_str(), "r");
#endif
    if (!p) return r;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int s = pclose(p);
    r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

bool validAgainst(const Json& schema, const Json& value, std::string* why = nullptr) {
    auto issues = mg::mcp::validate(schema, value);
    if (!issues.empty() && why) *why = issues[0].path + ": " + issues[0].message;
    return issues.empty();
}

// ---------------- planted registries ----------------
st::CommandRow completeRow(const std::string& name) {
    st::CommandRow r;
    r.name = name;
    r.summary = "planted command";
    r.exitCodes = {0, 1, 2};
    r.handler = [](st::Invocation&) { return mg::Result<Json>(Json::object()); };
    Json p = Json::object();
    p["type"] = "object";
    p["properties"] = Json::object();
    p["additionalProperties"] = false;
    r.catalog.params = p;
    Json o = Json::object();
    o["type"] = "object";
    r.catalog.output = o;
    r.catalog.sideEffect = "read";
    std::vector<std::string> args = {"studio"};
    for (const auto& w : words(name)) args.push_back(w);
    args.insert(args.end(), {"--input", "{song}", "--json"});
    r.catalog.examples = {{args, 0, "planted example"}};
    return r;
}

st::Registry builtinPlus(const std::vector<st::CommandRow>& extra) {
    st::Registry r;
    st::addBuiltinCommands(r);
    for (const auto& e : extra) r.add(e);
    return r;
}

[[maybe_unused]] bool contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

// ---------------- mode: schema ----------------
int modeSchema(const fs::path& schemaFile, const std::string& song, const fs::path& scratch) {
    std::error_code ec;
    fs::create_directories(scratch, ec);
    const st::Registry& reg = st::builtinRegistry();
    const st::HostInfo host{"r6_studio_catalog_check", false};
    const Json cat = st::catalogJson(reg, host);

    // Story 1 sc. 1: one entry per registered row, in registration order.
    EXPECT(cat["schema"].asString() == st::kCatalogSchema, "catalog schema id");
    EXPECT(cat["command_count"].asInt(-1) == static_cast<std::int64_t>(reg.rows().size()), "command_count equals the table");
    EXPECT(cat["commands"].isArray() && cat["commands"].size() == reg.rows().size(), "one entry per row");
    EXPECT(cat["version"]["major"].asInt() == 1 && cat["version"]["minor"].asInt() == st::catalogMinor(reg), "version");
    if (cat["commands"].isArray())
        for (std::size_t i = 0; i < cat["commands"].size() && i < reg.rows().size(); ++i)
            EXPECT(cat["commands"].asArray()[i]["id"].asString() == reg.rows()[i].name, "registration order at " + std::to_string(i));

    // Story 1 sc. 2: every entry complete, exit codes from the table with 0/1/2, examples declared.
    const auto defects = st::catalogDefects(reg);
    for (const auto& d : defects) std::printf("defect: %s\n", d.c_str());
    EXPECT(defects.empty(), "builtin catalog complete");
    std::set<int> table;
    for (const auto& r : st::exitTable()) table.insert(r.code);
    if (cat["commands"].isArray())
        for (const auto& e : cat["commands"].asArray()) {
            const std::string id = e["id"].asString();
            EXPECT(e["complete"].asBool(), id + " complete");
            EXPECT(e["params_schema"].isObject() && e["output_schema"].isObject(), id + " schemas");
            mg::mcp::SchemaRules loose;
            loose.requireBounds = false;
            EXPECT(mg::mcp::checkSchema(e["params_schema"], loose).empty() && e["params_schema"]["additionalProperties"].isBool() &&
                       !e["params_schema"]["additionalProperties"].asBool(),
                   id + " params schema in subset, closed root");
            EXPECT(mg::mcp::checkSchema(e["output_schema"], loose).empty(), id + " output schema in subset");
            EXPECT(e["outcomes"].isArray(), id + " outcomes listed");
            const std::string se = e["side_effect"].asString();
            EXPECT(se == "read" || se == "propose" || se == "write" || se == "provider", id + " side effect");
            std::set<int> codes;
            for (const auto& c : e["exit_codes"].asArray()) {
                codes.insert(static_cast<int>(c["code"].asInt(-1)));
                EXPECT(table.count(static_cast<int>(c["code"].asInt(-1))) && c["key"].isString() && c["meaning"].isString(),
                       id + " exit code from the table");
            }
            EXPECT(codes.count(0) && codes.count(1) && codes.count(2), id + " declares 0, 1 and 2");
            EXPECT(e["examples"].size() >= 1, id + " has an example");
            for (const auto& x : e["examples"].asArray())
                EXPECT(codes.count(static_cast<int>(x["exit"].asInt(-1))), id + " example exit declared");
            EXPECT(e["needs"]["base_revision"].isString() && e["needs"]["consent"].isBool() && e["needs"]["budget"].isBool() &&
                       e["needs"]["persistent_store"].isBool(),
                   id + " needs");
        }
    EXPECT(cat["exit_codes"].size() == st::exitTable().size(), "full exit-code table");
    EXPECT(cat["invalid_params"]["code"].asString() == st::kInvalidParamsCode && cat["invalid_params"]["exit"].asInt() == 2,
           "invalid params code");
    EXPECT(cat["placeholders"].isArray() && cat["placeholders"].size() == 3, "placeholders");

    // Catalog document against its published schema.
    auto schemaDoc = Json::parse(readFile(schemaFile));
    EXPECT(schemaDoc.ok(), "catalog schema file parses");
    if (schemaDoc.ok()) {
        mg::mcp::SchemaRules loose;
        loose.requireBounds = false;
        const auto si = mg::mcp::checkSchema(schemaDoc.value(), loose);
        for (const auto& i : si) std::printf("schema issue %s: %s\n", i.path.c_str(), i.message.c_str());
        EXPECT(si.empty(), "catalog schema in subset");
        std::string why;
        EXPECT(validAgainst(schemaDoc.value(), cat, &why), "catalog validates: " + why);
    }

    // Story 1 sc. 3: planted rows missing one field each stay listed but incomplete, with the field named.
    struct Plant {
        std::string field;
        void (*strip)(st::CommandRow&);
    };
    const std::vector<Plant> plants = {
        {"params_schema", [](st::CommandRow& r) { r.catalog.params = Json(); }},
        {"output_schema", [](st::CommandRow& r) { r.catalog.output = Json(); }},
        {"side_effect", [](st::CommandRow& r) { r.catalog.sideEffect.clear(); }},
        {"examples", [](st::CommandRow& r) { r.catalog.examples.clear(); }},
        {"side_effect", [](st::CommandRow& r) { r.catalog.sideEffect = "maybe"; }},
        {"exit_codes", [](st::CommandRow& r) { r.exitCodes = {0, 1, 2, 11}; }},
        {"base_revision", [](st::CommandRow& r) { r.catalog.baseRevision = "sometimes"; }},
        {"examples", [](st::CommandRow& r) { r.catalog.examples[0].args.pop_back(); }},  // no --json
        {"examples", [](st::CommandRow& r) { r.catalog.examples[0].exit = 9; }},         // undeclared exit
        {"examples", [](st::CommandRow& r) { r.catalog.examples[0].args[4] = "{nowhere}"; }},
        {"params_schema", [](st::CommandRow& r) { r.catalog.params["type"] = "frobnicate"; }},
    };
    for (const auto& pl : plants) {
        st::CommandRow row = completeRow("planted cmd");
        pl.strip(row);
        const st::Registry reg2 = builtinPlus({row});
        const Json c2 = st::catalogJson(reg2, host);
        EXPECT(c2["command_count"].asInt() == static_cast<std::int64_t>(reg2.rows().size()), "planted row still listed");
        const Json& last = c2["commands"].asArray().back();
        EXPECT(!last["complete"].asBool(), "planted " + pl.field + " incomplete");
        bool named = false;
        for (const auto& m : last["missing"].asArray()) named = named || m.asString() == pl.field;
        EXPECT(named, "planted missing field named: " + pl.field);
        EXPECT(!st::catalogDefects(reg2).empty(), "defects reported for " + pl.field);
    }
    // A complete planted row is complete; a deprecation entry stays listed and counts in the minor.
    {
        st::CommandRow ok = completeRow("planted ok");
        st::CommandRow old = completeRow("planted old");
        old.catalog.deprecated = "replaced by planted ok";
        const st::Registry reg3 = builtinPlus({ok, old});
        EXPECT(st::catalogDefects(reg3).empty(), "complete planted rows");
        const Json c3 = st::catalogJson(reg3, host);
        EXPECT(c3["commands"].asArray().back()["deprecated"].asString() == "replaced by planted ok", "deprecated note listed");
        EXPECT(st::catalogMinor(reg3) == st::catalogMinor(reg) + 2, "minor grows with entries");
    }

    // FR-006: params refused against the schema before the song is opened (missing file would be exit 3).
    {
        const std::string missing = (scratch / "missing-song.mgl").generic_string();
        auto r = runStudio({"studio", "info", "--input", missing, "--json", "--params", R"({"branch":5})"});
        EXPECT(r.code == 2 && r.parsed && r.env["error"]["code"].asString() == st::kInvalidParamsCode,
               "info wrong-type param refused with studio.usage.params before opening: " + r.out);
        auto u = runStudio({"studio", "snapshot", "--input", song, "--json", "--params", R"({"colour":"red"})"});
        EXPECT(u.code == 2 && u.env["error"]["code"].asString() == st::kInvalidParamsCode, "unknown param refused");
        auto d = runStudio({"studio", "--request", (scratch / "none.json").generic_string(), "--input", song, "--json"});
        EXPECT(d.code == 3, "request file missing stays an I/O error");
        auto ok = runStudio({"studio", "info", "--input", song, "--json", "--branch", "main"});
        EXPECT(ok.code == 0, "valid params still run: " + ok.out);
        // A row without a parameter schema keeps its previous behaviour (no validation).
        st::CommandRow bare = completeRow("planted bare");
        bare.catalog = st::CatalogInfo{};
        const st::Registry reg4 = builtinPlus({bare});
        auto b = runStudio({"studio", "planted", "bare", "--input", song, "--json", "--params", R"({"anything":1})"}, reg4);
        EXPECT(b.code == 0, "row without schema is not validated");
    }
    // In-process help: the envelope carries the catalog.
    {
        auto h = runStudio({"studio", "--help", "--json"});
        EXPECT(h.code == 0 && h.parsed && h.env["command"].asString() == "help" && h.env["ok"].asBool(), "help envelope");
        EXPECT(h.env["result"].dump() == st::catalogJson(reg, st::HostInfo{"r6_studio_catalog_check", false}).dump(),
               "help result equals catalogJson");
    }
    return 0;
}

// ---------------- mode: help_json ----------------
int modeHelpJson(const std::string& ws, const std::string& core, const fs::path& work) {
    std::error_code ec;
    fs::create_directories(work, ec);
    const st::Registry& reg = st::builtinRegistry();
    struct H {
        std::string exe, program;
        bool persistent;
    };
    const std::vector<H> hosts = {{ws, "midigenesis_ws", true}, {core, "midigenesis_studio_core", false}};
    std::vector<std::string> commandsDump;
    for (const auto& h : hosts) {
        const Proc p = runProc(h.exe, {"studio", "--help", "--json"});
        EXPECT(p.exit == 0 && p.parsed, h.program + " help exits 0 with JSON");
        EXPECT(p.env["schema"].asString() == "mg.studio.cli/1" && p.env["command"].asString() == "help" && p.env["ok"].asBool(),
               h.program + " help envelope");
        const Json expected = st::catalogJson(reg, st::HostInfo{h.program, h.persistent});
        EXPECT(p.env["result"].dump() == expected.dump(), h.program + " catalog equals the registration table");
        EXPECT(p.env["result"]["command_count"].asInt() == static_cast<std::int64_t>(reg.rows().size()), h.program + " count");
        commandsDump.push_back(p.env["result"]["commands"].dump());
        if (h.persistent) writeFile(work / "help-ws.json", p.out);
        // Group filter for every group, and one command named by more words than its id.
        std::set<std::string> groups;
        for (const auto& r : reg.rows()) groups.insert(words(r.name)[0]);
        for (const auto& g : groups) {
            const Proc gp = runProc(h.exe, {"studio", g, "--help", "--json"});
            EXPECT(gp.exit == 0 && gp.parsed, h.program + " group help " + g);
            std::size_t expectedCount = 0;
            for (const auto& r : reg.rows()) expectedCount += words(r.name)[0] == g ? 1 : 0;
            EXPECT(gp.env["result"]["commands"].size() == expectedCount, h.program + " group " + g + " count");
            for (const auto& e : gp.env["result"]["commands"].asArray()) EXPECT(e["group"].asString() == g, "group member " + g);
        }
        const Proc one = runProc(h.exe, {"studio", "do", "branch.list", "--help", "--json"});
        EXPECT(one.exit == 0 && one.env["result"]["commands"].size() == 1 &&
                   one.env["result"]["commands"].asArray()[0]["id"].asString() == "do",
               h.program + " words naming one command");
        const Proc bad = runProc(h.exe, {"studio", "nosuch", "--help", "--json"});
        EXPECT(bad.exit == 2 && bad.parsed && !bad.env["ok"].asBool() && bad.env["error"]["code"].asString() == "studio.usage.unknown_command",
               h.program + " unknown word refused");
        const Proc text = runProc(h.exe, {"studio", "--help"});
        EXPECT(text.exit == 0 && text.out.find("commands:") != std::string::npos && !text.parsed, h.program + " text help unchanged");
        const Proc withSong = runProc(h.exe, {"studio", "--help", "--json", "--input", (work / "missing.mgl").generic_string()});
        EXPECT(withSong.exit == 0, h.program + " help opens no song");
    }
    EXPECT(commandsDump.size() == 2 && commandsDump[0] == commandsDump[1], "both hosts list the same command entries");
    return 0;
}

// ---------------- mode: docs ----------------
int recordedMinor(const std::string& page) {
    static const std::regex re(R"(Catalog version: mg\.studio\.catalog/1 minor ([0-9]+))");
    std::smatch m;
    if (std::regex_search(page, m, re)) return std::stoi(m[1].str());
    return -1;
}

// First differing line (1-based) or 0 when equal.
int firstDiff(const std::string& a, const std::string& b, std::string* line) {
    const auto la = splitLines(a), lb = splitLines(b);
    for (std::size_t i = 0; i < std::max(la.size(), lb.size()); ++i) {
        const std::string x = i < la.size() ? la[i] : "<end of page>";
        const std::string y = i < lb.size() ? lb[i] : "<end of page>";
        if (x != y) {
            if (line) *line = "committed: " + x + " | generated: " + y;
            return static_cast<int>(i + 1);
        }
    }
    return a == b ? 0 : static_cast<int>(la.size() + 1);
}

// Refuses a regeneration that would lower the recorded minor (a removal without a deprecation entry).
bool writeAllowed(const std::string& oldPage, const st::Registry& reg) {
    const int old = recordedMinor(oldPage);
    return old < 0 || st::catalogMinor(reg) >= old;
}

int modeDocs(const fs::path& page, bool write) {
    const st::Registry& reg = st::builtinRegistry();
    const std::string generated = st::catalogMarkdown(reg);
    const std::string committed = noCr(readFile(page));
    EXPECT(!generated.empty() && recordedMinor(generated) == st::catalogMinor(reg), "generated page records the minor");
    if (write) {
        if (!writeAllowed(committed, reg)) {
            std::printf("r6_studio_catalog_check: FAIL refused: the page records catalog minor %d but the catalog has %d; "
                        "keep a deprecation entry for every removed command\n",
                        recordedMinor(committed), st::catalogMinor(reg));
            return 1;
        }
        if (!writeFile(page, generated)) {
            std::printf("r6_studio_catalog_check: FAIL cannot write the page\n");
            return 1;
        }
        std::printf("written: catalog minor %d\n", st::catalogMinor(reg));
        return 0;
    }
    std::string why;
    const int d = firstDiff(committed, generated, &why);
    EXPECT(d == 0, "tests/resources/generated/reference/cli/command-catalog.md is stale at line " + std::to_string(d) + " (" + why +
                       "); regenerate: mg_core_tests r6_studio_catalog_check docs tests/resources/generated/reference/cli/command-catalog.md --write");
    // Planted: a command added after the page was generated makes the page stale.
    const st::Registry grown = builtinPlus({completeRow("planted added")});
    EXPECT(firstDiff(generated, st::catalogMarkdown(grown), nullptr) != 0, "planted stale page detected");
    EXPECT(recordedMinor(st::catalogMarkdown(grown)) == st::catalogMinor(reg) + 1, "minor grows after an addition");
    // Planted: a page recording a higher minor (a command removed without deprecation) refuses regeneration.
    std::string higher = generated;
    const std::string from = "minor " + std::to_string(st::catalogMinor(reg));
    const auto pos = higher.find(from);
    EXPECT(pos != std::string::npos, "version line present");
    if (pos != std::string::npos) higher.replace(pos, from.size(), "minor " + std::to_string(st::catalogMinor(reg) + 1));
    EXPECT(!writeAllowed(higher, reg), "lower minor refused");
    EXPECT(writeAllowed(generated, grown), "higher minor allowed");
    return 0;
}

// ---------------- mode: cli_reference (MG-916) ----------------
// Frozen files (tests/governance/frozen/frozen-paths.tsv, found by walking up from the target): the repository
// path of `file` when it is listed, else empty.
std::string frozenPath(const fs::path& file) {
    std::error_code ec;
    const fs::path abs = fs::weakly_canonical(fs::absolute(file, ec), ec);
    for (fs::path dir = abs.parent_path(); !dir.empty(); dir = dir.parent_path()) {
        const fs::path list = dir / "tests" / "governance" / "frozen" / "frozen-paths.tsv";
        if (fs::is_regular_file(list, ec)) {
            const std::string rel = fs::relative(abs, dir, ec).generic_string();
            std::istringstream in(readFile(list));
            for (std::string line; std::getline(in, line);) {
                if (line.empty() || line[0] == '#') continue;
                if (line.substr(0, line.find('\t')) == rel) return rel;
            }
            return "";
        }
        if (dir == dir.parent_path()) break;
    }
    return "";
}

// The catalog midigenesis_ws answers (catalogJson for that host, as help_json proves) and the field names of the
// in-process `studio --help --json` envelope: the inputs of evidence.py render_cli_reference.
int modeCliReference(const fs::path& file, bool write) {
    const RunOut help = runStudio({"studio", "--help", "--json"});
    EXPECT(help.code == 0 && help.parsed && help.env.isObject(), "in-process studio --help --json");
    if (!help.parsed || !help.env.isObject()) return 1;
    std::vector<std::string> fields;
    for (const auto& [k, v] : help.env.asObject()) fields.push_back(k);
    const bool live = file.filename() != "cli.md";
    const std::string text = st::cliReferenceMarkdown(st::catalogJson(st::builtinRegistry(), st::HostInfo{"midigenesis_ws", true}), fields, live);
    if (write) {
        if (const std::string frozen = frozenPath(file); !frozen.empty()) {
            std::printf("r6_studio_catalog_check: FAIL frozen.write_refused: %s is a frozen file (tests/governance/frozen/frozen-paths.tsv)\n",
                        frozen.c_str());
            return 1;
        }
        if (!writeFile(file, text)) {
            std::printf("r6_studio_catalog_check: FAIL cannot write cli.md\n");
            return 1;
        }
        std::printf("written: cli.md (%zu bytes)\n", text.size());
        return 0;
    }
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) {
        std::printf("r6_studio_catalog_check: FAIL stale cli.md is missing; regenerate: mg_core_tests r6_studio_catalog_check "
                    "cli_reference tests/resources/generated/reference/cli/cli-reference.md --write\n");
        return 1;
    }
    std::string why;
    const int d = firstDiff(noCr(readFile(file)), text, &why);
    if (d != 0) {
        std::printf("r6_studio_catalog_check: FAIL stale cli.md differs from a fresh rendering at line %d (%s); regenerate: "
                    "mg_core_tests r6_studio_catalog_check cli_reference tests/resources/generated/reference/cli/cli-reference.md --write\n",
                    d, why.c_str());
        return 1;
    }
    return 0;
}

// ---------------- mode: covers ----------------
const std::set<std::string>& legacyMidigenesis() {
    // The commands the `midigenesis` executable has (src/cli/main.cpp); it gains no new command in the Paper v2 plan.
    static const std::set<std::string> s = {"generate", "validate",    "analyze",    "render",  "export",  "av",       "midi-export",
                                            "batch",    "campaign",    "reproduce",  "catalog", "presets", "aliases",  "strategies",
                                            "preview",  "pipeline",    "mgl",        "judge",   "adherence", "listen"};
    return s;
}

struct Ref {
    std::string source;  // E07 or R6-061/plan
    std::string kind;    // studio | legacy
    std::vector<std::string> words;
    std::vector<std::string> owners;
    std::string cls;     // registered | planned: ... | DEFECT ...
    std::string key() const {
        std::string k = source + " " + kind;
        for (const auto& w : words) k += " " + w;
        return k;
    }
};

// Separates a span from the explicit owner written after it (see codeSpans).
const std::string kOwnerMark = "\x1f";

std::vector<std::string> codeSpans(const std::vector<std::string>& lines) {
    std::vector<std::string> spans;
    for (const auto& l : lines) {
        if (l.rfind("```", 0) == 0) continue;
        std::size_t i = 0;
        while (true) {
            const auto a = l.find('`', i);
            if (a == std::string::npos) break;
            const auto b = l.find('`', a + 1);
            if (b == std::string::npos) break;
            std::string span = l.substr(a + 1, b - a - 1);
            // An explicit owner right after the span, `studio x` (R6-NNN), names the feature that adds the command
            // when that is not the section's own feature; classify() adds it to the owners of this span only.
            static const std::regex ownerNote(R"(^ \((R6-[0-9]+)\))");
            std::smatch om;
            const std::string after = l.substr(b + 1);
            if (std::regex_search(after, om, ownerNote)) span += kOwnerMark + om[1].str();
            spans.push_back(span);
            i = b + 1;
        }
    }
    return spans;
}

// Expands the command words of a studio span; empty when the span names no command.
std::vector<std::vector<std::string>> studioWords(const std::string& span) {
    static const std::vector<std::string> prefixes = {"studio ", "midigenesis_ws studio ", "midigenesis_studio_core studio "};
    static const std::regex tok(R"(^[a-z][a-z0-9._-]*(\|[a-z][a-z0-9._-]*)*$)");
    std::string rest;
    bool hit = false;
    for (const auto& p : prefixes)
        if (span.rfind(p, 0) == 0) {
            rest = span.substr(p.size());
            hit = true;
            break;
        }
    if (!hit) return {};
    std::vector<std::vector<std::string>> out = {{}};
    for (const auto& t : words(rest)) {
        if (!std::regex_match(t, tok)) break;
        std::vector<std::string> alts;
        std::string cur;
        for (char c : t) {
            if (c == '|') {
                alts.push_back(cur);
                cur.clear();
            } else {
                cur += c;
            }
        }
        alts.push_back(cur);
        std::vector<std::vector<std::string>> next;
        for (const auto& o : out)
            for (const auto& a : alts) {
                auto x = o;
                x.push_back(a);
                next.push_back(x);
            }
        out = next;
    }
    if (out[0].empty()) return {};
    return out;
}

std::string legacyWord(const std::string& span) {
    static const std::regex re(R"(^midigenesis ([a-z][a-z0-9-]*)(\s|$))");
    std::smatch m;
    if (std::regex_search(span, m, re)) return m[1].str();
    return {};
}

bool isPrefix(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    if (a.size() > b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i] != b[i]) return false;
    return true;
}

struct Coverage {
    std::vector<Ref> refs;
    int entries = 0, sections = 0, planned = 0, defects = 0;
};

Coverage covers(const fs::path& experiments, const fs::path& prompts, const fs::path& ledgerFile, const fs::path& idMapFile,
                const st::Registry& reg) {
    Coverage cov;
    std::map<std::string, std::string> r6ToMg, mgState;
    if (auto m = Json::parse(readFile(idMapFile)); m.ok())
        for (const auto& f : m.value()["features"].asArray()) r6ToMg[f["r6"].asString()] = f["mg"].asString();
    if (auto l = Json::parse(readFile(ledgerFile)); l.ok())
        for (const auto& f : l.value()["features"].asArray()) mgState[f["id"].asString()] = f["state"].asString();
    std::vector<std::vector<std::string>> registered;
    for (const auto& r : reg.rows()) registered.push_back(words(r.name));

    auto classify = [&](const std::string& source, const std::vector<std::string>& owners, const std::vector<std::string>& spanList) {
        std::set<std::string> seen;
        for (const auto& marked : spanList) {
            const auto mark = marked.find(kOwnerMark);
            const std::string span = marked.substr(0, mark);
            std::vector<std::string> spanOwners = owners;
            if (mark != std::string::npos) spanOwners.push_back(marked.substr(mark + kOwnerMark.size()));
            for (const auto& w : studioWords(span)) {
                Ref ref{source, "studio", w, spanOwners, {}};
                if (!seen.insert(ref.key()).second) continue;
                bool ok = false;
                for (const auto& n : registered) ok = ok || isPrefix(n, w) || isPrefix(w, n);
                if (ok) {
                    ref.cls = "registered";
                } else {
                    std::string pending;
                    bool unknown = spanOwners.empty();
                    for (const auto& o : spanOwners) {
                        auto it = r6ToMg.find(o);
                        if (it == r6ToMg.end()) {
                            unknown = true;
                            continue;
                        }
                        auto s = mgState.find(it->second);
                        if (s == mgState.end() || s->second != "pass") pending += (pending.empty() ? "" : ",") + o;
                    }
                    if (!pending.empty()) {
                        ref.cls = "planned: " + pending;
                        ++cov.planned;
                    } else {
                        ref.cls = std::string("DEFECT not registered and ") + (unknown ? "no known pending owner" : "every owner has passed");
                        ++cov.defects;
                    }
                }
                cov.refs.push_back(ref);
            }
            const std::string lw = legacyWord(span);
            if (!lw.empty()) {
                Ref ref{source, "legacy", {lw}, spanOwners, {}};
                if (!seen.insert(ref.key()).second) continue;
                if (legacyMidigenesis().count(lw)) {
                    ref.cls = "registered";
                } else {
                    ref.cls = "DEFECT `midigenesis " + lw + "` is not a legacy midigenesis command; use a studio command";
                    ++cov.defects;
                }
                cov.refs.push_back(ref);
            }
        }
    };

    static const std::regex entryHead(R"(^## (E[0-9]+)\s*$)"), featHead(R"(^## (R6-[0-9]+)\b.*)"), r6id(R"(R6-[0-9]+)");
    // Experiment entries: `## Enn` headers found at run time; owners from the entry's Features line.
    {
        const auto lines = splitLines(readFile(experiments));
        for (std::size_t i = 0; i < lines.size(); ++i) {
            std::smatch m;
            if (!std::regex_match(lines[i], m, entryHead)) continue;
            const std::string id = m[1].str();
            std::vector<std::string> body, owners;
            std::size_t j = i + 1;
            for (; j < lines.size() && lines[j].rfind("## ", 0) != 0; ++j) {
                body.push_back(lines[j]);
                if (lines[j].find("**Features**") != std::string::npos)
                    for (std::sregex_iterator it(lines[j].begin(), lines[j].end(), r6id), end; it != end; ++it) owners.push_back(it->str());
            }
            ++cov.entries;
            classify(id, owners, codeSpans(body));
            i = j - 1;
        }
    }
    // Feature instrument text: the /speckit-plan block of each `## R6-NNN` section; owner = the section.
    {
        const auto lines = splitLines(readFile(prompts));
        for (std::size_t i = 0; i < lines.size(); ++i) {
            std::smatch m;
            if (!std::regex_match(lines[i], m, featHead)) continue;
            const std::string id = m[1].str();
            std::vector<std::string> block;
            std::size_t j = i + 1;
            bool inPlan = false, inFence = false;
            for (; j < lines.size() && lines[j].rfind("## ", 0) != 0; ++j) {
                if (lines[j].rfind("#### ", 0) == 0) {
                    inPlan = lines[j].rfind("#### 3. /speckit-plan", 0) == 0;
                    inFence = false;
                    continue;
                }
                if (!inPlan) continue;
                if (lines[j].rfind("```", 0) == 0) {
                    if (inFence) inPlan = false;
                    inFence = !inFence;
                    continue;
                }
                if (inFence) block.push_back(lines[j]);
            }
            ++cov.sections;
            classify(id + "/plan", {id}, codeSpans(block));
            i = j - 1;
        }
    }
    return cov;
}

std::string report(const Coverage& c) {
    std::ostringstream o;
    for (const auto& r : c.refs) {
        o << r.source << " " << (r.kind == "studio" ? "studio" : "midigenesis");
        for (const auto& w : r.words) o << " " << w;
        o << ": " << r.cls << "\n";
    }
    o << "covers entries: " << c.entries << " entries, " << c.sections << " feature sections, " << c.refs.size() << " references, "
      << c.planned << " planned, " << c.defects << " defects\n";
    return o.str();
}

std::string findCls(const Coverage& c, const std::string& key) {
    for (const auto& r : c.refs)
        if (r.key() == key) return r.cls;
    return "<missing>";
}

int modeCovers(const fs::path& root, const fs::path& planted, const std::string& reportFile) {
    const st::Registry& reg = st::builtinRegistry();
    // Repository run: every frozen entry and every feature design text.
    const Coverage real = covers(root / "docs/lab/round6/experiments-r6.md", root / "docs/lab/round6/prompts.md",
                                 root / ".autonomy/ledger.json", root / "docs/lab/engineering/rounds/round6/id-map.json", reg);
    const std::string text = report(real);
    std::fputs(text.c_str(), stdout);
    if (!reportFile.empty()) writeFile(reportFile, text);
    EXPECT(real.entries > 0 && real.sections > 0, "entries and sections found");
    EXPECT(real.defects == 0, "repository references are registered or planned");
    // Planted cases P1-P5.
    const Coverage p = covers(planted / "experiments.md", planted / "prompts.md", planted / "ledger.json", planted / "id-map.json", reg);
    std::printf("planted:\n%s", report(p).c_str());
    EXPECT(p.entries == 4 && p.sections == 2, "planted entries and sections");
    EXPECT(findCls(p, "E01 studio nosuch run").rfind("DEFECT", 0) == 0, "P1 unregistered command with passed owner is a defect");
    EXPECT(findCls(p, "E02 legacy bench").rfind("DEFECT", 0) == 0, "P2 midigenesis bench is a defect");
    EXPECT(findCls(p, "E03 studio planned thing") == "planned: R6-902", "P3 pending owner is planned");
    EXPECT(findCls(p, "E04 studio info") == "registered" && findCls(p, "E04 studio do branch.list") == "registered" &&
               findCls(p, "E04 legacy analyze") == "registered" && findCls(p, "E04 studio mgl repair") == "<missing>",
           "P4 clean entry");
    EXPECT(findCls(p, "R6-901/plan studio ghost cmd").rfind("DEFECT", 0) == 0, "P5 feature design text with passed owner is a defect");
    EXPECT(findCls(p, "R6-901/plan legacy bench") == "<missing>", "specify text is not instrument text");
    EXPECT(findCls(p, "R6-902/plan studio ghost cmd") == "planned: R6-902", "pending feature design text is planned");
    EXPECT(findCls(p, "E03 studio alt one") == "planned: R6-902" && findCls(p, "E03 studio alt two") == "planned: R6-902",
           "alternatives expand");
    EXPECT(findCls(p, "R6-901/plan studio later cmd") == "planned: R6-902",
           "P6 an explicit (R6-NNN) owner after the span counts when the section's own feature has passed");
    EXPECT(p.defects == 3, "planted defects 3");
    return 0;
}

// ---------------- mode: sufficiency ----------------
Json dummyFor(const Json& s) {
    if (s["enum"].isArray() && s["enum"].size() > 0) return s["enum"].asArray()[0];
    const std::string t = s["type"].asString();
    if (t == "string") {
        const auto min = s["minLength"].asInt(0);
        return Json(std::string(static_cast<std::size_t>(min > 1 ? min : 1), 'x'));
    }
    if (t == "integer" || t == "number") return Json(s["minimum"].isNumber() ? s["minimum"].asInt() : 1);
    if (t == "boolean") return Json(true);
    if (t == "array") return Json::array();
    if (t == "null") return Json();
    return Json::object();
}

Json wrongFor(const Json& s) {
    const std::string t = s["type"].asString();
    if (t == "string") return Json(5);
    return Json("x");
}

Json minimalParams(const Json& schema) {
    Json p = Json::object();
    for (const auto& r : schema["required"].asArray()) p[r.asString()] = dummyFor(schema["properties"][r.asString()]);
    return p;
}

std::string fill(const std::string& a, const std::map<std::string, std::string>& ph) {
    std::string s = a;
    for (const auto& [k, v] : ph)
        for (std::size_t pos; (pos = s.find(k)) != std::string::npos;) s.replace(pos, k.size(), v);
    return s;
}

// The cases the catalog requires, counted from the catalog alone (MG-3821), apart from the loop that plans them.
struct RequiredCases {
    long long examples = 0, invalidInputs = 0, ablations = 0;
};
RequiredCases requiredCases(const Json& catalog) {
    RequiredCases r;
    for (const auto& e : catalog["commands"].asArray()) {
        r.examples += static_cast<long long>(e["examples"].size());
        const Json& schema = e["params_schema"];
        if (!schema.isObject()) continue;
        if (schema["required"].size() > 0) ++r.invalidInputs;                                           // one missing
        if (schema["properties"].isObject() && !schema["properties"].asObject().empty()) ++r.invalidInputs;  // one wrong type
        if (!e["needs"]["persistent_store"].asBool()) ++r.ablations;
    }
    return r;
}

int modeSufficiency(const std::string& ws, const std::string& core, const std::string& song, const fs::path& work) {
    const auto started = std::chrono::steady_clock::now();
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    // The client knows nothing but the catalog it reads from the CLI.
    const Proc help = runProc(ws, {"studio", "--help", "--json"});
    EXPECT(help.exit == 0 && help.parsed, "catalog readable");
    if (!help.parsed) return 0;
    const Json cat = help.env["result"];
    const std::string invalidCode = cat["invalid_params"]["code"].asString();
    const int invalidExit = static_cast<int>(cat["invalid_params"]["exit"].asInt(-1));
    std::vector<std::string> setup;
    for (const auto& p : cat["placeholders"].asArray())
        if (p["name"].asString() == "{project}")
            for (const auto& a : p["setup"].asArray()) setup.push_back(a.asString());

    // MG-1200 (FR-010..FR-012): two passes. The first walks the catalog in order and assigns every example and request
    // its number and its exN/reqN folder or file (the numbering of the old one-pass loop); the second runs the jobs on 4
    // workers, with every `keys` example on worker 0 in catalog order (they share the test key ring and its ledger);
    // results are judged afterwards in catalog order, so the counts and EXPECT lines keep their order. A `{project}`
    // project is created once from the catalog recipe into project-template and copied per example. Jobs whose
    // arguments hold nothing special to a shell start directly through mg::platform::runBounded (MG-3821: no shell between);
    // the rest ("shell examples", arguments with % ^ & | < > ! ") keep the old _popen path. Every job counts itself when it
    // has run; the counts are compared with a recount from the catalog, so a skipped case fails (case_tally.h).
    enum class Kind { Example, Invalid, Ablation };
    struct Job {
        Kind kind = Kind::Example;
        std::string exe;
        std::vector<std::string> args;
        bool needsProject = false, lane0 = false;
        fs::path projectDir;
        const Json* entry = nullptr;
        int want = 0;
        bool persistentHost = true;
        std::string label;  // invalid-input EXPECT text
        Proc result;
        int runs = 0;  // must be 1 at the end
        double seconds = 0;  // a reading: where the time goes
    };
    int exRun = 0, exOk = 0, invRun = 0, invOk = 0, ablRun = 0, ablOk = 0, coreRun = 0, coreOk = 0, coreSkipped = 0, counter = 0;
    std::vector<Job> jobs;
    auto planExample = [&](const std::string& exe, const Json& entry, const Json& ex, bool persistent) {
        bool needsProject = false;
        for (const auto& a : ex["args"].asArray()) needsProject = needsProject || a.asString().find("{project}") != std::string::npos;
        if (needsProject && !persistent) {
            ++coreSkipped;
            return;
        }
        const fs::path dir = work / ("ex" + std::to_string(++counter));
        fs::create_directories(dir / "out", ec);
        std::map<std::string, std::string> ph = {{"{song}", song}, {"{outdir}", (dir / "out").generic_string()},
                                                 {"{project}", (dir / "project").generic_string()}};
        Job j;
        j.exe = exe;
        for (const auto& a : ex["args"].asArray()) j.args.push_back(fill(a.asString(), ph));
        j.needsProject = needsProject;
        j.projectDir = dir / "project";
        j.entry = &entry;
        j.want = static_cast<int>(ex["exit"].asInt(-1));
        j.persistentHost = persistent;
        j.lane0 = entry["id"].asString().rfind("keys", 0) == 0;
        jobs.push_back(std::move(j));
    };
    auto planRequest = [&](Kind kind, const std::string& id, const Json& params, const std::string& label) {
        Json req = Json::object();
        req["schema"] = "mg.studio.cli/1";
        req["command"] = id;
        req["params"] = params;
        const fs::path f = work / ("req" + std::to_string(++counter) + ".json");
        writeFile(f, req.dump());
        Job j;
        j.kind = kind;
        j.exe = ws;
        j.args = {"studio", "--request", f.generic_string(), "--input", song, "--json"};
        j.label = label;
        j.lane0 = id.rfind("keys", 0) == 0;
        jobs.push_back(std::move(j));
    };
    std::vector<const Json*> ablationEntries;
    for (const auto& e : cat["commands"].asArray()) {
        const std::string id = e["id"].asString();
        // Examples on the persistent host, then on the Qt-free host.
        for (const auto& ex : e["examples"].asArray()) {
            planExample(ws, e, ex, true);
            planExample(core, e, ex, false);
        }
        const Json& ps = e["params_schema"];
        if (!ps.isObject()) continue;
        const Json minimal = minimalParams(ps);
        // (a) one required parameter missing.
        if (ps["required"].isArray() && ps["required"].size() > 0) {
            Json p = minimal;
            p.mutObject().erase(ps["required"].asArray()[0].asString());
            planRequest(Kind::Invalid, id, p, id + " required parameter missing -> " + invalidCode);
        }
        // (b) one parameter of a wrong type.
        if (ps["properties"].isObject() && !ps["properties"].asObject().empty()) {
            const auto& first = *ps["properties"].asObject().begin();
            Json p = minimal;
            p[first.first] = wrongFor(first.second);
            planRequest(Kind::Invalid, id, p, id + " wrong type for '" + first.first + "' -> " + invalidCode);
        }
        // Schema-only ablation (examples removed): minimal params from the schema alone; reported, not asserted.
        if (!e["needs"]["persistent_store"].asBool()) {
            planRequest(Kind::Ablation, id, minimal, "");
            ablationEntries.push_back(&e);
        }
    }

    // {project}: created once from the catalog recipe, copied per example.
    const fs::path tmpl = work / "project-template";
    bool anyProject = false;
    for (const auto& j : jobs) anyProject = anyProject || j.needsProject;
    if (anyProject) {
        std::vector<std::string> sargs;
        for (const auto& a : setup) sargs.push_back(fill(a, {{"{project}", tmpl.generic_string()}}));
        const Proc sp = runProc(ws, sargs);
        EXPECT(sp.exit == 0, "project setup from the catalog recipe");
    }

    // Shell examples: any argument with a character the shell treats specially, or one the platform runner refuses.
    auto needsShell = [](const Job& j) {
        for (const auto& a : j.args)
            if (a.find_first_of("%^&|<>!\"") != std::string::npos || !mg::platform::quoteArgument(a)) return true;
        return !mg::platform::quoteArgument(j.exe);
    };
    std::vector<std::string> shellNames;
    for (const auto& j : jobs)
        if (needsShell(j)) shellNames.push_back(j.entry ? (*j.entry)["id"].asString() : j.args[2]);
    auto runJob = [&](Job& j) {
        ++j.runs;  // one worker per job
        if (j.needsProject) {
            std::error_code e2;
            fs::copy(tmpl, j.projectDir, fs::copy_options::recursive, e2);
        }
        if (needsShell(j)) {
            j.result = runProc(j.exe, j.args);
            return;
        }
        mg::platform::BoundedOptions o;
        o.timeoutSeconds = 600.0;  // a child that hangs is stopped and its case fails
        const auto r = mg::platform::runBounded(j.exe, j.args, o);
        j.result.exit = r.kind == mg::platform::RunKind::Exited ? r.exitCode.value_or(-1) : -1;
        j.result.out = r.out;
        if (auto parsed = Json::parse(r.out); parsed.ok()) {
            j.result.env = parsed.value();
            j.result.parsed = true;
        }
    };
    std::vector<std::size_t> lane0, rest;
    for (std::size_t i = 0; i < jobs.size(); ++i) (jobs[i].lane0 ? lane0 : rest).push_back(i);
    // The requests with default parameters run whole commands and are the longest children: they start first, so that no
    // worker is left alone with one at the end. The order changes nothing else; results are judged in catalog order.
    std::stable_partition(rest.begin(), rest.end(), [&](std::size_t i) { return jobs[i].kind == Kind::Ablation; });
    std::atomic<std::size_t> next{0};
    auto timeJob = [&](Job& j) {
        const auto t0 = std::chrono::steady_clock::now();
        runJob(j);
        j.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    };
    auto worker = [&](bool first) {
        if (first)
            for (std::size_t i : lane0) timeJob(jobs[i]);
        for (std::size_t k; (k = next++) < rest.size();) timeJob(jobs[rest[k]]);
    };
    {
        std::vector<std::thread> pool;
        for (int w = 0; w < 4; ++w) pool.emplace_back(worker, w == 0);
        for (auto& t : pool) t.join();
    }
    std::printf("shell examples: %d", static_cast<int>(shellNames.size()));
    for (const auto& n : shellNames) std::printf(" [%s]", n.c_str());
    std::printf("\n");

    // Judged in catalog order.
    for (const auto& j : jobs) {
        const Proc& p = j.result;
        if (j.kind == Kind::Example) {
            int& run = j.persistentHost ? exRun : coreRun;
            int& ok = j.persistentHost ? exOk : coreOk;
            ++run;
            bool good = p.exit == j.want && p.parsed;
            std::string why;
            if (good && j.want == 0) good = p.env["ok"].asBool() && validAgainst((*j.entry)["output_schema"], p.env["result"], &why);
            if (good && j.want != 0) good = !p.env["ok"].asBool() && p.env["error"]["code"].isString();
            if (good) ++ok;
            EXPECT(good, (*j.entry)["id"].asString() + " example on " + j.exe.substr(j.exe.find_last_of("/\\") + 1) + " exit " +
                             std::to_string(p.exit) + " want " + std::to_string(j.want) + " " + why);
        } else if (j.kind == Kind::Invalid) {
            ++invRun;
            const bool good = p.exit == invalidExit && p.env["error"]["code"].asString() == invalidCode;
            invOk += good ? 1 : 0;
            EXPECT(good, j.label);
        }
    }
    {
        std::size_t a = 0;
        for (const auto& j : jobs) {
            if (j.kind != Kind::Ablation) continue;
            const Json& e = *ablationEntries[a++];
            ++ablRun;
            if (j.result.exit == 0 && j.result.env["ok"].asBool() && validAgainst(e["output_schema"], j.result.env["result"])) ++ablOk;
        }
    }
    std::printf("examples (midigenesis_ws): %d/%d\n", exOk, exRun);
    std::printf("examples (midigenesis_studio_core): %d/%d, skipped (persistent project): %d\n", coreOk, coreRun, coreSkipped);
    std::printf("invalid inputs: %d/%d\n", invOk, invRun);
    std::printf("schema-only ablation: %d/%d\n", ablOk, ablRun);
    EXPECT(exRun > 0 && exOk == exRun, "100% of examples");
    EXPECT(coreOk == coreRun, "100% of examples on the Qt-free host");
    EXPECT(invRun > 0 && invOk == invRun, "100% of invalid inputs");
    EXPECT(exRun == static_cast<int>(cat["command_count"].asInt()) || exRun >= static_cast<int>(cat["command_count"].asInt()),
           "every command has a run example");
    long long ran = 0;
    for (const auto& j : jobs) ran += j.runs == 1 ? 1 : 0;
    const RequiredCases required = requiredCases(cat);
    mg::testing::CaseTally tally;
    tally.add("examples on midigenesis_ws", required.examples, exRun);
    tally.add("examples on midigenesis_studio_core, run or skipped", required.examples, coreRun + coreSkipped);
    tally.add("invalid inputs", required.invalidInputs, invRun);
    tally.add("schema-only requests", required.ablations, ablRun);
    tally.add("child programs started once", 2 * required.examples - coreSkipped + required.invalidInputs + required.ablations, ran);
    for (const auto& p : tally.problems()) EXPECT(false, "tally: " + p);
    EXPECT(tally.noticesSkippedCase(), "tally: a skipped case would be noticed");
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started).count();
    std::printf("time: %lld s (target in a gate 90 s, a reading)\n", static_cast<long long>(seconds));
    std::vector<const Job*> slow;
    double total = 0;
    for (const Job& j : jobs) {
        slow.push_back(&j);
        total += j.seconds;
    }
    std::sort(slow.begin(), slow.end(), [](const Job* a, const Job* b) { return a->seconds > b->seconds; });
    std::printf("child programs: %d, %.0f s together; the slowest:", static_cast<int>(jobs.size()), total);
    for (std::size_t i = 0; i < slow.size() && i < 8; ++i)
        std::printf(" %s %.1f s;", slow[i]->entry ? (*slow[i]->entry)["id"].asString().c_str() : slow[i]->args[2].substr(slow[i]->args[2].find_last_of('/') + 1).c_str(), slow[i]->seconds);
    std::printf("\n");
    return 0;
}

// ---------------- mode: practice (MG-5008) ----------------
// Every file and folder below DIR with its hash.
std::map<std::string, std::string> folderState(const fs::path& dir) {
    std::map<std::string, std::string> s;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        s[fs::relative(e.path(), dir).generic_string()] = e.is_directory() ? "folder" : mg::sha256Hex(readFile(e.path()));
    return s;
}

// Every example of every command, with --dry-run, in a folder of its own that is also the working folder: no file or folder is
// made, changed or removed, the result says dry_run, and a command that only reads ends as it does without the option.
int modePractice(const std::string& ws, const std::string& song, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const Proc help = runProc(ws, {"studio", "--help", "--json"});
    EXPECT(help.exit == 0 && help.parsed, "catalog readable");
    if (!help.parsed) return 0;
    const Json cat = help.env["result"];
    const fs::path tmpl = work / "project-template";
    for (const auto& p : cat["placeholders"].asArray()) {
        if (p["name"].asString() != "{project}") continue;
        std::vector<std::string> setup;
        for (const auto& a : p["setup"].asArray()) setup.push_back(fill(a.asString(), {{"{project}", tmpl.generic_string()}}));
        EXPECT(runProc(ws, setup).exit == 0, "project setup from the catalog recipe");
    }
    struct Case {
        std::string id;
        std::vector<std::string> args;
        fs::path dir;
        bool project = false, reads = false, same = false;
        int want = 0;
        mg::platform::BoundedResult result;
        std::string changed;
    };
    std::vector<Case> cases;
    for (const auto& e : cat["commands"].asArray())
        for (const auto& ex : e["examples"].asArray()) {
            Case c;
            c.id = e["id"].asString();
            c.dir = work / ("p" + std::to_string(cases.size() + 1));
            c.reads = e["side_effect"].asString() == "read";
            c.want = static_cast<int>(ex["exit"].asInt(-1));
            bool dry = false;
            for (const auto& a : ex["args"].asArray()) {
                c.project = c.project || a.asString().find("{project}") != std::string::npos;
                dry = dry || a.asString() == "--dry-run";
                c.args.push_back(fill(a.asString(), {{"{song}", song}, {"{outdir}", (c.dir / "out").generic_string()},
                                                     {"{project}", (c.dir / "project").generic_string()}}));
            }
            if (!dry) c.args.push_back("--dry-run");
            cases.push_back(std::move(c));
        }
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> pool;
    for (int w = 0; w < 4; ++w)
        pool.emplace_back([&] {
            for (std::size_t i; (i = next++) < cases.size();) {
                Case& c = cases[i];
                std::error_code e2;
                fs::create_directories(c.dir / "out", e2);
                if (c.project) fs::copy(tmpl, c.dir / "project", fs::copy_options::recursive, e2);
                const auto before = folderState(c.dir);
                mg::platform::BoundedOptions o;
                o.timeoutSeconds = 600.0;
                o.cwd = c.dir;
                c.result = mg::platform::runBounded(ws, c.args, o);
                const auto after = folderState(c.dir);
                c.same = before == after;
                for (const auto& [name, hash] : after)
                    if (!before.count(name) || before.at(name) != hash) c.changed += " " + name;
                for (const auto& [name, hash] : before)
                    if (!after.count(name)) c.changed += " " + name + " (removed)";
            }
        });
    for (auto& t : pool) t.join();
    std::set<std::string> commands, succeeded;
    for (const auto& c : cases) {
        std::string line;
        for (const auto& a : c.args) line += " " + a;
        const int exit = c.result.kind == mg::platform::RunKind::Exited ? c.result.exitCode.value_or(-1) : -1;
        commands.insert(c.id);
        if (exit == 0) succeeded.insert(c.id);
        EXPECT(exit >= 0 && exit < 16, c.id + ": exit " + std::to_string(exit) + ":" + line);
        EXPECT(c.same, c.id + ": the practice run changed" + c.changed + ":" + line);
        if (c.reads) EXPECT(exit == c.want, c.id + ": exit " + std::to_string(exit) + " want " + std::to_string(c.want) + ":" + line);
        const auto env = Json::parse(c.result.out);
        EXPECT(env.ok() && (exit != 0 || env.value()["dry_run"].asBool()), c.id + ": the result does not say dry_run:" + line);
    }
    EXPECT(commands.size() == static_cast<std::size_t>(cat["command_count"].asInt()), "every command has a practice run");
    std::printf("practice runs: %zu of %zu commands, %zu lines, %zu commands with a run that succeeds\n", commands.size(),
                static_cast<std::size_t>(cat["command_count"].asInt()), cases.size(), succeeded.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_catalog_check, int argc, char** argv) {
    const std::vector<std::string> a(argv + 1, argv + argc);
    if (a.empty()) {
        std::printf("r6_studio_catalog_check: FAIL usage: schema|help_json|docs|covers|sufficiency|practice|cli_reference ...\n");
        return 2;
    }
    const std::string mode = a[0];
    int rc = 2;
    if (mode == "schema" && a.size() == 4) rc = modeSchema(a[1], a[2], a[3]);
    else if (mode == "help_json" && a.size() == 4) rc = modeHelpJson(a[1], a[2], a[3]);
    else if (mode == "docs" && (a.size() == 2 || (a.size() == 3 && a[2] == "--write"))) rc = modeDocs(a[1], a.size() == 3);
    else if (mode == "covers" && (a.size() == 3 || (a.size() == 5 && a[3] == "--report"))) rc = modeCovers(a[1], a[2], a.size() == 5 ? a[4] : "");
    else if (mode == "sufficiency" && a.size() == 5) rc = modeSufficiency(a[1], a[2], a[3], a[4]);
    else if (mode == "practice" && a.size() == 4) rc = modePractice(a[1], a[2], a[3]);
    else if (mode == "cli_reference" && (a.size() == 2 || (a.size() == 3 && a[2] == "--write"))) rc = modeCliReference(a[1], a.size() == 3);
    else {
        std::printf("r6_studio_catalog_check: FAIL usage for mode '%s'\n", mode.c_str());
        return 2;
    }
    if (rc != 0 || g_failures > 0) {
        std::printf("r6_studio_catalog_check: FAIL %s (%d failures)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("r6_studio_catalog_check: OK %s\n", mode.c_str());
    return 0;
}
