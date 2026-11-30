// MG-200 tool catalog (see header): counts per kind from the registry and from the discovery tools' own outputs.
#include "midigenesis/mcp/catalog.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"

namespace mg::mcp {

namespace {

std::set<std::string> propertyNames(const Json& schema) {
    std::set<std::string> out;
    if (schema["properties"].isObject())
        for (const auto& [k, v] : schema["properties"].asObject()) out.insert(k);
    return out;
}

std::vector<std::string> requiredNames(const Json& schema) {
    std::vector<std::string> out;
    if (schema["required"].isArray())
        for (const auto& r : schema["required"].asArray()) out.push_back(r.asString());
    std::sort(out.begin(), out.end());
    return out;
}

Json strings(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& s : v) a.emplace_back(s);
    return Json(std::move(a));
}

std::string joinNames(const Json& arr) {
    std::string s;
    for (const auto& v : arr.asArray()) s += (s.empty() ? "" : ", ") + v.asString();
    return s.empty() ? "-" : s;
}

// Calls a discovery tool the way a client would (no workspace); returns its structured result or null.
Json discover(const ToolRegistry& r, const char* tool, const Json& args) {
    if (!r.find(tool)) return Json();
    ToolContext ctx;
    auto out = r.call(tool, args, ctx);
    if (!out || out->isError) return Json();
    return out->structured;
}

std::int64_t countGeneratorStrategies(const ToolRegistry& r, bool& distinct) {
    std::set<std::string> ids;
    std::int64_t offset = 0, total = 0, guard = 0;
    while (offset >= 0 && ++guard < 1000) {
        Json a = Json::object();
        a["offset"] = Json(offset);
        a["limit"] = Json(std::int64_t{50});
        const Json page = discover(r, "engines.search", a);
        if (!page.isObject()) break;
        total = page["total"].asInt();
        for (const auto& it : page["items"].asArray()) ids.insert(it["id"].asString());
        offset = page["next_offset"].asInt(-1);
    }
    distinct = static_cast<std::int64_t>(ids.size()) == total;
    return static_cast<std::int64_t>(ids.size());
}

}  // namespace

Json toolCatalog(const ToolRegistry& registry) {
    const auto tools = registry.tools();
    Json c = Json::object();
    c["schema"] = Json("midigenesis.mcp-tool-catalog");
    c["version"] = Json(1);
    c["tool_contracts"] = Json(static_cast<std::int64_t>(tools.size()));

    // Aliases: equal input schema, output schema, capabilities and class.
    JsonArray aliases;
    for (std::size_t i = 0; i < tools.size(); ++i)
        for (std::size_t j = i + 1; j < tools.size(); ++j) {
            const ToolSpec& a = *tools[i];
            const ToolSpec& b = *tools[j];
            if (a.inputSchema == b.inputSchema && a.outputSchema == b.outputSchema && a.capabilities == b.capabilities &&
                a.sideEffect == b.sideEffect) {
                JsonArray pair;
                pair.emplace_back(a.name);
                pair.emplace_back(b.name);
                aliases.emplace_back(Json(std::move(pair)));
            }
        }

    // Variants: equal output schema, capabilities and class; input property names a strict subset of another tool's.
    JsonArray variants;
    JsonArray rows;
    std::size_t variantCount = 0;
    for (const auto* t : tools) {
        const auto mine = propertyNames(t->inputSchema);
        std::string variantOf;
        for (const auto* o : tools) {
            if (o == t || !(o->outputSchema == t->outputSchema) || o->capabilities != t->capabilities || o->sideEffect != t->sideEffect)
                continue;
            const auto theirs = propertyNames(o->inputSchema);
            if (mine.size() < theirs.size() && std::includes(theirs.begin(), theirs.end(), mine.begin(), mine.end())) {
                variantOf = o->name;
                break;
            }
        }
        if (!variantOf.empty()) {
            ++variantCount;
            Json v = Json::object();
            v["tool"] = Json(t->name);
            v["variant_of"] = Json(variantOf);
            variants.push_back(std::move(v));
        }
        const auto req = requiredNames(t->inputSchema);
        std::vector<std::string> opt;
        for (const auto& p : mine)
            if (std::find(req.begin(), req.end(), p) == req.end()) opt.push_back(p);
        Json row = Json::object();
        row["name"] = Json(t->name);
        row["title"] = Json(t->title);
        row["side_effect"] = Json(sideEffectName(t->sideEffect));
        row["capabilities"] = strings(t->capabilities);
        row["required"] = strings(req);
        row["optional"] = strings(opt);
        row["variant_of"] = Json(variantOf);
        rows.push_back(std::move(row));
    }
    c["aliases"] = Json(std::move(aliases));
    c["variants"] = Json(std::move(variants));
    c["distinct_operations"] = Json(static_cast<std::int64_t>(tools.size() - variantCount));
    c["tools"] = Json(std::move(rows));

    bool distinct = false;
    const std::int64_t generators = countGeneratorStrategies(registry, distinct);
    const Json ops = discover(registry, "evolve.operators", Json::object());
    const Json templates = discover(registry, "arrangement.templates", Json::object());
    Json mlimit = Json::object();
    mlimit["limit"] = Json(std::int64_t{1});
    const Json metrics = discover(registry, "metrics.catalog", mlimit);
    Json s = Json::object();
    s["generator_strategies"] = Json(generators);
    s["mutation_operators"] = Json(static_cast<std::int64_t>(ops["mutations"].isArray() ? ops["mutations"].size() : 0));
    s["crossover_kinds"] = Json(static_cast<std::int64_t>(ops["crossover_kinds"].isArray() ? ops["crossover_kinds"].size() : 0));
    s["arrangement_templates"] = Json(templates.contains("total") ? templates["total"].asInt()
                                                                   : static_cast<std::int64_t>(templates["items"].isArray() ? templates["items"].size() : 0));
    c["strategies"] = std::move(s);
    c["metrics"] = Json(metrics["total"].asInt(0));

    Json target = Json::object();
    target["required"] = Json(static_cast<std::int64_t>(kToolTarget));
    target["counted_kind"] = Json("generator_strategies");
    target["counted"] = Json(generators);
    target["met"] = Json(generators >= kToolTarget && distinct && c["aliases"].size() == 0);
    c["target"] = std::move(target);
    return c;
}

