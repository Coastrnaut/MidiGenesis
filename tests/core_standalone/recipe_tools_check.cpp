// MG-1068 mcp.recipe_tools: Qt-free check of the read-only MCP recipe tools (links mg_mcp, and through it mg_core only).
// recipe.list equals the core catalog (ids, versions, order); recipe.describe returns the document of a known id and a
// typed recipe.unknown error at /id for a near miss; recipe.validate gives the same findings as the core validation of
// the same document (valid built-ins, one planted pairing defect, a duplicated parameter); unknown input properties are
// refused by the registry; every recipe tool is read-only with capability catalog.read only; the tool count equals the
// committed interop catalog. Usage: recipe_tools_check <source dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "midigenesis/generators/recipes.h"
#include "midigenesis/mcp/tool_registry.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;

// The MCP form of a recipe document: role params as a list of {name, value}.
Json mcpForm(const Json& doc) {
    Json out = doc;
    Json roles = Json::array();
    for (const auto& r : doc["roles"].asArray()) {
        Json o = r;
        if (r.contains("params")) {
            Json list = Json::array();
            for (const auto& [k, v] : r["params"].asObject()) {
                Json p = Json::object();
                p["name"] = Json(k);
                p["value"] = v;
                list.push(std::move(p));
            }
            o.mutObject()["params"] = std::move(list);
        }
        roles.push(std::move(o));
    }
    out.mutObject()["roles"] = std::move(roles);
    return out;
}

int run(const fs::path& src) {
    const mcp::ToolRegistry reg = mcp::builtinRegistry();
    {
        std::ifstream cat(src / "tests/fixtures/mcp/interop/tools.catalog.txt");
        std::size_t lines = 0;
        int listed = 0;
        for (std::string l; std::getline(cat, l);) {
            if (!l.empty()) ++lines;
            for (const char* n : {"recipe.list ", "recipe.describe ", "recipe.validate "})
                if (l.rfind(n, 0) == 0) ++listed;
        }
        CHECK(listed == 3 && lines == reg.size());
    }
    for (const char* name : {"recipe.list", "recipe.describe", "recipe.validate"}) {
        const mcp::ToolSpec* t = reg.find(name);
        CHECK(t && t->sideEffect == mcp::SideEffect::ReadOnly && t->capabilities == std::vector<std::string>{"catalog.read"} && t->version == 1);
    }
    mcp::ToolContext ctx;
    const auto& cat = gen::RecipeCatalog::builtin();
    // recipe.list
    {
        auto o = reg.call("recipe.list", Json::object(), ctx);
        CHECK(o && !o->isError);
        const Json& items = o->structured["recipes"];
        CHECK(items.size() == cat.recipes().size() && o->structured["count"].asInt() == static_cast<std::int64_t>(cat.recipes().size()));
        for (std::size_t i = 0; i < cat.recipes().size(); ++i) {
            CHECK(items.asArray()[i]["id"].asString() == cat.recipes()[i].id);
            CHECK(items.asArray()[i]["version"].asInt() == cat.recipes()[i].version);
            CHECK(items.asArray()[i]["roles"].size() == cat.recipes()[i].roles.size());
        }
    }
    // recipe.describe
    {
        Json a = Json::object();
        a["id"] = Json("rock_first_sketch");
        auto o = reg.call("recipe.describe", a, ctx);
        CHECK(o && !o->isError);
        CHECK(o->structured["recipe"] == gen::recipeToJson(cat.resolve("rock_first_sketch").value().recipe));
        CHECK(!o->structured.contains("migration"));
        a["id"] = Json("rock_first_sketc");
        auto miss = reg.call("recipe.describe", a, ctx);
        CHECK(miss && miss->isError && miss->structured.dump().find("recipe.unknown") != std::string::npos &&
              miss->structured.dump().find("/id") != std::string::npos);
        Json extra = Json::object();
        extra["id"] = Json("rock_first_sketch");
        extra["seed"] = Json(1);
        auto refused = reg.call("recipe.describe", extra, ctx);
        CHECK(refused && refused->isError);
    }
    // recipe.validate: parity with the core validation.
    {
        for (const auto& r : cat.recipes()) {
            Json a = Json::object();
            a["recipe"] = mcpForm(gen::recipeToJson(r));
            auto o = reg.call("recipe.validate", a, ctx);
            CHECK(o && !o->isError && o->structured["valid"].asBool() && o->structured["findings"].size() == 0);
        }
        Json doc = gen::recipeToJson(cat.recipes().front());
        doc.mutObject()["roles"].mutArray()[1]["strategy"] = Json("drums_rock");
        Json a = Json::object();
        a["recipe"] = mcpForm(doc);
        auto o = reg.call("recipe.validate", a, ctx);
        CHECK(o && !o->isError && !o->structured["valid"].asBool());
        CHECK(o->structured["findings"] == gen::recipeFindingsJson(gen::validateRecipeDocument(doc)));
        CHECK(o->structured["findings"].asArray()[0]["code"].asString() == "recipe.role_pairing");
        // A parameter given twice.
        Json dup = mcpForm(gen::recipeToJson(cat.recipes().front()));
        Json p = Json::object();
        p["name"] = Json("density");
        p["value"] = Json(1);
        Json list = Json::array();
        list.push(p);
        list.push(p);
        dup.mutObject()["roles"].mutArray()[4]["params"] = list;
        Json b = Json::object();
        b["recipe"] = dup;
        auto d = reg.call("recipe.validate", b, ctx);
        CHECK(d && !d->isError && !d->structured["valid"].asBool());
        CHECK(d->structured["findings"].asArray()[0]["code"].asString() == "recipe.bad_param");
        // Unknown property inside the document: refused by the closed schema.
        Json bad = mcpForm(gen::recipeToJson(cat.recipes().front()));
        bad.mutObject()["colour"] = Json("blue");
        Json c = Json::object();
        c["recipe"] = bad;
        auto refused = reg.call("recipe.validate", c, ctx);
        CHECK(refused && refused->isError);
    }
    std::printf("recipe_tools_check: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(recipe_tools_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: recipe_tools_check <source dir>\n");
        return 2;
    }
    try {
        return run(argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
