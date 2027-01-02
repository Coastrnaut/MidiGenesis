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
#include <optional>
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


    // MG-3333: a no-longer-flagged finding counts as resolved only when its round changed the cited bars as requested.
    // Versions on a draft branch: v1 changes the velocity of every note in bars 9-10 (Bass), v2 then changes one note of
    // bar 3. Rounds (unregistered metrics, so nothing is measured now): a real repair of bars 9-10 (resolved); a second
    // round of the same loop over bars 9-10 compared with v1 (only bar 3 changed: not resolved); bars 3-4 against v1
    // (outside); a worse deviation; no stored version; a version that cannot be read; a track finding of another track.
    {
        ws::MemoryWorkspaceStore st;
        ws::IdGenerator ids3;
        auto sg = ws::WorkspaceService::create(st, "resolve", ids3).take();
        auto p0 = ws::DocumentBridge::attach(sg).take();
        CHECK(p0.edit(burstSong(), "seed").ok());
        CHECK(sg.createBranch("loop", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        auto pl = ws::DocumentBridge::attach(sg, "loop").take();
        Composition v1 = sg.snapshot("loop").take().envelope.score;
        for (auto& n : v1.tracks[0].notes)
            if (n.start >= 8 * mgtest::kModeBar && n.start < 10 * mgtest::kModeBar) n.velocity = 60;
        const std::string rev1 = pl.edit(v1, "repair bars 9-10").take().revision.str();
        Composition v2 = v1;
        for (auto& n : v2.tracks[0].notes)
            if (n.start >= 2 * mgtest::kModeBar && n.start < 3 * mgtest::kModeBar) {
                n.velocity = n.velocity == 70 ? 71 : 70;
                break;
            }
        const std::string rev2 = pl.edit(v2, "touch bar 3").take().revision.str();
        SessionService ss(st, ids3, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(ss, ws::SessionMode::Guided, "main").take();
        const auto task = mgtest::taskId(ss, sid, "review@song");
        auto round = [&](const std::string& loop, int n, const std::string& metric, const std::string& kind, const std::string& track, int bar,
                         double before, double after, std::optional<std::string> cand) {
            CritiqueRoundRecord r;
            r.loop = loop;
            r.round = n;
            r.kept = true;
            r.findingId = metric + "@" + kind;
            r.citation = CritiqueCitation{"critic", metric, kind, track, bar, 2, 0.9, 0.5, before};
            r.deviationBefore = before;
            r.deviationAfter = after;
            r.candidateRevision = cand;
            return appendRound(st, task, r);
        };
        CHECK(round("a", 1, "planted.real", "bar", "", 9, 0.4, 0.1, rev1).ok());
        CHECK(round("a", 2, "planted.second", "bar", "", 9, 0.4, 0.1, rev2).ok());
        CHECK(round("b", 1, "planted.outside", "bar", "", 3, 0.4, 0.1, rev1).ok());
        CHECK(round("c", 1, "planted.worse", "bar", "", 9, 0.4, -0.5, rev1).ok());
        CHECK(round("d", 1, "planted.none", "bar", "", 9, 0.4, 0.1, std::nullopt).ok());
        CHECK(round("e", 1, "planted.unreadable", "bar", "", 9, 0.4, 0.1, std::string("rev_00000000-0000-7000-8000-000000000000")).ok());
        CHECK(round("f", 1, "planted.track", "track", "Other", 9, 0.4, 0.1, rev1).ok());
        CHECK(round("g", 1, "planted.track_bass", "track", "Bass", 9, 0.4, 0.1, rev1).ok());
        const std::size_t e0 = events(st);
        auto built3 = buildReviewerDashboard(sg, ss, "main");
        CHECK(built3.ok());
        const auto& r3 = built3.value();
        CHECK(events(st) == e0);
        std::set<std::string> resolvedMetrics;
        for (const auto& r : r3.resolved) resolvedMetrics.insert(r.citation.metric);
        CHECK((resolvedMetrics == std::set<std::string>{"planted.real", "planted.track_bass"}));
        auto reasonOf = [&](const std::string& metric) {
            for (const auto& r : r3.notResolved)
                if (r.citation.metric == metric) return r.reason;
            return std::string("(absent)");
        };
        CHECK(reasonOf("planted.second") == "the round changed no note in bars 9-10");
        CHECK(reasonOf("planted.outside") == "the round changed no note in bars 3-4");
        CHECK(reasonOf("planted.worse") == "the deviation did not move toward the typical value (0.4 to -0.5)");
        CHECK(reasonOf("planted.none") == kNoRoundVersion);
        CHECK(reasonOf("planted.unreadable") == kRoundVersionUnreadable);
        CHECK(reasonOf("planted.track") == "the round changed no note in bars 9-10 of track Other");
        CHECK(r3.notResolvedCount() == 6 && r3.resolvedCount() + r3.notResolvedCount() == 8);
        CHECK(r3.countsText().find("2 earlier finding(s) no longer flagged and resolved; 6 no longer flagged but not counted as resolved") != std::string::npos);
        CHECK(r3.text().find("No longer flagged, not counted as resolved:") != std::string::npos);
        // The pure rule on its own: no versions, and a planted pair with the cited bars unchanged.
        const Composition base = sg.snapshot("main").take().envelope.score;
        CHECK(roundResolution(nullptr, &base, CritiqueCitation{}, 0.4, 0.1).reason == kNoRoundVersion);
        const auto same = roundResolution(&base, &base, CritiqueCitation{"critic", "m", "bar", "", 9, 2, 0, 0, 0.4}, 0.4, 0.1);
        CHECK(!same.resolved && same.notesInBars == 0);
        const auto real = roundResolution(&base, &v1, CritiqueCitation{"critic", "m", "bar", "", 9, 2, 0, 0, 0.4}, 0.4, 0.1);
        CHECK(real.resolved && real.notesInBars > 0 && real.reason.empty());
        std::printf("reviewer_dashboard_check: MG-3333 round resolution, 2 resolved and 6 planted rounds not resolved\n");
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
    // MG-3333: the synthetic round stored no version, so its finding is no longer flagged but not counted as resolved.
    CHECK(d.resolvedCount() == 0 && d.notResolvedCount() == 1 && d.notResolved.front().citation.metric == "no_such_metric_now");
    CHECK(d.notResolved.front().reason == kNoRoundVersion && d.notResolved.front().text().find("no longer flagged") != std::string::npos &&
          d.notResolved.front().text().find("not counted as resolved") != std::string::npos);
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
        CHECK(dd.resolvedCount() == 0 && dd.notResolvedCount() == 1);
    }
    // MG-2672 T010: a kept round whose finding has no place in the song. The dashboard asks the citation check, shows its
    // refusal and names no bar. The round neither claims a measured finding of bar 1 nor hides behind another round of bar 1.
    {
        ws::MemoryWorkspaceStore st;
        ws::IdGenerator ids4;
        auto sg = ws::WorkspaceService::create(st, "unlocated", ids4).take();
        auto p4 = ws::DocumentBridge::attach(sg).take();
        CHECK(p4.edit(burstSong(), "seed").ok());
        SessionService ss(st, ids4, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(ss, ws::SessionMode::Guided, "main").take();
        const auto task = mgtest::taskId(ss, sid, "review@song");
        const Composition score = sg.snapshot("main").take().envelope.score;
        CriticInput in;
        in.score = score;
        const CriticReport rep = critique(in);
        const CriticFinding* atBar1 = nullptr;
        for (const auto& f : rep.findings)
            if (f.bar == 1) atBar1 = &f;
        auto kept = [&](const std::string& loop, CritiqueCitation c) {
            CritiqueRoundRecord r;
            r.loop = loop;
            r.round = 1;
            r.kept = true;
            r.findingId = c.metric + "@gone";
            r.citation = std::move(c);
            r.deviationBefore = 0.4;
            r.deviationAfter = 0.1;
            return appendRound(st, task, r);
        };
        CHECK(kept("a", CritiqueCitation{"critic", "planted.gone", "", "", 1, 1, 0.9, 0.5, 0.4}).ok());  // the same metric, in bar 1
        const CritiqueCitation miss = roundCitation(CriticReport{}, "planted.gone@gone", "planted.gone", "");
        CHECK(!miss.located);
        CHECK(kept("b", miss).ok());
        if (atBar1) {  // the same metric, kind and track as a finding measured in bar 1, but without a place
            CritiqueCitation c{"critic", atBar1->metric, atBar1->kind, atBar1->track, 1, 1, atBar1->value, atBar1->typical, atBar1->deviation};
            c.located = false;
            CHECK(kept("c", c).ok());
        }
        const auto u = buildReviewerDashboard(sg, ss, "main").take();
        for (const auto& f : u.findings) CHECK(f.targetedBy.empty());
        CHECK(u.resolvedCount() == 0 && u.notResolvedCount() == (atBar1 ? 3u : 2u));
        std::size_t unlocated = 0;
        for (const auto& r : u.notResolved) {
            if (r.citation.located) {
                CHECK(r.reason == kNoRoundVersion && r.text().find("at bar 1") != std::string::npos);
                continue;
            }
            ++unlocated;
            CHECK(r.reason == verifyFindingCitation(score, r.citation).error().message);
            CHECK(r.reason == "the citation is not located");
            CHECK(r.text().find("bar 1") == std::string::npos && r.text().find("no longer flagged") == std::string::npos);
            CHECK(r.text().find(", not located in the song: cited by kept critique round ") != std::string::npos);
        }
        CHECK(unlocated == (atBar1 ? 2u : 1u));
        for (const auto& r : u.notResolved)
            if (r.citation == miss)
                CHECK(r.text() == "planted.gone, not located in the song: cited by kept critique round " + task.str() +
                                      "/b#1; not counted as resolved: the citation is not located");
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
