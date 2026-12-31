// MG-4147: approvals name the draft they came from, and the version shows it (offscreen, the person's way, offline). One
// studio document attached to a workspace folder per slot; drafts are stored as an assistant would store them (role
// bass_specialist, model qwen-label, a mock provenance); nothing reaches a model or a network. Slots:
//   ac01 approveNamesDraft: the document's Approve of a stored draft (the composer session's Approve) names the draft,
//        edited no. partialNamesDraftEdited: the candidate decisions panel's Accept part (Alt+P, Alt+A) names the draft,
//        edited yes. composerApproveNamesDraft: Approve in the composer session's window (the usual Approve) names the
//        stored draft, edited no, and the draft carries the role of the proposal that wrote it (not "composer").
//   ac02 commandsShowDraft: `studio revision show` and `studio history list` print draft, draft_role, draft_model and
//        edited for the two approvals and for no other version.
//   ac03 reopenShowsSame: after the document is closed and a new one attached to the same folder (raw transcripts are
//        not kept, the default), both commands print the same bytes.
#include "mg_test_main.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QDir>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <QSignalSpy>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <sstream>
#include <string>
#include <vector>

#include "candidate_decisions_panel.h"
#include "composer_session.h"
#include "midigenesis/workspace/session_record.h"
#include "document.h"
#include "studio_core.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;
namespace st = mg::studio;

namespace {
constexpr Tick kBar = 1920;
Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Song {
    QTemporaryDir dir;
    std::unique_ptr<StudioDocument> doc;
    bool ok = false;
    Song() {
        if (!dir.isValid() || !reopen()) return;
        if (!doc->bridge() || !doc->bridge()->edit(song(), "seed").ok() || !doc->followCommittedHead()) return;
        ok = true;
    }
    // Closes the document and attaches a new one to the same folder.
    bool reopen() {
        doc.reset();
        doc = std::make_unique<StudioDocument>();
        return doc->attachWorkspace(dir.filePath(QStringLiteral("song")), QStringLiteral("MG-4147")).ok();
    }
    ws::WorkspaceService& svc() { return *doc->workspaceService(); }
    ws::Snapshot head() { return svc().snapshot("main").value(); }
    ws::RevisionMetadata meta(const std::string& id) { return svc().revisionMetadata(id).value(); }
    // A draft adding `adds` to the Bass in bars 3..6, stored as an assistant stores it.
    orch::StoredCandidate draft(std::vector<orch::NoteAdd> adds) {
        const auto base = head();
        orch::NotePatch p;
        p.add = std::move(adds);
        const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        return orch::storeIngestedCandidate(svc(), ws::processIdGenerator(), task,
                                            orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base,
                                            r, ws::UtcTime{1700000000000})
            .take();
    }
    std::string draftHash(const orch::StoredCandidate& c) {
        return svc().snapshotAt(c.record.candidateRevision.str())->revision.envelopeHash;
    }
    // The composer session's Approve: the stored draft exactly, as the person's approval.
    bool approve(const orch::StoredCandidate& c, QString* error) {
        return doc->acceptStoredCandidate(QString::fromStdString(c.record.candidateRevision.str()), QString::fromStdString(draftHash(c)),
                                          QString::fromStdString(head().token.str()), QStringLiteral("approve the bass draft"), error);
    }
    // The candidate decisions panel's Accept part of `c`, bars `from`..`to` of the Bass, by keyboard.
    bool acceptPart(const orch::StoredCandidate& c, int from, int to, QString* status) {
        CandidateDecisionsPanel panel(svc());
        panel.setPersonBridge([this] { return doc->bridge(); });
        panel.show();
        if (!QTest::qWaitForWindowExposed(&panel)) return false;
        panel.activateWindow();
        if (!QTest::qWaitForWindowActive(&panel)) return false;
        int row = -1;
        for (int i = 0; i < static_cast<int>(panel.candidates().size()); ++i)
            if (panel.candidates()[static_cast<std::size_t>(i)].revision == c.record.candidateRevision) row = i;
        if (row < 0 || !panel.selectRow(row) || !panel.setTrackChecked("Bass", true)) return false;
        panel.setBars(from, to);
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_P, Qt::AltModifier);
        if (!panel.previewSafe()) return false;
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_A, Qt::AltModifier);
        *status = panel.statusText();
        return status->contains("Part accepted") && doc->followCommittedHead();
    }
    // The studio CLI in process on this workspace.
    std::string cli(std::vector<std::string> args, Json* result) {
        auto opened = doc->workerStoreFactory()();
        if (!opened.ok()) return {};
        std::shared_ptr<ws::WorkspaceStore> store(std::move(opened).take());
        st::Host h;
        h.program = "test_mg4147_approval_draft";
        h.openProject = [store](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = store;
            return a;
        };
        args.insert(args.begin(), "studio");
        for (const char* a : {"--project", "song", "--json"}) args.push_back(a);
        std::ostringstream out, err;
        std::istringstream in;
        if (st::run(args, h, out, err, in) != 0) return {};
        auto j = Json::parse(out.str());
        if (result) *result = j.ok() ? j.value()["result"] : Json();
        return out.str();
    }
};

// Both approvals on one branch: Approve of draft 1 (bar 3), then Accept part (bar 3 only) of draft 2 (bars 3 and 5).
struct Approved {
    std::string seed, full, part, draft1, draft2, hash1, hash2;
};
bool approveBoth(Song& s, Approved* a) {
    a->seed = s.head().revision.id.str();
    const auto d1 = s.draft({orch::NoteAdd{"Bass", 43, 2 * kBar + 960, 240, 90}});
    a->draft1 = d1.record.candidateRevision.str();
    a->hash1 = s.draftHash(d1);
    QString error;
    if (!s.approve(d1, &error)) {
        qWarning() << "approve" << error;
        return false;
    }
    a->full = s.head().revision.id.str();
    const auto d2 = s.draft({orch::NoteAdd{"Bass", 45, 2 * kBar + 1440, 240, 90}, orch::NoteAdd{"Bass", 47, 4 * kBar + 960, 240, 90}});
    a->draft2 = d2.record.candidateRevision.str();
    a->hash2 = s.draftHash(d2);
    QString status;
    if (!s.acceptPart(d2, 3, 3, &status)) {
        qWarning() << "accept part" << status;
        return false;
    }
    a->part = s.head().revision.id.str();
    return true;
}
bool namesDraft(const Json& j, const std::string& draft, const std::string& hash, bool edited) {
    return j["draft"]["revision"].asString() == draft && j["draft"]["hash"].asString() == hash && j["draft_role"].asString() == "bass_specialist" &&
           j["draft_model"].asString() == "qwen-label" && j["edited"].isBool() && j["edited"].asBool() == edited;
}
const char* kSessionPlan =
    "MGL 1\nCOMPOSITION \"Draft names\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 60000);
    QCoreApplication::processEvents();
}
int firstApprovable(const ComposerSessionService& s) {
    const auto rows = s.proposalRows();
    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        if (rows[static_cast<std::size_t>(i)].approvable) return i;
    return -1;
}
// The stored draft of proposal `id` in the session record the window keeps with the song.
std::optional<ws::SessionProposalRecord> storedDraft(StudioDocument& doc, const QString& id) {
    auto draft = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    if (!draft) return std::nullopt;
    auto rec = ws::parseSessionRecord(draft->toStdString());
    if (!rec.ok()) return std::nullopt;
    for (const auto& p : rec->proposals)
        if (QString::fromStdString(p.id) == id && p.candidateRevision) return p;
    return std::nullopt;
}
// MG-4704 T024: the open change that ResumeResponder proposed through its tool.
int providerRow(const ComposerSessionService& s) {
    const auto rows = s.proposalRows();
    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        if (rows[static_cast<std::size_t>(i)].approvable && rows[static_cast<std::size_t>(i)].summary.contains(QStringLiteral("draft-check bass colour"))) return i;
    return -1;
}

