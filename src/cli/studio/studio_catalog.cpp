// Studio command catalog (MG-684, R6-062): mg.studio.catalog/1 built at run time from the registration table, its
// completeness check, the group filter, the generated documentation page and parameter validation. See studio_catalog.h.
// Qt-free and network-free: mg_core only. Run-time validation uses the mg_core JSON-Schema validator (mg::ai), a superset
// of the MCP draft 2020-12 subset; that every catalog schema stays inside the MCP subset is asserted by
// core.r6_studio_catalog_schema (the cli layer may not include midigenesis/mcp/ headers: rule cli-core-only, ADR 0006).
#include "studio_catalog.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

#include "../option_table.h"
#include "midigenesis/ai/structured.h"

namespace mg::studio {

namespace {

std::vector<std::string> wordsOf(const std::string& name) {
    std::vector<std::string> w;
    std::istringstream ss(name);
    for (std::string x; ss >> x;) w.push_back(x);
    return w;
}

const ExitRow* exitRow(int code) {
    for (const auto& r : exitTable())
        if (r.code == code) return &r;
    return nullptr;
}

Json exitRowJson(int code) {
    Json j = Json::object();
    j["code"] = code;
    const ExitRow* r = exitRow(code);
    j["key"] = r ? std::string(r->key) : std::string("unknown");
    j["meaning"] = r ? std::string(r->meaning) : std::string("not in the studio exit-code table");
    return j;
}

std::vector<int> declaredCodes(const CommandRow& row) {
    std::set<int> s(row.exitCodes.begin(), row.exitCodes.end());
    return {s.begin(), s.end()};
}

struct Placeholder {
    const char* name;
    const char* meaning;
    std::vector<std::string> setup;  // arguments for the persistent host (empty: none)
};

const std::vector<Placeholder>& placeholders() {
    static const std::vector<Placeholder> p = {
        {"{song}", "an existing song file: .mgl, MGL plan .json, .mid, .midi or .mgproj", {}},
        {"{outdir}", "an existing empty folder outside any song workspace (outputs are written there)", {}},
        {"{project}",
         "a song workspace folder; create it first with the setup arguments (midigenesis_ws only; hosts without a persistent "
         "store cannot run such examples)",
         {"create", "{project}", "--title", "catalog example"}},
    };
    return p;
}

// A placeholder is {identifier} (lower-case letters, digits, '_'); any other brace is literal text, such as the JSON
// object of a --params example (MG-899..902: `studio stats` examples carry inline JSON params).
bool placeholderAt(const std::string& arg, std::size_t a) {
    std::size_t i = a + 1;
    while (i < arg.size() && (std::islower(static_cast<unsigned char>(arg[i])) || std::isdigit(static_cast<unsigned char>(arg[i])) || arg[i] == '_'))
        ++i;
    return i > a + 1 && i < arg.size() && arg[i] == '}';
}

bool knownPlaceholders(const std::string& arg) {
    for (std::size_t a = arg.find('{'); a != std::string::npos; a = arg.find('{', a + 1)) {
        if (!placeholderAt(arg, a)) continue;
        const auto b = arg.find('}', a);
        const std::string name = arg.substr(a, b - a + 1);
        bool ok = false;
        for (const auto& p : placeholders()) ok = ok || name == p.name;
        if (!ok) return false;
    }
    return true;
}

// Parameter schemas: the validator subset, an object root that refuses unknown parameters (additionalProperties false);
// nested objects may stay open (for example the workspace command params of `do`).
bool paramsSchemaOk(const Json& s) {
    return s.isObject() && s["type"].asString() == "object" && s["additionalProperties"].isBool() && !s["additionalProperties"].asBool();
}

bool outputSchemaOk(const Json& s) { return s.isObject() && s["type"].isString(); }

Json entryJson(const CommandRow& row) {
    const CatalogInfo& c = row.catalog;
    Json e = Json::object();
    e["id"] = row.name;
    Json w = Json::array();
    const auto words = wordsOf(row.name);
    for (const auto& x : words) w.push(x);
    e["words"] = w;
    e["group"] = words.empty() ? std::string() : words[0];
    e["summary"] = row.summary;
    e["params_schema"] = c.params;
    e["output_schema"] = c.output;
    Json outcomes = Json::array();
    for (const auto& o : c.outcomes) outcomes.push(o);
    e["outcomes"] = outcomes;
    e["side_effect"] = c.sideEffect;
    Json needs = Json::object();
    needs["consent"] = c.needsConsent;
    needs["budget"] = c.needsBudget;
    needs["base_revision"] = c.baseRevision;
    needs["persistent_store"] = row.needsPersistentStore;
    e["needs"] = needs;
    Json codes = Json::array();
    for (int code : declaredCodes(row)) codes.push(exitRowJson(code));
    e["exit_codes"] = codes;
    Json examples = Json::array();
    for (const auto& x : c.examples) {
        Json ex = Json::object();
        Json args = Json::array();
        for (const auto& a : x.args) args.push(a);
        ex["args"] = args;
        ex["exit"] = x.exit;
        ex["description"] = x.description;
        examples.push(ex);
    }
    e["examples"] = examples;
    if (!c.deprecated.empty()) e["deprecated"] = c.deprecated;
    const auto problems = entryProblems(row);
    e["complete"] = problems.empty();
    Json missing = Json::array();
    for (const auto& p : problems) missing.push(p);
    e["missing"] = missing;
    return e;
}

Json catalogOf(const Registry& registry, const HostInfo& host, const std::vector<const CommandRow*>& rows) {
    Json j = Json::object();
    j["schema"] = kCatalogSchema;
    Json v = Json::object();
    v["major"] = 1;
    v["minor"] = catalogMinor(registry);
    j["version"] = v;
    Json h = Json::object();
    h["program"] = host.program;
    h["persistent_store"] = host.persistentStore;
    j["host"] = h;
    Json codes = Json::array();
    for (const auto& r : exitTable()) codes.push(exitRowJson(r.code));
    j["exit_codes"] = codes;
    Json ph = Json::array();
    for (const auto& p : placeholders()) {
        Json x = Json::object();
        x["name"] = p.name;
        x["meaning"] = p.meaning;
        if (!p.setup.empty()) {
            Json s = Json::array();
            for (const auto& a : p.setup) s.push(a);
            x["setup"] = s;
            x["setup_host"] = "midigenesis_ws";
        }
        ph.push(x);
    }
    j["placeholders"] = ph;
    Json inv = Json::object();
    inv["code"] = kInvalidParamsCode;
    inv["exit"] = static_cast<int>(kExitUsage);
    j["invalid_params"] = inv;
    Json cmds = Json::array();
    for (const CommandRow* r : rows) cmds.push(entryJson(*r));
    j["command_count"] = static_cast<std::uint64_t>(rows.size());
    j["commands"] = cmds;
    return j;
}

}  // namespace

int catalogMinor(const Registry& registry) { return static_cast<int>(registry.rows().size()); }

std::vector<std::string> entryProblems(const CommandRow& row) {
    std::vector<std::string> out;
    auto add = [&](const std::string& f) {
        for (const auto& x : out)
            if (x == f) return;
        out.push_back(f);
    };
    const CatalogInfo& c = row.catalog;
    if (row.summary.empty()) add("summary");
    if (!paramsSchemaOk(c.params)) add("params_schema");
    if (!outputSchemaOk(c.output)) add("output_schema");
    if (c.sideEffect != "read" && c.sideEffect != "propose" && c.sideEffect != "write" && c.sideEffect != "provider") add("side_effect");
    if (c.baseRevision != "none" && c.baseRevision != "optional" && c.baseRevision != "required") add("base_revision");
    for (const auto& o : c.outcomes)
        if (o.empty()) add("outcomes");
    const auto codes = declaredCodes(row);
    std::set<int> codeSet(codes.begin(), codes.end());
    bool codesOk = codeSet.count(kExitOk) && codeSet.count(kExitInternal) && codeSet.count(kExitUsage);
    for (int code : codes) codesOk = codesOk && inExitTable(code);
    if (!codesOk) add("exit_codes");
    if (c.examples.empty()) add("examples");
    const auto words = wordsOf(row.name);
    for (const auto& x : c.examples) {
        bool ok = x.args.size() > words.size() && x.args[0] == "studio" && codeSet.count(x.exit) && !x.description.empty();
        for (std::size_t i = 0; ok && i < words.size(); ++i) ok = x.args[i + 1] == words[i];
        bool json = false;
        for (const auto& a : x.args) {
            json = json || a == "--json";
            ok = ok && knownPlaceholders(a);
        }
        if (!ok || !json) add("examples");
    }
    return out;
}

std::vector<std::string> catalogDefects(const Registry& registry) {
    std::vector<std::string> out;
    for (const auto& r : registry.rows())
        for (const auto& p : entryProblems(r)) out.push_back(r.name + ": " + p + " missing or invalid");
    return out;
}

Json catalogJson(const Registry& registry, const HostInfo& host) {
    std::vector<const CommandRow*> rows;
    for (const auto& r : registry.rows()) rows.push_back(&r);
    return catalogOf(registry, host, rows);
}

Result<Json> catalogForWords(const Registry& registry, const HostInfo& host, const std::vector<std::string>& words) {
    std::vector<const CommandRow*> rows;
    for (const auto& r : registry.rows()) {
        const auto w = wordsOf(r.name);
        bool prefix = words.size() <= w.size();
        for (std::size_t i = 0; prefix && i < words.size(); ++i) prefix = w[i] == words[i];
        if (prefix) rows.push_back(&r);
    }
    if (rows.empty())
        if (const CommandRow* m = registry.match(words)) rows.push_back(m);
    if (rows.empty()) {
        std::string joined;
        for (const auto& w : words) joined += (joined.empty() ? "" : " ") + w;
        return Result<Json>::fail("studio.usage.unknown_command", "no studio command or group '" + joined + "'; run studio --help --json");
    }
    return catalogOf(registry, host, rows);
}

Status validateParams(const CommandRow& row, const Json& params) {
    const Json& schema = row.catalog.params;
    if (!paramsSchemaOk(schema)) return okStatus();  // incomplete rows: reported elsewhere
    const auto issue = ai::validateJsonSchema(params, schema);
    if (!issue) return okStatus();
    return Status::fail(kInvalidParamsCode, "params" + issue->path + ": " + issue->message + " (see studio " + row.name +
                                                " --help --json); nothing was run");
}

namespace {

std::string withChar(std::string s, char from, char to) {
    std::replace(s.begin(), s.end(), from, to);
    return s;
}

// The values of one option as the parameter's type. What does not fit stays text, and the parameter check refuses it.
Json optionValue(const Json& schema, const std::vector<std::string>& values) {
    const std::string type = schema["type"].asString();
    const std::string& last = values.back();
    if (type.empty() || type == "string") return Json(last);
    const auto json = Json::parse(last);
    if (type == "array") {
        if (values.size() == 1 && json.ok() && json.value().isArray()) return json.value();
        Json list = Json::array();
        const std::string item = schema["items"]["type"].asString();
        for (const auto& v : values) {
            const auto one = Json::parse(v);
            list.push(item != "string" && one.ok() ? one.value() : Json(v));
        }
        return list;
    }
    return json.ok() && !json.value().isString() ? json.value() : Json(last);
}

// Two whole numbers are compared as such: a large seed has more digits than a decimal number keeps.
bool sameValue(const Json& a, const Json& b) {
    const bool decimal = a.isNumber() && b.isNumber() && !(a.isInt() && b.isInt());
    return decimal ? a.asDouble() == b.asDouble() : a == b;
}

// What --params holds; empty for `do`, where it holds the parameters of the workspace command, and when there is none.
Json paramsOption(const CommandRow& row, const std::map<std::string, std::vector<std::string>>& options) {
    const auto it = options.find("params");
    if (row.name == "do" || it == options.end() || it->second.empty()) return Json::object();
    const auto given = Json::parse(it->second.back());
    return given.ok() && given.value().isObject() ? given.value() : Json::object();
}

// The parameter that an option sets.
std::string parameterOf(const Json& schema, const std::string& option, std::size_t count) {
    if (option == "declaration" && schema.contains("declaration_file")) return "declaration_file";
    if (option == "compile-seed" && count > 1 && schema.contains("compile_seeds")) return "compile_seeds";
    return withChar(option, '-', '_');
}

}  // namespace

std::set<std::string> repeatableOptions(const CommandRow& row) {
    std::set<std::string> out;
    if (!paramsSchemaOk(row.catalog.params) || !row.catalog.params["properties"].isObject()) return out;
    const Json& props = row.catalog.params["properties"];
    for (const auto& [name, schema] : props.asObject())
        if (schema["type"].asString() == "array") out.insert(withChar(name, '_', '-'));
    if (props.contains("compile_seeds")) out.insert("compile-seed");
    return out;
}

std::vector<std::string> yesNoOptions(const CommandRow& row) {
    std::vector<std::string> out;
    if (!paramsSchemaOk(row.catalog.params) || !row.catalog.params["properties"].isObject()) return out;
    for (const auto& [name, schema] : row.catalog.params["properties"].asObject())
        if (schema["type"].asString() == "boolean") out.push_back(withChar(name, '_', '-'));
    return out;
}

Status takeOptions(const CommandRow& row, const std::map<std::string, std::vector<std::string>>& options, bool request, Json& params) {
    // Read by the program for every command. With a request file, base-revision and params belong in the request; the last
    // six decide how a song file is opened.
    static const std::set<std::string> kProgram = {"json", "dry-run", "help", "allow-lock-override", "project", "input", "score", "clock", "seed", "request"};
    static const std::set<std::string> kCommandLine = {"base-revision", "params"};
    static const std::set<std::string> kOpening = {"spec", "mgl", "engine-mode", "engine-family", "humanize", "groove"};
    if (!paramsSchemaOk(row.catalog.params)) return okStatus();
    const Json& schema = row.catalog.params["properties"];
    cli::OptionTable known;
    known.valued.insert(kProgram.begin(), kProgram.end());
    known.valued.insert(kCommandLine.begin(), kCommandLine.end());
    if (schema.isObject())
        for (const auto& [name, unused] : schema.asObject())
            if (name != "args") known.valued.insert(withChar(name, '_', '-'));  // args: the positional words

    const Json given = request ? Json::object() : paramsOption(row, options);
    for (const auto& [option, values] : options) {
        const std::string parameter = parameterOf(schema, option, values.size());
        if (given.contains(parameter) && schema.contains(parameter) && !sameValue(optionValue(schema[parameter], values), given[parameter]))
            return Status::fail(kInvalidParamsCode, "option --" + option + " and " + parameter +
                                                        " in --params have different values; give it only once; nothing was run");
        if (kProgram.count(option)) continue;
        if (request) {
            if (kOpening.count(option)) continue;
            return Status::fail(kInvalidParamsCode, "option --" + cli::optionNameOnly(option) + " does not go with --request; put it in the request" + cli::spaceHint(option) + "; nothing was run");
        }
        if (kCommandLine.count(option)) continue;
        if (option == "declaration" && schema.contains("declaration_file")) continue;  // stats: names a file, passed on as declaration_file
        const std::string name = withChar(option, '-', '_');
        if (!known.valued.count(option) || !schema.contains(name))
            return Status::fail(kInvalidParamsCode, cli::unknownOptionMessage(option, "studio " + row.name, known) + "; nothing was run");
        const std::string type = schema[name]["type"].asString();
        if (!params.contains(name) || (params[name].isString() && !type.empty() && type != "string")) params[name] = optionValue(schema[name], values);
    }
    return okStatus();
}

std::string catalogMarkdown(const Registry& registry) {
    std::ostringstream o;
    o << "# Studio command catalog\n\n"
      << "Generated from the studio registration table by `mg_core_tests r6_studio_catalog_check docs "
         "tests/resources/generated/reference/cli/command-catalog.md --write` (MG-684); do not edit by hand. "
         "`governance.r6_studio_catalog_docs` fails when this page is stale.\n\n"
      << "The same catalog is machine-readable: `midigenesis_ws studio --help --json` or `midigenesis_studio_core studio "
         "--help --json` (one `mg.studio.cli/1` envelope, command `help`, result schema "
         "[studio-catalog.schema.json](../../../../../docs/cli/schema/studio-catalog.schema.json)); `studio <group> --help --json` lists one group.\n\n"
      << "Catalog version: " << kCatalogSchema << " minor " << catalogMinor(registry) << "\n\n"
      << "Commands: " << registry.rows().size() << ". Parameters that do not match a command's parameter schema are refused "
      << "with `" << kInvalidParamsCode << "` (exit 2) before anything runs.\n\n"
      << "## Exit codes\n\n| Code | Key | Meaning |\n|------|-----|---------|\n";
    for (const auto& r : exitTable()) o << "| " << r.code << " | " << r.key << " | " << r.meaning << " |\n";
    o << "\n## Placeholders in examples\n\n| Placeholder | Meaning | Setup |\n|-------------|---------|-------|\n";
    for (const auto& p : placeholders()) {
        std::string setup;
        for (const auto& a : p.setup) setup += (setup.empty() ? "midigenesis_ws " : " ") + a;
        o << "| `" << p.name << "` | " << p.meaning << " | " << (setup.empty() ? "-" : "`" + setup + "`") << " |\n";
    }
    for (const auto& r : registry.rows()) {
        const Json e = entryJson(r);
        o << "\n## studio " << r.name << "\n\n" << r.summary << "\n\n";
        if (!r.catalog.deprecated.empty()) o << "**Deprecated**: " << r.catalog.deprecated << "\n\n";
        if (!e["complete"].asBool()) {
            o << "**Incomplete catalog record**: missing or invalid";
            for (const auto& m : e["missing"].asArray()) o << " " << m.asString();
            o << "\n\n";
        }
        o << "- Side effect: " << (r.catalog.sideEffect.empty() ? "-" : r.catalog.sideEffect) << "\n"
          << "- Needs: consent " << (r.catalog.needsConsent ? "yes" : "no") << ", budget " << (r.catalog.needsBudget ? "yes" : "no")
          << ", base revision " << r.catalog.baseRevision << ", persistent project " << (r.needsPersistentStore ? "yes" : "no") << "\n"
          << "- Exit codes:";
        for (int c : declaredCodes(r)) {
            const ExitRow* x = exitRow(c);
            o << " " << c << " (" << (x ? std::string(x->key) : std::string("unknown")) << ")";
        }
        o << "\n- Outcomes (`result.outcome`): ";
        if (r.catalog.outcomes.empty()) o << "none (no verdict field)";
        for (std::size_t i = 0; i < r.catalog.outcomes.size(); ++i) o << (i ? ", " : "") << "`" << r.catalog.outcomes[i] << "`";
        o << "\n\nExamples:\n\n";
        for (const auto& x : r.catalog.examples) {
            o << "- `";
            for (std::size_t i = 0; i < x.args.size(); ++i) o << (i ? " " : "") << x.args[i];
            o << "` -> exit " << x.exit << ": " << x.description << "\n";
        }
        o << "\nParameter schema:\n\n```json\n" << r.catalog.params.dump(2) << "\n```\n\n"
          << "Output schema (`result`):\n\n```json\n" << r.catalog.output.dump(2) << "\n```\n";
    }
    return o.str();
}

}  // namespace mg::studio
