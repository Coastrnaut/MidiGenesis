// MG-3054: the recovery report says which version a song resumes from, whether that is the last saved one, and what is kept beside it.
//   recovered  three saved versions, a note moved but not saved, a stop, Recover: version 3, equal, the moved note is not in it.
//   clean      after a normal close: equal, nothing kept (an empty draft bundle is no draft); with a draft: listed as kept;
//              without Recover "Opened"; a newer version in a read-only open is no damage; "at least 200".
//   planted    an older version as head, another content in memory, the stored music damaged after the scan.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/recovery_report.h"
#include "midigenesis/workspace/shutdown.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition song(int pitch) {
    mg::Composition c;
    c.title = "Report";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.notes.push_back({c.allocateId(), 0, 480, pitch, 90});
    c.tracks.push_back(t);
    return c;
}

bool has(const std::string& text, const char* part) {
    if (text.find(part) != std::string::npos) return true;
    std::fprintf(stderr, "'%s' is not in: %s\n", part, text.c_str());
    return false;
}

struct Song {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    bool open() {  // with two versions besides the empty first one: numbers 1, 2, 3
        svc.emplace(WorkspaceService::create(store, "song").value());
        bridge.emplace(DocumentBridge::attach(*svc).value());
        autosave.emplace(EditAutosave::create(*bridge, tracker).value());
        checkpoints.emplace(CheckpointScheduler::create(*svc, "main", &tracker, {}, 0).value());
        return checkpoints->stage(0).ok() && bridge->edit(song(60), "first").ok() && bridge->edit(song(62), "second").ok();
    }
    bool close() {
        ShutdownInputs in;
        in.service = &*svc;
        in.autosave = &*autosave;
        in.checkpoints = &*checkpoints;
        return gracefulShutdown(in, 100).clean;
    }
};

int recovered() {
    Song s;
    CHECK(s.open());
    CHECK(s.checkpoints->setDraft("mgl.source", "MGL 1 secret text").ok() && s.checkpoints->saveNow(10).ok());
    mg::orch::SessionService sessions(s.store);
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), mg::orch::TaskActor::user());
    CHECK(created.ok());
    const auto form = created->task("form@song")->record.id;
    using mg::orch::TaskState;
    CHECK(sessions.transition(form, TaskState::Queued, 0, TaskState::Ready, mg::orch::TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(form, TaskState::Ready, 1, TaskState::Running, mg::orch::TaskActor::systemActor(), "").ok());
    s.autosave->completed(song(70), "Move note", 0);  // not saved
    s.autosave.reset();                               // the stop: no close
    s.checkpoints.reset();
    s.bridge.reset();

    // Looked at without Recover first: the task still counts as running.
    auto before = scanRecovery(*s.svc);
    CHECK(before.ok());
    auto looked = recoveryReport(*s.svc, before.value());
    CHECK(looked.ok() && looked->activeTasks.size() == 1 && looked->interruptedTasks.empty() && has(recoveryReportText(looked.value()), "Opened version 3"));

    RequestJournal journal(s.store);
    auto scan = recoverSession(*s.svc, journal);
    CHECK(scan.ok());
    const std::size_t events = s.store.read().value()->events(100000)->size();
    const RecoveryReportInput input{true, {"Move note"}};
    auto r = recoveryReport(*s.svc, scan.value(), input);
    CHECK(r.ok() && r->matches() && !r->newerVersion && r->sequence == 3 && r->branchName == "main");
    CHECK(s.svc->snapshotAt(r->revision)->envelope.score.tracks[0].notes[0].pitch == 62);  // the moved note is not in it
    CHECK(r->drafts == std::vector<std::string>{"mgl.source"} && r->interruptedTasks == std::vector<std::string>{form.str()} && r->activeTasks.empty());
    const std::string text = recoveryReportText(r.value());
    CHECK(has(text, "Recovered version 3 of 'main', saved ") && has(text, "equals the last saved version") &&
          has(text, "Changes made after this version and not saved are not in it.") && has(text, "1 draft (mgl.source)") &&
          has(text, "1 interrupted task") && has(text, "edits that were not saved (Move note)"));
    CHECK(text.find("secret") == std::string::npos && recoveryReportJson(r.value()).dump().find("secret") == std::string::npos);
    // The record, worked out by hand: version 3 is the edit "second", and nothing but the draft, the task and the edit is kept.
    const auto saved = s.svc->history("main", 10)->front().record;
    const mg::Json j = recoveryReportJson(r.value());
    CHECK(j["schema"].asString() == "mg.ws.recovery_report/1" && j["recovered"].asBool() && !j["read_only"].asBool(true) && j["matches"].asBool());
    CHECK(j["branch"].asString() == "main" && j["branch_id"].asString() == saved.branch.str() && j["revision"].asString() == saved.id.str());
    CHECK(j["sequence"].asInt() == 3 && j["saved_at"].asString() == formatUtc(saved.createdAt) && j["failed_checks"].dump() == "[]" && j["newer_version"].isNull());
    const mg::Json& kept = j["kept_beside_the_song"];
    CHECK(kept["drafts"].dump() == "[\"mgl.source\"]" && !kept["draft_unreadable"].asBool(true) && kept["unsaved_edits"].dump() == "[\"Move note\"]");
    CHECK(kept["interrupted_tasks"].dump() == "[\"" + form.str() + "\"]" && kept["active_tasks"].dump() == "[]" && kept["unreadable_sessions"].dump() == "[]");
    for (const char* queue : {"pending_decisions", "pending_proposals"}) CHECK(kept[queue]["count"].asInt(-1) == 0 && !kept[queue]["at_least"].asBool(true));
    // The check takes a report written by hand, and refuses it as soon as one of its words is wrong.
    SongRecoveryReport hand;
    hand.branchId = saved.branch.str();
    hand.revision = saved.id.str();
    hand.sequence = 3;
    CHECK(checkRecoveryReport(hand, *s.svc, scan.value()).ok());
    const auto refused = [&](const std::function<void(SongRecoveryReport&)>& wrong) {
        SongRecoveryReport claim = hand;
        wrong(claim);
        const auto st = checkRecoveryReport(claim, *s.svc, scan.value());
        return !st.ok() && st.error().code == "ws.recovery_report.mismatch";
    };
    CHECK(refused([](SongRecoveryReport& c) { c.sequence = 2; }));
    CHECK(refused([&](SongRecoveryReport& c) { c.revision = s.svc->history("main", 10)->at(1).record.id.str(); }));
    CHECK(refused([](SongRecoveryReport& c) { c.failedChecks = {"content_differs"}; }));
    CHECK(refused([](SongRecoveryReport& c) { c.newerVersion = 4; }));
    CHECK(s.store.read().value()->events(100000)->size() == events && s.svc->history("main", 100)->size() == 3);  // nothing written
    return 0;
}

