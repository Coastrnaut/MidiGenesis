// MG-4278: after composing, the window says which engine played when the asked one could not write a part. The plan editor (with and
// without a song folder, and in the preview of a fix), the composer workbench (after loading and when a proposal is compared) and the composer session (the plan it
// started from, and each proposal). Without a swap the messages are the ones of before.
#include "mg_test_main.h"
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "composer_session.h"
#include "composer_workbench.h"
#include "document.h"
#include "mgl_editor.h"
#include "midigenesis/generators/engine_swap.h"

using namespace mg;
using namespace mg::gui;

namespace {
// The plan check tries seed 1 only. There expect_phrase_arch can write both sections; with seed 3 it cannot write section B.
const char* kLead =
    "MGL 1\nCOMPOSITION \"Late\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY main { [I | vi | IV | V] }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER C2..C4 }\n"
    "TRACK LEAD { ENGINE expect_phrase_arch; ROLE lead; REGISTER C4..D5 }\n";
// bass_walking needs an octave.
QString bassPlan(const char* range) {
    return QStringLiteral("MGL 1\nCOMPOSITION \"Narrow\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
                          "HARMONY main { [I | vi | IV | V] }\nTRACK BASS { ENGINE bass_walking; ROLE bass; REGISTER %1 }\n"
                          "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\n").arg(QLatin1String(range));
}
const QString kCouldNot = QStringLiteral("could not write it");

bool namesLead(const QString& text) {
    return text.contains(QStringLiteral("LEAD in section B (bars 5-8): expect_phrase_arch could not write it")) &&
           text.contains(QStringLiteral("so contour_arch played.")) && !text.contains(QStringLiteral("section A"));
}
bool namesBass(const QString& text, const QString& section) {
    const auto at = text.indexOf(QStringLiteral("BASS in section ") + section);
    return at >= 0 && text.indexOf(QStringLiteral("bass_walking could not write it"), at) > at &&
           text.indexOf(QStringLiteral("so tresillo_bass played"), at) > at;
}
void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 60000);
    QCoreApplication::processEvents();
}
QString shownStatus(const ComposerSessionPanel& panel) {
    const auto* label = panel.findChild<QLabel*>(QStringLiteral("sessionStatus"));
    return label ? label->text() : QString();
}
}  // namespace

class TestEngineSwapsWindow : public QObject {
    Q_OBJECT
private slots:
    void planEditor_data();
    void planEditor();
    void previewOfAFix();
    void workbenchLoad();
    void sharedChannelSentence();
    void workbenchComparison();
    void sessionStart();
    void sessionProposal();
};

void TestEngineSwapsWindow::planEditor_data() {
    QTest::addColumn<bool>("songFolder");
    QTest::newRow("song folder") << true;
    QTest::newRow("no song folder") << false;
}

void TestEngineSwapsWindow::planEditor() {
    QFETCH(bool, songFolder);
    QTemporaryDir dir;
    StudioDocument doc;
    if (songFolder) QVERIFY(doc.attachWorkspace(dir.path()).ok());
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kLead));
    ed.setSeed(3);
    QVERIFY(ed.previewPlan());
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
    QVERIFY2(ed.statusText().startsWith(QStringLiteral("Applied (seed 3)")), qPrintable(ed.statusText()));
    QVERIFY2(namesLead(ed.statusText()), qPrintable(ed.statusText()));
    // The next plan has no swap: nothing of the earlier notice stays.
    ed.setSeed(1);
    QVERIFY(ed.previewPlan());
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
    QVERIFY2(ed.statusText().startsWith(QStringLiteral("Applied (seed 1)")), qPrintable(ed.statusText()));
    QVERIFY2(!ed.statusText().contains(kCouldNot), qPrintable(ed.statusText()));
    QVERIFY(doc.engineSwaps().empty());
}

