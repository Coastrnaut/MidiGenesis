// MG-095: an example reviewed algorithm progresses through all lab gates; gates cannot be skipped; aliases rejected.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/evolution/lab.h"

using namespace mg;
using namespace mg::lab;

class TestLab : public QObject {
    Q_OBJECT
private slots:
    void fullWorkflow() {
        static_assert(!DiscoveryLab::executesGeneratedCode());
        DiscoveryLab lab;
        const std::string id = "golden_angle_melody";
        QVERIFY(lab.propose(id, "Golden-angle (phi) stepping through scale degrees with Fibonacci-word rhythm", "original; golden ratio mathematics").ok());
        QVERIFY(!lab.propose(id, "dup", "x").ok());
        QVERIFY(!lab.test(id).ok());  // cannot test before implementation
        QVERIFY(lab.implement(id, goldenAngleInfo(), goldenAngleFn()).ok());
        QVERIFY(!lab.review(id, "reviewer", true, "").ok());  // cannot review before test/audition
        auto t = lab.test(id);
        QVERIFY(t.ok());
        QVERIFY2(t.value().passed, t.value().failures.empty() ? "" : t.value().failures.front().c_str());
        auto a = lab.audition(id, 100, 300.0);
        QVERIFY(a.ok());
        QCOMPARE(a.value().candidates, 100);
        QVERIFY(a.value().withinBudget);
        QVERIFY(a.value().meanScaleAlignment > 0.95);
        QVERIFY(lab.revise(id, "softer velocities", goldenAngleFn()).ok());
        QVERIFY(!lab.review(id, "reviewer", true, "").ok());  // revision invalidates prior test/audition
        QVERIFY(lab.test(id).value().passed);
        QVERIFY(lab.audition(id, 100, 300.0).ok());
        QVERIFY(!lab.review(id, "", true, "").ok());  // reviewer identity required
        QVERIFY(lab.review(id, "test-reviewer", true, "fixture review").ok());
        auto p = lab.promote(id);
        QVERIFY(p.ok());
        QCOMPARE(p.value()["id"].asString(), id);
        QVERIFY(p.value()["requiresManualSourceChange"].asBool());
        QVERIFY(!gen::GeneratorRegistry::builtin().contains(id));  // promotion never mutates the catalog
        QCOMPARE(lab.record(id).value().stage, Stage::Promoted);
        QVERIFY(lab.record(id).value().history.size() >= 8);
    }
    void rejectedReviewBlocksPromotionAndAliasesFail() {
        DiscoveryLab lab;
        QVERIFY(lab.propose("arch_clone", "copy of an existing strategy", "original").ok());
        auto info = goldenAngleInfo();
        info.id = "arch_clone";
        info.name = "Arch clone";
        QVERIFY(lab.implement("arch_clone", info, [](const gen::StrategyInput& in, RandomStream& rng) {
            return gen::GeneratorRegistry::builtin().run("contour_arch", in, RandomStream(rng.seed()), false);
        }).ok());
        auto t = lab.test("arch_clone");
        QVERIFY(t.ok());
        QVERIFY(!t.value().passed);  // alias of contour_arch detected
        DiscoveryLab lab2;
        QVERIFY(lab2.propose("golden_angle_melody", "d", "original").ok());
        QVERIFY(lab2.implement("golden_angle_melody", goldenAngleInfo(), goldenAngleFn()).ok());
        QVERIFY(lab2.test("golden_angle_melody").value().passed);
        QVERIFY(lab2.audition("golden_angle_melody", 10, 300.0).ok());
        QVERIFY(lab2.review("golden_angle_melody", "test-reviewer", false, "not musical enough").ok());
        QVERIFY(!lab2.promote("golden_angle_melody").ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_lab, TestLab)
#include "test_lab.moc"
