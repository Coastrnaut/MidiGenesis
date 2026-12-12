// MG-200 tool count target. Acceptance: count distinct tool contracts separately from strategy count; no aliases or schema
// inflation. The catalog must equal the registry, report zero aliases (and report a synthetic one), list the role-scoped
// generator conveniences as variants of generator.run (hand-written oracle), count generator strategies exactly as a client sees
// them (engines.search paged to the end, distinct ids), meet the target on that kind only, and match the committed document.
#include "mg_test_main.h"
#include <QtTest>

#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/catalog.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    std::string out;
    for (char c : s)
        if (c != '\r') out += c;
    return out;
}

}  // namespace

class TestMcpCatalog : public QObject {
    Q_OBJECT
private slots:
    void countsMatchRegistry() {
        const auto reg = mcp::builtinRegistry();
        const Json c = mcp::toolCatalog(reg);
        QCOMPARE(c["tool_contracts"].asInt(), static_cast<std::int64_t>(reg.size()));
        QCOMPARE(c["tools"].size(), reg.size());
        QCOMPARE(c["distinct_operations"].asInt(), c["tool_contracts"].asInt() - static_cast<std::int64_t>(c["variants"].size()));
        std::vector<std::string> names;
        for (const auto& t : c["tools"].asArray()) names.push_back(t["name"].asString());
        std::vector<std::string> expected;
        for (const auto* t : reg.tools()) expected.push_back(t->name);
        QCOMPARE(names, expected);
    }

    void noAliases() {
        const Json c = mcp::toolCatalog(mcp::builtinRegistry());
        QVERIFY(c["aliases"].isArray());
        QCOMPARE(c["aliases"].size(), std::size_t{0});
    }

    void variantsAreTheRoleConveniences() {
        const Json c = mcp::toolCatalog(mcp::builtinRegistry());
        std::set<std::string> got;
        for (const auto& v : c["variants"].asArray()) {
            got.insert(v["tool"].asString());
            QCOMPARE(v["variant_of"].asString(), std::string("generator.run"));
        }
        const std::set<std::string> oracle = {"generator.arpeggio", "generator.bass", "generator.chords", "generator.drums",
                                              "generator.melody"};
        QCOMPARE(got, oracle);
    }

    void syntheticAliasIsReported() {
        mcp::ToolRegistry reg = mcp::builtinRegistry();
        mcp::ToolSpec copy = *reg.find("score.summary");
        copy.name = "score.overview";
        mcp::addBuiltin(reg, std::move(copy));
        const Json c = mcp::toolCatalog(reg);
        QCOMPARE(c["aliases"].size(), std::size_t{1});
        const auto& pair = c["aliases"].asArray()[0];
        QCOMPARE(pair.asArray()[0].asString(), std::string("score.overview"));
        QCOMPARE(pair.asArray()[1].asString(), std::string("score.summary"));
        QVERIFY(!c["target"]["met"].asBool(true));
    }

    void strategiesDiscoverableAndDistinct() {
        const auto reg = mcp::builtinRegistry();
        mcp::ToolContext ctx;
        std::set<std::string> ids;
        std::int64_t offset = 0, total = -1;
        while (offset >= 0) {
            auto r = reg.call("engines.search", args({{"offset", Json(offset)}, {"limit", Json(50)}}), ctx);
            QVERIFY(r && !r->isError);
            total = r->structured["total"].asInt();
            for (const auto& it : r->structured["items"].asArray()) {
                QVERIFY(!it["params"].isNull());
                ids.insert(it["id"].asString());
            }
            offset = r->structured["next_offset"].asInt();
        }
        QCOMPARE(static_cast<std::int64_t>(ids.size()), total);
        const Json c = mcp::toolCatalog(reg);
        QCOMPARE(c["strategies"]["generator_strategies"].asInt(), total);
        QVERIFY(total >= mcp::kToolTarget);
        QVERIFY(c["strategies"]["mutation_operators"].asInt() > 0);
        QVERIFY(c["strategies"]["crossover_kinds"].asInt() > 0);
        QVERIFY(c["strategies"]["arrangement_templates"].asInt() > 0);
        QVERIFY(c["metrics"].asInt() >= 100);
    }

    void targetMet() {
        const Json c = mcp::toolCatalog(mcp::builtinRegistry());
        QCOMPARE(c["target"]["required"].asInt(), std::int64_t{100});
        QCOMPARE(c["target"]["counted_kind"].asString(), std::string("generator_strategies"));
        QVERIFY(c["target"]["met"].asBool());
        // tool contracts are reported separately and are not what meets the target
        QVERIFY(c["target"]["counted"].asInt() != c["tool_contracts"].asInt());
    }

    void documentIsCurrent() {
        const std::string doc = readFile(std::string(MG_DOCS_DIR) + "/../tests/resources/generated/mcp/tool-catalog.md");
        const std::string gen = mcp::toolCatalogMarkdown(mcp::toolCatalog(mcp::builtinRegistry()));
        QVERIFY(!gen.empty());
        for (unsigned char ch : gen) QVERIFY(ch < 0x80);
        QVERIFY2(doc == gen, "tests/resources/generated/mcp/tool-catalog.md is stale: regenerate with midigenesis_mcp --print-catalog");
    }
};

MG_QTEST_GUILESS_MAIN(test_mcp_catalog, TestMcpCatalog)
#include "test_mcp_catalog.moc"