// "Preview fix": the corrected plan is played with the chosen seed, and the preview names the engine that played. Planted
// (spec-handover planted-4278-preview-fix-other-seed.patch): the preview plays seed 1 and tells no swap for seed 3.
void TestEngineSwapsWindow::previewOfAFix() {
    StudioDocument doc;
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kLead).replace(QStringLiteral("expect_phrase_arch"), QStringLiteral("expect_phrase_arhc")));
    for (const int seed : {3, 1}) {  // with seed 1 there is no swap, and nothing of the earlier preview stays
        ed.setSeed(seed);
        QVERIFY(!ed.check());
        int row = -1;
        for (int i = 0; i < static_cast<int>(ed.diagnostics().size()); ++i)
            if (ed.diagnostics()[static_cast<std::size_t>(i)].code == "mgl.sem.unknown_engine") row = i;
        QVERIFY(row >= 0);
        ed.diagnosticsList()->setCurrentRow(row);
        QVERIFY(ed.previewFixButton()->isEnabled());
        ed.previewFixButton()->click();
        const QString shown = ed.previewView()->toPlainText();
        QVERIFY2(shown.contains(QStringLiteral("notes after")), qPrintable(shown));
        QCOMPARE(shown.count(kCouldNot), seed == 3 ? 1 : 0);
        QCOMPARE(shown.contains(QStringLiteral("engine: LEAD in section B (bars 5-8): expect_phrase_arch could not write it")), seed == 3);
        QCOMPARE(shown.contains(QStringLiteral("so contour_arch played\n")), seed == 3);
        QVERIFY(doc.comp().tracks.empty());  // a preview changes nothing
    }
}

void TestEngineSwapsWindow::workbenchLoad() {
    StudioDocument doc;
    ComposerWorkbench panel(&doc, nullptr);
    QVERIFY2(panel.loadPlanText(bassPlan("C2..C4"), 1), qPrintable(panel.statusText()));
    const QString before = panel.statusText();
    QVERIFY2(!before.contains(kCouldNot), qPrintable(before));
    QVERIFY2(panel.loadPlanText(bassPlan("C2..G2"), 1), qPrintable(panel.statusText()));
    QVERIFY2(panel.statusText().startsWith(before + QLatin1Char(' ')), qPrintable(panel.statusText()));  // the message of before, then the notice
    QVERIFY2(namesBass(panel.statusText(), QStringLiteral("A")) && namesBass(panel.statusText(), QStringLiteral("B")), qPrintable(panel.statusText()));
    QVERIFY(panel.loadPlanText(bassPlan("C2..C4"), 1));
    QCOMPARE(panel.statusText(), before);
}

// MG-3546 A1-FR-004: after a plan is applied, both windows say once that two instruments share a MIDI channel.
void TestEngineSwapsWindow::sharedChannelSentence() {
    const auto plan = [](int keysChannel) {
        return QStringLiteral("MGL 1\nKEY A_MINOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
                              "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; CHANNEL 1; PROGRAM 33 }\n"
                              "TRACK KEYS { ENGINE comp_block; ROLE PIANO; CHANNEL %1; PROGRAM 4 }\n").arg(keysChannel);
    };
    const QString sentence = QStringLiteral("2 tracks share a MIDI channel with a track that has another instrument, first 'BASS' and 'KEYS' on channel 1");
    for (const int channel : {1, 2}) {
        StudioDocument doc;
        MglEditorPanel ed(&doc);
        ed.setPlanText(plan(channel));
        QVERIFY(ed.previewPlan());
        QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
        QVERIFY2(ed.statusText().count(sentence) == (channel == 1 ? 1 : 0), qPrintable(ed.statusText()));
        StudioDocument other;
        ComposerWorkbench panel(&other, nullptr);
        QVERIFY2(panel.loadPlanText(plan(channel), 1), qPrintable(panel.statusText()));
        QVERIFY2(panel.statusText().count(sentence) == (channel == 1 ? 1 : 0), qPrintable(panel.statusText()));
    }
}

