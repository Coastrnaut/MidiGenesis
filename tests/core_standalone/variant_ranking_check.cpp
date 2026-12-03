// Qt-free MG-506 variant ranking check (mg_core only; every preset including core-only). Candidates of bass@s01 add one
// note of different pitch (and one near-duplicate that differs only in velocity). Oracle: objective values recomputed
// independently and the weighted mean of known criteria; choices: 1/(1+e^-s) of an independent Bradley-Terry fit;
// uncompared candidates are unknown, never zero; "unknown last" moves them after fully known ones; candidates with no
// known criterion are last and say why; diversity penalizes the near-duplicate by exactly diversity x similarity and the
// explanation names the earlier position; identical inputs give identical rankings (twice, reopen, read-only); the
// inputs hash follows the inputs; refusals; nothing is written; 64-candidate timing printed.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <map>
#include <set>
#include <string>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/orchestration/preference_feedback.h"
#include "midigenesis/orchestration/variant_ranking.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
bool near(double a, double b) { return std::fabs(a - b) <= 1e-9; }

// A candidate adding one Bass note at bar 1 + half bar with the given pitch and velocity.
Result<StoredCandidate> addNote(ws::WorkspaceService& song, const ws::TaskId& task, int pitch, int velocity) {
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, mgtest::kModeBar / 2, mgtest::kModeBar / 4, velocity}};
    auto r = checkNotePatch(base.value().envelope.score, IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", "patch"};
    return storeIngestedCandidate(song, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "offline", "scripted-fixture", true},
                                  base.value(), r, ws::UtcTime{1700000000000});
}

std::optional<double> metricOf(ws::WorkspaceService& song, const std::string& record, const std::string& id) {
    auto l = loadCandidate(song, record).take();
    for (const auto& v : analysis::computeSymbolicMetrics(l.envelope.score))
        if (v.id == id) return v.unknown ? std::nullopt : std::optional<double>(v.value);
    return std::nullopt;
}

