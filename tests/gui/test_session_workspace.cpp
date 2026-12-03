// MG-330 composer session bridge: the session lives in ComposerSessionService, not in the panel. Destroying and
// recreating the panel (closing it, switching workspace views) keeps proposals, findings and status, and approval from
// the new panel works. In a song workspace the session record and every staged proposal's candidate are saved; after
// the studio closes, a new document and service restore the session from the workspace without contacting any provider,
// and a restored proposal is approved exactly (hash) or refused as stale when the song changed.
#include "mg_test_main.h"
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <memory>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Session bridge\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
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

std::vector<QString> ids(const ComposerSessionService& s) {
    std::vector<QString> out;
    for (const auto& r : s.proposalRows()) out.push_back(r.id + ":" + r.status);
    return out;
}
}  // namespace

class TestSessionWorkspace : public QObject {
    Q_OBJECT
private slots:
    void panelRecreationKeepsSession();
    void reopenRestoresAndApprovesExactly();
    void restoredProposalStaleAfterEdit();
};

void TestSessionWorkspace::panelRecreationKeepsSession() {
    StudioDocument doc;  // legacy mode: the service still owns the session
    ComposerSessionService svc(&doc);
    svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    std::vector<QString> before;
    {
        auto panel = std::make_unique<ComposerSessionPanel>(&svc);
        QVERIFY(panel->startFromPlan());
        panel.reset();  // closed while the run continues
    }
    waitIdle(svc);
    before = ids(svc);
    QVERIFY(!before.empty());
    ComposerSessionPanel again(&svc);  // reopened
    QCOMPARE(again.proposalsTable()->rowCount(), static_cast<int>(before.size()));
    QCOMPARE(ids(svc), before);
    QCOMPARE(again.coordinator(), svc.coordinator());
    const int row = firstApprovable(svc);
    if (row < 0) QSKIP("no staged change on this fixture");
    const QString t = doc.revisionToken();
    QVERIFY2(again.approveRow(row), qPrintable(again.statusText()));
    waitIdle(svc);
    QVERIFY(doc.revisionToken() != t);
}

void TestSessionWorkspace::reopenRestoresAndApprovesExactly() {
    QTemporaryDir dir;
    QString candidateHash;
    int row = -1;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(svc.startFromPlan({}));
        waitIdle(svc);
        // The lead plan may wait for approval first; approve it so role proposals are staged (as a musician would).
        if (svc.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
            const int planRow = firstApprovable(svc);
            QVERIFY(planRow >= 0);
            QVERIFY(svc.approveRow(planRow));
            waitIdle(svc);
        }
        row = firstApprovable(svc);
        if (row < 0) QSKIP("no staged change on this fixture");
        auto draft = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(draft.has_value());
        auto rec = ws::parseSessionRecord(draft->toStdString());
        QVERIFY(rec.ok());
        bool found = false;
        for (const auto& p : rec->proposals)
            if (QString::fromStdString(p.id) == svc.proposalRows()[static_cast<std::size_t>(row)].id) {
                QVERIFY(p.candidateRevision.has_value());
                candidateHash = QString::fromStdString(p.candidateHash);
                found = true;
            }
        QVERIFY(found);
    }  // the studio closes: document, service and lock released
    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    std::atomic<int> providerAsked{0};
    svc2.setProviderSupplier([&]() -> ComposerSessionService::ProviderAccess {
        ++providerAsked;
        return {};
    });
    QVERIFY(svc2.restoreFromWorkspace());
    QCOMPARE(providerAsked.load(), 0);  // nothing is sent or even prepared on reopen
    QVERIFY(svc2.statusText().contains("nothing was sent"));
    ComposerSessionPanel view(&svc2);
    QVERIFY(view.proposalsTable()->rowCount() > row);
    const int restoredRow = firstApprovable(svc2);
    QVERIFY(restoredRow >= 0);
    QVERIFY2(view.approveRow(restoredRow), qPrintable(view.statusText()));
    QCOMPARE(QString::fromStdString(doc2.bridge()->head().revision.envelopeHash).isEmpty(), false);
    // The approved head equals one of the saved candidates exactly.
    bool matches = false;
    for (const auto& p : svc2.restoredRecord()->proposals)
        if (p.status == "applied") matches = p.candidateHash == doc2.bridge()->head().revision.envelopeHash;
    QVERIFY(matches);
    QCOMPARE(providerAsked.load(), 0);
}

void TestSessionWorkspace::restoredProposalStaleAfterEdit() {
    QTemporaryDir dir;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(svc.startFromPlan({}));
        waitIdle(svc);
        if (svc.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
            QVERIFY(svc.approveRow(firstApprovable(svc)));
            waitIdle(svc);
        }
        if (firstApprovable(svc) < 0) QSKIP("no staged change on this fixture");
    }
    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    // The person edits the song after the session (an edit that changes music).
    const QString before = doc2.revisionToken();
    QVERIFY(doc2.apply("rename", [](Composition& c) {
        c.title += " (edited)";
        return okStatus();
    }));
    QVERIFY(doc2.revisionToken() != before);
    ComposerSessionService svc2(&doc2);
    QVERIFY(svc2.restoreFromWorkspace());
    const QString head = doc2.revisionToken();
    const int row = firstApprovable(svc2);
    QVERIFY(row >= 0);
    QVERIFY(!svc2.approveRow(row));
    QVERIFY2(svc2.statusText().contains("ws.service.stale"), qPrintable(svc2.statusText()));
    QCOMPARE(doc2.revisionToken(), head);
    // A new session over the saved one asks first: declining keeps the restored session, accepting replaces it.
    svc2.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    int asked = 0;
    svc2.setReplacePrompter([&](int open) {
        ++asked;
        return open < 0;  // decline
    });
    QVERIFY(!svc2.startFromPlan({}));
    QCOMPARE(asked, 1);
    QVERIFY(svc2.restoredRecord().has_value() && svc2.coordinator() == nullptr);
    QVERIFY(svc2.statusText().contains("Kept the saved session"));
    svc2.setReplacePrompter([&](int) { ++asked; return true; });
    QVERIFY(svc2.startFromPlan({}));
    QCOMPARE(asked, 2);
    waitIdle(svc2);
    QVERIFY(svc2.coordinator() != nullptr && !svc2.restoredRecord().has_value());
}

MG_QTEST_MAIN(test_session_workspace, TestSessionWorkspace)
#include "test_session_workspace.moc"
