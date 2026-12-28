// MG-329 workbench bridge in the studio: the composer workbench on a document attached to a real SQLite workspace -
// compare saves the candidate (hash and branch shown as text), approval installs exactly the previewed candidate (head
// hash == preview hash, one version), a hand edit after the comparison makes approval stale, and candidate audition
// plays the stored candidate. Legacy behaviour is covered by the unchanged test_composer_workbench.
#include "mg_test_main.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "composer_workbench.h"
#include "document.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include <QPushButton>

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Workbench studio\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// Selects and compares the first proposal that previews successfully; -1 when none does.
int compareFirstUsable(ComposerWorkbench& w) {
    for (int i = 0; i < static_cast<int>(w.proposals().size()); ++i) {
        w.selectProposal(i);
        if (w.compareSelected()) return i;
    }
    return -1;
}
}  // namespace

class TestWorkbenchWorkspace : public QObject {
    Q_OBJECT
private slots:
    void approveInstallsExactlyThePreview();
    void staleAfterHandEdit();
    void loadPlanNamesTheDroppedWords();  // MG-4123
    void rejectKeepsTheStoredCandidate();  // MG-568 follow-up (KJ-F3/F4)
    void unsavedPreviewIsNotOffered();     // MG-4707 FR-006
};

void TestWorkbenchWorkspace::approveInstallsExactlyThePreview() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench w(&doc, nullptr);
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 5));
    QVERIFY(w.generateProposals());
    const int row = compareFirstUsable(w);
    QVERIFY(row >= 0);
    QVERIFY(w.workspacePreview().has_value());
    const auto pv = *w.workspacePreview();
    QVERIFY(pv.saved);
    QVERIFY(w.compareView()->toPlainText().contains("Preview hash: " + QString::fromStdString(pv.previewHash)));
    QVERIFY(w.compareView()->toPlainText().contains("Saved as candidate"));
    // Audition plays the stored candidate (logical player; no device needed).
    QVERIFY2(w.auditionCandidate(), qPrintable(w.lastError()));
    const QString before = doc.revisionToken();
    QVERIFY2(w.approveSelected(), qPrintable(w.lastError()));
    QVERIFY(doc.revisionToken() != before);
    QCOMPARE(QString::fromStdString(doc.bridge()->head().revision.envelopeHash), QString::fromStdString(pv.previewHash));
    QCOMPARE(QString::fromStdString(doc.bridge()->head().revision.author), QString("user"));
    // Reopen: the accepted version and the saved candidate branch are durable.
    const std::string hash = pv.previewHash;
    const std::string branch = pv.candidateBranch;
    StudioDocument reopened;
    QVERIFY(reopened.attachWorkspace(dir.path()).ok());  // read-only second opener (doc still holds the lock)
    QCOMPARE(QString::fromStdString(reopened.bridge()->head().revision.envelopeHash), QString::fromStdString(hash));
    auto branches = reopened.workspaceService()->branches();
    QVERIFY(branches.ok());
    bool found = false;
    for (const auto& b : branches.value()) found = found || b.name == branch;
    QVERIFY(found);
}

void TestWorkbenchWorkspace::staleAfterHandEdit() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench w(&doc, nullptr);
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 5));
    QVERIFY(w.generateProposals());
    QVERIFY(compareFirstUsable(w) >= 0);
    // The person changes a note velocity (keeps the plan attached? no: music changed, so it detaches) after comparing.
    QVERIFY(doc.apply("hand edit", [](Composition& c) {
        auto& n = c.tracks.back().notes.back();
        n.velocity = n.velocity == 90 ? 91 : 90;
        return okStatus();
    }));
    const QString head = doc.revisionToken();
    QVERIFY(!w.approveSelected());
    QCOMPARE(doc.revisionToken(), head);
    QVERIFY(!w.lastError().isEmpty());
}

