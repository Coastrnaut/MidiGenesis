// MG-285 paired statistics (written before the implementation). Expected values are computed by hand from the
// definitions: exact signed-rank tail probabilities by counting sign assignments, Holm by the step-down rule,
// rank-biserial by the simple difference formula. All data are constructed test values, not ratings.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/analysis/paired_stats.h"

using namespace mg::stats;

class TestPairedStats : public QObject {
    Q_OBJECT
private slots:
    void allPositiveSix() {
        auto s = wilcoxonSignedRank({1, 2, 3, 4, 5, 6});
        QCOMPARE(s.n, 6);
        QCOMPARE(s.wPlus, 21.0);
        QCOMPARE(s.wMinus, 0.0);
        QVERIFY(s.exact);
        QVERIFY(std::abs(s.pTwoSided - 2.0 / 64.0) < 1e-12);
        QVERIFY(std::abs(s.minAttainableP - 2.0 / 64.0) < 1e-12);
        QCOMPARE(rankBiserial(s), 1.0);
    }
    void oneNegative() {
        // ranks 1..6, W- = 2; P(W- <= 2) = |{}, {1}, {2}| / 64 = 3/64; two-sided 6/64
        auto s = wilcoxonSignedRank({1, -2, 3, 4, 5, 6});
        QCOMPARE(s.wPlus, 19.0);
        QCOMPARE(s.wMinus, 2.0);
        QVERIFY(std::abs(s.pTwoSided - 6.0 / 64.0) < 1e-12);
        QVERIFY(std::abs(rankBiserial(s) - 17.0 / 21.0) < 1e-12);
        // symmetric: negating every difference keeps p and flips r
        auto m = wilcoxonSignedRank({-1, 2, -3, -4, -5, -6});
        QVERIFY(std::abs(m.pTwoSided - s.pTwoSided) < 1e-12);
        QVERIFY(std::abs(rankBiserial(m) + rankBiserial(s)) < 1e-12);
    }
    void zerosDropped() {
        auto s = wilcoxonSignedRank({0, 1, 2, 0, 3, 4, 5, 6});
        QCOMPARE(s.pairs, 8);
        QCOMPARE(s.zeros, 2);
        QCOMPARE(s.n, 6);
        QVERIFY(std::abs(s.pTwoSided - 2.0 / 64.0) < 1e-12);
    }
    void tiesUseMidRanks() {
        // |d| = 1,1,1,2 -> mid-ranks 2,2,2,4; W+ = 8, W- = 2. Doubled ranks 4,4,4,8 over 16 sign sets:
        // P(W+ >= 8) = 4/16, P(W+ <= 8) = 15/16 -> two-sided 0.5
        auto s = wilcoxonSignedRank({1, 1, -1, 2});
        QVERIFY(s.ties);
        QCOMPARE(s.wPlus, 8.0);
        QCOMPARE(s.wMinus, 2.0);
        QVERIFY(std::abs(s.pTwoSided - 0.5) < 1e-12);
        QVERIFY(std::abs(rankBiserial(s) - 0.6) < 1e-12);
    }
    void degenerateInputs() {
        auto z = wilcoxonSignedRank({0, 0, 0});
        QCOMPARE(z.n, 0);
        QCOMPARE(z.pTwoSided, 1.0);
        QCOMPARE(rankBiserial(z), 0.0);
        auto e = wilcoxonSignedRank({});
        QCOMPARE(e.pairs, 0);
        QCOMPARE(e.pTwoSided, 1.0);
        auto nan = wilcoxonSignedRank({std::nan(""), 1.0, INFINITY});
        QCOMPARE(nan.pairs, 1);
        // n = 5: smallest attainable two-sided p is 2/32 > 0.05
        auto five = wilcoxonSignedRank({1, 2, 3, 4, 5});
        QVERIFY(std::abs(five.pTwoSided - 0.0625) < 1e-12);
        QVERIFY(five.minAttainableP > 0.05);
    }
    void normalApproximationAboveLimit() {
        std::vector<double> d;
        for (int i = 1; i <= kExactLimit + 1; ++i) d.push_back(i % 7 == 0 ? -i : i);
        auto s = wilcoxonSignedRank(d);
        QVERIFY(!s.exact);
        QVERIFY(s.pTwoSided < 1e-10);
        // exact at the limit agrees with the approximation in order of magnitude
        std::vector<double> balanced;
        for (int i = 1; i <= kExactLimit; ++i) balanced.push_back(i % 2 ? i : -i);
        auto b = wilcoxonSignedRank(balanced);
        QVERIFY(b.exact);
        QVERIFY(b.pTwoSided > 0.5);
    }
    void holmStepDown() {
        // m = 4: 0.01 <= 0.05/4 rejected; 0.02 > 0.05/3 stops. Adjusted: 0.04, 0.06, 0.08, 1.
        auto h = holm({{"c1", 0.01}, {"c2", 0.04}, {"c3", 0.02}, {"c4", std::nullopt}}, 0.05);
        QCOMPARE(h.size(), std::size_t(4));
        QVERIFY(h[0].rejected);
        QVERIFY(!h[1].rejected && !h[2].rejected && !h[3].rejected);
        QVERIFY(std::abs(h[0].adjustedP - 0.04) < 1e-12);
        QVERIFY(std::abs(h[2].adjustedP - 0.06) < 1e-12);
        QVERIFY(std::abs(h[1].adjustedP - 0.08) < 1e-12);
        QCOMPARE(h[3].adjustedP, 1.0);
        QVERIFY(!h[3].run);
        QCOMPARE(h[3].p, 1.0);
        // the running maximum keeps adjusted p monotone: 0.021 x 1 < 0.02 x 2, so both become 0.04
        auto mono = holm({{"a", 0.02}, {"b", 0.021}}, 0.05);
        QVERIFY(std::abs(mono[0].adjustedP - 0.04) < 1e-12 && std::abs(mono[1].adjustedP - 0.04) < 1e-12);
        // without the not-run cell (m = 3) every cell would be rejected: m is fixed by the plan, not by the data
        auto h3 = holm({{"c1", 0.01}, {"c2", 0.04}, {"c3", 0.02}}, 0.05);
        QVERIFY(h3[0].rejected && h3[1].rejected && h3[2].rejected);
        QVERIFY(holm({}, 0.05).empty());
    }
    void quantileDefinition7() {
        QVERIFY(std::abs(quantile7({4, 1, 3, 2}, 0.25) - 1.75) < 1e-12);
        QCOMPARE(quantile7({5}, 0.9), 5.0);
        QVERIFY(std::isnan(quantile7({}, 0.5)));
        QCOMPARE(median({3, 1, 2}), 2.0);
        QCOMPARE(mean({1, 2, 3, 6}), 3.0);
    }
    void bootstrap() {
        auto a = bootstrapRankBiserial({1, 2, 3, 4, 5, 6}, 2000, 20261130);
        QCOMPARE(a.low, 1.0);
        QCOMPARE(a.high, 1.0);
        QCOMPARE(a.resamples, 2000);
        auto z = bootstrapRankBiserial({0, 0, 0}, 500, 1);
        QCOMPARE(z.degenerate, 500);
        std::vector<double> d = {0.5, -1, 2, 1.5, -0.5, 3, 1, 0.25, -2, 2.5, 1, 0.75};
        auto b1 = bootstrapRankBiserial(d, 10000, 20261130);
        auto b2 = bootstrapRankBiserial(d, 10000, 20261130);
        QCOMPARE(b1.low, b2.low);
        QCOMPARE(b1.high, b2.high);
        QVERIFY(b1.low <= b1.estimate && b1.estimate <= b1.high);
        QVERIFY(b1.low < b1.high);
        QVERIFY(std::abs(b1.estimate - rankBiserial(wilcoxonSignedRank(d))) < 1e-12);
        QCOMPARE(b1.seed, std::uint64_t(20261130));
        QCOMPARE(b1.level, 0.95);
    }
};

MG_QTEST_GUILESS_MAIN(test_paired_stats, TestPairedStats)
#include "test_paired_stats.moc"
