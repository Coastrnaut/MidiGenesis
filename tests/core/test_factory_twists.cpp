// MG-3667: twists as named, hashed prompt variants of a sheet. Golden: 8 pool briefs numbered 1-8 with a mod-4 map
// [none, a, b, c] give 6 twists and 2 none, byte-stable, with pinned manifest hashes; the seeded rule is
// deterministic and spreads; every malformed table is refused; built-in sheets serialise without variant fields.
// Synthetic twist texts only. `mg_core_tests factory_twists_check print` prints the golden values.
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_prompt.h"

using namespace mg;
using namespace mg::factory;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_twists_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

// Manifest sha256 of briefs 1-8 (SC-001), pinned from `print`.
const char* const kGolden[8] = {
    "691489027fa44b90339693661f2cf753a22efe2f77b02a60db7f95330201bbcc",
    "35150fe8344c99ddf69a0a52d6f3644a6358e0fe849fd5b91a3e455af1db152f",
    "cc5ad4ba67e6605b8066ce3f3cd4f6127507c43ddad7d55d19bf5fddd9dbd257",
    "d220ec5dc0ba98697d569d93e579f9faa1dde04585cdb0c0d1539804b7efb47f",
    "5067ad4dea373937afb824c2f25f984ca434451ebf0a6fefb7dba8dd5b39e46c",
    "5f9f016ad7c77a452478ab696044c4aa7c215a6e8e634774642164feb9ec8f69",
    "04fc255d6177b1f7732b9fa611bf5aa78a3681f8409fdcd0982fe8fb146628cc",
    "b4c422fd1f14ed23e476e602f7955951e3cf25e79a4c9f6f19088fedf9463d72",
};

PromptSheet twisted() {
    PromptSheet s = findSheet("industrial-chart3@1").value();
    s.id = "test-twists";
    s.templ += "TWIST\n<<TWIST>>\n";
    s.variants = {{"a", "Test twist A: let one lane drop out for two bars.\n"},
                  {"b", "Test twist B: end one section on an unexpected chord.\n"},
                  {"c", "Test twist C: double the tempo feel in the bridge.\n"}};
    s.assign.rule = "mod";
    s.assign.divisor = 4;
    s.assign.map = {"none", "a", "b", "c"};
    return s;
}

// The briefs as a pool from before MG-4204 stores them: a compound metre without `tempo_text` gives the old text for ever (MG-4204
// FR-005), so the pinned prints below stay as they are. `compound` counts the briefs that a new pool words in another way.
std::vector<FactoryBrief> briefs(int& compound) {
    auto p = makePool("industrial_metal", 8, 3667).value();
    compound = 0;
    for (FactoryBrief& b : p.briefs)
        if (b.tempoText != 1) {
            ++compound;
            b.tempoText = 1;
            b.sha256 = briefHash(b);
        }
    return p.briefs;
}

bool refused(const PromptSheet& s, const char* code) {
    auto st = validateSheet(s);
    if (st) return false;
    if (st.error().code != code) {
        std::printf("  got %s: %s\n", st.error().code.c_str(), st.error().message.c_str());
        return false;
    }
    return true;
}

