// MG-453 region instruction panel (offscreen): every control has a spoken name; typing stores nothing; Show scope lists
// bars, tracks, included and left-out notes and the song version, or the problems by field; Save stores one record that
// is listed; nothing creates a song version.
#include "mg_test_main.h"
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

#include "accessible_naming.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "region_instruction_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Bass" : "Piano";
        for (int b = 0; b < 8; ++b) tr.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 40 + 20 * t + b, 80});
        c.tracks.push_back(tr);
    }
    return c;
}
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
}  // namespace

class TestRegionInstructionPanel : public QObject {
    Q_OBJECT
private slots:
    void scopeSaveAndNames() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "panel").take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(song(), "seed").ok());
        RegionInstructionPanel panel(svc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        const std::size_t before = events(store);
        const auto head = svc.snapshot("main").take().token.str();
        auto* text = panel.findChild<QPlainTextEdit*>("regionInstructionText");
        text->setFocus();
        QTest::keyClicks(text, "Make the bass walk up");
        panel.setBars(3, 4);
        panel.setTracks({"Bass"});
        QCOMPARE(events(store), before);

        auto* show = panel.findChild<QPushButton*>("regionInstructionShowScope");
        show->setFocus();
        QTest::keyClick(show, Qt::Key_Space);
        QVERIFY(panel.scopeText().contains("Bars 3-4"));
        QVERIFY(panel.scopeText().contains("Tracks: Bass"));
        QVERIFY(panel.scopeText().contains("Included: 2 notes"));
        QVERIFY(panel.scopeText().contains("Piano (8 notes)"));
        QVERIFY(panel.scopeText().contains("Nothing has been sent"));
        QCOMPARE(events(store), before);

        // Chosen notes outside the region are reported by field.
        panel.setChosenNotes({song().tracks[1].notes[0].id});
        QVERIFY(!panel.showScope());
        QVERIFY(panel.scopeText().contains("Problem (notes[0])"));
        panel.setChosenNotes({});

        QTest::mouseClick(panel.findChild<QPushButton*>("regionInstructionSave"), Qt::LeftButton);
        QVERIFY(panel.statusText().startsWith("Saved"));
        QCOMPARE(panel.savedLines().size(), 1);
        QVERIFY(panel.savedLines().front().contains("bars 3-4, Bass"));
        QCOMPARE(orch::listRegionInstructions(svc).take().size(), std::size_t(1));
        QCOMPARE(svc.snapshot("main").take().token.str(), head);
        QVERIFY(!panel.savedLines().front().contains("older song version"));

        // After the song changes, the saved instruction says it was written for an older version.
        Composition changed = svc.snapshot("main").take().envelope.score;
        changed.tracks[0].notes[0].velocity = 50;
        QVERIFY(person.edit(changed, "manual").ok());
        QTest::mouseClick(panel.findChild<QPushButton*>("regionInstructionSave"), Qt::LeftButton);
        QCOMPARE(panel.savedLines().size(), 2);
        QVERIFY(panel.savedLines().front().contains("older song version"));
        QVERIFY(!panel.savedLines().back().contains("older song version"));
    }
};

MG_QTEST_MAIN(test_region_instruction_panel, TestRegionInstructionPanel)
#include "test_region_instruction_panel.moc"
