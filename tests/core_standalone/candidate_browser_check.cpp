// Qt-free MG-497 candidate browser check (mg_core only; every preset including core-only). A guided session on main
// and a collaborative session on a draft branch over the shared 20-bar mode fixture (intro 1-4, verse 5-12, chorus
// 13-20), six stored candidates: bass@s01 x2 (one approved, one left undecided and stale once main moved), bass@s02 (revise),
// bass@s03 (rejected), one in the collaborative session (undecided), one free-standing candidate without a
// session (other provider profile). Oracles: every stored candidate exactly once with fields equal to its record;
// deterministic order; status from durable decisions; an independent filter written here for every offered facet value
// and combinations; reopen gives an identical list; browsing writes nothing and creates no provider attempt; a damaged
// candidate event fails loudly; 500 candidates are listed within the bound (time printed). Scripted fixtures only.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_browser.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/utc_time.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

Result<StoredCandidate> freeStanding(ws::WorkspaceService& song, ws::IdGenerator& ids, int pitch, Tick start, const std::string& profile) {
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    auto task = ids.next<ws::IdKind::Task>();
    if (!task.ok()) return task.error();
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, start, mgtest::kModeBar / 4, 90}};
    auto r = checkNotePatch(base.value().envelope.score, IngestScope::bars("bass_specialist", 1, 20, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", "free-standing"};
    return storeIngestedCandidate(song, ids, task.value(), CandidateProvenance{"bass_specialist", profile, "scripted-fixture", true}, base.value(), r,
                                  ws::UtcTime{1700000005000});
}

std::vector<std::string> hashes(const CandidateBrowser& b) {
    std::vector<std::string> out;
    for (const auto& r : b.rows) out.push_back(r.candidate);
    return out;
}

// The independent oracle: a direct field comparison written here, not the browser's own matcher.
std::vector<std::string> oracle(const CandidateBrowser& all, const CandidateFilter& f) {
    std::vector<std::string> out;
    for (const auto& r : all.rows) {
        if (f.task && r.task.str() != *f.task) continue;
        if (f.branch && r.branch != *f.branch) continue;
        if (f.section && r.section != *f.section) continue;
        if (f.provider && r.providerProfile != *f.provider) continue;
        if (f.status && r.status != *f.status) continue;
        if (f.tag && std::count(r.tags.begin(), r.tags.end(), *f.tag) == 0) continue;
        out.push_back(r.candidate);
    }
    return out;
}

}  // namespace

