// MG-257 metric registry and frozen baseline regression (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <fstream>
#include <set>
#include <sstream>

#include "../support/metric_reference_fixtures.h"
#include "../support/runtime_pins.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::analysis;

namespace {
std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss; ss << in.rdbuf();
    return ss.str();
}
// Chore C48-2: on a math runtime with a runtime pin set (tests/fixtures/runtime-pins/<label>, recorded on that runtime)
// the snapshot is compared exactly with the set's metrics/baseline_v1.txt (core.r7_stats_runtime_pins checks that every
// decision there equals the frozen Windows baseline); everywhere else with the frozen baseline, byte for byte.
// MG-3527: the current oracle is baseline_v2.txt. On a runtime whose pin set has only the v1 record, the v2 file is
// pending (recorded on that runtime, never derived), so the comparison is skipped there; empty means pending.
std::string frozenPath() {
    const std::string base = std::string(MG_FIXTURE_DIR) + "/metrics/baseline_v2.txt";
    const auto set = testfx::runtimePinSetFor(testfx::repoRootAbove(MG_FIXTURE_DIR), platform::mathRuntime());
    if (!set.empty() && std::filesystem::is_regular_file(set / "metrics" / "baseline_v1.txt"))
        return std::filesystem::is_regular_file(set / "metrics" / "baseline_v2.txt") ? (set / "metrics" / "baseline_v2.txt").string() : std::string();
    return base;
}
std::string replaceFirst(std::string s, const std::string& from, const std::string& to) {
    auto p = s.find(from);
    if (p != std::string::npos) s.replace(p, from.size(), to);
    return s;
}
}  // namespace