int clean() {
    {
        Song s;
        CHECK(s.open() && s.close());
        auto scan = scanRecovery(*s.svc);
        CHECK(scan.ok() && scan->checkpoint && scan->checkpoint->draft);  // the close checkpoint holds an empty bundle
        auto r = recoveryReport(*s.svc, scan.value());
        CHECK(r.ok() && r->matches() && r->sequence == 3 && r->drafts.empty() && !r->draftUnreadable);
        const std::string text = recoveryReportText(r.value());
        CHECK(has(text, "Opened version 3") && has(text, "equals the last saved version") && text.find("Kept beside") == std::string::npos);

        // A version stored after the close is the last saved one.
        CHECK(s.bridge->edit(song(64), "after the close").ok());
        auto later = scanRecovery(*s.svc);
        CHECK(later.ok() && later->condition == SessionCondition::Dirty);
        auto r2 = recoveryReport(*s.svc, later.value());
        CHECK(r2.ok() && r2->matches() && r2->sequence == 4);

        // Opened to read only, while another program stores one more.
        CHECK(s.bridge->edit(song(65), "another program").ok());
        s.store.setReadOnly(true);
        auto r3 = recoveryReport(*s.svc, later.value());
        CHECK(r3.ok() && r3->matches() && r3->newerVersion == std::optional<std::uint64_t>(5) && r3->readOnly);
        CHECK(has(recoveryReportText(r3.value()), "A newer version was stored since (version 5)"));
        CHECK(recoveryReportText(r3.value()).find("last saved version") == std::string::npos);
    }
    {
        Song s;  // a draft that the person left on purpose
        CHECK(s.open() && s.checkpoints->setDraft("mgl.source", "MGL 1").ok() && s.close());
        auto scan = scanRecovery(*s.svc);
        auto r = recoveryReport(*s.svc, scan.value());
        CHECK(r.ok() && r->matches() && has(recoveryReportText(r.value()), "Kept beside the song: 1 draft (mgl.source)."));
        // Something that is no draft bundle is said, not hidden.
        scan->checkpoint->draft = "[1]";
        auto odd = recoveryReport(*s.svc, scan.value());
        CHECK(odd.ok() && odd->drafts.empty() && has(recoveryReportText(odd.value()), "a draft that can't be read"));
        // Lists that the scan cut.
        RecoveryScan many = scan.value();
        many.pendingProposals.assign(kRecoveryListLimit, ProposalRecord{processIdGenerator().next<IdKind::Proposal>().value(),
                                                                        processIdGenerator().next<IdKind::Candidate>().value()});
        auto cut = recoveryReport(*s.svc, many);
        CHECK(cut.ok() && has(recoveryReportText(cut.value()), "at least 200 proposals waiting for your review"));
        CHECK(recoveryReportJson(cut.value())["kept_beside_the_song"]["pending_proposals"]["at_least"].asBool());
    }
    {
        MemoryWorkspaceStore store;  // never closed by the studio: no checkpoint
        auto svc = WorkspaceService::create(store, "song");
        CHECK(svc.ok());
        auto scan = scanRecovery(svc.value());
        auto r = recoveryReport(svc.value(), scan.value());
        CHECK(r.ok() && r->matches() && r->sequence == 1 && r->reasons == scan->reasons && !r->reasons.empty());
        // A session that can't be read is counted.
        const auto head = svc->snapshot("main").value();
        WorkspaceSessionRecord broken{processIdGenerator().next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt,
                                      "{\"schema\":\"mg.session/1\"}", SessionStatus::Active, utcNow(), utcNow()};
        auto tx = store.write();
        CHECK(tx.ok() && tx.value()->insertSession(broken).ok() && tx.value()->commit().ok());
        auto with = scanRecovery(svc.value());
        CHECK(with.ok() && with->unreadableSessions.size() == 1);
        CHECK(has(recoveryReportText(recoveryReport(svc.value(), with.value()).value()), "1 session that can't be read"));
    }
    return 0;
}