// MG-4319: while this lives, the song takes everything except a draft of the composer session (another program's rule in
// the song file).
class NoSessionDrafts {
public:
    explicit NoSessionDrafts(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4319_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        ok = db_.open() && QSqlQuery(db_).exec(QStringLiteral(
                               "CREATE TRIGGER mg4319 BEFORE INSERT ON branches WHEN NEW.name LIKE 'session/%' BEGIN SELECT RAISE(ABORT, 'full'); END"));
    }
    bool run(const QString& sql) { return QSqlQuery(db_).exec(sql); }
    ~NoSessionDrafts() {
        run(QStringLiteral("DROP TRIGGER IF EXISTS mg4319"));
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4319_other"));
    }
    bool ok = false;

private:
    QSqlDatabase db_;
};
bool namesNoDraft(const Json& j) {
    return j.isObject() && !j.contains("draft") && !j.contains("draft_role") && !j.contains("draft_model") && !j.contains("edited");
}

// MG-4147 with the locks: one lock of each kind, set on a part a stored draft changes ("touched") or on one it leaves as it
// is. Returns false when this session's draft has no such part (the case is reported as not run).
enum class LockKind { Track, Note, Chord, Section, Region };
const char* lockKindName(LockKind k) {
    switch (k) {
        case LockKind::Track: return "track";
        case LockKind::Note: return "note";
        case LockKind::Chord: return "chord";
        case LockKind::Section: return "section";
        case LockKind::Region: return "region";
    }
    return "?";
}
bool sameNoteMusic(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity;
}
// The notes of `song` that `draft` changes or removes, and the notes `draft` adds, by track index of `song`.
struct DraftChange {
    std::vector<std::pair<std::size_t, Note>> changed;  // in `song`
    std::vector<std::pair<std::size_t, Note>> added;    // in `draft`, track index of `song`
    std::set<std::size_t> tracks;                       // touched track indices of `song`
};
DraftChange changeOf(const Composition& song, const Composition& draft) {
    DraftChange d;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track* other = nullptr;
        for (const auto& t : draft.tracks)
            if (t.id == song.tracks[i].id) other = &t;
        std::map<StableId, Note> theirs;
        if (other)
            for (const auto& n : other->notes) theirs[n.id] = n;
        std::set<StableId> mine;
        for (const auto& n : song.tracks[i].notes) {
            mine.insert(n.id);
            const auto it = theirs.find(n.id);
            if (it == theirs.end() || !sameNoteMusic(it->second, n)) d.changed.push_back({i, n});
        }
        for (const auto& [id, n] : theirs)
            if (!mine.count(id)) d.added.push_back({i, n});
        if (!other) d.tracks.insert(i);
    }
    for (const auto& c : d.changed) d.tracks.insert(c.first);
    for (const auto& a : d.added) d.tracks.insert(a.first);
    return d;
}
bool lockPart(Composition& c, const Composition& draft, LockKind kind, bool touched) {
    const DraftChange d = changeOf(c, draft);
    std::vector<std::pair<std::size_t, Note>> hit = d.changed;
    hit.insert(hit.end(), d.added.begin(), d.added.end());
    auto untouchedTrack = [&]() -> int {
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (!d.tracks.count(i) && !c.tracks[i].notes.empty()) return static_cast<int>(i);
        return -1;
    };
    auto inSection = [&](const Section& s, Tick t) { return c.timeMap.barToTick(s.startBar) <= t && t < c.timeMap.barToTick(s.startBar + s.bars); };
    switch (kind) {
        case LockKind::Track: {
            if (touched) {
                if (d.tracks.empty()) return false;
                c.tracks[*d.tracks.begin()].locked = true;
                return true;
            }
            const int u = untouchedTrack();
            if (u < 0) return false;
            c.tracks[static_cast<std::size_t>(u)].locked = true;
            return true;
        }
        case LockKind::Note: {
            if (touched) {
                if (d.changed.empty()) return false;
                for (auto& n : c.tracks[d.changed.front().first].notes)
                    if (n.id == d.changed.front().second.id) n.locked = true;
                return true;
            }
            const int u = untouchedTrack();
            if (u < 0) return false;
            c.tracks[static_cast<std::size_t>(u)].notes.front().locked = true;
            return true;
        }
        case LockKind::Chord: {
            for (std::size_t i = 0; i < c.chords.size(); ++i) {
                ChordEvent mine = c.chords[i];
                const bool differs = i >= draft.chords.size() || [&] {
                    ChordEvent theirs = draft.chords[i];
                    mine.locked = theirs.locked = false;
                    return !(mine == theirs);
                }();
                if (differs == touched) {
                    c.chords[i].locked = true;
                    return true;
                }
            }
            return false;
        }
        case LockKind::Section: {
            for (auto& s : c.sections) {
                bool any = false;
                for (const auto& h : hit) any = any || inSection(s, h.second.start);
                if (any == touched) {
                    s.locked = true;
                    return true;
                }
            }
            return false;
        }
        case LockKind::Region: {
            RegionLock l;
            l.id = "rl1";
            l.reason = "mg4147 exact-path check";
            if (touched) {
                if (hit.empty()) return false;
                l.start = hit.front().second.start;
                l.end = hit.front().second.start + std::max<Tick>(1, hit.front().second.duration);
                l.tracks = {c.tracks[hit.front().first].id};
            } else {
                const int u = untouchedTrack();
                if (u < 0) return false;
                const Note& n = c.tracks[static_cast<std::size_t>(u)].notes.front();
                l.start = n.start;
                l.end = n.start + std::max<Tick>(1, n.duration);
                l.tracks = {c.tracks[static_cast<std::size_t>(u)].id};
            }
            return setRegionLocks(c, {l}).ok();
        }
    }
    return false;
}