class TestMetricRegistry : public QObject {
    Q_OBJECT
private slots:
    // US2: the 39 baseline values on the reference fixtures are byte-identical to the frozen fixture.
    void baselineSnapshotMatchesFrozenFixture() {
        if (frozenPath().empty()) QSKIP("runtime pin set has no metrics/baseline_v2.txt yet (pending, MG-3527)");
        std::string frozen = readFile(frozenPath());
        QVERIFY2(!frozen.empty(), "frozen baseline fixture missing");
        std::string now = baselineSnapshot(testfx::metricReferenceFixtures());
        auto diffs = diffSnapshots(frozen, now);
        for (auto& d : diffs) qWarning("%s", d.c_str());
        QVERIFY(diffs.empty());
        // header carries schema version and the baseline count; 7 fixtures x 39 metrics
        QVERIFY(now.rfind("# mg.metrics baseline snapshot schema=mg.metrics.v2 baseline_metrics=39 fixtures=7\n", 0) == 0);
        QCOMPARE(std::count(now.begin(), now.end(), '\n'), std::ptrdiff_t(1 + 7 * 39));
    }
    void snapshotDiffNamesMutations() {
        std::vector<NamedComposition> fx = {{"c_major_song", testfx::fxCMajorSong()}};
        std::string s = baselineSnapshot(fx);
        QVERIFY(diffSnapshots(s, s).empty());
        // CRLF checkout of the frozen file is not a difference
        std::string crlf; for (char ch : s) { if (ch == '\n') crlf += '\r'; crlf += ch; }
        QVERIFY(diffSnapshots(crlf, s).empty());
        // renamed ID
        auto renamed = diffSnapshots(replaceFirst(s, "id=melody.stepwise_ratio ", "id=melody.step_ratio "), s);
        QVERIFY(!renamed.empty());
        QVERIFY(renamed.front().find("c_major_song") != std::string::npos);
        QVERIFY(renamed.front().find("melody.step") != std::string::npos);
        // changed value (one digit)
        auto pos = s.find("id=harmony.scale_alignment unknown=0 value=");
        QVERIFY(pos != std::string::npos);
        std::string changed = s;
        auto vpos = changed.find("value=", pos) + 6;
        changed[vpos] = changed[vpos] == '0' ? '1' : '0';
        auto vd = diffSnapshots(changed, s);
        QCOMPARE(vd.size(), std::size_t(1));
        QVERIFY(vd.front().find("harmony.scale_alignment") != std::string::npos);
        // flipped unknown flag
        auto ud = diffSnapshots(replaceFirst(s, "id=harmony.chord_tone_ratio unknown=0", "id=harmony.chord_tone_ratio unknown=1"), s);
        QCOMPARE(ud.size(), std::size_t(1));
        // missing line (silent removal)
        std::string removed = s.substr(0, s.rfind('\n', s.size() - 2) + 1);
        QVERIFY(!diffSnapshots(s, removed).empty());
    }
    void computeAllMetricsMatchesBaseline() {
        for (auto& [name, c] : testfx::metricReferenceFixtures()) {
            if (name == "reference_trance") continue;  // covered by the snapshot; keep this test fast
            auto base = computeMetrics(c);
            auto all = computeAllMetrics(c);
            QCOMPARE(all.size(), metricCount());
            for (std::size_t i = 0; i < base.size(); ++i) {
                QCOMPARE(all[i].id, base[i].id);
                QCOMPARE(all[i].value, base[i].value);
                QCOMPARE(all[i].raw, base[i].value);
                QCOMPARE(all[i].confidence, base[i].confidence);
                QCOMPARE(all[i].unknown, base[i].unknown);
            }
        }
    }
    // US1: inventory of the 39 baseline metrics.
    void registryBaselineOrderAndFields() {
        const auto& cat = metricCatalog();
        QCOMPARE(cat.size(), kBaselineMetricCount);  // round-1 list stays exactly 39 (FR-010)
        const auto& reg = metricRegistry();
        QVERIFY(reg.size() >= kBaselineMetricCount);
        for (std::size_t i = 0; i < reg.size(); ++i) {
            const auto& s = reg[i];
            QCOMPARE(s.baseline, i < kBaselineMetricCount);
            if (i < kBaselineMetricCount) {
                QCOMPARE(s.id, cat[i].id);
                QCOMPARE(int(s.category), int(cat[i].category));
                QVERIFY2(s.family.rfind("baseline.", 0) == 0, s.id.c_str());
            }
            for (const std::string* f : {&s.family, &s.formula, &s.units, &s.direction, &s.scope, &s.confidence, &s.unknownWhen, &s.overlap, &s.fixture})
                QVERIFY2(!f->empty(), s.id.c_str());
            QVERIFY(s.version >= 1);
            QVERIFY2(s.targetLow >= 0.0 && s.targetLow <= s.targetHigh && s.targetHigh <= 1.0, s.id.c_str());
            QVERIFY2(s.direction.find("better") == std::string::npos, s.id.c_str());  // never equate score with taste
        }
    }
    void overlapPartnersExist() {
        for (const auto& s : metricRegistry()) {
            if (s.overlap == "independent") continue;
            auto colon = s.overlap.find(':');
            QVERIFY2(colon != std::string::npos, s.id.c_str());
            std::string cls = s.overlap.substr(0, colon);
            QVERIFY2(cls == "shared-input" || cls == "high-overlap", s.id.c_str());
            std::stringstream ss(s.overlap.substr(colon + 1));
            std::string partner; int n = 0;
            while (std::getline(ss, partner, ',')) {
                while (!partner.empty() && partner.front() == ' ') partner.erase(partner.begin());
                QVERIFY2(findMetricSpec(partner) != nullptr, (s.id + " -> " + partner).c_str());
                QVERIFY(partner != s.id);
                ++n;
            }
            QVERIFY(n >= 1);
        }
    }
    void kindsSeparateDescriptorsFromConformance() {
        int desc = 0, conf = 0;
        for (std::size_t i = 0; i < kBaselineMetricCount; ++i) (metricRegistry()[i].kind == MetricKind::Descriptor ? desc : conf)++;
        QVERIFY(desc > 0 && conf > 0);
        QCOMPARE(findMetricSpec("harmony.dissonance_rate")->kind, MetricKind::Descriptor);
        QCOMPARE(findMetricSpec("longform.final_resolution")->kind, MetricKind::Conformance);
        QCOMPARE(kindName(MetricKind::Descriptor), std::string("descriptor"));
        QCOMPARE(kindName(MetricKind::Conformance), std::string("conformance"));
    }
    // US3: count and schema version.
    void countAndSchemaVersion() {
        std::set<std::string> ids;
        for (const auto& s : metricRegistry()) QVERIFY2(ids.insert(s.id).second, s.id.c_str());
        QCOMPARE(metricCount(), ids.size());
        QVERIFY(metricCount() >= 39);
        QVERIFY(findMetricSpec("no.such.metric") == nullptr);
        QCOMPARE(std::string(kMetricSchemaVersion), std::string("mg.metrics.v2"));
        auto j = Json::parse(registryJson());
        QVERIFY(j.ok());
        QCOMPARE(j.value()["schema"].asString(), std::string("mg.metrics.v2"));
        QCOMPARE(std::size_t(j.value()["count"].asInt()), metricCount());
        QCOMPARE(j.value()["metrics"].size(), metricCount());
        std::string md = registryMarkdown();
        QVERIFY(md.find("mg.metrics.v2") != std::string::npos);
        QVERIFY(md.find("not measures of musical taste") != std::string::npos);
        for (const auto& s : metricRegistry()) QVERIFY2(md.find("`" + s.id + "`") != std::string::npos, s.id.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_registry, TestMetricRegistry)
#include "test_metric_registry.moc"
