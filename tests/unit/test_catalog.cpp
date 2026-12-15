// MG-059 acceptance: the catalog validator proves >= 100 distinct runnable entries, each with a committed
// fixture and provenance; no aliases are counted. Written before the catalog implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"

using namespace mg;
using namespace mg::gen;

class TestCatalog : public QObject {
    Q_OBJECT
private slots:
    void atLeast100DocumentedEntries() {
        const auto& reg = GeneratorRegistry::builtin();
        auto all = reg.list(true);
        QVERIFY2(all.size() >= 100, std::to_string(all.size()).c_str());
        std::set<std::string> ids, names;
        for (const auto& s : all) {
            QVERIFY(ids.insert(s.id).second);
            QVERIFY(names.insert(s.name).second);
            QVERIFY(s.version >= 1);
            QVERIFY(!s.provenance.empty());
            QVERIFY(s.description.size() >= 20);
            QVERIFY(!s.category.empty());
            QVERIFY(!s.roles.empty());
        }
    }
    void everyEntryRunsAndIsValid() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& s : reg.list(true)) {
            auto in = catalogFixtureInput(s);
            auto r = reg.run(s.id, in, RandomStream(kCatalogFixtureSeed));
            QVERIFY2(r.ok(), (s.id + ": " + (r.ok() ? "" : r.error().message)).c_str());
            QVERIFY2(!r.value().empty(), s.id.c_str());
            Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
            for (const auto& n : r.value()) {
                QVERIFY2(n.start >= t0 && n.end() <= t1 && n.duration > 0, s.id.c_str());
                QVERIFY2(n.velocity >= 1 && n.velocity <= 127, s.id.c_str());
                if (in.role != TrackRole::Drums) QVERIFY2(n.pitch >= in.low && n.pitch <= in.high, s.id.c_str());
            }
            // parameter contract: every parameter accepts its min and max
            for (const auto& p : s.params) {
                for (double v : {p.min, p.max}) {
                    auto in2 = in;
                    in2.params[p.name] = v;
                    auto r2 = reg.run(s.id, in2, RandomStream(kCatalogFixtureSeed));
                    QVERIFY2(r2.ok(), (s.id + "." + p.name).c_str());
                }
            }
        }
    }
    void noAliases() {
        // Same stream for every strategy: two entries that are the same algorithm would produce identical output.
        const auto& reg = GeneratorRegistry::builtin();
        std::map<std::string, std::string> seen;
        for (const auto& s : reg.list(true)) {
            auto in = catalogFixtureInput(s);
            for (std::uint64_t seed : {std::uint64_t(1), std::uint64_t(99)}) {
                auto r = reg.run(s.id, in, RandomStream(seed), false);
                QVERIFY(r.ok());
                std::string fp = std::to_string(seed) + ":" + catalogFingerprint(r.value());
                auto [it, inserted] = seen.emplace(fp, s.id);
                QVERIFY2(inserted, (s.id + " aliases " + it->second).c_str());
            }
        }
    }
    void deterministicAndMatchesCommittedFixtures() {
        const auto& reg = GeneratorRegistry::builtin();
        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/../../tests/catalog/fixtures.json", std::ios::binary);
        QVERIFY2(f.good(), "tests/catalog/fixtures.json missing (generate with catalog_tool)");
        std::stringstream ss; ss << f.rdbuf();
        auto j = Json::parse(ss.str());
        QVERIFY(j.ok());
        const auto& fx = j.value()["fixtures"];
        QCOMPARE(fx.size(), reg.list(true).size());
        for (const auto& s : reg.list(true)) {
            auto in = catalogFixtureInput(s);
            auto a = reg.run(s.id, in, RandomStream(kCatalogFixtureSeed)).value();
            auto b = reg.run(s.id, in, RandomStream(kCatalogFixtureSeed)).value();
            QCOMPARE(a, b);
            QVERIFY2(fx.contains(s.id), (s.id + " has no committed fixture").c_str());
            QVERIFY2(fx[s.id]["sha256"].asString() == catalogFingerprint(a), (s.id + " output changed vs committed fixture").c_str());
            QVERIFY(fx[s.id]["provenance"].asString() == s.provenance);
        }
    }
    void disabledEntriesAreRefusedButListed() {
        GeneratorRegistry r;
        registerBuiltinStrategies(r);
        auto first = r.list().front().id;
        QVERIFY(r.setEnabled(first, false).ok());
        QVERIFY(!r.run(first, catalogFixtureInput(r.info(first).value()), RandomStream(1)).ok());
        QCOMPARE(r.list().size() + 1, r.list(true).size());
    }
};

MG_QTEST_GUILESS_MAIN(test_catalog, TestCatalog)
#include "test_catalog.moc"