// MG-568 follow-up (KJ-F3/F4): Reject on the compared proposal records an MG-509 rejection of the stored candidate
// (its music is kept, the rejection can be withdrawn in Candidate decisions), removes the proposal from the list and
// leaves the song unchanged.
void TestWorkbenchWorkspace::rejectKeepsTheStoredCandidate() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench w(&doc, nullptr);
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 5));
    QVERIFY(w.generateProposals());
    const int row = compareFirstUsable(w);
    QVERIFY(row >= 0);
    const auto pv = *w.workspacePreview();
    QVERIFY(pv.saved && pv.candidateRevision.has_value());
    const std::size_t before = w.proposals().size();
    const QString head = doc.revisionToken();
    QVERIFY(w.rejectButton()->isEnabled());
    w.rejectButton()->click();
    QVERIFY2(w.lastError().isEmpty(), qPrintable(w.lastError()));
    QCOMPARE(w.proposals().size(), before - 1);
    QCOMPARE(doc.revisionToken(), head);
    QVERIFY(!w.currentPreview().has_value());
    auto disp = mg::orch::candidateDisposition(*doc.workspaceService(), *pv.candidateRevision);
    QVERIFY(disp.ok());
    QVERIFY(disp->rejected);
    QVERIFY(w.statusText().contains(QStringLiteral("Rejected")));
}

// MG-4123 FR-007: Load MGL plan has no question before it, so its message names the fitted words that the compile dropped
// and says that the version before keeps them. Planted: the status without the sentence.
void TestWorkbenchWorkspace::loadPlanNamesTheDroppedWords() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench w(&doc, nullptr);
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 5));
    QVERIFY2(!w.statusText().contains("words"), qPrintable(w.statusText()));
    const StableId lead = doc.comp().tracks.front().id;
    const QString name = QString::fromStdString(doc.comp().tracks.front().name);
    QVERIFY(doc.apply("Fit words", [lead](Composition& c) {
        auto f = gen::fitLyricToTrack(c, lead, "'la-la 'day");
        return f.ok() ? okStatus() : Status(f.error());
    }));
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 6));
    QVERIFY2(w.statusText().contains("The words fitted to the melody were dropped (" + name + ": \"'la-la 'day\"); the version before this one keeps them."),
             qPrintable(w.statusText()));
    auto* label = w.findChild<QLabel*>("wbStatus");
    QVERIFY(label != nullptr);
    QCOMPARE(label->textFormat(), Qt::PlainText);
    QVERIFY(!midi::lyricEntryOf(doc.comp(), lead).has_value());
    doc.undo();
    QVERIFY(midi::lyricEntryOf(doc.comp(), lead).has_value());
}


// MG-4707 FR-006: with the song attached, a preview that could not be saved as a candidate (here: every statement of the
// song folder fails while Compare runs) cannot be approved; once saving works, a new Compare saves it and Approve is offered.
void TestWorkbenchWorkspace::unsavedPreviewIsNotOffered() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench w(&doc, nullptr);
    QVERIFY(w.loadPlanText(QString::fromUtf8(kPlan), 5));
    QVERIFY(w.generateProposals());
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc.workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
        return std::nullopt;
    });
    (void)compareFirstUsable(w);
    QVERIFY(!w.workspacePreview() || !w.workspacePreview()->saved);
    QVERIFY(!w.approveButton()->isEnabled());
    QVERIFY(!w.approveSelected());
    auto* audition = w.findChild<QPushButton*>("wbAuditionCandidate");
    QVERIFY(audition && !audition->isEnabled());  // FR-006 holds for both buttons
    sql->setStatementHookForTest({});
    QVERIFY(compareFirstUsable(w) >= 0);
    QVERIFY(w.workspacePreview() && w.workspacePreview()->saved);
    QVERIFY(w.approveButton()->isEnabled() && audition->isEnabled());
}

MG_QTEST_MAIN(test_workbench_workspace, TestWorkbenchWorkspace)
#include "test_workbench_workspace.moc"