void TestEngineSwapsWindow::workbenchComparison() {
    for (const bool narrow : {true, false}) {
        StudioDocument doc;
        ComposerWorkbench panel(&doc, nullptr);
        QVERIFY(panel.loadPlanText(bassPlan(narrow ? "C2..G2" : "C2..C4"), 1));
        QVERIFY(panel.generateProposals());
        int row = -1;  // the proposal that writes the bass of a section again
        for (int i = 0; i < static_cast<int>(panel.proposals().size()); ++i)
            if (panel.proposals()[static_cast<std::size_t>(i)].role == "rhythm_specialist") row = i;
        QVERIFY(row >= 0);
        panel.selectProposal(row);
        QVERIFY2(panel.compareSelected(), qPrintable(panel.statusText()));
        const QString shown = panel.compareView()->toPlainText();
        QVERIFY2(shown.contains(QStringLiteral("engine: BASS in section A")) == narrow, qPrintable(shown));
        QVERIFY2(namesBass(shown, QStringLiteral("A")) == narrow && shown.contains(kCouldNot) == narrow, qPrintable(shown));
    }
}

void TestEngineSwapsWindow::sessionStart() {
    StudioDocument doc;
    ComposerSessionService svc(&doc);
    ComposerSessionPanel panel(&svc);
    QString text = bassPlan("C2..G2");
    svc.setPlanSupplier([&text] { return text; });
    QVERIFY2(svc.startFromPlan({}), qPrintable(svc.statusText()));
    waitIdle(svc);
    QVERIFY2(shownStatus(panel).startsWith(svc.statusText()), qPrintable(shownStatus(panel)));
    QVERIFY2(namesBass(shownStatus(panel), QStringLiteral("A")) && namesBass(shownStatus(panel), QStringLiteral("B")), qPrintable(shownStatus(panel)));
    QVERIFY(!svc.statusText().contains(kCouldNot));  // the window's alerts read this text; it stays as it was
    // Another session from a plan without a swap: only the status is shown.
    text = bassPlan("C2..C4");
    QVERIFY2(svc.startFromPlan({}), qPrintable(svc.statusText()));
    waitIdle(svc);
    QCOMPARE(shownStatus(panel), svc.statusText());
}

// The bass role writes the bass of a section again. When its engine cannot, the line of the proposal says so before the person decides.
void TestEngineSwapsWindow::sessionProposal() {
    StudioDocument doc;
    int swapped = 0, clean = 0;
    for (const char* range : {"C2..G2", "C2..C4"})
        for (int seed = 1; seed <= 6; ++seed) {
            ComposerSessionService svc(&doc);
            ComposerSessionPanel panel(&svc);
            svc.setPlanSupplier([range] { return bassPlan(range); });
            ComposerSessionService::StartParams p;
            p.seed = seed;
            p.roles = {"bass_specialist"};
            QVERIFY2(svc.startFromPlan(p), qPrintable(svc.statusText()));
            waitIdle(svc);
            const auto& proposals = svc.coordinator()->proposals();
            const auto rows = svc.proposalRows();
            QCOMPARE(rows.size(), proposals.size());
            const Json record = svc.coordinator()->toJson()["proposals"];  // the record of the session: the list, and nothing without a swap
            QCOMPARE(record.size(), proposals.size());
            for (std::size_t i = 0; i < rows.size(); ++i) {
                const auto& swaps = proposals[i].engineSwaps;
                (swaps.empty() ? clean : swapped) += 1;
                QCOMPARE(rows[i].summary.contains(kCouldNot), !swaps.empty());
                QVERIFY(gen::engineSwapsFromJson(record.asArray()[i]["engine_swaps"]) == swaps);
                QCOMPARE(record.asArray()[i].contains("engine_swaps"), !swaps.empty());
                QVERIFY(!QString::fromStdString(proposals[i].summary).contains(kCouldNot));  // the summary goes into the history: unchanged
                for (const auto& s : swaps) {
                    QCOMPARE(QString::fromStdString(s.track), QStringLiteral("BASS"));
                    QVERIFY2(rows[i].summary.contains(QString::fromStdString(gen::engineSwapText(s))), qPrintable(rows[i].summary));
                }
                const auto* table = panel.findChild<QTableWidget*>(QStringLiteral("sessionProposals"));
                QVERIFY(table);
                QCOMPARE(table->item(static_cast<int>(i), 7)->text(), rows[i].summary);
            }
        }
    QVERIFY2(swapped > 0, "no proposal of the bass role needed another engine; the test proves nothing");
    QVERIFY2(clean > 0, "every proposal needed another engine");
}

MG_QTEST_MAIN(test_engine_swaps_window, TestEngineSwapsWindow)
#include "test_engine_swaps_window.moc"