int planted() {
    Song s;
    CHECK(s.open());
    const auto scan = scanRecovery(*s.svc);
    CHECK(scan.ok());
    const auto second = s.svc->history("main", 10)->at(1).record;
    CHECK(second.sequence == 2);

    RecoveryScan older = scan.value();
    older.head = s.svc->snapshotAt(second.id.str()).value();
    RecoveryScan other = scan.value();
    other.head.envelope.score.tracks[0].notes[0].start += 1;
    const struct {
        const RecoveryScan* scan;
        const char* check;
        const char* words;
        std::uint64_t sequence;
    } cases[] = {{&older, "head_not_branch_head", "is not the last saved version of this branch", 2},
                 {&other, "content_differs", "differs from what was saved under that number", 3}};
    for (const auto& c : cases) {
        auto r = recoveryReport(*s.svc, *c.scan);
        CHECK(r.ok() && !r->matches() && r->failedChecks == std::vector<std::string>{c.check});
        const std::string text = recoveryReportText(r.value());
        CHECK(has(text, c.words) && text.find("equals") == std::string::npos);
        SongRecoveryReport claim;  // written by hand: the true one is taken, the one that claims a match is not
        claim.branchId = c.scan->head.branch.id.str();
        claim.revision = c.scan->head.revision.id.str();
        claim.sequence = c.sequence;
        claim.failedChecks = {c.check};
        CHECK(checkRecoveryReport(claim, *s.svc, *c.scan).ok());
        claim.failedChecks.clear();
        const auto refused = checkRecoveryReport(claim, *s.svc, *c.scan);
        CHECK(!refused.ok() && refused.error().code == "ws.recovery_report.mismatch");
    }
    // The stored music is damaged after the scan: the copy in memory still looks right, but there is no report.
    CHECK(s.store.corruptBlobForTest(encodeEnvelope(scan->head.envelope)->score.hash, "{\"damaged\":true}"));
    CHECK(!recoveryReport(*s.svc, scan.value()).ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(recovery_report_check, int argc, char** argv) {
    const std::string mode = argc == 2 ? argv[1] : "";
    if (mode != "recovered" && mode != "clean" && mode != "planted") {
        std::fprintf(stderr, "usage: recovery_report_check recovered|clean|planted\n");
        return 2;
    }
    if (mode == "recovered" ? recovered() : mode == "clean" ? clean() : planted()) return 1;
    std::printf("recovery_report_check: OK %s\n", mode.c_str());
    return 0;
}
