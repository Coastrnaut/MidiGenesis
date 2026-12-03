// Qt-free MG-480 reviewer dashboard check (mg_core only; every preset including core-only). A 20-bar song with three
// sections and a dense burst in the verse; sessions on main (review tasks moved to different states, one task kept at an
// older base after the song changed) and on a draft branch (must not count); kept critique.round records written with
// the MG-374 codec, one citing a finding measured now and one citing a finding that is not measured (no longer flagged).
// Unresolved findings are reproduced by measuring the head again; every count equals the size of its id list; coverage
// per section equals an oracle; unknown metrics are listed apart; the text never presents a score, grade, taste or
// listening claim and always states the measurement basis; an empty song measures nothing honestly; nothing is written.
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/reviewer_dashboard.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

Composition burstSong() {
    Composition c = mgtest::modeSong();
    for (auto& t : c.tracks)
        for (int i = 0; i < 24; ++i) {  // dense sixteenths in bars 9-10 (verse)
            Note n;
            n.id = c.allocateId();
            n.start = 8 * mgtest::kModeBar + i * (mgtest::kModeBar / 12);
            n.duration = mgtest::kModeBar / 16;
            n.pitch = 52 + (i % 7);
            n.velocity = 110;
            t.notes.push_back(n);
        }
    return c;
}

Status appendRound(ws::WorkspaceStore& store, const ws::TaskId& task, const CritiqueRoundRecord& r) {
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{id.value(), kCritiqueRoundEvent, task.str(), critiqueRoundToJson(r).dump(), ws::UtcTime{1700000000000}});
        !s.ok())
        return s;
    return tx.value()->commit();
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
}  // namespace

