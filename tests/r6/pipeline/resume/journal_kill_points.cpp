// MG-971 (Round 7 HB): governance.r6_journal_kill_points (and shards _2.._4), converted from
// tests/r6/pipeline/resume/test_journal_kill_points.py. The reference run lists its kill points in order; the first
// point of each kind (stage start, stage completion, atomic write, bundling) is always taken and the rest are drawn with
// the fixed seeds 1..56 from all points (CPython's random.Random(seed).randrange(n) + 1, reimplemented test-only in
// tests/r6/hb/pyrandom.h and self-checked against recorded CPython draws), 60 in all. Each run is killed there with its
// whole process tree, resumed, and must reach the reference content root. --shard K/N takes every N-th point of that
// list starting at the K-th (chore C31).
// MG-1200 (gate time): with `--fixture <dir>` the shard adopts a copy of governance.r6_journal_reference's template root
// and reads its labels, reference root and KPT-005 verdict instead of planting, running its own reference and a second
// planting (KPT-005 runs once, in the fixture, which fails on it). `--shard K/8`: K = 3 runs exactly old shard 3/4's
// points (list indexes i with i mod 4 = 2, the timing-sensitive serial shard); the other 45 points are dealt in list
// order, round robin, to K = 1, 2, 4, 5, 6, 7, 8. `--list-points` prints this shard's point indexes and stops.
// Old-to-new map: specs/1200-mg-1200-slowest-default-tier-tests-journal-census-catalog/evidence/test-name-map.md.
// Assertion ids:
// specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_journal_kill_points.md.
#include "journal_common.h"
#include "mg_test_main.h"
#include "pyrandom.h"
#include "report.h"

#include <cstdlib>

namespace {

constexpr std::size_t kTotal = 60;

std::vector<std::size_t> chosen(const std::vector<std::string>& labels) {
    std::vector<std::size_t> points;
    for (const auto& kind : journal::kinds())
        for (std::size_t i = 0; i < labels.size(); ++i)
            if (journal::startsWith(labels[i], kind)) {
                points.push_back(i + 1);
                break;
            }
    const std::size_t forced = points.size();
    for (std::uint64_t seed = 1; seed <= kTotal - forced; ++seed)
        points.push_back(static_cast<std::size_t>(hb::PyRandom(seed).randrange(labels.size())) + 1);
    return points;
}

// MG-1200: true when list index i belongs to shard k of n (n = 8: the layout above; any other n: every n-th index).
bool inShard(std::size_t i, int k, int n) {
    if (n != 8) return static_cast<int>(i % static_cast<std::size_t>(n)) == k - 1;
    if (i % 4 == 2) return k == 3;
    static const int others[] = {1, 2, 4, 5, 6, 7, 8};
    const std::size_t before = i - (i + 1) / 4;  // indexes before i that are not in shard 3 (i mod 4 != 2)
    return others[before % 7] == k;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_journal_kill_points, int argc, char** argv) {
    mgh::Report rep("r6_journal_kill_points");
    const hb::Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS", bins.error))
        return rep.finish();
    const std::string shard = hb::option(argc, argv, "--shard").value_or("1/1");
    const auto slash = shard.find('/');
    const int k = slash == std::string::npos ? 0 : std::atoi(shard.substr(0, slash).c_str());
    const int n = slash == std::string::npos ? 0 : std::atoi(shard.substr(slash + 1).c_str());
    if (!rep.check(k >= 1 && n >= 1 && k <= n, "KPT-006", "--shard must be K/N with 1 <= K <= N")) return rep.finish();
    if (hb::flag(argc, argv, "--list-points")) {
        std::printf("shard %d/%d points:", k, n);
        for (std::size_t i = 0; i < kTotal; ++i)
            if (inShard(i, k, n)) std::printf(" %zu", i);
        std::printf("\n");
        return 0;
    }
    // KPT-SC-1..5: the test-only generator reproduces the recorded CPython draws.
    if (!hb::pyrandomSelfCheck(rep, "KPT-SC")) return rep.finish();
    const auto fixtureDir = hb::option(argc, argv, "--fixture");
    std::unique_ptr<hb::PipelineRoot> p;
    journal::Reference ref;
    std::string kpt005;
    if (fixtureDir) {
        const auto fx = journal::readFixture(*fixtureDir);
        if (!rep.check(fx.ok, "KPT-000", fx.error)) return rep.finish();
        p = hb::PipelineRoot::adoptCopy(bins, fx.templateRoot);
        if (!rep.check(p->ok(), "KPT-000", "template copy: " + p->error())) return rep.finish();
        ref = fx.ref;
        kpt005 = fx.kpt005;
    } else {
        p = hb::three(bins);
        if (!rep.check(p->ok(), "KPT-000", "planted root: " + p->error())) return rep.finish();
        ref = journal::reference(*p, "ref");
        if (!rep.check(ref.ok, "KPT-000", ref.error)) return rep.finish();
    }
    bool allKinds = true;
    for (const auto& kind : journal::kinds()) {
        bool any = false;
        for (const auto& l : ref.labels) any = any || journal::startsWith(l, kind);
        allKinds = allKinds && any;
    }
    // KPT-001: the reference run lists every kill point kind.
    if (!rep.check(allKinds, "KPT-001", "reference run lacks a kill point kind")) return rep.finish();
    const auto points = chosen(ref.labels);
    int ok = 0, mine = 0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (!inShard(i, k, n)) continue;
        ++mine;
        const std::size_t at = points[i];
        const std::string want = ref.labels[at - 1];
        const auto kr = journal::killed(*p, "k" + std::to_string(i), at);
        const std::string tag = "#" + std::to_string(i) + " point " + std::to_string(at);
        if (!rep.check(kr.label && *kr.label == want, "KPT-002",
                       tag + ": paused at " + journal::rootText(kr.label) + ", want " + want + " " + kr.error))
            continue;
        const auto r = journal::resume(*p, kr.folder);
        if (!rep.check(r.code() == 0 && r.str("outcome") == "complete", "KPT-003", tag + " " + want + ": resume " + r.brief()))
            continue;
        if (rep.check(hb::contentRoot(kr.folder) == ref.root, "KPT-004",
                      tag + " " + want + ": resumed content root differs from the reference"))
            ++ok;
    }
    // KPT-005 (equivalent of the MG-950 cross-tool agreement): an independent planting reaches the same reference root.
    // With --fixture it ran once in governance.r6_journal_reference, which fails on it; the shard prints the verdict.
    if (fixtureDir) {
        std::printf("KPT-005 (governance.r6_journal_reference): %s\n", kpt005.c_str());
    } else {
        auto q = hb::three(bins);
        const auto ref2 = q->ok() ? journal::reference(*q, "ref") : journal::Reference{};
        rep.check(ref2.ok && ref2.root == ref.root, "KPT-005",
                  "reference content roots differ between two plantings " + ref2.error);
    }
    std::printf("shard %d/%d: %d/%d of the %zu kill points of %zu resumed to the reference root\n", k, n, ok, mine,
                points.size(), ref.labels.size());
    return rep.finish();
}