int run(bool print) {
    const PromptSheet s = twisted();
    CHECK(validateSheet(s));
    // The sheet round-trips through JSON with its variants, and they are part of its hash.
    auto back = sheetFromJson(sheetToJson(s));
    CHECK(back && sheetHash(back.value()) == sheetHash(s));
    PromptSheet changed = s;
    changed.variants[0].text = "Test twist A, reworded.\n";
    CHECK(sheetHash(changed) != sheetHash(s));
    // Built-in sheets carry no variant fields (SC-003).
    for (const auto& b : builtinSheets()) CHECK(!sheetToJson(b).contains("variants") && !sheetToJson(b).contains("assign"));

    int compound = 0;
    const auto bs = briefs(compound);
    CHECK(bs.size() == 8);
    CHECK(compound > 0);  // the pool has a compound metre, so the prints also hold the old tempo line
    const char* want[8] = {"a", "b", "c", "none", "a", "b", "c", "none"};
    int twists = 0;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        auto a1 = assemblePrompt(s, bs[i]);
        auto a2 = assemblePrompt(s, bs[i]);
        CHECK(a1 && a2);
        CHECK(a1.value().user == a2.value().user && a1.value().manifest.dump() == a2.value().manifest.dump());
        const Json& v = a1.value().manifest["variant"];
        CHECK(v["id"].asString() == want[i] && v["rule"].asString() == "mod 4");
        if (v["id"].asString() == "none") {
            CHECK(v["sha256"].asString() == sha256Hex(std::string()));
            CHECK(a1.value().user.find("Test twist") == std::string::npos);
        } else {
            ++twists;
            const std::string text = s.variants[static_cast<std::size_t>(v["id"].asString()[0] - 'a')].text;
            CHECK(v["sha256"].asString() == sha256Hex(text) && a1.value().user.find(text) != std::string::npos);
        }
        const std::string h = a1.value().manifest["sha256"].asString();
        if (print) std::printf("\"%s\",\n", h.c_str());
        else CHECK(h == kGolden[i]);
    }
    CHECK(twists == 6);
    // The built-in sheet gives no variant field.
    auto plain = assemblePrompt(findSheet("industrial-chart3@1").value(), bs[0]);
    CHECK(plain && !plain.value().manifest.contains("variant"));
    // A mod rule needs a pool brief.
    FactoryBrief single = bs[0];
    single.number = 0;
    auto r = assemblePrompt(s, single);
    CHECK(!r && r.error().code == "factory.sheet_variant");

    // Seeded: the same brief gives the same variant; none_weight 0 never gives none; the variants spread.
    PromptSheet sd = s;
    sd.assign = {};
    sd.assign.rule = "seeded";
    std::set<std::string> seen;
    auto pool = makePool("industrial_metal", 50, 3668).value();
    for (const auto& b : pool.briefs) {
        const std::string v1 = chooseVariant(sd, b).value(), v2 = chooseVariant(sd, b).value();
        CHECK(v1 == v2 && v1 != "none");
        seen.insert(v1);
    }
    CHECK(seen.size() > 1);
    auto sv = assemblePrompt(sd, pool.briefs[0]);
    CHECK(sv && sv.value().manifest["variant"]["rule"].asString() == "seeded");
    sd.assign.noneWeight = 64;
    int nones = 0;
    for (const auto& b : pool.briefs) nones += chooseVariant(sd, b).value() == "none" ? 1 : 0;
    CHECK(nones > 0);

    // Refusals (US3).
    PromptSheet x = s;
    x.assign.map = {"none", "a", "b", "zz"};
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[1].id = "a";
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[1].id = "none";
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[1].id = "B";
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.assign.divisor = 0;
    x.assign.map.clear();
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.assign.map.pop_back();
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[2].text.clear();
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants.clear();
    x.assign = {};
    CHECK(refused(x, "factory.sheet_variant"));  // <<TWIST>> slot without variants
    x = findSheet("industrial-chart3@1").value();
    x.variants = s.variants;
    x.assign = s.assign;
    CHECK(refused(x, "factory.sheet_variant"));  // variants without the slot
    x = s;
    x.templ += "<<TWIST>>\n";
    CHECK(refused(x, "factory.sheet_variant"));  // the slot twice
    x = s;
    x.variants[0].text = "Test twist A.\r\n";
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[0].text = std::string(4001, 'x');
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.assign = {};
    x.assign.rule = "seeded";
    x.assign.noneWeight = 65;
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.assign.rule = "random";
    CHECK(refused(x, "factory.sheet_variant"));
    x = s;
    x.variants[0].text = "Use <<BRIEF>> again.\n";
    CHECK(refused(x, "factory.sheet_slot"));
    Json j = sheetToJson(s, false);
    j["assign"]["map"] = Json(JsonArray{Json("none"), Json("a")});
    auto fj = sheetFromJson(j);
    CHECK(!fj && fj.error().code == "factory.sheet_variant");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_twists_check, int argc, char** argv) {
    const bool print = argc > 1 && std::strcmp(argv[argc - 1], "print") == 0;
    if (int rc = run(print)) return rc;
    if (!print) std::printf("factory_twists_check: OK\n");
    return 0;
}
