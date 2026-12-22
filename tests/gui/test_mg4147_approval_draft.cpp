// MG-4147: approvals name the draft they came from, and the version shows it (offscreen, the person's way, offline). One
// studio document attached to a workspace folder per slot; drafts are stored as an assistant would store them (role
// bass_specialist, model qwen-label, a mock provenance); nothing reaches a model or a network. Slots:
//   ac01 approveNamesDraft: the document's Approve of a stored draft (the composer session's Approve) names the draft,
//        edited no. partialNamesDraftEdited: the candidate decisions panel's Accept part (Alt+P, Alt+A) names the draft,
//        edited yes.
//   ac02 commandsShowDraft: `studio revision show` and `studio history list` print draft, draft_role, draft_model and
//        edited for the two approvals and for no other version.
//   ac03 reopenShowsSame: after the document is closed and a new one attached to the same folder (raw transcripts are
//        not kept, the default), both commands print the same bytes.
#include "mg_test_main.h"
#include <QApplication>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "candidate_decisions_panel.h"
#include "document.h"
#include "studio_core.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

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
bool namesNoDraft(const Json& j) {
    return j.isObject() && !j.contains("draft") && !j.contains("draft_role") && !j.contains("draft_model") && !j.contains("edited");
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