MG_TEST_MAIN(reviewer_dashboard_check) {
    // Empty song: nothing can be measured, said plainly.
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "empty", ids).take();
        SessionService sessions(store, ids);
        auto d = buildReviewerDashboard(song, sessions, "main");
        CHECK(d.ok() && d.value().unresolvedCount() == 0 && !d.value().criticError.empty());
        CHECK(d.value().text().find("could not be measured") != std::string::npos || d.value().text().find("nothing") != std::string::npos);
    }

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "review", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(burstSong(), "seed").ok());
    CHECK(song.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});

    // Session A on main: plan with one whole-song review task; run it to success.
    const auto sa = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
        CHECK(mgtest::moveTask(sessions, sa, "review@song", to, TaskActor::systemActor()).ok());
    // Session B on main: a review task for the chorus only, left running (pending).
    TaskGraph g;
    CHECK(g.addTask(PlannedTask{"review@chorus", TaskKind::Review, TaskRegion::section("chorus", 13, 20), "reviewer", {}}).ok());
    DurableSessionConfig cfg;
    cfg.branch = "main";
    const auto sb = sessions.create(cfg, g, TaskActor::user()).take().record.id;
    CHECK(mgtest::moveTask(sessions, sb, "review@chorus", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(mgtest::moveTask(sessions, sb, "review@chorus", TaskState::Running, TaskActor::systemActor()).ok());
    // Session C on the draft: a succeeded review that must not count for main.
    const auto sc = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft").take();
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
        CHECK(mgtest::moveTask(sessions, sc, "review@song", to, TaskActor::systemActor()).ok());

    // The critic's own measurement of the head (the oracle for findings).
    const auto head = song.snapshot("main").take();
    CriticInput input;
    input.score = head.envelope.score;
    const CriticReport report = critique(input);
    CHECK(report.error.empty());
    std::printf("critic: %zu findings, %zu unknown metrics, %zu metrics\n", report.findings.size(), report.unknowns.size(), report.metrics.size());
    CHECK(!report.findings.empty());

    // Kept critique rounds on session A's review task: one cites a measured finding, one an absent one.
    const auto reviewTask = mgtest::taskId(sessions, sa, "review@song");
    {
        const auto& f = report.findings.front();
        CritiqueRoundRecord kept;
        kept.loop = "loop1";
        kept.round = 1;
        kept.kept = true;
        kept.findingId = f.id;
        kept.citation = CritiqueCitation{"critic", f.metric, f.kind, f.track, f.bar, f.bars, f.value, f.typical, f.deviation};
        CHECK(appendRound(store, reviewTask, kept).ok());
        CritiqueRoundRecord gone = kept;
        gone.round = 2;
        gone.findingId = "absent@bar99";
        gone.citation.bar = 19;
        gone.citation.kind = "phrase";
        gone.citation.metric = "no_such_metric_now";
        CHECK(appendRound(store, reviewTask, gone).ok());
        CritiqueRoundRecord rolledBack = gone;
        rolledBack.round = 3;
        rolledBack.kept = false;
        rolledBack.citation.metric = "rolled_back_metric";
        CHECK(appendRound(store, reviewTask, rolledBack).ok());
    }

    const std::size_t before = events(store);
    auto built = buildReviewerDashboard(song, sessions, "main");
    CHECK(built.ok());
    const auto& d = built.value();
    CHECK(events(store) == before);  // nothing written
    CHECK(d.revision == head.revision.id && d.basis == kMeasurementBasis);

    // Findings equal the critic's findings, each reproduced by measuring again.
    CHECK(d.findings.size() == report.findings.size());
    CHECK(verifyDashboardFindings(d, head.envelope.score).ok());
    std::set<std::string> ids1;
    for (const auto& f : d.findings) {
        ids1.insert(f.id);
        CHECK(!f.sections.empty());
        CHECK(f.text().find(f.metric) != std::string::npos && f.text().find("bar") != std::string::npos);
    }
    CHECK(ids1.size() == d.unresolvedCount());
    // Tampered value is caught by verification.
    {
        auto tampered = d;
        tampered.findings.front().value += 1.0;
        CHECK(!verifyDashboardFindings(tampered, head.envelope.score).ok());
    }
    // Findings touching the burst are listed under the verse.
    bool verseFlagged = false;
    for (const auto& f : d.findings)
        if (f.bar <= 10 && f.bar + f.bars - 1 >= 9) verseFlagged = verseFlagged || std::count(f.sections.begin(), f.sections.end(), "verse") > 0;
    CHECK(verseFlagged);
    // Section lists equal the findings that overlap each section.
    for (const auto& row : d.coverage) {
        const auto inSection = d.findingIdsInSection(row.section);
        std::size_t n = 0;
        for (const auto& f : d.findings) n += (f.bar <= row.toBar && f.bar + f.bars - 1 >= row.fromBar) ? 1 : 0;
        CHECK(inSection.size() == n);
    }
    // Not measured equals the critic's unknowns.
    CHECK(d.notMeasuredCount() == report.unknowns.size());
    // Critique rounds: the measured citation is targeted; the absent one is no longer flagged; rolled back ignored.
    CHECK(d.resolvedCount() == 1 && d.resolved.front().citation.metric == "no_such_metric_now");
    CHECK(d.resolved.front().text().find("no longer flagged") != std::string::npos);
    CHECK(!d.findings.front().targetedBy.empty());

    // Coverage oracle: whole-song review succeeded at this version covers every section; chorus also has a pending one.
    CHECK(d.coverage.size() == 3);
    for (const auto& row : d.coverage) {
        CHECK(row.status == CoverageStatus::ReviewedCurrent);
        CHECK(std::find(row.tasks.begin(), row.tasks.end(), reviewTask.str()) != row.tasks.end());
        CHECK(std::find(row.tasks.begin(), row.tasks.end(), mgtest::taskId(sessions, sc, "review@song").str()) == row.tasks.end());
    }
    CHECK(d.sectionsWith(CoverageStatus::ReviewedCurrent) == 3);

    // Change the song: the earlier review is now at an older version; the chorus keeps its pending task listed.
    {
        Composition c = head.envelope.score;
        c.tracks[0].notes.front().pitch += 1;
        CHECK(person.edit(c, "small edit").ok());
    }
    auto after = buildReviewerDashboard(song, sessions, "main").take();
    for (const auto& row : after.coverage) {
        CHECK(row.status == CoverageStatus::ReviewedOlder);
        CHECK(row.text().find("older version") != std::string::npos);
    }
    CHECK(after.sectionsWith(CoverageStatus::ReviewedOlder) == 3 && after.sectionsWith(CoverageStatus::ReviewedCurrent) == 0);
    // Draft branch: its own review at its own base.
    auto draft = buildReviewerDashboard(song, sessions, "draft").take();
    CHECK(draft.sectionsWith(CoverageStatus::ReviewedCurrent) == 3);

    // Honest wording.
    const std::string t = lower(d.text());
    CHECK(t.find(lower(kMeasurementBasis)) != std::string::npos);
    for (const char* w : {"grade", "song score", "points", "% good", "quality score", "sounds ", "heard", "listen", "taste certainty", "excellent", "rating"}) {
        if (t.find(w) != std::string::npos) std::fprintf(stderr, "wording found: '%s' in: %s\n", w, t.c_str());
        CHECK(t.find(w) == std::string::npos);
    }
    CHECK(d.countsText().find(std::to_string(d.unresolvedCount())) != std::string::npos);

    // T011: a branch whose only review tasks are running (chorus) and cancelled (whole song): pending / failed / none.
    {
        CHECK(song.createBranch("statuses", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        TaskGraph g2;
        CHECK(g2.addTask(PlannedTask{"review@verse", TaskKind::Review, TaskRegion::section("verse", 5, 12), "reviewer", {}}).ok());
        CHECK(g2.addTask(PlannedTask{"review@chorus", TaskKind::Review, TaskRegion::section("chorus", 13, 20), "reviewer", {}}).ok());
        DurableSessionConfig c2;
        c2.mode = ws::SessionMode::Collaborative;
        c2.branch = "statuses";
        const auto s2 = sessions.create(c2, g2, TaskActor::user()).take().record.id;
        CHECK(mgtest::moveTask(sessions, s2, "review@chorus", TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(mgtest::moveTask(sessions, s2, "review@chorus", TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(mgtest::moveTask(sessions, s2, "review@verse", TaskState::Cancelled, TaskActor::user()).ok());
        auto sd = buildReviewerDashboard(song, sessions, "statuses").take();
        CHECK(sd.coverage.size() == 3);
        CHECK(sd.coverage[0].status == CoverageStatus::None && sd.coverage[0].tasks.empty() && sd.coverage[0].text().find("not reviewed") != std::string::npos);
        CHECK(sd.coverage[1].status == CoverageStatus::Failed && sd.coverage[1].tasks.size() == 1);
        CHECK(sd.coverage[2].status == CoverageStatus::Pending && sd.coverage[2].tasks.size() == 1);
        CHECK(sd.sectionsWith(CoverageStatus::None) == 1 && sd.sectionsWith(CoverageStatus::Failed) == 1 && sd.sectionsWith(CoverageStatus::Pending) == 1);
    }
    // T012: a damaged critique record is a note and is ignored.
    {
        auto tx = store.write().take();
        auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        CHECK(tx->appendEvent(ws::EventRecord{id.value(), kCritiqueRoundEvent, reviewTask.str(), "{\"schema\":\"other\"}", ws::UtcTime{1700000000000}}).ok());
        CHECK(tx->commit().ok());
        auto dd = buildReviewerDashboard(song, sessions, "main").take();
        CHECK(!dd.notes.empty() && dd.notes.front().find("ignored") != std::string::npos);
        CHECK(dd.resolvedCount() == 1);
    }
    // T013: a song without sections has one whole-song row.
    {
        ws::MemoryWorkspaceStore s3;
        ws::IdGenerator ids3;
        auto song3 = ws::WorkspaceService::create(s3, "plain", ids3).take();
        auto p3 = ws::DocumentBridge::attach(song3).take();
        Composition c = burstSong();
        c.sections.clear();
        CHECK(p3.edit(c, "seed").ok());
        SessionService ss3(s3, ids3);
        auto d3 = buildReviewerDashboard(song3, ss3, "main").take();
        CHECK(d3.coverage.size() == 1 && d3.coverage[0].section == "whole song" && d3.coverage[0].fromBar == 1);
        for (const auto& f : d3.findings) CHECK(f.sections == std::vector<std::string>{"whole song"});
    }

    // Unknown branch.
    CHECK(!buildReviewerDashboard(song, sessions, "nope").ok());
    // No attempts.
    CHECK(store.read().value()->attemptsForSession(sa).value().empty());

    std::printf("reviewer_dashboard_check: OK\n");
    return 0;
}
