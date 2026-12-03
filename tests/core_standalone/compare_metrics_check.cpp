// Qt-free MG-502 compare metrics check (mg_core only; every preset including core-only): two scripted candidates of
// bass@s01 (one added note each, different pitches) and their base version are compared. Oracle: an independent
// computeSymbolicMetrics on each loaded stored version (raw, normalized, confidence, unknown); harmony metrics of the
// chordless fixture are unknown and carry no number; target fits equal interpretMetric for no style and for a chosen
// style; differences only when both values are known; localized findings equal localizeMetric's flagged slices;
// provenance names every input; the fingerprint is identical twice and after reopen and changes with the inputs; no
// aggregate score and no forbidden phrases; refusals; nothing is written; read-only workspaces compare.
#include "mg_test_main.h"
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/orchestration/compare_metrics.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::map<std::string, analysis::MetricValue> byId(const Composition& c) {
    std::map<std::string, analysis::MetricValue> m;
    for (auto& v : analysis::computeSymbolicMetrics(c)) m[v.id] = v;
    return m;
}
bool near(double a, double b) { return std::fabs(a - b) <= 1e-12 || (std::isnan(a) && std::isnan(b)); }
bool scoreKey(const Json& j) {
    if (j.isArray()) {
        for (const auto& e : j.asArray())
            if (scoreKey(e)) return true;
    }
    if (!j.isObject()) return false;
    for (const auto& [k, v] : j.asObject()) {
        if (k.find("score") != std::string::npos || k.find("rank") != std::string::npos || k == "best") return true;
        if (scoreKey(v)) return true;
    }
    return false;
}
std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
}  // namespace