std::string toolCatalogMarkdown(const Json& c) {
    const auto n = [&](const Json& v) { return std::to_string(v.asInt()); };
    std::string m;
    m += "# MidiGenesis MCP tool catalog\n\n";
    m += "Generated by `midigenesis_mcp --print-catalog` (MG-200) from the built-in registry and the discovery tools; do not edit\n";
    m += "by hand. CTest `mcp.tool_catalog_current` fails when this file differs from the generated text. Host-side names (Claude\n";
    m += "Code): `mcp__midigenesis__<tool>` with dots replaced by underscores (see host-configuration.md).\n\n";
    m += "## Counts\n\n";
    m += "Counts are reported per kind and never summed.\n\n";
    m += "| Kind | Count | Discovered with |\n|---|---|---|\n";
    m += "| Tool contracts | " + n(c["tool_contracts"]) + " | `tools/list` |\n";
    m += "| Distinct operations (tool contracts minus variants) | " + n(c["distinct_operations"]) + " | `tools/list` |\n";
    m += "| Generator strategies (each with its own id, version and parameters; run by `generator.run`) | " +
         n(c["strategies"]["generator_strategies"]) + " | `engines.search`, `generator.describe` |\n";
    m += "| Mutation operators | " + n(c["strategies"]["mutation_operators"]) + " | `evolve.operators` |\n";
    m += "| Crossover kinds | " + n(c["strategies"]["crossover_kinds"]) + " | `evolve.operators` |\n";
    m += "| Arrangement templates (aliases not counted) | " + n(c["strategies"]["arrangement_templates"]) + " | `arrangement.templates` |\n";
    m += "| Metrics (measurements, not operations; not counted toward the target) | " + n(c["metrics"]) + " | `metrics.catalog` |\n\n";
    m += "- Aliases: " + std::to_string(c["aliases"].size()) +
         " (two tools with equal input schema, output schema, capabilities and class; must be 0).\n";
    m += "- Variants: " + std::to_string(c["variants"].size()) +
         " (same output schema, capabilities and class as another tool, with a strict subset of its inputs; counted as tool\n"
         "  contracts, excluded from distinct operations, never counted toward the target).\n";
    m += "- Round-2 target: at least " + n(c["target"]["required"]) + " callable operations or independently parameterized registered\n"
         "  strategies with discoverability. Counted kind: " + c["target"]["counted_kind"].asString() + " = " + n(c["target"]["counted"]) +
         " (distinct ids). Met: " + std::string(c["target"]["met"].asBool() ? "yes" : "no") + ".\n\n";
    if (c["variants"].size() > 0) {
        m += "## Variants\n\n| Tool | Variant of |\n|---|---|\n";
        for (const auto& v : c["variants"].asArray()) m += "| `" + v["tool"].asString() + "` | `" + v["variant_of"].asString() + "` |\n";
        m += "\n";
    }
    m += "## Tools\n\n";
    m += "| Tool | Title | Class | Capabilities | Required inputs | Optional inputs |\n|---|---|---|---|---|---|\n";
    for (const auto& t : c["tools"].asArray()) {
        std::string title = t["title"].asString();
        std::replace(title.begin(), title.end(), '|', '/');
        m += "| `" + t["name"].asString() + "` | " + title + " | " + t["side_effect"].asString() + " | " + joinNames(t["capabilities"]) + " | " +
             joinNames(t["required"]) + " | " + joinNames(t["optional"]) + " |\n";
    }
    return m;
}

}  // namespace mg::mcp