int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "rank", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const ws::TaskId task = mgtest::taskId(sessions, sid, "bass@s01");
    const auto c1 = addNote(song, task, 70, 96).take();  // widest range
    const auto c2 = addNote(song, task, 30, 96).take();
    const auto c3 = addNote(song, task, 52, 96).take();
    const auto c4 = addNote(song, task, 70, 60).take();  // near-duplicate of c1 (velocity only)
    const std::vector<std::string> all{c1.recordHash, c2.recordHash, c3.recordHash, c4.recordHash};
    const std::string metric = "pitch.range_semitones";
    const std::size_t e0 = events(store);

    // 1. One metric criterion: values and order equal an independent calculation.
    RankingCriteria crit;
    crit.metrics = {MetricCriterion{metric, analysis::ObjectiveSense::More, 1.0, 0.0, 1.0}};
    auto r1 = rankVariants(song, all, crit).take();
    CHECK(r1.order.size() == 4);
    std::vector<std::pair<double, std::size_t>> oracle;
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto v = metricOf(song, all[i], metric);
        CHECK(v.has_value());
        oracle.push_back({*v, i});
    }
    std::stable_sort(oracle.begin(), oracle.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (std::size_t k = 0; k < oracle.size(); ++k) {
        const auto& row = r1.order[k];
        CHECK(row.position == k + 1 && row.candidate == all[oracle[k].second]);
        CHECK(row.relevance && near(*row.relevance, oracle[k].first));
        CHECK(row.criteria.size() == 1 && row.criteria[0].value && near(*row.criteria[0].value, oracle[k].first));
        CHECK(row.unknown.empty() && near(row.knownWeightShare, 1.0));
        CHECK(row.explanation.find("relevance") != std::string::npos && row.explanation.find(metric) != std::string::npos);
    }
    // c1 and c4 tie on range; the earlier input wins.
    CHECK(r1.order[0].candidate == c1.recordHash && r1.order[1].candidate == c4.recordHash);
    // Less sense reverses the scale.
    RankingCriteria less = crit;
    less.metrics[0].sense = analysis::ObjectiveSense::Less;
    auto rl = rankVariants(song, all, less).take();
    CHECK(rl.order.back().candidate == c4.recordHash || rl.order.back().candidate == c1.recordHash);

    // 2. Choices: c1 preferred over c2 twice, c2 over c1 once; c3 and c4 never compared (unknown, not zero).
    CHECK(recordPreference(song, ids, {c1.recordHash, c2.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1700000500000}).ok());
    CHECK(recordPreference(song, ids, {c2.recordHash, c1.recordHash, PreferenceChoice::Second, ""}, TaskActor::user(), ws::UtcTime{1700000501000}).ok());
    CHECK(recordPreference(song, ids, {c2.recordHash, c1.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1700000502000}).ok());
    const std::size_t e1 = events(store);
    std::vector<pref::Comparison> comps = {{c1.recordHash, c2.recordHash, 1, "", pref::Provenance::User},
                                           {c2.recordHash, c1.recordHash, -1, "", pref::Provenance::User},
                                           {c2.recordHash, c1.recordHash, 1, "", pref::Provenance::User}};
    auto fit = pref::fitBradleyTerry(comps).take();
    std::map<std::string, double> expect;
    for (const auto& s : fit.ranking) expect[s.id] = 1.0 / (1.0 + std::exp(-s.strength));
    RankingCriteria withPref = crit;
    withPref.preferenceWeight = 1.0;
    auto r2 = rankVariants(song, all, withPref).take();
    CHECK(r2.preferenceChoices == 3 && r2.preferenceSufficiency == fit.sufficiency && r2.preferenceLabel == fit.dataLabel);
    CHECK(r2.preferenceRecords.size() == 3);
    for (const auto& row : r2.order) {
        const auto& pc = row.criteria.back();
        CHECK(pc.name == "your choices");
        if (row.candidate == c1.recordHash || row.candidate == c2.recordHash) {
            CHECK(pc.value && near(*pc.value, expect[row.candidate]));
            CHECK(row.unknown.empty());
            const double m = *row.criteria[0].value;
            CHECK(row.relevance && near(*row.relevance, (m + *pc.value) / 2.0));
        } else {
            CHECK(!pc.value && row.unknown == std::vector<std::string>{"your choices"});
            CHECK(near(row.knownWeightShare, 0.5) && row.relevance && near(*row.relevance, *row.criteria[0].value));
            CHECK(row.explanation.find("Unknown:") != std::string::npos);
        }
    }
    // Unknown last: the fully known candidates (c1, c2) come first.
    RankingCriteria unknownLast = withPref;
    unknownLast.unknowns = UnknownPlacement::UnknownLast;
    auto r3 = rankVariants(song, all, unknownLast).take();
    std::set<std::string> firstTwo{r3.order[0].candidate, r3.order[1].candidate};
    CHECK((firstTwo == std::set<std::string>{c1.recordHash, c2.recordHash}));
    CHECK(r3.order[2].explanation.find("placed after the fully measured candidates") != std::string::npos);
    // Choices only: candidates with no known criterion are last, with the reason.
    RankingCriteria prefOnly;
    prefOnly.preferenceWeight = 1.0;
    auto r4 = rankVariants(song, all, prefOnly).take();
    CHECK(!r4.order[2].relevance && !r4.order[3].relevance);
    CHECK(r4.order[3].explanation.find("no criterion could be measured") != std::string::npos);
    CHECK(r4.order[0].relevance && r4.order[1].relevance);

    // 3. Diversity: c4 duplicates c1 melodically (similarity 1); with diversity it is penalized by diversity x 1.
    const auto fp1 = analysis::invariantFingerprint(loadCandidate(song, c1.recordHash).take().envelope.score);
    const auto fp4 = analysis::invariantFingerprint(loadCandidate(song, c4.recordHash).take().envelope.score);
    const auto sim = analysis::compareFingerprints(fp1, fp4);
    CHECK(sim.known && near(sim.similarity, 1.0));
    RankingCriteria diverse = crit;
    diverse.diversity = 0.5;
    auto r5 = rankVariants(song, all, diverse).take();
    CHECK(r5.order[0].candidate == c1.recordHash && r5.order[0].diversityPenalty == 0.0);
    const RankedVariant* dup = nullptr;
    for (const auto& row : r5.order)
        if (row.candidate == c4.recordHash) dup = &row;
    CHECK(dup && dup->similarity && dup->similarTo >= 1);
    CHECK(near(dup->diversityPenalty, 0.5 * *dup->similarity));
    CHECK(dup->position >= 2);  // never ahead of the candidate it duplicates
    CHECK(dup->explanation.find("Most similar to position") != std::string::npos);
    CHECK(dup->selectionValue && near(*dup->selectionValue, 0.5 * *dup->relevance - dup->diversityPenalty));

    // 4. Reproducible; inputs hash follows the inputs; nothing written; no approval path.
    CHECK(rankVariants(song, all, withPref).take().toJson().dump() == r2.toJson().dump());
    CHECK(rankVariants(song, all, diverse).take().inputsHash == r5.inputsHash);
    CHECK(r5.inputsHash != r1.inputsHash && r2.inputsHash != r1.inputsHash && r1.inputsHash.size() == 64);
    std::vector<std::string> reordered{c2.recordHash, c1.recordHash, c3.recordHash, c4.recordHash};
    CHECK(rankVariants(song, reordered, crit).take().inputsHash != r1.inputsHash);
    CHECK(r2.text().find(kVariantRankingNote) != std::string::npos);
    CHECK(rankTaskVariants(song, task, withPref).take().toJson().dump() == r2.toJson().dump());
    CHECK(events(store) == e1);
    (void)e0;
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        CHECK(rankVariants(reopened, all, withPref).take().toJson().dump() == r2.toJson().dump());
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(rankVariants(ro, all, diverse).take().toJson().dump() == r5.toJson().dump());
        store.setReadOnly(false);
    }

    // 5. Refusals.
    CHECK(rankVariants(song, {}, crit).error().code == "orch.rank.count");
    CHECK(rankVariants(song, {c1.recordHash, c1.recordHash}, crit).error().code == "orch.rank.duplicate");
    CHECK(rankVariants(song, all, RankingCriteria{}).error().code == "orch.rank.criteria");
    RankingCriteria bad = crit;
    bad.metrics[0].metric = "no.such.metric";
    CHECK(rankVariants(song, all, bad).error().code == "orch.rank.metric");
    bad = crit;
    bad.metrics[0].weight = 0.0;
    CHECK(rankVariants(song, all, bad).error().code == "orch.rank.weight");
    bad = crit;
    bad.diversity = 1.5;
    CHECK(rankVariants(song, all, bad).error().code == "orch.rank.weight");
    bad = crit;
    bad.preferenceWeight = -1.0;
    CHECK(rankVariants(song, all, bad).error().code == "orch.rank.weight");
    bad = crit;
    bad.metrics[0].sense = analysis::ObjectiveSense::Target;
    bad.metrics[0].low = 0.8;
    bad.metrics[0].high = 0.2;
    CHECK(rankVariants(song, all, bad).error().code == "orch.rank.weight");
    auto other = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
    CHECK(rankVariants(song, {c1.recordHash, other.recordHash}, crit).error().code == "orch.rank.task");
    CHECK(!rankVariants(song, {c1.recordHash, std::string(64, 'e')}, crit).ok());

    // 6. 64 candidates with variety: timing (measured on this host, printed; not a claim beyond this fixture).
    {
        std::vector<std::string> many;
        for (int p = 24; many.size() < kMaxRankedVariants; ++p) {
            auto c = addNote(song, task, p, 90);
            CHECK(c.ok());
            many.push_back(c.value().recordHash);
        }
        RankingCriteria d = crit;
        d.diversity = 0.3;
        const auto t0 = std::chrono::steady_clock::now();
        auto r = rankVariants(song, many, d);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(r.ok() && r.value().order.size() == kMaxRankedVariants);
        std::vector<std::string> more = many;
        more.push_back(c1.recordHash);
        CHECK(rankVariants(song, more, d).error().code == "orch.rank.count");
        std::printf("variant_ranking_check: 64 candidates with variety ranked in %lld ms\n", static_cast<long long>(ms));
    }
    std::printf("variant_ranking_check: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(variant_ranking_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "variant_ranking_check: unexpected exception: %s\n", e.what());
        return 1;
    }
}