MG_TEST_MAIN(candidate_browser_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "browser", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("collab-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto cid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "collab-draft").take();

    // Empty song: nothing stored yet.
    {
        auto empty = browseCandidates(song, sessions);
        CHECK(empty.ok() && empty.value().rows.empty());
        CHECK(empty.value().text().find("No candidates are stored for this song.") != std::string::npos);
    }

    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    {
        const auto plans = buildApprovalInbox(song, sessions).take();
        CHECK(plans.items.size() == 2);
        const InboxItem& guidedPlan = plans.items[0].session == sid ? plans.items[0] : plans.items[1];
        CHECK(actions.decide(guidedPlan, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    }
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    for (const char* k : {"bass@s01", "bass@s02", "bass@s03"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    }
    const auto c1a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    const auto c1b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
    const auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
    const auto c5 = mgtest::produceCandidate(song, sessions, sid, "bass@s03", "main", 48).take();
    const auto c3 = mgtest::produceCandidate(song, sessions, cid, "bass@s01", "collab-draft", 44).take();
    CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    CHECK(move("bass@s03", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());

    auto itemFor = [&](const std::string& cand) -> std::optional<InboxItem> {
        for (const auto& i : buildApprovalInbox(song, sessions).take().items)
            if (i.candidate == cand) return i;
        return std::nullopt;
    };
    // Decisions (one per task): revise c2 (verse), reject c5 (chorus), then approve c1a (intro; main moves); c1b stays
    // undecided and becomes stale.
    CHECK(itemFor(c2.recordHash).has_value());
    CHECK(actions.decide(*itemFor(c2.recordHash), DecisionChoice::Revise, TaskActor::user(), "try another line").ok());
    CHECK(itemFor(c5.recordHash).has_value());
    CHECK(actions.decide(*itemFor(c5.recordHash), DecisionChoice::Reject, TaskActor::user(), "no").ok());
    CHECK(itemFor(c1a.recordHash).has_value());
    CHECK(actions.decide(*itemFor(c1a.recordHash), DecisionChoice::Approve, TaskActor::user(), "this one").ok());
    const auto c4 = freeStanding(song, ids, 50, mgtest::kModeBar * 3, "prof_local_test").take();

    // ---- US1: every stored candidate exactly once, fields equal to the record, deterministic order, status.
    const std::size_t eventsBefore = events(store);
    auto browsed = browseCandidates(song, sessions);
    CHECK(browsed.ok());
    const CandidateBrowser all = browsed.value();
    CHECK((hashes(all) == std::vector<std::string>{c1a.recordHash, c1b.recordHash, c2.recordHash, c5.recordHash, c3.recordHash, c4.recordHash}));
    for (std::size_t i = 0; i < all.rows.size(); ++i) {
        const auto& r = all.rows[i];
        auto loaded = loadCandidate(song, r.candidate);
        CHECK(loaded.ok());
        const auto& rec = loaded.value().record;
        CHECK(r.task == rec.task && r.role == rec.provenance.role && r.providerProfile == rec.provenance.providerProfile);
        CHECK(r.model == rec.provenance.model && r.mock == rec.provenance.mock && r.baseRevision == rec.baseRevision);
        CHECK(r.candidateBranch == rec.candidateBranch && r.createdAt == rec.createdAt);
        CHECK(r.added == rec.evaluation.added && r.removed == rec.evaluation.removed && r.modified == rec.evaluation.modified);
        CHECK(!r.text().empty() && r.text().find(std::string(candidateStatusName(r.status))) != std::string::npos);
        CHECK(r.text().find("Stored " + ws::formatUtc(rec.createdAt)) != std::string::npos);  // FR-002 creation time
    }
    const auto& r1a = all.rows[0];
    CHECK(r1a.session == sid && r1a.taskKey == "bass@s01" && r1a.branch == "main" && r1a.section == "intro" && r1a.fromBar == 1 && r1a.toBar == 4);
    CHECK(r1a.status == CandidateStatus::Approved && r1a.text().find("scripted test result (mock)") != std::string::npos);
    CHECK(all.rows[1].status == CandidateStatus::Stale && all.rows[1].baseMoved && all.rows[1].text().find("stale") != std::string::npos);
    CHECK(all.rows[2].status == CandidateStatus::Revise && all.rows[2].section == "verse" && all.rows[2].taskKey == "bass@s02");
    CHECK(all.rows[2].text().find("revision requested") != std::string::npos);
    CHECK(all.rows[3].status == CandidateStatus::Rejected && all.rows[3].baseMoved && all.rows[3].section == "chorus");
    CHECK(all.rows[3].text().find("The song has changed since it was prepared.") != std::string::npos);
    CHECK(all.rows[4].session == cid && all.rows[4].branch == "collab-draft" && all.rows[4].status == CandidateStatus::Undecided &&
          all.rows[4].section == "intro");
    CHECK(!all.rows[5].session && all.rows[5].branch == kNoSession && all.rows[5].section == kUnknownSection && all.rows[5].taskKey.empty());
    CHECK(all.rows[5].status == CandidateStatus::Undecided && all.rows[5].providerProfile == "prof_local_test");
    CHECK(all.notes.empty());
    CHECK(all.text().find("6 stored candidate(s)") != std::string::npos);
    // Status names round-trip.
    for (auto s : {CandidateStatus::Undecided, CandidateStatus::Approved, CandidateStatus::Rejected, CandidateStatus::Revise, CandidateStatus::Stale})
        CHECK(candidateStatusFromName(candidateStatusName(s)) == s);
    CHECK(!candidateStatusFromName("maybe").has_value());

    // ---- US2: facets are the distinct values; every value and combinations equal the independent oracle.
    const CandidateFacets f = all.facets();
    CHECK((f.branches == std::vector<std::string>{"collab-draft", "main", "none"}));
    CHECK((f.sections == std::vector<std::string>{"chorus", "intro", "unknown section", "verse"}));
    CHECK((f.providers == std::vector<std::string>{"offline", "prof_local_test"}));
    CHECK(f.tasks.size() == 5);  // bass@s01..s03 of the guided session, bass@s01 of the collaborative one, free-standing
    CHECK(f.statuses.size() == 5);
    std::size_t checkedFilters = 0;
    auto same = [&](const CandidateFilter& flt) {
        ++checkedFilters;
        return hashes(filterCandidates(all, flt)) == oracle(all, flt);
    };
    for (const auto& v : f.tasks) CHECK(same(CandidateFilter{v, std::nullopt, std::nullopt, std::nullopt, std::nullopt}));
    for (const auto& v : f.branches) CHECK(same(CandidateFilter{std::nullopt, v, std::nullopt, std::nullopt, std::nullopt}));
    for (const auto& v : f.sections) CHECK(same(CandidateFilter{std::nullopt, std::nullopt, v, std::nullopt, std::nullopt}));
    for (const auto& v : f.providers) CHECK(same(CandidateFilter{std::nullopt, std::nullopt, std::nullopt, v, std::nullopt}));
    for (auto v : f.statuses) CHECK(same(CandidateFilter{std::nullopt, std::nullopt, std::nullopt, std::nullopt, v}));
    for (const auto& b : f.branches)
        for (const auto& s : f.sections)
            for (auto st : f.statuses) CHECK(same(CandidateFilter{std::nullopt, b, s, std::nullopt, st}));
    // Hand-counted expectations (independent of both).
    CHECK(filterCandidates(all, CandidateFilter{std::nullopt, std::nullopt, std::string("intro"), std::nullopt, std::nullopt}).rows.size() == 3);
    CHECK(filterCandidates(all, CandidateFilter{std::nullopt, std::string("main"), std::nullopt, std::nullopt, std::nullopt}).rows.size() == 4);
    CHECK(filterCandidates(all, CandidateFilter{std::nullopt, std::string("main"), std::string("intro"), std::nullopt, std::nullopt}).rows.size() == 2);
    CHECK((hashes(filterCandidates(all, CandidateFilter{std::nullopt, std::nullopt, std::nullopt, std::nullopt, CandidateStatus::Stale})) ==
           std::vector<std::string>{c1b.recordHash}));
    CHECK((hashes(filterCandidates(all, CandidateFilter{std::nullopt, std::nullopt, std::nullopt, std::string("prof_local_test"), std::nullopt})) ==
           std::vector<std::string>{c4.recordHash}));
    const auto none = filterCandidates(all, CandidateFilter{std::nullopt, std::string("collab-draft"), std::string("verse"), std::nullopt, std::nullopt});
    CHECK(none.rows.empty() && none.text().find("No candidate matches") != std::string::npos);
    CHECK(filterCandidates(all, CandidateFilter{}).rows == all.rows);

    // ---- US3: browsing wrote nothing; reopen gives an identical list.
    CHECK(events(store) == eventsBefore);
    {
        auto rd = store.read().take();
        CHECK(rd->attemptsForSession(sid).take().empty() && rd->attemptsForSession(cid).take().empty());
    }
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        auto second = browseCandidates(reopened, again);
        CHECK(second.ok());
        CHECK(second.value().rows == all.rows);
        CHECK(second.value().text() == all.text());
    }

    // ---- MG-2542: the tags of the latest notes, alone and with another filter.
    {
        const auto me = TaskActor::user();
        const std::string free = c4.recordHash;
        const std::string first = all.rows.front().candidate;
        CHECK(first != free && f.tags.empty());
        CHECK(saveCandidateAnnotation(song, ids, first, AnnotationContent{"", true, {"dark", "keep"}}, me, ws::UtcTime{1700000006000}).ok());
        CHECK(saveCandidateAnnotation(song, ids, free, AnnotationContent{"old", false, {"old"}}, me, ws::UtcTime{1700000006001}).ok());
        CHECK(saveCandidateAnnotation(song, ids, free, AnnotationContent{"", false, {"dark"}}, me, ws::UtcTime{1700000006002}).ok());
        const std::size_t stored = events(store);
        auto r = browseCandidates(song, sessions);
        CHECK(r.ok());
        const CandidateBrowser tagged = std::move(r).take();
        CHECK(tagged.rows.size() == all.rows.size() && (tagged.facets().tags == std::vector<std::string>{"dark", "keep"}));
        for (const std::string t : {"dark", "keep", "old"}) {
            CandidateFilter flt;
            flt.tag = t;
            CHECK(hashes(filterCandidates(tagged, flt)) == oracle(tagged, flt));
            CHECK(filterCandidates(tagged, flt).rows.size() == (t == "dark" ? 2u : t == "keep" ? 1u : 0u));
            flt.provider = "prof_local_test";
            CHECK(hashes(filterCandidates(tagged, flt)) == oracle(tagged, flt));
        }
        CHECK(tagged.rows.front().text().find("Tags: dark, keep.") != std::string::npos);
        CHECK(events(store) == stored);
        // Unreadable notes hide no candidate: its task is named in a note, the other task keeps its tags.
        auto eid = ids.next<ws::IdKind::Event>().take();
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{eid, kAnnotationEvent, c4.record.task.str(), "{\"schema\":\"damaged\"}", ws::UtcTime{1700000008000}}).ok());
        CHECK(tx->commit().ok());
        auto partly = browseCandidates(song, sessions);
        CHECK(partly.ok() && partly.value().rows.size() == all.rows.size());
        CHECK((partly.value().facets().tags == std::vector<std::string>{"dark", "keep"}));
        std::size_t named = 0;
        for (const auto& n : partly.value().notes) named += n.find(c4.record.task.str()) != std::string::npos && n.find("without tags") != std::string::npos;
        CHECK(named == 1);
        for (const auto& row : partly.value().rows) CHECK(row.candidate != free || row.tags.empty());
    }

    // ---- Damaged candidate event: fails loudly, never a silently partial list.
    {
        auto eid = ids.next<ws::IdKind::Event>().take();
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{eid, kCandidateStoredEvent, c4.record.task.str(), "{\"schema\":\"mg.candidate.event/1\",\"record\":\"blob_missing\"}",
                                              ws::UtcTime{1700000009000}})
                  .ok());
        CHECK(tx->commit().ok());
        auto damaged = browseCandidates(song, sessions);
        CHECK(!damaged.ok());
    }

    // ---- 500 candidates: timing bound (measured on this host, printed). The Debug core build (lead gate and CI compile
    // check) carries MSVC iterator debugging, which makes the fixture setup take minutes; it lists a smaller set and
    // checks only the count. The bound applies to optimized builds.
#ifdef NDEBUG
    constexpr int kScale = 500;
#else
    constexpr int kScale = 40;
#endif
    {
        ws::MemoryWorkspaceStore big;
        ws::IdGenerator bids;
        auto s2 = ws::WorkspaceService::create(big, "browser-scale", bids).take();
        auto p2 = ws::DocumentBridge::attach(s2).take();
        CHECK(p2.edit(mgtest::modeSong(), "seed").ok());
        SessionService ss(big, bids, mgtest::StepClock{});
        for (int i = 0; i < kScale; ++i) CHECK(freeStanding(s2, bids, 30 + (i % 40), Tick(i) * 30, i % 2 ? "offline" : "prof_b").ok());
        const auto t0 = std::chrono::steady_clock::now();
        auto listed = browseCandidates(s2, ss);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(listed.ok() && listed.value().rows.size() == static_cast<std::size_t>(kScale));
        std::printf("candidate_browser_check: %d candidates listed in %.1f ms (bound 2000 ms for 500 in optimized builds)\n", kScale, ms);
#ifdef NDEBUG
        CHECK(ms < 2000.0);
#endif
    }
    std::printf("candidate_browser_check: %zu filter comparisons matched the independent oracle\n", checkedFilters);
    std::printf("candidate_browser_check: OK\n");
    return 0;
}