// A scripted tool-use provider for a durable composer run (as in test_composer_resume_run): a read tool, then once the
// propose tool (the bass program), then the role's answer. With `blockAfter` >= 0 the next tool send waits until
// released and is reported cancelled before the request (the person stopped the run; nothing was sent).
class ResumeResponder final : public ai::ModelProvider {
public:
    explicit ResumeResponder(int blockAfter) : blockAfter_(blockAfter) {}
    std::string name() const override { return "scripted-draft-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::unique_lock<std::mutex> lock(mutex_);
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.ok = true;
        r.usage = {10, 5, 0, 0, true};
        if (!req.tools.empty()) {
            ++sends_;
            if (blockAfter_ >= 0 && sends_ == blockAfter_ + 1) {
                --sends_;
                blocked = true;
                lock.unlock();
                while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
                return r;
            }
            int rounds = 0;
            for (const auto& t : req.turns) rounds += t.role == "assistant" ? 1 : 0;
            std::set<std::string> offered;
            for (const auto& t : req.tools) offered.insert(t.name);
            const std::string id = "t" + std::to_string(++serial_);
            auto tool = [&](const std::string& n, const Json& in) {
                r.toolCalls = {ai::ToolCall{id, n, in}};
                r.stopReason = ai::StopReason::ToolUse;
                r.stopReasonRaw = "tool_use";
                return r;
            };
            if (rounds == 0 && offered.count("song_summary")) return tool("song_summary", Json::parse("{}").value());
            if (rounds == 1 && !proposed_ && offered.count("song_propose_change")) {
                proposed_ = true;
                Json in = Json::object();
                in["kind"] = Json("transaction");
                in["change"] = Json(R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})");
                in["reason"] = Json("draft-check bass colour");
                return tool("song_propose_change", in);
            }
        }
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::atomic<bool> blocked{false}, release{false};

private:
    std::mutex mutex_;
    int blockAfter_;
    int sends_ = 0, serial_ = 0;
    bool proposed_ = false;
};

// One durable session with one task on the song's main branch; every role loop of a run is recorded on it.
std::optional<std::pair<ws::SessionId, ws::TaskId>> durableTask(ws::WorkspaceService& svc) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return std::nullopt;
    ws::IdGenerator& g = ws::processIdGenerator();
    auto tx = svc.store().write();
    if (!tx.ok()) return std::nullopt;
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Active, t, t};
    ws::TaskRecord tr;
    tr.id = g.next<ws::IdKind::Task>().value();
    tr.session = s.id;
    tr.role = "composer";
    tr.baseRevision = head->revision.id;
    tr.providerProfile = "pp_00112233aabbccdd";
    tr.createdAt = tr.updatedAt = t;
    if (!tx.value()->insertSession(s).ok() || !tx.value()->insertTask(tr).ok() || !tx.value()->commit().ok()) return std::nullopt;
    return std::make_pair(s.id, tr.id);
}
}  // namespace

class Mg4147ApprovalDraft : public QObject {
    Q_OBJECT
    // An interrupted durable run in copy A and copy B (see resumedOtherNotesStoredAgain); B's kept record points at A's
    // resumed draft with one note moved.
    struct Resumed {
        QTemporaryDir dirA, dirB;
        std::pair<ws::SessionId, ws::TaskId> dt;
        ws::SessionProposalRecord shown;
        std::string planted;
        StableId movedId{};
        int movedPitch = -1, shownPitch = -1;
        bool resume(StudioDocument& doc, ComposerSessionService& svc) {
            const ws::TaskId task = dt.second;
            svc.setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
            svc.restoreFromWorkspace();
            if (!svc.resumeInfo().available) return false;
            if (!svc.resumeRun(std::make_shared<ResumeResponder>(-1))) return false;
            if (afterStart && !afterStart(doc)) return false;
            QElapsedTimer t;
            t.start();
            while ((svc.isRunning() || svc.endNotToldYet()) && t.elapsed() < 120000) QTest::qWait(20);
            QCoreApplication::processEvents();
            return !svc.isRunning() && !svc.endNotToldYet();
        }
        std::function<bool(StudioDocument&)> afterStart;  // MG-4319: what the person does right after pressing Resume
        int rowOf(const ComposerSessionService& svc) const {
            const auto rows = svc.proposalRows();
            for (int i = 0; i < static_cast<int>(rows.size()); ++i)
                if (rows[static_cast<std::size_t>(i)].id.toStdString() == shown.id && rows[static_cast<std::size_t>(i)].approvable) return i;
            return -1;
        }
        // The approved song holds the notes the resumed run showed, not the moved one.
        void checkShownNotes(const Composition& song) const {
            bool found = false;
            for (const auto& t : song.tracks)
                for (const auto& n : t.notes)
                    if (n.id == movedId) {
                        found = true;
                        QVERIFY2(n.pitch != movedPitch, "the old draft's notes were committed, not the music shown");
                        QCOMPARE(int(n.pitch), shownPitch);
                    }
            QVERIFY2(found, "the moved note is not in the approved song");
        }
    };
    void plantResumed(Resumed& out) {
        QVERIFY(out.dirA.isValid() && out.dirB.isValid());
        auto& dirA = out.dirA;
        auto& dirB = out.dirB;
        auto& dt = out.dt;
        auto& shown = out.shown;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dirA.path()).ok());
            auto made = durableTask(*doc.workspaceService());
            QVERIFY(made.has_value());
            dt = *made;
            ComposerSessionService svc(&doc);
            const ws::TaskId task = dt.second;
            svc.setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
            svc.setDurableLoopSession(dt.first);
            auto first = std::make_shared<ResumeResponder>(2);  // stopped while a turn is in flight
            ComposerSessionService::StartParams p;
            p.useProvider = true;
            p.useTools = true;
            p.providerCalls = 32;
            p.roles = orch::aiSongSessionRoles();
            QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kSessionPlan), p, first), qPrintable(svc.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(first->blocked.load(), 120000);
            svc.cancel();
            first->release = true;
            waitIdle(svc);
            QVERIFY2(svc.resumeInfo().available, qPrintable(svc.resumeInfo().reason));
        }  // the studio closes
        std::error_code ec;
        std::filesystem::copy(pathFromUtf8(dirA.path().toStdString()), pathFromUtf8(dirB.path().toStdString()),
                              std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
        QVERIFY2(!ec, ec.message().c_str());
        auto resume = [&](StudioDocument& doc, ComposerSessionService& svc) {
            const ws::TaskId task = dt.second;
            svc.setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
            svc.restoreFromWorkspace();
            if (!svc.resumeInfo().available) return false;
            if (!svc.resumeRun(std::make_shared<ResumeResponder>(-1))) return false;
            QElapsedTimer t;
            t.start();
            while ((svc.isRunning() || svc.endNotToldYet()) && t.elapsed() < 120000) QTest::qWait(20);
            QCoreApplication::processEvents();
            (void)doc;
            return !svc.isRunning() && !svc.endNotToldYet();
        };
        // Copy A: the row the resumed run shows and the draft it stores for it.
        ws::RevisionEnvelope otherNotes;
        {
            StudioDocument docA;
            QVERIFY(docA.attachWorkspace(dirA.path()).ok());
            ComposerSessionService svcA(&docA);
            QVERIFY2(resume(docA, svcA), qPrintable(svcA.statusText()));
            auto rec = ws::parseSessionRecord(docA.draft(QString::fromUtf8(ws::kSessionDraftKey))->toStdString());
            QVERIFY(rec.ok());
            for (const auto& r : svcA.proposalRows())
                for (const auto& pr : rec.value().proposals)
                    if (shown.id.empty() && r.approvable && pr.candidateRevision && QString::fromStdString(pr.id) == r.id) shown = pr;
            QVERIFY2(!shown.id.empty(), "the resumed run stored no draft");
            auto old = docA.workspaceService()->snapshotAt(shown.candidateRevision->str());
            QVERIFY(old.ok());
            otherNotes = old.value().envelope;
        }
        Note* moved = nullptr;
        for (auto& t : otherNotes.score.tracks)
            if (!moved && !t.notes.empty()) moved = &t.notes.front();
        QVERIFY(moved);
        out.shownPitch = moved->pitch;
        moved->pitch = static_cast<std::uint8_t>(moved->pitch < 100 ? moved->pitch + 7 : moved->pitch - 7);
        const StableId movedId = moved->id;
        const int movedPitch = moved->pitch;

        // Copy B: the kept record holds that draft with one note moved, under the same id, role and summary.
        StudioDocument doc2;
        QVERIFY(doc2.attachWorkspace(dirB.path()).ok());
        auto& ws2 = *doc2.workspaceService();
        auto planted = ws::saveCandidate(ws2, ws2.snapshot("main").value(), "session/" + shown.id + "-old", otherNotes, "bass", "planted old draft");
        QVERIFY2(planted.ok(), planted.ok() ? "" : planted.error().message.c_str());
        auto rec = ws::parseSessionRecord(doc2.draft(QString::fromUtf8(ws::kSessionDraftKey))->toStdString());
        QVERIFY(rec.ok());
        ws::SessionProposalRecord kept = shown;
        kept.baseToken = ws2.snapshot("main").value().token.str();
        kept.candidateRevision = planted->revision;
        kept.candidateHash = planted->hash;
        kept.candidateBranch = planted->branch;
        rec.value().proposals.push_back(kept);
        QVERIFY(doc2.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump()), true).ok());
        out.movedId = movedId;
        out.movedPitch = movedPitch;
        out.planted = planted->revision.str();
    }

