// Qt-free MG-2527 check (specs/2527-mg-2527-extends-mg-475-agent-result-summaries): the MG-475 result summary keeps the
// person's bar comment markers and the earlier decisions on a take. Guided session over the mode fixture: bass@s01's
// take is first rejected ("too loud at first"), then approved through the inbox ("keep the low note") and annotated
// "bar 9 too busy; bars 5-8 keep; barline 3, bar x, BAR 12" ; bass@s02's take is rejected ("too busy"), annotated and then
// cleared, and later rebased after a manual edit of bar 3 into a successor; expression@s03's take is left alone.
// Modes:
//   bars              AC-1: verbatim note, bars 5,6,7,8,9,12, cleared and missing annotations show nothing.
//   bars-planted      the same assertions against the MG-475 behaviour (annotation absent) must fail.
//   decisions         AC-2: earlier decision listed oldest first, outcomes unchanged, successor names its rejected original.
//   decisions-planted the same assertions against "only the newest decision" must fail.
// Every mode also checks that summarizing stores nothing. Scripted fixtures only; no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/result_summaries.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

const char* kNote = "bar 9 too busy; bars 5-8 keep; barline 3, bar x, BAR 12, bars 8-5";

struct Fixture {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::string a, b, successor, untouched;
    ws::UtcTime firstRejectAt{1700000400000};
};

// The fixture described in the header. Returns 0 on success.
int build(Fixture& f, ResultSummary& out) {
    auto song = ws::WorkspaceService::create(f.store, "context", f.ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(f.store, f.ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, f.ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    ApprovalInboxActions inbox(song, sessions, f.ids, mgtest::StepClock{});
    CHECK(inbox.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to) { return mgtest::moveTask(sessions, sid, key, to, TaskActor::systemActor(), gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(move(k, s).ok());
    for (const char* k : {"bass@s01", "bass@s02"})
        for (TaskState s : {TaskState::Ready, TaskState::Running}) CHECK(move(k, s).ok());
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 44).take();
    f.a = c1.recordHash;
    f.b = c2.recordHash;
    for (const char* k : {"bass@s01", "bass@s02"}) CHECK(move(k, TaskState::WaitingApproval).ok());
    // Take A: the person's two decisions, an earlier reject and the newest approve, stored as mode decisions in that
    // order (the inbox offers a decided take only once, so the earlier decision is written as the record it would be).
    auto items = buildApprovalInbox(song, sessions).take().items;
    auto itemOf = [&](const std::string& rec) -> const InboxItem* {
        for (const auto& i : items)
            if (i.candidate == rec) return &i;
        return nullptr;
    };
    CHECK(itemOf(c1.recordHash));
    for (const auto& [choice, why, at] : {std::tuple{DecisionChoice::Reject, "too loud at first", f.firstRejectAt},
                                         std::tuple{DecisionChoice::Approve, "keep the low note", ws::UtcTime{f.firstRejectAt.ms + 1000}}}) {
        ModeDecision d;
        d.id = f.ids.next<ws::IdKind::Decision>().take();
        d.event = f.ids.next<ws::IdKind::Event>().take();
        d.subject = DecisionSubject::Patch;
        d.choice = choice;
        d.actor = "user";
        d.rationale = why;
        d.task = c1.record.task;
        d.candidate = c1.recordHash;
        d.baseRevision = song.snapshot("main").take().revision.id;
        auto tx = f.store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{d.event, kModeDecisionEvent, sid.str(), modeDecisionToJson(d).dump(), at}).ok());
        CHECK(tx->commit().ok());
    }
    items = buildApprovalInbox(song, sessions).take().items;
    CHECK(itemOf(c2.recordHash) && inbox.decide(*itemOf(c2.recordHash), DecisionChoice::Reject, TaskActor::user(), "too busy").ok());
    // Annotations: A keeps a note with bar markers; B's note is cleared.
    CHECK(saveCandidateAnnotation(song, f.ids, c1.recordHash, AnnotationContent{kNote, false, {}}, TaskActor::user(), ws::UtcTime{1700000500000}).ok());
    CHECK(saveCandidateAnnotation(song, f.ids, c2.recordHash, AnnotationContent{"bar 2 thin", true, {}}, TaskActor::user(), ws::UtcTime{1700000510000}).ok());
    CHECK(clearCandidateAnnotation(song, f.ids, c2.recordHash, TaskActor::user(), ws::UtcTime{1700000520000}).ok());
    // B is rebased after a manual edit of bar 3.
    const auto view = sessions.load(sid).take();
    person = ws::DocumentBridge::attach(song).take();
    auto score = song.snapshot("main").take().envelope.score;
    for (auto& n : score.tracks[0].notes)
        if (n.start == 2 * mgtest::kModeBar) n.velocity = 61;
    CHECK(person.edit(score, "manual edit bar 3").ok());
    {
        const auto* t = view.task("bass@s02");
        auto r = rebaseCandidate(song, f.ids, t->record.id, readSetFor(*t), ingestScopeOf(t->assignment), c2, song.snapshot("main").take(), ws::UtcTime{1700000800000});
        CHECK(r.ok() && r.value().kind == RebaseKind::Rebased);
        f.successor = r.value().rebased->recordHash;
    }
    f.untouched = mgtest::produceCandidate(song, sessions, sid, "expression@s03", "main", 48).take().recordHash;

    const std::size_t e0 = events(f.store);
    auto rs = buildResultSummary(song, sessions, sid);
    CHECK(rs.ok());
    CHECK(events(f.store) == e0);  // summarizing stores nothing
    out = std::move(rs).take();
    CHECK(out.notes.empty());
    // FR-007: a damaged annotation record (its text blob missing) is reported as a summary note; the summary still builds.
    {
        auto tx = f.store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{f.ids.next<ws::IdKind::Event>().take(), kAnnotationEvent, c1.record.task.str(),
                                                 "{\"candidate\":\"" + c1.recordHash + "\",\"annotation\":\"" + std::string(64, '0') + "\",\"version\":9}",
                                                 ws::UtcTime{1700000900000}}).ok());
        CHECK(tx->commit().ok());
        auto damaged = buildResultSummary(song, sessions, sid);
        if (!damaged.ok()) std::fprintf(stderr, "damaged: %s %s\n", damaged.error().code.c_str(), damaged.error().message.c_str());
        CHECK(damaged.ok());
        bool noted = false;
        for (const auto& n : damaged.value().notes) noted = noted || n.find("an annotation could not be read (orch.annotation.record)") != std::string::npos;
        CHECK(noted);
    }
    return 0;
}

