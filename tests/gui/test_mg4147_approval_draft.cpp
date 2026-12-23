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
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <sstream>
#include <string>
#include <vector>

#include "candidate_decisions_panel.h"
#include "composer_session.h"
#include "document.h"
#include "studio_core.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"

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
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning(), 60000);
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
bool namesNoDraft(const Json& j) {
    return j.isObject() && !j.contains("draft") && !j.contains("draft_role") && !j.contains("draft_model") && !j.contains("edited");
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

    void composerApproveNamesDraft() {
        Song s;
        QVERIFY(s.ok);
        ComposerSessionService svc(s.doc.get());
        svc.setPlanSupplier([] { return QString::fromUtf8(kSessionPlan); });
        ComposerSessionPanel view(&svc);
        QVERIFY(view.startFromPlan());
        waitIdle(svc);
        int row = firstApprovable(svc), exactly = 0;
        QVERIFY2(row >= 0, "the session staged no change");
        for (int round = 0; round < 6 && row >= 0; ++round) {
            const auto r = svc.proposalRows()[static_cast<std::size_t>(row)];
            const auto stored = storedDraft(*s.doc, r.id);
            QVERIFY2(stored.has_value(), qPrintable("no stored draft for " + r.id));
            const std::string before = s.head().revision.id.str();
            const bool onThisVersion = stored->baseToken == s.head().token.str();
            QVERIFY2(view.approveRow(row), qPrintable(view.statusText()));
            QVERIFY(s.head().revision.id.str() != before);
            const auto m = s.meta(s.head().revision.id.str());
            QCOMPARE(m.operation, std::string("approval"));
            // A draft made on the version it is approved on, with the music shown, is taken exactly and named; a draft
            // made before an earlier approval is not the music shown, so the shown music is committed and no draft named.
            if (!onThisVersion) {
                QVERIFY2(!m.draftSource.has_value(), qPrintable("Approve of " + r.id + " names a draft that is not the music shown"));
                waitIdle(svc);
                row = firstApprovable(svc);
                continue;
            }
            ++exactly;
            QVERIFY2(m.draftSource.has_value(), qPrintable("Approve of " + r.id + " names no draft"));
            QCOMPARE(m.draftSource->revision.str(), stored->candidateRevision->str());
            QVERIFY(!m.editedBeforeApproval);
            const auto dm = s.meta(stored->candidateRevision->str());
            if (!r.role.isEmpty() && r.role != QStringLiteral("composer"))
                QVERIFY2(dm.role == r.role.toStdString(), qPrintable("the draft of " + r.id + " is stored with role " + QString::fromStdString(dm.role) +
                                                                     ", not " + r.role));
            waitIdle(svc);
            row = firstApprovable(svc);
        }
        QVERIFY(exactly >= 1);
    }

    // "Resume interrupted run": the draft kept from before the resume holds other notes than the resumed run shows, under
    // the same proposal id, role and summary. An interrupted run is copied while closed: copy A is resumed to learn the
    // row and its draft; in copy B that draft, one note moved, is kept in the session record (planted), then B is resumed.
    // Approve in the window commits the music shown, never the old notes, and the version names no draft.
    void resumedOtherNotesNamesNoDraft() {
        QTemporaryDir dirA, dirB;
        QVERIFY(dirA.isValid() && dirB.isValid());
        std::pair<ws::SessionId, ws::TaskId> dt;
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
            while (svc.isRunning() && t.elapsed() < 120000) QTest::qWait(20);
            QCoreApplication::processEvents();
            (void)doc;
            return !svc.isRunning();
        };
        // Copy A: the row the resumed run shows and the draft it stores for it.
        ws::SessionProposalRecord shown;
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
        ComposerSessionService svc2(&doc2);
        QVERIFY2(resume(doc2, svc2), qPrintable(svc2.statusText()));
        ComposerSessionPanel view(&svc2);
        int row = -1;
        const auto rows = svc2.proposalRows();
        for (int i = 0; i < static_cast<int>(rows.size()); ++i)
            if (rows[static_cast<std::size_t>(i)].id.toStdString() == shown.id && rows[static_cast<std::size_t>(i)].approvable) row = i;
        QVERIFY2(row >= 0, ("the resumed run does not show " + shown.id).c_str());
        const auto still = storedDraft(doc2, QString::fromStdString(shown.id));
        QVERIFY2(still && still->candidateRevision->str() == planted->revision.str(), "the resumed run did not reuse the kept draft");
        QVERIFY2(view.approveRow(row), qPrintable(view.statusText()));
        auto head = ws2.snapshot("main").value();
        const auto m = ws2.revisionMetadata(head.revision.id.str()).value();
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY2(!m.draftSource.has_value(), "the version names the old draft");
        bool found = false;
        for (const auto& t : head.envelope.score.tracks)
            for (const auto& n : t.notes)
                if (n.id == movedId) {
                    found = true;
                    QVERIFY2(n.pitch != movedPitch, "the old draft's notes were committed, not the music shown");
                }
        QVERIFY2(found, "the moved note is not in the approved song");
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