private slots:
    void approveNamesDraft() {
        Song s;
        QVERIFY(s.ok);
        const auto d = s.draft({orch::NoteAdd{"Bass", 43, 2 * kBar + 960, 240, 90}});
        QString error;
        QVERIFY2(s.approve(d, &error), qPrintable(error));
        const auto m = s.meta(s.head().revision.id.str());
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY2(m.draftSource.has_value(), "the approval names no draft");
        QCOMPARE(m.draftSource->revision.str(), d.record.candidateRevision.str());
        QCOMPARE(m.draftSource->hash, s.draftHash(d));
        QVERIFY(!m.editedBeforeApproval);
    }

    void partialNamesDraftEdited() {
        Song s;
        QVERIFY(s.ok);
        const auto d = s.draft({orch::NoteAdd{"Bass", 45, 2 * kBar + 1440, 240, 90}, orch::NoteAdd{"Bass", 47, 4 * kBar + 960, 240, 90}});
        QString status;
        QVERIFY2(s.acceptPart(d, 3, 3, &status), qPrintable(status));
        const auto m = s.meta(s.head().revision.id.str());
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY2(m.draftSource.has_value(), "the partial acceptance names no draft");
        QCOMPARE(m.draftSource->revision.str(), d.record.candidateRevision.str());
        QCOMPARE(m.draftSource->hash, s.draftHash(d));
        QVERIFY(m.editedBeforeApproval);
    }

    // (a) A session with several open changes: every Approve in the window names its own draft, stored again on the
    // version it is approved on, taken exactly (edited no), with the role of the proposal that wrote it.
    void composerApproveNamesDraft() {
        Song s;
        QVERIFY(s.ok);
        ComposerSessionService svc(s.doc.get());
        svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
        ComposerSessionPanel view(&svc);
        QVERIFY(view.startFromPlan());
        waitIdle(svc);
        int row = firstApprovable(svc), approved = 0;
        QVERIFY2(row >= 0, "the session staged no change");
        for (int round = 0; round < 6 && row >= 0; ++round) {
            const auto r = svc.proposalRows()[static_cast<std::size_t>(row)];
            const auto stored = storedDraft(*s.doc, r.id);
            QVERIFY2(stored.has_value(), qPrintable("no stored draft for " + r.id));
            QVERIFY2(stored->baseToken == s.head().token.str(), qPrintable("the draft of " + r.id + " was not stored again on this version"));
            const std::string before = s.head().revision.id.str();
            QVERIFY2(view.approveRow(row), qPrintable(view.statusText()));
            QVERIFY(s.head().revision.id.str() != before);
            const auto m = s.meta(s.head().revision.id.str());
            QCOMPARE(m.operation, std::string("approval"));
            QVERIFY2(m.draftSource.has_value(), qPrintable(QStringLiteral("Approve %1 (%2) names no draft").arg(approved + 1).arg(r.id)));
            QCOMPARE(m.draftSource->revision.str(), stored->candidateRevision->str());
            QVERIFY(!m.editedBeforeApproval);
            const auto dm = s.meta(stored->candidateRevision->str());
            if (!r.role.isEmpty() && r.role != QStringLiteral("composer"))
                QVERIFY2(dm.role == r.role.toStdString(), qPrintable("the draft of " + r.id + " is stored with role " + QString::fromStdString(dm.role) +
                                                                     ", not " + r.role));
            ++approved;
            waitIdle(svc);
            row = firstApprovable(svc);
        }
        qInfo("composerApproveNamesDraft: %d approval(s), each naming its own draft", approved);
        QVERIFY2(approved >= 2, qPrintable(QStringLiteral("only %1 approval(s); a later Approve is the case").arg(approved)));
    }

    // MG-4704 (FR-006, FR-007): the saved session keeps each proposal's author. A saved record whose session ran with a
    // provider but whose proposal the offline engines wrote announces "offline engines" on approval after reopening; a
    // proposal saved with a provider author names that provider and model; a record without the author (saved before
    // MG-4704) announces from the session's provider mode as before.
    void reopenAnnouncesSavedAuthor() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok());
            QVERIFY(doc.bridge() && doc.bridge()->edit(song(), "seed").ok() && doc.followCommittedHead());
            ComposerSessionService svc(&doc);
            svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
            ComposerSessionPanel view(&svc);
            QVERIFY(view.startFromPlan());
            waitIdle(svc);
            const int first = firstApprovable(svc);
            QVERIFY2(first >= 0, "the session staged no change");
            QVERIFY2(view.approveRow(first), qPrintable(view.statusText()));  // as reopenAfterApprovalNotStale: one open change is left
            waitIdle(svc);
            QVERIFY2(firstApprovable(svc) >= 0, "no second open change after the first approval");
        }
        // Rewrite the saved record as if the session had run with a provider: first open change by the offline engines,
        // second by a provider, the rest without an author (an older record).
        const auto rewrite = [&](bool keepAuthors) {
            StudioDocument doc;
            if (!doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok()) return false;
            const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
            if (!text) return false;
            auto rec = ws::parseSessionRecord(text->toStdString());
            if (!rec.ok()) return false;
            rec->providerMode = "claude";
            int open = 0;
            for (auto& p : rec->proposals) {
                if (p.status != "staged" && p.status != "restaged") continue;
                if (!keepAuthors) p.author.reset();
                else if (open == 0) p.author = ws::SessionAuthor{"offline_engine", "", "", false};
                else p.author = ws::SessionAuthor{"provider", "claude", "test-model", true};
                ++open;
            }
            if (!doc.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump())).ok())
                return false;
            return doc.flushAutosave();
        };
        const auto approveFirst = [&](QString* said) -> QString {
            StudioDocument doc;
            if (!doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok()) return "attach";
            ComposerSessionService svc(&doc);
            svc.restoreFromWorkspace();
            ComposerSessionPanel view(&svc);
            QSignalSpy spy(&svc, &ComposerSessionService::aiChangeDecided);
            const int row = firstApprovable(svc);
            if (row < 0) return "no open change: " + svc.statusText();
            if (!view.approveRow(row)) return "refused: " + svc.statusText();
            if (spy.isEmpty()) return "not announced";
            *said = spy.last().at(1).toString();
            (void)doc.flushAutosave();
            return {};
        };
        QString why;
        QVERIFY(rewrite(true));
        QString said;
        why = approveFirst(&said);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QVERIFY2(said.contains(QStringLiteral("offline engines")), qPrintable(said));
        // The provider author and the older record without an author (FR-007) are checked on the core record
        // (core.mg4207_session_record_standalone); one approval is left open in this saved session.
    }

    // MG-4704 (judge 2026-12-26): without touching the saved record: an offline session is saved, the studio closes, and
    // the reopened session approves its open change naming the offline engines (taking the line that fills the author
    // away turns this red, as the saved record then has no author and announces the session's mode).
    void reopenOfflineAuthorUntouched() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok());
            QVERIFY(doc.bridge() && doc.bridge()->edit(song(), "seed").ok() && doc.followCommittedHead());
            ComposerSessionService svc(&doc);
            svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
            ComposerSessionPanel view(&svc);
            QVERIFY(view.startFromPlan());
            waitIdle(svc);
            QVERIFY2(firstApprovable(svc) >= 0, "the session staged no change");
            QVERIFY(doc.flushAutosave());
        }
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok());
            const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
            QVERIFY(text);
            auto rec = ws::parseSessionRecord(text->toStdString());
            QVERIFY(rec.ok());
            bool authored = false;
            for (const auto& pr : rec->proposals)
                authored = authored || (pr.author && pr.author->kind == "offline_engine");
            QVERIFY2(authored, "the saved record holds no offline author");
            ComposerSessionService svc(&doc);
            svc.restoreFromWorkspace();
            ComposerSessionPanel view(&svc);
            QSignalSpy spy(&svc, &ComposerSessionService::aiChangeDecided);
            const int row = firstApprovable(svc);
            QVERIFY2(row >= 0, qPrintable(svc.statusText()));
            QVERIFY2(view.approveRow(row), qPrintable(svc.statusText()));
            QVERIFY(!spy.isEmpty());
            QVERIFY2(spy.last().at(1).toString().contains(QStringLiteral("offline engines")), qPrintable(spy.last().at(1).toString()));
        }
    }

    // MG-4704 T024: the same with a change that a model proposed: approved after reopening, without touching the saved record,
    // it is announced with the same provider and model as when it is approved in the window that asked for it.
    void reopenProviderAuthorUntouched() {
        QString said[2];
        for (const bool reopen : {false, true}) {
            QTemporaryDir dir;
            QVERIFY(dir.isValid());
            const auto approve = [&](ComposerSessionService& svc) {
                QSignalSpy spy(&svc, &ComposerSessionService::aiChangeDecided);
                const int row = providerRow(svc);
                QVERIFY2(row >= 0, qPrintable("the model's change is not open: " + svc.statusText()));
                ComposerSessionPanel view(&svc);
                QVERIFY2(view.approveRow(row), qPrintable(svc.statusText()));
                QVERIFY(!spy.isEmpty());
                said[reopen ? 1 : 0] = spy.last().at(1).toString();
            };
            {
                StudioDocument doc;
                QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok());
                ComposerSessionService svc(&doc);
                ComposerSessionService::StartParams p;
                p.useProvider = true;
                p.useTools = true;
                p.providerCalls = 32;
                p.roles = orch::aiSongSessionRoles();
                QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kSessionPlan), p, std::make_shared<ResumeResponder>(-1), QStringLiteral("author-model")),
                         qPrintable(svc.statusText()));
                waitIdle(svc);
                if (!reopen) approve(svc);
                if (QTest::currentTestFailed()) return;
                waitIdle(svc);
                QVERIFY(doc.flushAutosave());
            }
            if (!reopen) continue;
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4704")).ok());
            ComposerSessionService svc(&doc);
            svc.restoreFromWorkspace();
            approve(svc);
            if (QTest::currentTestFailed()) return;
        }
        QVERIFY2(said[0].contains(QStringLiteral("author-model")), qPrintable(said[0]));
        QCOMPARE(said[1], said[0]);
    }

    // (c) After an approval in the window the studio closes; reopened, the other open changes are approved from the saved
    // session without being refused as stale, naming their draft. On a copy of the same folder, a change of the song after
    // reopening (a hand edit) makes the saved change really out of date: it is still refused (ws.service.stale).
    void reopenAfterApprovalNotStale() {
        QTemporaryDir dir, copy;
        QVERIFY(dir.isValid() && copy.isValid());
        QString open;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4147")).ok());
            QVERIFY(doc.bridge() && doc.bridge()->edit(song(), "seed").ok() && doc.followCommittedHead());
            ComposerSessionService svc(&doc);
            svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
            ComposerSessionPanel view(&svc);
            QVERIFY(view.startFromPlan());
            waitIdle(svc);
            const int first = firstApprovable(svc);
            QVERIFY2(first >= 0, "the session staged no change");
            QVERIFY2(view.approveRow(first), qPrintable(view.statusText()));
            waitIdle(svc);
            const int next = firstApprovable(svc);
            QVERIFY2(next >= 0, "no second open change after the first approval");
            open = svc.proposalRows()[static_cast<std::size_t>(next)].id;
        }  // the studio closes
        std::error_code ec;
        std::filesystem::copy(pathFromUtf8(dir.path().toStdString()), pathFromUtf8(copy.path().toStdString()),
                              std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
        QVERIFY2(!ec, ec.message().c_str());
        auto rowOf = [&](ComposerSessionService& svc) {
            const auto rows = svc.proposalRows();
            for (int i = 0; i < static_cast<int>(rows.size()); ++i)
                if (rows[static_cast<std::size_t>(i)].id == open) return i;
            return -1;
        };
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), QStringLiteral("MG-4147")).ok());
            ComposerSessionService svc(&doc);
            svc.restoreFromWorkspace();
            ComposerSessionPanel view(&svc);
            const int row = rowOf(svc);
            QVERIFY2(row >= 0 && svc.proposalRows()[static_cast<std::size_t>(row)].approvable, qPrintable(open + " is not open after reopening"));
            QVERIFY2(view.approveRow(row), qPrintable("refused after reopening: " + svc.statusText()));
            auto& ws = *doc.workspaceService();
            const auto m = ws.revisionMetadata(ws.snapshot("main").value().revision.id.str()).value();
            QVERIFY2(m.draftSource.has_value(), "the approval from the saved session names no draft");
        }
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(copy.path(), QStringLiteral("MG-4147")).ok());
            ComposerSessionService svc(&doc);
            svc.restoreFromWorkspace();
            ComposerSessionPanel view(&svc);
            QVERIFY(doc.apply(QStringLiteral("hand edit"), [](Composition& c) {
                for (auto& t : c.tracks)
                    if (!t.notes.empty()) {
                        t.notes.front().velocity = static_cast<std::uint8_t>(t.notes.front().velocity > 60 ? 40 : 90);
                        break;
                    }
                return okStatus();
            }));
            const int row = rowOf(svc);
            QVERIFY(row >= 0);
            QVERIFY2(!view.approveRow(row), "a change prepared before the hand edit was approved");
            QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.stale"));
            auto& ws = *doc.workspaceService();
            QVERIFY(ws.revisionMetadata(ws.snapshot("main").value().revision.id.str()).value().operation != "approval");
        }
    }

    // "Resume interrupted run": the draft kept from before the resume holds other notes than the resumed run shows, under
    // the same proposal id, role and summary. An interrupted run is copied while closed: copy A is resumed to learn the
    // row and its draft; in copy B that draft, one note moved, is kept in the session record (planted), then B is resumed.
    // The draft is stored again with the music shown; Approve in the window commits that music and names the new draft.
    void resumedOtherNotesStoredAgain() {
        Resumed r;
        plantResumed(r);
        if (QTest::currentTestFailed()) return;
        StudioDocument doc2;
        QVERIFY(doc2.attachWorkspace(r.dirB.path()).ok());
        ComposerSessionService svc2(&doc2);
        QVERIFY2(r.resume(doc2, svc2), qPrintable(svc2.statusText()));
        ComposerSessionPanel view(&svc2);
        const int row = r.rowOf(svc2);
        QVERIFY2(row >= 0, ("the resumed run does not show " + r.shown.id).c_str());
        const auto again = storedDraft(doc2, QString::fromStdString(r.shown.id));
        QVERIFY2(again && again->candidateRevision->str() != r.planted, "the kept draft with the old notes was not stored again");
        QVERIFY2(view.approveRow(row), qPrintable(view.statusText()));
        auto& ws2 = *doc2.workspaceService();
        auto head = ws2.snapshot("main").value();
        const auto m = ws2.revisionMetadata(head.revision.id.str()).value();
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY2(m.draftSource.has_value(), "the version names no draft");
        QVERIFY2(m.draftSource->revision.str() != r.planted, "the version names the old draft");
        QCOMPARE(m.draftSource->revision.str(), again->candidateRevision->str());
        r.checkShownNotes(head.envelope.score);
    }

    // (b) The same, but the studio is closed after the resume and before Approve: reopened, Approve commits the notes the
    // resumed run showed, not the old ones.
    void resumedClosedReopenedCommitsShown() {
        Resumed r;
        plantResumed(r);
        if (QTest::currentTestFailed()) return;
        {
            StudioDocument doc2;
            QVERIFY(doc2.attachWorkspace(r.dirB.path()).ok());
            ComposerSessionService svc2(&doc2);
            QVERIFY2(r.resume(doc2, svc2), qPrintable(svc2.statusText()));
            QVERIFY2(r.rowOf(svc2) >= 0, ("the resumed run does not show " + r.shown.id).c_str());
        }  // closed before Approve
        StudioDocument doc3;
        QVERIFY(doc3.attachWorkspace(r.dirB.path()).ok());
        ComposerSessionService svc3(&doc3);
        const ws::TaskId task = r.dt.second;
        svc3.setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
        svc3.restoreFromWorkspace();
        ComposerSessionPanel view(&svc3);
        const int row = r.rowOf(svc3);
        QVERIFY2(row >= 0, ("the reopened session does not show " + r.shown.id).c_str());
        QVERIFY2(view.approveRow(row), qPrintable(svc3.statusText()));
        auto& ws3 = *doc3.workspaceService();
        auto head = ws3.snapshot("main").value();
        const auto m = ws3.revisionMetadata(head.revision.id.str()).value();
        QVERIFY2(!m.draftSource || m.draftSource->revision.str() != r.planted, "the reopened session approved the old draft");
        r.checkShownNotes(head.envelope.score);
    }

    // MG-4319: a resumed run gets other notes than the draft kept under the same id, and the song can't take the new draft.
    // The old draft never stands for the new answer: the answer counts as not saved, is stored when the song takes it again,
    // also when the song has moved on since, and is there after the studio was closed. An Approve before that names no draft.
    void resumedAnswerNotStored_data() {
        QTest::addColumn<bool>("songChanged");
        QTest::addColumn<bool>("approveAtOnce");
        QTest::newRow("stored later") << false << false;
        QTest::newRow("stored later, the song has moved on") << true << false;
        QTest::newRow("approved before it could be stored") << false << true;
    }
    void resumedAnswerNotStored() {
        QFETCH(bool, songChanged);
        QFETCH(bool, approveAtOnce);
        Resumed r;
        plantResumed(r);
        if (QTest::currentTestFailed()) return;
        const QString id = QString::fromStdString(r.shown.id);
        if (songChanged)
            r.afterStart = [](StudioDocument& doc) {
                return doc.apply(QStringLiteral("a track of my own"), [](Composition& c) {
                    Track t;
                    t.id = c.allocateId();
                    t.name = "Mine";
                    c.tracks.push_back(t);
                    return okStatus();
                });
            };
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(r.dirB.path()).ok());
            ComposerSessionService svc(&doc);
            auto full = std::make_unique<NoSessionDrafts>(r.dirB.path());
            QVERIFY(full->ok);
            QVERIFY2(r.resume(doc, svc), qPrintable(svc.statusText()));
            if (!songChanged) QVERIFY2(r.rowOf(svc) >= 0, qPrintable(svc.statusText()));
            const auto kept = storedDraft(doc, id);
            QVERIFY2(!kept || kept->candidateRevision->str() != r.planted, "the old draft stands for the new answer");
            if (approveAtOnce) {
                ComposerSessionPanel view(&svc);
                QVERIFY2(view.approveRow(r.rowOf(svc)), qPrintable(view.statusText()));
                const auto head = doc.workspaceService()->snapshot("main").value();
                const auto m = doc.workspaceService()->revisionMetadata(head.revision.id.str()).value();
                QCOMPARE(m.operation, std::string("approval"));
                QVERIFY2(!m.draftSource, "the approval names a draft with other notes");
                r.checkShownNotes(head.envelope.score);
                return;
            }
            QVERIFY2(!svc.saveUnsavedAnswers(), "an answer that is not stored counts as saved");
            full.reset();
            QVERIFY2(svc.saveUnsavedAnswers(), qPrintable(svc.statusText()));
        }  // the studio closes
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(r.dirB.path()).ok());
        const auto kept = storedDraft(doc, id);
        QVERIFY2(kept, "after closing, the answer has no draft");
        QVERIFY(kept->candidateRevision->str() != r.planted);
        QCOMPARE(kept->role, r.shown.role);
        QCOMPARE(kept->summary, r.shown.summary);
        QVERIFY(!kept->status.empty());
        r.checkShownNotes(doc.workspaceService()->snapshotAt(kept->candidateRevision->str()).value().envelope.score);
    }

    // MG-4319: a change whose draft could not be stored is stored first when it is approved; when that still fails the
    // approval goes on and names no draft.
    void approvalStoresItsDraftFirst_data() {
        QTest::addColumn<bool>("storedNow");
        QTest::newRow("the song takes it now") << true;
        QTest::newRow("the song still does not take it") << false;
    }
    void approvalStoresItsDraftFirst() {
        QFETCH(bool, storedNow);
        Song s;
        QVERIFY(s.ok);
        ComposerSessionService svc(s.doc.get());
        svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
        auto full = std::make_unique<NoSessionDrafts>(s.dir.filePath(QStringLiteral("song")));
        QVERIFY(full->ok);
        ComposerSessionPanel view(&svc);
        QVERIFY(view.startFromPlan());
        waitIdle(svc);
        const int row = firstApprovable(svc);
        QVERIFY2(row >= 0, qPrintable(svc.statusText()));
        QVERIFY(!storedDraft(*s.doc, svc.proposalRows()[static_cast<std::size_t>(row)].id));
        if (storedNow) full.reset();
        QVERIFY2(view.approveRow(row), qPrintable(svc.statusText()));
        const auto m = s.meta(s.head().revision.id.str());
        QCOMPARE(m.operation, std::string("approval"));
        QCOMPARE(m.draftSource.has_value(), storedNow);
        QVERIFY(!m.editedBeforeApproval);
    }

    // Locks with the exact path: a draft is stored on the current version, then the person sets a lock (each kind, on a
    // part the draft changes and, where the draft leaves one alone, on that one). Setting a lock is its own version (lock_change), so the stored
    // draft is no longer on the current version and Approve cannot take it exactly: it gives the answer of the other
    // path, which the song's own check of the music shown predicts (stage, nothing stored). A refusal stores nothing.
    void lockAfterDraftTakesOtherPath() {
        QStringList ran, notRun;
        int refused = 0;
        for (const LockKind kind : {LockKind::Track, LockKind::Note, LockKind::Chord, LockKind::Section, LockKind::Region})
            for (const bool touched : {true, false}) {
                const QString name = QStringLiteral("%1/%2").arg(QString::fromUtf8(lockKindName(kind)), touched ? QStringLiteral("touched") : QStringLiteral("untouched"));
                Song s;
                QVERIFY(s.ok);
                // More parts (a second track, chords, a second section), so every lock kind has a part to lock and an
                // untouched case runs wherever the draft leaves a part alone.
                QVERIFY(s.doc->apply(QStringLiteral("more parts"), [](Composition& c) {
                    Track keys;
                    keys.id = c.allocateId();
                    keys.name = "Keys";
                    for (int b = 0; b < 12; ++b) {
                        Note n;
                        n.id = c.allocateId();
                        n.start = b * kBar;
                        n.duration = 960;
                        n.pitch = 64;
                        keys.notes.push_back(n);
                    }
                    c.tracks.push_back(keys);
                    for (int b = 0; b < 12; b += 4) {
                        ChordEvent ch;
                        ch.start = b * kBar;
                        ch.duration = 4 * kBar;
                        ch.symbol = "C";
                        ch.roman = "I";
                        ch.pitchClasses = {0, 4, 7};
                        c.chords.push_back(ch);
                    }
                    c.sections.push_back({"b", "outro", 8, 4, 0.5, 0.5, false});
                    return okStatus();
                }));
                ComposerSessionService svc(s.doc.get());
                svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
                ComposerSessionPanel view(&svc);
                QVERIFY(view.startFromPlan());
                waitIdle(svc);
                const int row = firstApprovable(svc);
                QVERIFY2(row >= 0, "the session staged no change");
                const auto stored = storedDraft(*s.doc, svc.proposalRows()[static_cast<std::size_t>(row)].id);
                QVERIFY(stored.has_value());
                const std::string drafted = s.head().token.str();
                QCOMPARE(stored->baseToken, drafted);  // the exact path is open before the lock
                const Composition draftScore = s.svc().snapshotAt(stored->candidateRevision->str()).value().envelope.score;
                bool can = false;
                QVERIFY(s.doc->apply(QStringLiteral("lock"), [&](Composition& c) {
                    can = lockPart(c, draftScore, kind, touched);
                    return okStatus();
                }));
                if (!can) {
                    notRun << name;
                    continue;
                }
                QVERIFY2(s.doc->revisionToken().toStdString() != drafted, qPrintable(name + ": setting the lock made no new version"));
                QCOMPARE(s.meta(s.head().revision.id.str()).operation, std::string("lock_change"));
                // The other path's answer: the song's check of the music shown (the change with the song's locks now).
                const auto head = s.head();
                ws::ChangeRequest req;
                req.branch = head.branch.name;
                req.baseToken = head.token.str();
                req.kind = ws::ChangeKind::Approval;
                req.reason = "check";
                req.proposed = ws::envelopeWithScore(head.envelope, orch::withLocksOf(s.doc->comp(), draftScore), "approved: check").value();
                const auto expect = s.svc().stage(req, ws::Actor::user());
                const auto locksBefore = orch::lockSummaryOf(s.doc->comp());
                const std::string before = head.revision.id.str();
                const bool ok = view.approveRow(row);
                QVERIFY2(ok == expect.ok(), qPrintable(name + ": " + svc.statusText() + " | expected " +
                                                       (expect.ok() ? QStringLiteral("approved") : QString::fromStdString(expect.error().code))));
                if (ok) {
                    const auto m = s.meta(s.head().revision.id.str());
                    QVERIFY2(m.draftSource && m.draftSource->revision.str() == stored->candidateRevision->str(),
                             qPrintable(name + ": the approval does not name the draft stored before the lock"));
                    QVERIFY2(m.editedKnown && !m.editedBeforeApproval, qPrintable(name + ": a lock counts as an edit"));  // MG-4319
                    const auto after = orch::lockSummaryOf(s.head().envelope.score);
                    QVERIFY2(after.tracks == locksBefore.tracks && after.notes == locksBefore.notes && after.chords == locksBefore.chords &&
                                 after.sections == locksBefore.sections && after.regions == locksBefore.regions,
                             qPrintable(name + ": the lock did not stay"));
                } else {
                    ++refused;
                    QCOMPARE(s.doc->lastErrorCode(), QString::fromStdString(expect.error().code));
                    QVERIFY2(svc.statusText().contains(QString::fromStdString(expect.error().message)),
                             qPrintable(name + ": " + svc.statusText() + " | expected " + QString::fromStdString(expect.error().message)));
                    QCOMPARE(s.head().revision.id.str(), before);  // nothing stored
                }
                ran << name;
            }
        qInfo("lockAfterDraftTakesOtherPath: ran %s; not run (no such part in this draft): %s; refused %d", qPrintable(ran.join(", ")),
              qPrintable(notRun.join(", ")), refused);
        // Every lock kind runs on a part the draft changes. The composer session's change is the whole planned song, so it
        // leaves no part of the song alone and the "untouched" cases are listed above as not run.
        for (const char* kind : {"track", "note", "chord", "section", "region"})
            QVERIFY2(ran.contains(QStringLiteral("%1/touched").arg(QString::fromUtf8(kind))), qPrintable(ran.join(", ")));
        QVERIFY2(refused >= 1, "no case was refused: no lock was in the way of a draft");
    }

    // T010 (reader round 2, 7b fault 1): after the person sets a lock and takes it away again, the song is the version
    // the draft was made on in music and locks, but its token moved on, so Approve commits the music shown, not the
    // draft exactly. It still names the stored draft (AC-1: every Approve names its draft); the music is the same, so it is not edited.
    void lockThenUnlockNamesDraft() {
        Song s;
        QVERIFY(s.ok);
        ComposerSessionService svc(s.doc.get());
        svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
        ComposerSessionPanel view(&svc);
        QVERIFY(view.startFromPlan());
        waitIdle(svc);
        const int row = firstApprovable(svc);
        QVERIFY2(row >= 0, "the session staged no change");
        const auto stored = storedDraft(*s.doc, svc.proposalRows()[static_cast<std::size_t>(row)].id);
        QVERIFY(stored.has_value());
        const std::string drafted = s.head().token.str();
        QCOMPARE(stored->baseToken, drafted);
        for (const bool on : {true, false})
            QVERIFY(s.doc->apply(on ? QStringLiteral("lock") : QStringLiteral("unlock"), [&](Composition& c) {
                c.tracks.front().locked = on;
                return okStatus();
            }));
        QCOMPARE(s.meta(s.head().revision.id.str()).operation, std::string("lock_change"));
        QVERIFY2(s.head().token.str() != drafted, "taking the lock away again made no new version");
        QVERIFY2(view.approveRow(row), qPrintable(svc.statusText()));
        const auto m = s.meta(s.head().revision.id.str());
        QVERIFY2(m.draftSource.has_value(), "after a lock and its removal the approval names no draft");
        QCOMPARE(m.draftSource->revision.str(), stored->candidateRevision->str());
        QVERIFY2(m.editedKnown && !m.editedBeforeApproval, "a lock and its removal count as an edit");  // MG-4319
    }

    void commandsShowDraft() {
        Song s;
        QVERIFY(s.ok);
        Approved a;
        QVERIFY(approveBoth(s, &a));
        Json full, part, seed, history;
        QVERIFY(!s.cli({"revision", "show", "--revision", a.full}, &full).empty());
        QVERIFY(!s.cli({"revision", "show", "--revision", a.part}, &part).empty());
        QVERIFY(!s.cli({"revision", "show", "--revision", a.seed}, &seed).empty());
        QVERIFY2(namesDraft(full, a.draft1, a.hash1, false), full.dump().c_str());
        QVERIFY2(namesDraft(part, a.draft2, a.hash2, true), part.dump().c_str());
        QVERIFY2(namesNoDraft(seed), seed.dump().c_str());
        QVERIFY(!s.cli({"history", "list", "--branch", "main"}, &history).empty());
        int named = 0, rows = 0;
        for (const auto& row : history["revisions"].asArray()) {
            ++rows;
            const std::string id = row["id"].asString();
            if (id == a.full) {
                QVERIFY2(namesDraft(row, a.draft1, a.hash1, false), row.dump().c_str());
                ++named;
            } else if (id == a.part) {
                QVERIFY2(namesDraft(row, a.draft2, a.hash2, true), row.dump().c_str());
                ++named;
            } else {
                QVERIFY2(namesNoDraft(row), row.dump().c_str());
            }
        }
        QCOMPARE(named, 2);
        QVERIFY(rows >= 3);
    }

    // MG-4319: the draft of an edited approval is damaged. Whether the music was edited can't be told, so nothing is said.
    void unreadableDraftLeavesEditedOut() {
        Song s;
        QVERIFY(s.ok);
        Approved a;
        QVERIFY(approveBoth(s, &a));
        {
            NoSessionDrafts other(s.dir.filePath(QStringLiteral("song")));
            QVERIFY(other.run(QStringLiteral("UPDATE blobs SET data = zeroblob(size) WHERE hash = (SELECT score_hash FROM revisions WHERE id = '%1')")
                                  .arg(QString::fromStdString(a.draft2))));
        }
        Json part;
        QVERIFY(!s.cli({"revision", "show", "--revision", a.part}, &part).empty());
        QVERIFY2(part["draft"]["revision"].asString() == a.draft2 && !part.contains("edited"), part.dump().c_str());
    }

    void reopenShowsSame() {
        Song s;
        QVERIFY(s.ok);
        Approved a;
        QVERIFY(approveBoth(s, &a));
        const std::vector<std::vector<std::string>> commands = {
            {"revision", "show", "--revision", a.full}, {"revision", "show", "--revision", a.part}, {"history", "list", "--branch", "main"}};
        std::vector<std::string> before;
        for (const auto& c : commands) before.push_back(s.cli(c, nullptr));
        QVERIFY(s.reopen());
        for (std::size_t i = 0; i < commands.size(); ++i) {
            const std::string after = s.cli(commands[i], nullptr);
            QVERIFY(!after.empty());
            QCOMPARE(after, before[i]);
        }
        Json full;
        (void)s.cli(commands[0], &full);
        QVERIFY2(namesDraft(full, a.draft1, a.hash1, false), full.dump().c_str());
    }
};

MG_QTEST_MAIN(test_mg4147_approval_draft, Mg4147ApprovalDraft)
#include "test_mg4147_approval_draft.moc"
