// MG-1068 recipe tools (contract: specs/1068-mg-1068-recipes-interface-validation-cli-mcp/contracts/recipe-mcp-tools.md).
// recipe.list, recipe.describe and recipe.validate: read only, capability catalog.read, closed and bounded input schemas.
// No tool composes, stores a candidate, changes a session or project, writes anything or connects anywhere.
// recipe.validate takes the mg.recipe/1 document with one difference forced by the closed-schema rule: a role's
// parameters are a list of {name, value} instead of an object; they are converted back before validation, so the
// findings equal `midigenesis recipes validate --file` of the same document.
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/recipes.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

constexpr const char* kRecipeIdPattern = "^[a-z][a-z0-9_]{2,47}$";

Json plainNumber(const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("number");
    s["description"] = Json(description);
    return s;
}

Json plainInteger(const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("integer");
    s["description"] = Json(description);
    return s;
}

Json arrayOf(Json item, std::int64_t maxItems, const std::string& description) {
    Json s = Json::object();
    s["type"] = Json("array");
    s["maxItems"] = Json(maxItems);
    s["items"] = std::move(item);
    s["description"] = Json(description);
    return s;
}

Json recipeInputSchema() {
    Json param = objectSchema({{"name", stringSchema(1, 32, "parameter name declared by the strategy")}, {"value", plainNumber("parameter value")}},
                              {"name", "value"});
    Json range = objectSchema({{"low", plainInteger("lowest MIDI pitch")}, {"high", plainInteger("highest MIDI pitch")}}, {"low", "high"});
    Json role = objectSchema({{"role", stringSchema(1, 32, "track role (drums, bass, piano, lead, pad, ...)")},
                              {"strategy", stringSchema(1, 64, "registered strategy id (see engines.search)")},
                              {"instrument", stringSchema(0, 64, "instrument name; empty or absent = role default")},
                              {"range", std::move(range)},
                              {"min_energy", plainNumber("section energy below which the role rests (0..1)")},
                              {"params", arrayOf(std::move(param), static_cast<std::int64_t>(gen::kMaxRecipeParams), "strategy parameter values")}},
                             {"role", "strategy", "min_energy"});
    Json tempo = objectSchema({{"min", plainNumber("lowest tempo (BPM)")}, {"max", plainNumber("highest tempo (BPM)")},
                               {"default", plainNumber("default tempo (BPM)")}},
                              {"min", "max", "default"});
    Json key = objectSchema({{"tonic", plainInteger("tonic pitch class 0..11")}, {"scale", stringSchema(1, 64, "scale name")}}, {"tonic", "scale"});
    Json doc = objectSchema({{"schema", stringSchema(1, 32, "must be mg.recipe/1")},
                             {"id", stringSchema(1, 64, "recipe id")},
                             {"version", plainInteger("recipe version 1..999")},
                             {"name", stringSchema(0, 512, "display name")},
                             {"use_case", stringSchema(0, 512, "use case")},
                             {"description", stringSchema(0, 1024, "description")},
                             {"preset", stringSchema(1, 64, "base genre preset id")},
                             {"tempo", std::move(tempo)},
                             {"key", std::move(key)},
                             {"meter", stringSchema(1, 16, "meter N/D, for example 4/4")},
                             {"form", stringSchema(1, 1024, "form template id or inline label:bars,...")},
                             {"roles", arrayOf(std::move(role), static_cast<std::int64_t>(gen::kMaxRecipeRoles), "one entry per role")}},
                            {"schema", "id", "version", "name", "use_case", "description", "preset", "tempo", "key", "meter", "form", "roles"});
    return objectSchema({{"recipe", std::move(doc)}}, {"recipe"});
}

Json findingsOutputSchema() {
    return parse(R"({"type":"object","required":["valid","findings"],"properties":{"valid":{"type":"boolean"},
      "findings":{"type":"array","items":{"type":"object","required":["code","field","message"],"properties":{
        "code":{"type":"string"},"field":{"type":"string"},"message":{"type":"string"}}}}}})");
}

ToolOutcome listRecipes(const Json&, ToolContext&) {
    const auto& cat = gen::RecipeCatalog::builtin();
    JsonArray items;
    for (const auto& r : cat.recipes()) {
        Json x = Json::object();
        x["id"] = Json(r.id);
        x["version"] = Json(r.version);
        x["name"] = Json(r.name);
        x["use_case"] = Json(r.useCase);
        JsonArray roles;
        for (const auto& rr : r.roles) roles.emplace_back(roleName(rr.role));
        x["roles"] = Json(std::move(roles));
        items.push_back(std::move(x));
    }
    Json out = Json::object();
    out["count"] = Json(static_cast<std::int64_t>(items.size()));
    out["recipes"] = Json(std::move(items));
    return ok(std::move(out));
}

