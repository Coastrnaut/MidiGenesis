// MG-3776 (split from MG-1412 AC-6, AC-8): the plan card (the plan view and the plan preview) labels a tempo reset (back to
// the song tempo) differently from a tempo override, and names a metre conflict (a theme written in 4/4 played in 3/4 bars,
// which generation regroups, MG-1400) before generation starts. Offscreen; the AI plan comes from a scripted mock provider
// (ai::ScriptedModelProvider, isMock true) at the flow's provider seam: nothing is sent over any network.
// Planted failures: one wording for every tempo change; a conflict listed for a theme played in its own metre or for a theme
// without METER; the conflict only after generation.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/plan_card.h"
#include "plan_card_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kHead = "MGL 1\nCOMPOSITION \"Metre study\"\nKEY A_MINOR\nTEMPO 96\n";

// Two written bars of 4/4 (four quarters, then two halves); `item` adds METER 4/4 to the theme.
std::string themePlan(const std::string& meters, const std::string& item) {
    return std::string(kHead) + meters + "SECTION A 4 BARS { TYPE VERSE }\nSECTION B 4 BARS { TYPE CHORUS }\nHARMONY main { Am | F | C | G }\n" +
           "THEME MAIN { " + item + "MOTIF A4 B4 C5 D5 E5 A4; RHYTHM 1/4 1/4 1/4 1/4 1/2 1/2 }\n" +
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK LEAD { ROLE LEAD; THEME MAIN }\n";
}

std::optional<composer::PlanCard> cardOf(const std::string& mgl) {
    StudioDocument doc;
    BriefPanel brief(&doc);
    PlanCardPanel panel(&doc, &brief);
    if (!panel.showProposedPlan(QString::fromStdString(mgl), QStringLiteral("test plan"))) return std::nullopt;
    return panel.card();
}

QString lines(const composer::PlanCard& c) {
    QStringList out;
    for (const auto& l : c.lines) out << QString::fromStdString(l);
    return out.join(QLatin1Char('\n'));
}

MainWindow::Options opts(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    return o;
}

QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

}  // namespace

class TestPlanTempoMetre : public QObject {
    Q_OBJECT
private slots:
    void tempoResetVsOverride();
    void metreConflictBeforeGeneration();
};

void TestPlanTempoMetre::tempoResetVsOverride() {
    const std::string body = "SECTION A 8 BARS\nSECTION B 8 BARS\nSECTION C 8 BARS\nHARMONY main { Am | F | C | G }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n";
    // 96 -> 120 at bar 9 (override) -> 96 at bar 17 (reset).
    auto card = cardOf("MGL 1\nKEY A_MINOR\nTEMPO 96\nTEMPO 120 AT BAR 9\nTEMPO 96 AT BAR 17\n" + body);
    QVERIFY(card);
    QCOMPARE(int(card->tempoChanges.size()), 2);
    QCOMPARE(card->tempoChanges[0].bar, 9);
    QCOMPARE(int(card->tempoChanges[0].kind), int(composer::TempoChangeKind::Override));
    QCOMPARE(card->tempoChanges[1].bar, 17);
    QCOMPARE(int(card->tempoChanges[1].kind), int(composer::TempoChangeKind::Reset));
    const QString text = lines(*card);
    QVERIFY2(text.contains(QStringLiteral("changing to 120 BPM at bar 9 (tempo override)")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("returning to the song tempo of 96 BPM at bar 17 (tempo reset)")), qPrintable(text));
    // Planted: one wording for both would fail here.
    QVERIFY(!text.contains(QStringLiteral("changing to 96 BPM at bar 17")));

    // One tempo: no change listed.
    card = cardOf("MGL 1\nKEY A_MINOR\nTEMPO 96\n" + body);
    QVERIFY(card && card->tempoChanges.empty());
    QVERIFY(!lines(*card).contains(QStringLiteral("tempo reset")) && !lines(*card).contains(QStringLiteral("tempo override")));

    // 96 -> 120 -> 110: two overrides, no reset.
    card = cardOf("MGL 1\nKEY A_MINOR\nTEMPO 96\nTEMPO 120 AT BAR 9\nTEMPO 110 AT BAR 17\n" + body);
    QVERIFY(card && card->tempoChanges.size() == 2);
    QCOMPARE(int(card->tempoChanges[1].kind), int(composer::TempoChangeKind::Override));
    QVERIFY(!lines(*card).contains(QStringLiteral("tempo reset")));
    qInfo("plan card: override at bar 9, reset at bar 17, in different words; one tempo lists none; 96-120-110 gives two overrides");
}

void TestPlanTempoMetre::metreConflictBeforeGeneration() {
    // 4/4 in section A, 3/4 from bar 5 (section B): the 4/4 theme conflicts in B only.
    const std::string conflicting = themePlan("METER 4/4\nMETER 3/4 AT BAR 5\n", "METER 4/4; ");
    auto card = cardOf(conflicting);
    QVERIFY(card);
    QCOMPARE(int(card->metreConflicts.size()), 1);
    const auto& m = card->metreConflicts.front();
    QCOMPARE(QString::fromStdString(m.section), QStringLiteral("B"));
    QCOMPARE(QString::fromStdString(m.track), QStringLiteral("LEAD"));
    QCOMPARE(QString::fromStdString(m.theme), QStringLiteral("MAIN"));
    QVERIFY(m.themeMeter == std::make_pair(4, 4) && m.sectionMeter == std::make_pair(3, 4));
    const QString expected = QStringLiteral(
        "Metre conflict in section B (bars 5-8): track LEAD plays theme MAIN, written in 4/4, in 3/4 bars; generation will fit each written "
        "bar into one bar of the section.");
    QVERIFY2(lines(*card).contains(expected), qPrintable(lines(*card)));
    // Planted negatives: the theme in 4/4 sections only, and a theme without METER in 3/4.
    card = cardOf(themePlan("METER 4/4\n", "METER 4/4; "));
    QVERIFY(card && card->metreConflicts.empty());
    card = cardOf(themePlan("METER 3/4\n", ""));
    QVERIFY(card && card->metreConflicts.empty());
    QVERIFY(!lines(*card).contains(QStringLiteral("Metre conflict")));

    // In the studio window: the AI plan at plan review shows the conflict on the plan card before anything is generated.
    QTemporaryDir d;
    QVERIFY(d.isValid());
    auto w = std::make_unique<MainWindow>(opts(d, "metre.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    ai::StructuredResponse r;
    r.text = conflicting;
    r.stopReason = ai::StopReason::EndTurn;
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-metre-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{r});
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A calm piece in A minor whose chorus moves to three beats.";
    auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
    QVERIFY(briefTab);
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel && panel->triggerPrimary());
    flow->waitForIdle();
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    auto* shown = qobject_cast<PlanCardPanel*>(tab(*w, "plan_card"));
    QVERIFY(shown && shown->card().has_value());
    QVERIFY2(shown->cardText().contains(QStringLiteral("Metre conflict in section B")), qPrintable(shown->cardText()));
    int notes = 0;
    for (const auto& t : w->document()->comp().tracks) notes += int(t.notes.size());
    QCOMPARE(notes, 0);  // before generation: nothing generated yet
    QCOMPARE(mock->calls(), 1);
    qInfo("metre conflict: named on the plan card at plan review with 0 generated notes; none for matching or METER-less themes. "
          "Provider: scripted mock (not a real model); network requests: 0");
}

MG_QTEST_MAIN(test_plan_tempo_metre, TestPlanTempoMetre)
#include "test_plan_tempo_metre.moc"