MG_TEST_MAIN(compare_metrics_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "compare", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 52).take();
    auto c3 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
    const auto l1 = loadCandidate(song, c1.recordHash).take();
    const auto l2 = loadCandidate(song, c2.recordHash).take();
    const auto base = song.snapshotAt(c1.record.baseRevision.str()).take();
    const std::size_t eventsBefore = events(store);
    const auto mainBefore = song.snapshot("main").take().token.str();

    CompareMetricsRequest req;
    req.candidates = {c1.recordHash, c2.recordHash};
    auto r = compareCandidateMetrics(song, req);
    CHECK(r.ok());
    const MetricComparison cmp = r.value();

    // Columns and provenance.
    CHECK(cmp.columns.size() == 3);
    CHECK(cmp.columns[0].base && cmp.columns[0].label == "base" && cmp.columns[0].revision == c1.record.baseRevision.str());
    CHECK(cmp.columns[0].versionHash == base.revision.envelopeHash);
    CHECK(cmp.columns[1].candidate == c1.recordHash && cmp.columns[2].candidate == c2.recordHash);
    CHECK(cmp.columns[1].versionHash == c1.record.candidateHash && cmp.columns[1].revision == c1.record.candidateRevision.str());
    CHECK(cmp.columns[1].role == "bass_specialist" && cmp.columns[1].model == "scripted-fixture" && cmp.columns[1].mock);
    CHECK(cmp.columns[1].providerProfile == "offline" && cmp.columns[1].task == c1.record.task.str());
    CHECK(cmp.columns[1].baseRevision == c1.record.baseRevision.str());
    CHECK(cmp.columns[1].storedMeasuresAgree.has_value() && *cmp.columns[1].storedMeasuresAgree);
    CHECK(!cmp.basesDiffer);
    CHECK(cmp.metricSchema == analysis::kMetricSchemaVersion && cmp.registeredMetrics == analysis::metricCount());
    CHECK(cmp.style.empty() && cmp.styleSource == "none");
    CHECK(cmp.fingerprint.size() == 64);

    // Rows equal an independent computation on the stored versions.
    const auto mb = byId(base.envelope.score), m1 = byId(l1.envelope.score), m2 = byId(l2.envelope.score);
    CHECK(cmp.rows.size() == analysis::computeSymbolicMetrics(base.envelope.score).size());
    CHECK(cmp.rows.size() >= 100);
    std::size_t unknownCells = 0, deltas = 0, changed = 0;
    for (const auto& row : cmp.rows) {
        CHECK(row.values.size() == 3);
        const auto* spec = analysis::findMetricSpec(row.id);
        CHECK(spec && row.units == spec->units && row.direction == spec->direction && row.confidenceRule == spec->confidence);
        CHECK(row.targetSource == kRegistryNeutralRange && row.targetLow == spec->targetLow && row.targetHigh == spec->targetHigh);
        const analysis::MetricValue* ref[3] = {&mb.at(row.id), &m1.at(row.id), &m2.at(row.id)};
        for (int k = 0; k < 3; ++k) {
            const auto& v = row.values[static_cast<std::size_t>(k)];
            CHECK(v.unknown == ref[k]->unknown);
            CHECK(v.explanation == ref[k]->explanation);
            CHECK(v.fit == analysis::interpretMetric(*ref[k], ""));
            if (v.unknown) {
                ++unknownCells;
                CHECK(!v.delta);
                continue;
            }
            CHECK(near(v.raw, ref[k]->raw) && near(v.value, ref[k]->value) && near(v.confidence, ref[k]->confidence));
            if (k == 0) {
                CHECK(!v.delta);
            } else if (!ref[0]->unknown) {
                CHECK(v.delta && near(*v.delta, ref[k]->value - ref[0]->value));
                CHECK(near(v.deltaConfidence, std::min(ref[k]->confidence, ref[0]->confidence)));
                ++deltas;
            } else {
                CHECK(!v.delta);
            }
        }
        if (row.changed) ++changed;
    }
    CHECK(unknownCells > 0 && deltas > 0 && changed > 0);
    std::printf("compare_metrics_check: %zu rows, %zu unknown cells, %zu differences, %zu changed rows\n", cmp.rows.size(), unknownCells, deltas, changed);

    // Unknown text: spelled "unknown" with the reason, never a number.
    for (const auto& row : cmp.rows)
        if (row.values[1].unknown) {
            const std::string t = row.text(cmp.columns);
            CHECK(t.find("unknown") != std::string::npos);
            break;
        }

    // No aggregate score, no ranking: no JSON member named like a score or rank anywhere, and the comparison's own
    // wording (everything except the registry's metric explanations) has no ranking phrase.
    CHECK(!scoreKey(cmp.toJson()));
    const std::string own = lower(cmp.text().substr(0, cmp.text().find("\n- ")));
    for (const char* bad : {"quality score", "best", "winner", "overall", "recommended"}) CHECK(own.find(bad) == std::string::npos);
    CHECK(cmp.text().find(kCompareMetricsDisclaimer) != std::string::npos);
    CHECK(cmp.toJson()["schema"].asString() == kMetricComparisonSchema);
    CHECK(cmp.toJson()["fingerprint"].asString() == cmp.fingerprint);

    // Localized findings: default = up to 3 most changed known metrics; equal to localizeMetric of the candidate.
    CHECK(!cmp.localizedMetrics.empty() && cmp.localizedMetrics.size() <= kDefaultLocalizedMetrics);
    for (const auto& f : cmp.findings) {
        CHECK(f.column >= 1 && f.column <= 2);
        const auto& music = f.column == 1 ? l1.envelope.score : l2.envelope.score;
        auto L = analysis::localizeMetric(music, f.metric).take();
        bool found = false;
        for (std::size_t i = 0; i < L.flagged.size() && i < kMaxFindingsPerMetric; ++i) {
            const auto& s = L.slices[L.flagged[i].slice];
            if (s.label == f.label && analysis::sliceKindName(s.kind) == f.kind && near(s.deviation, f.deviation)) found = true;
        }
        CHECK(found);
    }
    // Explicit metric list and explicit localization.
    CompareMetricsRequest few = req;
    few.metrics = {"pitch.range_semitones", "rhythm.syncopation"};
    few.localize = std::vector<std::string>{"pitch.range_semitones"};
    auto fr = compareCandidateMetrics(song, few).take();
    CHECK(fr.rows.size() == 2 && fr.rows[0].id == "pitch.range_semitones" && fr.localizedMetrics == few.localize.value());
    few.localize = std::vector<std::string>{};
    CHECK(compareCandidateMetrics(song, few).take().findings.empty());

    // Chosen style: ranges and fits from the style table when it has an entry.
    CompareMetricsRequest styled = req;
    styled.style = "pop_rock";
    auto st = compareCandidateMetrics(song, styled).take();
    CHECK(st.style == "pop_rock" && st.styleSource == "chosen" && st.fingerprint != cmp.fingerprint);
    std::size_t styledRows = 0;
    for (const auto& row : st.rows) {
        const auto t = analysis::findStyleTarget("pop_rock", row.id);
        if (t) {
            ++styledRows;
            CHECK(row.targetSource == "style:pop_rock" && row.targetLow == t->low && row.targetHigh == t->high);
        } else {
            CHECK(row.targetSource == kRegistryNeutralRange);
        }
        CHECK(row.values[1].fit == analysis::interpretMetric(m1.at(row.id), "pop_rock"));
    }
    CHECK(styledRows > 0);

    // Reproducible fingerprint; different input set changes it; candidate as reference.
    CHECK(compareCandidateMetrics(song, req).take().fingerprint == cmp.fingerprint);
    CompareMetricsRequest swapped = req;
    swapped.candidates = {c2.recordHash, c1.recordHash};
    CHECK(compareCandidateMetrics(song, swapped).take().fingerprint != cmp.fingerprint);
    CompareMetricsRequest noBase = req;
    noBase.baseReference = false;
    auto nb = compareCandidateMetrics(song, noBase).take();
    CHECK(nb.columns.size() == 2 && !nb.columns[0].base && nb.columns[0].candidate == c1.recordHash);
    CHECK(!nb.rows[0].values[0].delta);
    // Different bases and tasks are allowed and named.
    CompareMetricsRequest mixed;
    mixed.candidates = {c1.recordHash, c3.recordHash};
    auto mx = compareCandidateMetrics(song, mixed).take();
    CHECK(mx.columns[2].task == c3.record.task.str() && mx.columns[2].task != mx.columns[1].task);

    // Refusals.
    CompareMetricsRequest bad;
    CHECK(compareCandidateMetrics(song, bad).error().code == "orch.compare.count");
    bad.candidates.assign(9, c1.recordHash);
    CHECK(compareCandidateMetrics(song, bad).error().code == "orch.compare.count");
    bad.candidates = {c1.recordHash, c1.recordHash};
    CHECK(compareCandidateMetrics(song, bad).error().code == "orch.compare.duplicate");
    bad.candidates = {c1.recordHash, std::string(64, 'e')};
    CHECK(!compareCandidateMetrics(song, bad).ok());
    bad.candidates = {c1.recordHash};
    bad.metrics = {"no.such.metric"};
    CHECK(compareCandidateMetrics(song, bad).error().code == "orch.compare.metric");
    bad.metrics.clear();
    bad.localize = std::vector<std::string>{"no.such.metric"};
    CHECK(compareCandidateMetrics(song, bad).error().code == "orch.compare.metric");

    // Nothing was written.
    CHECK(events(store) == eventsBefore);
    CHECK(song.snapshot("main").take().token.str() == mainBefore);

    // Reopen and read-only: same fingerprint.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        CHECK(compareCandidateMetrics(reopened, req).take().fingerprint == cmp.fingerprint);
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(compareCandidateMetrics(ro, req).take().fingerprint == cmp.fingerprint);
        store.setReadOnly(false);
    }

    // Eight columns: timing (measured and printed, not a claim beyond this fixture).
    {
        CompareMetricsRequest eight;
        for (int p = 44; eight.candidates.size() < kMaxComparedCandidates; ++p)
            eight.candidates.push_back(mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", p).take().recordHash);
        const auto t0 = std::chrono::steady_clock::now();
        auto e = compareCandidateMetrics(song, eight);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(e.ok() && e.value().columns.size() == 9);
        std::printf("compare_metrics_check: 8 candidates + base, %zu rows in %lld ms\n", e.value().rows.size(), static_cast<long long>(ms));
    }
    std::printf("compare_metrics_check: OK\n");
    return 0;
}