ToolOutcome describeRecipe(const Json& a, ToolContext&) {
    auto r = gen::RecipeCatalog::builtin().resolve(a["id"].asString());
    if (!r) return fail(r.error().code, r.error().message, "/id");
    Json out = Json::object();
    out["recipe"] = gen::recipeToJson(r.value().recipe);
    if (r.value().migration) {
        Json m = Json::object();
        m["from"] = Json(r.value().migration->from);
        m["to"] = Json(r.value().migration->to);
        m["reason"] = Json(r.value().migration->reason);
        out["migration"] = std::move(m);
    }
    return ok(std::move(out));
}

ToolOutcome validateRecipeTool(const Json& a, ToolContext&) {
    // The document with each role's parameter list turned back into the mg.recipe/1 object form.
    Json doc = Json::object();
    std::vector<gen::RecipeFinding> duplicates;
    for (const auto& [k, v] : a["recipe"].asObject()) {
        if (k != "roles") {
            doc[k] = v;
            continue;
        }
        Json roles = Json::array();
        for (std::size_t i = 0; i < v.size(); ++i) {
            const Json& role = v.asArray()[i];
            Json o = Json::object();
            for (const auto& [rk, rv] : role.asObject()) {
                if (rk != "params") {
                    o[rk] = rv;
                    continue;
                }
                Json ps = Json::object();
                std::set<std::string> seen;
                for (const auto& p : rv.asArray()) {
                    const std::string name = p["name"].asString();
                    if (!seen.insert(name).second)
                        duplicates.push_back({"recipe.bad_param", "roles[" + std::to_string(i) + "].params." + name, "parameter '" + name + "' is given twice"});
                    ps[name] = p["value"];
                }
                o["params"] = std::move(ps);
            }
            roles.push(std::move(o));
        }
        doc["roles"] = std::move(roles);
    }
    const auto findings = duplicates.empty() ? gen::validateRecipeDocument(doc) : duplicates;
    Json out = Json::object();
    out["valid"] = Json(findings.empty());
    out["findings"] = gen::recipeFindingsJson(findings);
    return ok(std::move(out));
}

}  // namespace

void registerRecipeTools(ToolRegistry& r) {
    addTool(r, "recipe.list", "List the curated recipes",
            "Lists the built-in curated first-sketch recipes in catalog order: id, version, name, use case and roles. A recipe is a "
            "versioned combination of existing strategies (roles, ranges, tempo, key, meter, form); it carries no quality claim. Read only.",
            objectSchema({}, {}),
            parse(R"({"type":"object","required":["recipes","count"],"properties":{"count":{"type":"integer","minimum":0},
              "recipes":{"type":"array","items":{"type":"object","required":["id","version","name","use_case","roles"],"properties":{
                "id":{"type":"string"},"version":{"type":"integer","minimum":1},"name":{"type":"string"},"use_case":{"type":"string"},
                "roles":{"type":"array","items":{"type":"string"}}}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, listRecipes);
    addTool(r, "recipe.describe", "Describe a curated recipe",
            "Returns one built-in recipe as an mg.recipe/1 document, resolved by its exact stable id. An old id resolves only through "
            "an explicit migration entry, which is returned; an unknown id is refused (recipe.unknown), never replaced. Read only.",
            objectSchema({{"id", stringSchema(3, 48, "recipe id (see recipe.list)", kRecipeIdPattern)}}, {"id"}),
            parse(R"({"type":"object","required":["recipe"],"properties":{"recipe":{"type":"object"},
              "migration":{"type":"object","description":"present only when the id was a migration source","required":["from","to","reason"],
                "properties":{"from":{"type":"string"},"to":{"type":"string"},"reason":{"type":"string"}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, describeRecipe);
    addTool(r, "recipe.validate", "Validate a recipe",
            "Checks a proposed recipe (mg.recipe/1; role parameters given as a list of name and value) against the strategy catalog: "
            "roles, strategy-role pairing, instruments, pitch ranges, tempo range, key, meter, form and parameters. Returns every "
            "finding with its code and field. Composes nothing and changes nothing.",
            recipeInputSchema(), findingsOutputSchema(), {"catalog.read"}, SideEffect::ReadOnly, validateRecipeTool);
}

}  // namespace mg::mcp
