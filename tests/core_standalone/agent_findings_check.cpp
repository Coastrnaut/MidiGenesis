// Qt-free MG-472 agent findings check (mg_core only; every preset including core-only). On the mode fixture (20-bar Bass
// song; sections intro 1-4, verse 5-12, chorus 13-20; guided session over the song plan) it stores a three-finding
// critic report (severity 0.8 / 0.5 / 0.2, one cited note that exists and one that does not), a rationale with one
// finding at bar 14 and a critique round record, then checks the findings view against an oracle: every field equals the
// stored records, severity levels only from recorded values ("not recorded" otherwise), order, navigation targets
// (bar 6 -> ticks 9600..11520 in "verse", present and missing notes, bars outside the song), registry caveats with the
// measurement basis, the stated-finding label, no listening or reasoning claims, idempotent recording, empty report,
// invalid findings, unknown task and read-only refusals, damaged records as notes, viewing writes nothing, and a
// 64-task x 64-finding timing smoke. Scripted fixtures only: no provider is contacted.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/agent_findings.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
bool honest(const std::string& t) {
    if (claimsListening(t)) return false;
    for (const char* bad : {"chain of thought", "thinking", "Thinking", "reasoning trace", "the model reasoned", "thought process"})
        if (t.find(bad) != std::string::npos) return false;
    return true;
}
const ws::TaskId* taskOfKind(const SessionView& v, TaskKind k) {
    for (const auto& t : v.tasks)
        if (t.kind == k) return &t.record.id;
    return nullptr;
}
StableId noteAtBar(const Composition& c, int bar1) {
    for (const auto& n : c.tracks[0].notes)
        if (n.start == (bar1 - 1) * mgtest::kModeBar) return n.id;
    return 0;
}
CriticFinding finding(const std::string& metric, const std::string& kind, int bar, int bars, const std::string& track, double sev,
                      std::vector<StableId> notes, std::string text) {
    CriticFinding f;
    f.id = metric + "@" + kind + std::to_string(bar);
    f.metric = metric;
    f.kind = kind;
    f.bar = bar;
    f.bars = bars;
    f.track = track;
    f.trackIndex = track.empty() ? -1 : 0;
    f.value = 0.9;
    f.typical = 0.5;
    f.deviation = 0.4;
    f.severity = sev;
    f.confidence = 0.7;
    f.noteIds = std::move(notes);
    f.suggestedRole = "bass_specialist";
    f.text = std::move(text);
    f.suggestion = "Consider varying the register here.";
    return f;
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "findings", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto view0 = sessions.load(sid).take();
    const ws::TaskId harmony = *taskOfKind(view0, TaskKind::Harmony);
    const ws::TaskId review = *taskOfKind(view0, TaskKind::Review);
    const Composition head = song.snapshot("main").take().envelope.score;
    const StableId bar6 = noteAtBar(head, 6);
    CHECK(bar6 != 0);
    const std::string metric = analysis::metricRegistry().front().id;
    const auto* spec = analysis::findMetricSpec(metric);
    CHECK(spec != nullptr);

    // Severity levels (FR-003).
    CHECK(severityLevelOf(0.67) == SeverityLevel::High && severityLevelOf(0.669) == SeverityLevel::Medium);
    CHECK(severityLevelOf(0.34) == SeverityLevel::Medium && severityLevelOf(0.0) == SeverityLevel::Low);
    CHECK(severityLevelOf(std::nullopt) == SeverityLevel::NotRecorded && severityLevelName(SeverityLevel::NotRecorded) == "not recorded");
    CHECK(findingSourceName(FindingSource::CritiqueRound) == "critique_round");

    // Record a critic report (FR-001).
    CriticReport report;
    report.metrics = {metric};
    report.basis = "registered symbolic metrics";
    report.findings = {finding(metric, "bar", 6, 1, "Bass", 0.8, {bar6, 999999}, "Bass measures high in bar 6."),
                       finding(metric, "bar", 2, 1, "", 0.2, {}, "Bar 2 measures low."),
                       finding(metric, "phrase", 17, 2, "Bass", 0.5, {}, "Phrase at bar 17 deviates.")};
    report.unknowns = {{"other.metric", "no chords"}};
    const std::size_t e0 = events(store);
    auto rec = recordCriticFindings(song, ids, harmony, report, ws::UtcTime{1700000100000});
    CHECK(rec.ok() && rec.value() == 1);
    CHECK(events(store) == e0 + 1);
    auto again = recordCriticFindings(song, ids, harmony, report, ws::UtcTime{1700000200000});
    CHECK(again.ok() && again.value() == 0 && events(store) == e0 + 1);
    CHECK(recordCriticFindings(song, ids, harmony, CriticReport{}, ws::UtcTime{1700000200000}).value() == 0);
    {
        CriticReport bad = report;
        bad.findings[0].severity = 1.5;
        auto r = recordCriticFindings(song, ids, harmony, bad, ws::UtcTime{1700000200000});
        CHECK(!r.ok() && r.error().code == "orch.findings.record");
        bad = report;
        bad.findings[1].bar = 0;
        CHECK(recordCriticFindings(song, ids, harmony, bad, ws::UtcTime{1}).error().code == "orch.findings.record");
        bad = report;
        bad.findings[1].text = std::string(501, 'x');
        CHECK(recordCriticFindings(song, ids, harmony, bad, ws::UtcTime{1}).error().code == "orch.findings.record");
        bad = report;
        bad.findings[1].text = "line\nbreak";
        CHECK(recordCriticFindings(song, ids, harmony, bad, ws::UtcTime{1}).error().code == "orch.findings.record");
        auto ghost = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        CHECK(recordCriticFindings(song, ids, ghost, report, ws::UtcTime{1}).error().code == "orch.findings.task");
        CHECK(events(store) == e0 + 1);
    }

    // A stated finding (MG-455 rationale) and a critique round (MG-374) as further durable sources.
    auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s03", "main").take();
    CHECK(recordCandidateRationale(song, ids, CandidateRationale{cand.recordHash, RationaleSource::Result, "Adds a pickup.", {{"Bass", 14, "Leaves space before the chorus hook."}}},
                                   ws::UtcTime{1700000300000})
              .ok());
    CritiqueRoundRecord round;
    round.loop = "loop1";
    round.round = 1;
    round.seed = 3;
    round.baseToken = song.snapshot("main").take().token.str();
    round.kept = false;
    round.reason = "no improvement";
    round.findingId = metric + "@bar2";
    round.citation = CritiqueCitation{"critic", metric, "bar", "", 3, 1, 0.31, 0.52, -0.21};
    round.patchHash = std::string(64, 'a');
    round.revisionAfter = "r";
    {
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kCritiqueRoundEvent, review.str(), critiqueRoundToJson(round).dump(),
                                              ws::UtcTime{1700000400000}})
                  .ok());
        CHECK(tx->commit().ok());
    }

    // The view (FR-002..FR-008).
    const std::size_t e1 = events(store);
    auto fv = buildFindingsView(song, sessions, sid);
    CHECK(fv.ok());
    CHECK(events(store) == e1);
    const auto& v = fv.value();
    CHECK(v.notes.empty());
    CHECK(v.findings.size() == 5);
    const auto& f0 = v.findings[0];
    CHECK(f0.source == FindingSource::Critic && f0.severity && *f0.severity == 0.8 && f0.level == SeverityLevel::High);
    CHECK(f0.task == harmony && f0.taskKey == "harmony@song" && f0.role == "harmony_specialist" && f0.metric == metric && f0.kind == "bar");
    CHECK(f0.explanation == "Bass measures high in bar 6." && f0.suggestion == "Consider varying the register here.");
    CHECK(f0.value && *f0.value == 0.9 && f0.typical && *f0.typical == 0.5 && f0.deviation && *f0.deviation == 0.4 && f0.confidence && *f0.confidence == 0.7);
    CHECK(f0.track == "Bass" && f0.bar == 6 && f0.bars == 1 && f0.at.ms == 1700000100000);
    CHECK(f0.target.track == "Bass" && f0.target.fromBar == 6 && f0.target.toBar == 6 && f0.target.fromTick == 9600 && f0.target.toTick == 11520);
    CHECK((f0.target.sections == std::vector<std::string>{"verse"}) && f0.target.inSong);
    CHECK((f0.target.notes == std::vector<StableId>{bar6}) && (f0.target.missingNotes == std::vector<StableId>{999999}));
    CHECK(f0.caveats.size() >= 3);
    bool basis = false, direction = false;
    for (const auto& c : f0.caveats) {
        basis = basis || c == kMeasurementBasis;
        direction = direction || c.find(spec->direction) != std::string::npos;
    }
    CHECK(basis && direction);
    CHECK(f0.where().find("bars 6-6") != std::string::npos && f0.where().find("verse") != std::string::npos);
    CHECK(f0.text().find("high") != std::string::npos && f0.text().find("harmony_specialist") != std::string::npos);
    const auto& f1 = v.findings[1];
    CHECK(f1.level == SeverityLevel::Medium && f1.bar == 17 && f1.bars == 2 && f1.target.fromBar == 17 && f1.target.toBar == 18);
    CHECK((f1.target.sections == std::vector<std::string>{"chorus"}));
    const auto& f2 = v.findings[2];
    CHECK(f2.level == SeverityLevel::Low && f2.track.empty() && f2.target.track.empty() && (f2.target.sections == std::vector<std::string>{"intro"}));
    const auto& f3 = v.findings[3];
    CHECK(f3.source == FindingSource::CritiqueRound && !f3.severity && f3.level == SeverityLevel::NotRecorded && f3.task == review);
    CHECK(f3.metric == metric && f3.bar == 3 && f3.value && *f3.value == 0.31 && f3.typical && *f3.typical == 0.52 && f3.deviation && *f3.deviation == -0.21);
    CHECK(f3.text().find("severity not recorded") != std::string::npos);
    const auto& f4 = v.findings[4];
    CHECK(f4.source == FindingSource::Result && !f4.severity && f4.metric.empty() && f4.kind == "stated" && f4.candidate == cand.recordHash);
    CHECK(f4.explanation == "Leaves space before the chorus hook." && f4.bar == 14 && f4.track == "Bass" && f4.role == "bass_specialist");
    CHECK((f4.caveats == std::vector<std::string>{kStatedFindingCaveat}));
    CHECK((f4.target.sections == std::vector<std::string>{"chorus"}) && f4.target.fromTick == 13 * mgtest::kModeBar);
    for (const auto& f : v.findings) CHECK(honest(f.text()));
    // MG-2243 AC-1: severity and support both shown, from the records only; a planted line without the support is caught.
    {
        auto bothShown = [](const AgentFinding& f, const std::string& line) {
            const std::string sev = f.severity ? "severity (" : "severity not recorded";
            return line.find(sev) != std::string::npos && line.find(", support: " + f.supportText()) != std::string::npos;
        };
        CHECK(f0.supportText() == "confidence 0.7; 1 of 2 cited notes present");
        CHECK(f0.text().find("high severity (0.8), support: confidence 0.7; 1 of 2 cited notes present - ") != std::string::npos);
        for (const auto& f : v.findings) CHECK(bothShown(f, f.text()));
        for (const auto& f : v.findings) CHECK(v.text().find(f.text()) != std::string::npos);
        std::string planted = f0.text();
        planted.erase(planted.find(", support: "), std::string(", support: ").size() + f0.supportText().size());
        CHECK(!bothShown(f0, planted));
        AgentFinding a;
        CHECK(a.supportText() == "support not recorded");
        a.confidence = 0.6;
        CHECK(a.supportText() == "confidence 0.6; no notes cited");
        a.confidence.reset();
        a.noteIds = {1, 2};
        a.target.notes = {1, 2};
        CHECK(a.supportText() == "confidence not recorded; 2 of 2 cited notes present");
        a.target.notes.clear();
        a.confidence = 0.123456;
        CHECK(a.supportText() == "confidence 0.123; 0 of 2 cited notes present");
        std::printf("agent_findings_check: support statements and the planted line without support checked\n");
    }
    CHECK(honest(v.text()) && v.text().find("Leaves space before the chorus hook.") != std::string::npos);

    // Targets outside the song, caveats of an unregistered metric.
    {
        auto t = resolveTarget(head, "Bass", 40, 2, {});
        CHECK(!t.inSong && t.sections.empty() && t.fromBar == 40 && t.toBar == 41);
        auto c = resolveTarget(head, "", 0, 0, {});
        CHECK(c.fromBar == 1 && c.toBar == 1 && c.fromTick == 0);
        CHECK((metricCaveats("no.such.metric") == std::vector<std::string>{kUnregisteredMetricCaveat}));
        // MG-2243 AC-5: whole song only for bars 1..last (or beyond) without cited notes, and only in a song with bars.
        auto whole = resolveTarget(head, "Bass", 1, 20, {});
        CHECK(whole.wholeSong && whole.text() == "Bass, whole song");
        CHECK(resolveTarget(head, "", 1, 30, {}).wholeSong && resolveTarget(head, "", 1, 30, {}).text() == "all tracks, whole song");
        CHECK(!resolveTarget(head, "Bass", 1, 19, {}).wholeSong);
        CHECK(!resolveTarget(head, "Bass", 1, 20, {head.tracks[0].notes[0].id}).wholeSong);
        CHECK(!resolveTarget(head, "Bass", 6, 1, {}).wholeSong);
        CHECK(!resolveTarget(Composition{}, "", 1, 1, {}).wholeSong);
        // planted: a target that claims whole song text without meeting the rule is told apart by the rule
        auto planted = resolveTarget(head, "Bass", 6, 1, {});
        planted.wholeSong = true;
        CHECK(planted.text() == "Bass, whole song" && resolveTarget(head, "Bass", 6, 1, {}).text() != planted.text());
    }

    // Damaged record: reported as a note, the rest still listed (FR-008).
    {
        auto tx = store.write().take();
        Json p = Json::object();
        p["schema"] = Json(kCriticFindingsSchema);
        p["record"] = Json(std::string(64, 'b'));
        p["findings"] = Json(1);
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kCriticFindingsEvent, harmony.str(), p.dump(), ws::UtcTime{1700000500000}}).ok());
        CHECK(tx->commit().ok());
        auto dv = buildFindingsView(song, sessions, sid);
        CHECK(dv.ok() && dv.value().notes.size() == 1 && dv.value().findings.size() == 5);
        CHECK(dv.value().notes[0].find("harmony@song") != std::string::npos);
    }

    // Read-only: viewing works, recording refused.
    store.setReadOnly(true);
    CHECK(buildFindingsView(song, sessions, sid).ok());
    CriticReport other = report;
    other.findings.pop_back();
    CHECK(recordCriticFindings(song, ids, review, other, ws::UtcTime{1}).error().code == "ws.service.read_only");
    store.setReadOnly(false);
    CHECK(!buildFindingsView(song, sessions, ws::processIdGenerator().next<ws::IdKind::Session>().take()).ok());

    // Timing smoke (NFR-003): 64 tasks x 64 findings.
    {
        ws::MemoryWorkspaceStore big;
        auto s2 = ws::WorkspaceService::create(big, "big", ids).take();
        auto p2 = ws::DocumentBridge::attach(s2).take();
        CHECK(p2.edit(mgtest::modeSong(), "seed").ok());
        std::vector<SongSection> secs;
        for (int i = 0; i < 15; ++i) secs.push_back({"s" + std::to_string(i), i + 1, i + 1});
        SessionService ss(big, ids, mgtest::StepClock{});
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto sv = ss.create(cfg, planSongDag(secs).take(), TaskActor::user()).take();
        CHECK(sv.tasks.size() == 64);
        CriticReport many;
        for (int i = 0; i < 64; ++i) many.findings.push_back(finding(metric, "bar", 1 + (i % 15), 1, "Bass", (i % 10) / 10.0, {}, "f" + std::to_string(i)));
        for (const auto& t : sv.tasks) CHECK(recordCriticFindings(s2, ids, t.record.id, many, ws::UtcTime{1700000000000}).value() == 1);
        const auto t0 = std::chrono::steady_clock::now();
        auto bv = buildFindingsView(s2, ss, sv.record.id);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(bv.ok() && bv.value().findings.size() == 64 * 64);
        std::printf("timing: 4096 findings in %lld ms\n", static_cast<long long>(ms));
#ifdef NDEBUG
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 2000);
#endif
#endif
    }
    std::printf("agent_findings_check: OK\n");
    return 0;
}

MG_TEST_MAIN(agent_findings_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
