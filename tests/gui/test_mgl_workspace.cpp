// MG-328 MGL bridge in the studio: the MGL editor and composer workbench on a document attached to a real SQLite
// workspace - preview + apply commits one mgl_compile version with the plan attached, a hand edit detaches it (state
// shown as text, workbench proposals refused, music unchanged), a stale preview is refused, a saved draft is restored
// after reopening without changing the plan, and legacy mode keeps the old behaviour.
#include "mg_test_main.h"
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "composer_workbench.h"
#include "document.h"
#include "mgl_editor.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Editor bridge\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
std::string canon(const Composition& c) { return toJson(c).dump(); }
Status nudge(Composition& c) {
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch += 1;
            return okStatus();
        }
    return Status::fail("x", "no notes");
}
}  // namespace

class TestMglWorkspace : public QObject {
    Q_OBJECT
private slots:
    void applyAttachesAndEditDetaches();
    void stalePreviewRefused();
    void draftSurvivesReopen();
    void workbenchLoadsThroughCompile();
    void legacyUnchanged();
};

void TestMglWorkspace::applyAttachesAndEditDetaches() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.planStateText().contains("No accepted plan"));
    QVERIFY(ed.planStateText().contains("draft (not compiled)"));
    QVERIFY(ed.previewPlan());
    const QString before = doc.revisionToken();
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
    QVERIFY(doc.revisionToken() != before);
    QCOMPARE(doc.planStatus().state, QString("attached"));
    QVERIFY(ed.planStateText().startsWith("Accepted plan"));
    QVERIFY(doc.comp().metadata.count("mgl.plan"));
    // A hand edit detaches; the edited music is kept exactly; the mirror is gone.
    QVERIFY(doc.apply("hand edit", nudge));
    QCOMPARE(doc.planStatus().state, QString("detached"));
    QVERIFY(ed.planStateText().startsWith("Detached: manual edit: hand edit"));
    QVERIFY(!doc.comp().metadata.count("mgl.plan"));
    // The workbench cannot propose against a detached plan; the music stays unchanged.
    ComposerWorkbench wbPanel(&doc, nullptr);
    const std::string music = canon(doc.comp());
    QVERIFY(!wbPanel.generateProposals());
    QVERIFY(wbPanel.proposals().empty());
    QCOMPARE(wbPanel.lastError(), QString("workbench.plan_detached"));
    QCOMPARE(canon(doc.comp()), music);
    // Undo returns to the attached compile version.
    doc.undo();
    QCOMPARE(doc.planStatus().state, QString("attached"));
}

void TestMglWorkspace::stalePreviewRefused() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.previewPlan());
    QVERIFY(ed.applyPlan());
    QVERIFY(ed.previewPlan());
    // Another change lands after the preview (here a second document on the same workspace would be read-only, so the
    // change is made through the same document): the editor's preview no longer matches and apply is refused.
    QVERIFY(doc.apply("hand edit", nudge));
    const QString head = doc.revisionToken();
    QVERIFY(!ed.applyPlan());
    QCOMPARE(doc.revisionToken(), head);
    QVERIFY(ed.statusText().contains("Refused"));
}

void TestMglWorkspace::draftSurvivesReopen() {
    QTemporaryDir dir;
    const QString draftText = QString::fromUtf8(kPlan) + "// unfinished idea\n";
    QString token;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        MglEditorPanel ed(&doc);
        QVERIFY(ed.saveDraftButton()->isEnabled());
        ed.setPlanText(draftText);
        QVERIFY(ed.saveDraft());
        token = doc.revisionToken();
        QCOMPARE(doc.planStatus().state, QString("none"));  // a draft is never the accepted plan
    }
    StudioDocument reopened;
    QVERIFY(reopened.attachWorkspace(dir.path()).ok());
    QCOMPARE(reopened.revisionToken(), token);
    auto d = reopened.draft("mgl.source");
    QVERIFY(d.has_value());
    QCOMPARE(*d, draftText);
    // Legacy documents have no workspace drafts.
    StudioDocument legacy;
    MglEditorPanel led(&legacy);
    QVERIFY(!led.saveDraftButton()->isEnabled());
    QVERIFY(!led.saveDraft());
}

void TestMglWorkspace::workbenchLoadsThroughCompile() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerWorkbench wbPanel(&doc, nullptr);
    QVERIFY(wbPanel.loadPlanText(QString::fromUtf8(kPlan), 3));
    QCOMPARE(doc.planStatus().state, QString("attached"));
    auto h = doc.bridge();
    QVERIFY(h != nullptr);
    QVERIFY(wbPanel.generateProposals());
}

void TestMglWorkspace::legacyUnchanged() {
    StudioDocument doc;
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.previewPlan());
    QVERIFY(ed.applyPlan());
    QVERIFY(doc.dirty());
    QVERIFY(doc.canUndo());
    const QString st = doc.planStatus().state;  // legacy: no workspace plan state, at most the stored plan text
    QVERIFY(st.isEmpty() || st == "legacy");
    QVERIFY(!doc.attached());
}

MG_QTEST_MAIN(test_mgl_workspace, TestMglWorkspace)
#include "test_mgl_workspace.moc"