// The MG-475 behaviour this feature extends (planted faults).
void dropAnnotations(ResultSummary& s) {
    for (auto& l : s.lines) {
        l.note.reset();
        l.bars.clear();
    }
}
void newestOnly(ResultSummary& s) {
    for (auto& l : s.lines) {
        l.earlier.clear();
        l.supersededDecision.reset();
    }
}

std::map<std::string, const OutputLine*> index(const ResultSummary& s) {
    std::map<std::string, const OutputLine*> by;
    for (const auto& l : s.lines) by[l.record] = &l;
    return by;
}

bool plain(const OutputLine& l) {
    const std::string t = l.text();
    return t.find("Person's note") == std::string::npos && t.find("Earlier decision") == std::string::npos && t.find("Supersedes") == std::string::npos;
}

int checkBars(const Fixture& f, const ResultSummary& s) {
    auto by = index(s);
    CHECK(by.count(f.a) && by.count(f.b) && by.count(f.successor) && by.count(f.untouched));
    const auto& a = *by.at(f.a);
    CHECK(a.note && *a.note == kNote);  // byte for byte
    CHECK((a.bars == std::vector<int>{5, 6, 7, 8, 9, 12}));
    CHECK(a.text().find(std::string("Person's note: \"") + kNote + "\" (bars 5, 6, 7, 8, 9, 12).") != std::string::npos);
    CHECK(s.text().find(kNote) != std::string::npos);
    CHECK(!by.at(f.b)->note && by.at(f.b)->bars.empty());  // cleared
    CHECK(by.at(f.b)->text().find("bar 2 thin") == std::string::npos);
    CHECK(!by.at(f.untouched)->note && plain(*by.at(f.untouched)));  // MG-475 text
    // The helper on its own.
    CHECK((barMarkers("Bars 1-3 and bar 3") == std::vector<int>{1, 2, 3}));
    CHECK(barMarkers("rebar 4, bar 0, bar 9b, bars 1-65, m. 7").empty());
    return 0;
}

int checkDecisions(const Fixture& f, const ResultSummary& s) {
    auto by = index(s);
    CHECK(by.count(f.a) && by.count(f.b) && by.count(f.successor) && by.count(f.untouched));
    const auto& a = *by.at(f.a);
    CHECK(a.outcome == OutputOutcome::Accepted && a.reason == "keep the low note");  // MG-475 outcome unchanged
    CHECK(a.earlier.size() == 1 && a.earlier[0].choice == OutputOutcome::Rejected && a.earlier[0].rationale == "too loud at first" &&
          a.earlier[0].at == f.firstRejectAt);
    CHECK(a.text().find("Earlier decision: rejected at " + ws::formatUtc(f.firstRejectAt) + " - reason: too loud at first.") != std::string::npos);
    const auto& b = *by.at(f.b);
    CHECK(b.outcome == OutputOutcome::Rejected && b.reason == "too busy" && b.earlier.empty());
    const auto& n = *by.at(f.successor);
    CHECK(n.outcome == OutputOutcome::Waiting && n.supersedes && *n.supersedes == f.b);
    CHECK(n.supersededDecision && n.supersededDecision->choice == OutputOutcome::Rejected && n.supersededDecision->rationale == "too busy");
    CHECK(n.text().find("Supersedes candidate " + f.b.substr(0, 12) + " (rejected - reason: too busy).") != std::string::npos);
    CHECK(s.accepted == 1 && s.rejected == 1 && s.waiting == 2 && s.withdrawn == 0);
    CHECK(plain(*by.at(f.untouched)));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(result_summary_context_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        Fixture f;
        ResultSummary s;
        if (mode != "bars" && mode != "bars-planted" && mode != "decisions" && mode != "decisions-planted") {
            std::fprintf(stderr, "usage: result_summary_context_check bars|bars-planted|decisions|decisions-planted\n");
            return 2;
        }
        if (build(f, s) != 0) return 1;
        if (mode == "bars") {
            if (checkBars(f, s) != 0) return 1;
            std::printf("result_summary_context_check: OK bars (note verbatim, 6 bars listed, cleared and missing show nothing)\n");
            return 0;
        }
        if (mode == "decisions") {
            if (checkDecisions(f, s) != 0) return 1;
            std::printf("result_summary_context_check: OK decisions (1 earlier decision, successor names its rejected original, outcomes unchanged)\n");
            return 0;
        }
        std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
        if (mode == "bars-planted") {
            dropAnnotations(s);
            CHECK(checkBars(f, s) != 0);
        } else {
            newestOnly(s);
            CHECK(checkDecisions(f, s) != 0);
        }
        std::printf("result_summary_context_check: OK planted (%s caught)\n", mode.c_str());
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
