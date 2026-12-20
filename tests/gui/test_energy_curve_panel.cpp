// MG-441 energy curve panel (offscreen): spoken names; a keyboard target edit is one undo step that changes only the
// section target and emits no generation request; the explicit request emits exactly one request and leaves the song
// unchanged; locked sections are refused; the curve is rebuilt after a document change.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "energy_curve_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    const char* labels[] = {"verse", "chorus"};
    for (int i = 0; i < 2; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 2;
        s.bars = 2;
        s.energy = 0.4 + 0.2 * i;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < 4; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b, 70 + 5 * b});
    c.tracks.push_back(t);
    return c;
}
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestEnergyCurvePanel : public QObject {
    Q_OBJECT
private slots:
    void namesTargetEditAndRequest() {
        qRegisterMetaType<mg::arrange::EnergyGenerationRequest>();
        StudioDocument doc;
        doc.setComposition(song(), "load");
        EnergyCurvePanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.curveText().contains("chorus: target 0.60, measured "));
        QVERIFY(panel.curveText().contains("relative to the busiest bar"));

        QSignalSpy requests(&panel, &EnergyCurvePanel::generationRequested);
        const Composition before = doc.comp();
        const int depth = undoDepth(doc);
        auto* section = panel.findChild<QComboBox*>("energyTargetSection");
        auto* value = panel.findChild<QDoubleSpinBox*>("energyTargetValue");
        section->setFocus();
        QTest::keyClick(section, Qt::Key_End);  // chorus
        QCOMPARE(value->value(), 0.6);
        value->setFocus();
        value->selectAll();
        QTest::keyClicks(value, "0.85");
        QTest::keyClick(value, Qt::Key_Enter);
        auto* set = panel.findChild<QPushButton*>("energySetTarget");
        set->setFocus();
        QTest::keyClick(set, Qt::Key_Space);
        QCOMPARE(doc.comp().sections[1].energy, 0.85);
        QVERIFY(panel.statusText().contains("one undo step"));
        QCOMPARE(undoDepth(doc), depth + 1);
        Composition restored = doc.comp();
        restored.sections[1].energy = before.sections[1].energy;
        QCOMPARE(dump(restored), dump(before));  // only the target changed
        QCOMPARE(requests.count(), 0);           // no generation from a target edit
        QVERIFY(panel.curveText().contains("chorus: target 0.85"));  // rebuilt

        // undoDepth() walked the history back to the empty song and forward again, which rebuilt the section list;
        // select the chorus again (as a user would) before requesting.
        section->setCurrentIndex(1);
        const std::string now = dump(doc.comp());
        QTest::keyClick(panel.findChild<QPushButton*>("energyRequestGeneration"), Qt::Key_Space);
        QCOMPARE(requests.count(), 1);
        const auto r = requests.at(0).at(0).value<mg::arrange::EnergyGenerationRequest>();
        QCOMPARE(r.startBar, 2);
        QCOMPARE(r.endBar, 4);
        QCOMPARE(r.target, 0.85);
        QCOMPARE(dump(doc.comp()), now);  // the request itself changes nothing
        QVERIFY(panel.statusText().contains("Nothing has been generated yet"));
    }

    void lockedSectionRefused() {
        StudioDocument doc;
        Composition c = song();
        c.sections[0].locked = true;
        doc.setComposition(c, "load");
        EnergyCurvePanel panel(&doc);
        QSignalSpy requests(&panel, &EnergyCurvePanel::generationRequested);
        panel.findChild<QComboBox*>("energyTargetSection")->setCurrentIndex(0);
        panel.findChild<QDoubleSpinBox*>("energyTargetValue")->setValue(0.9);
        QVERIFY(!panel.setTarget());
        QVERIFY(panel.statusText().contains("locked"));
        QVERIFY(!panel.requestGeneration());
        QCOMPARE(requests.count(), 0);
        QCOMPARE(dump(doc.comp()), dump(c));
    }
    // MG-1438: the selected section's inspection shows its per-bar values and both denominators, and follows the
    // selection.
    void inspectionOfSelectedSection() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        EnergyCurvePanel panel(&doc);
        auto* combo = panel.findChild<QComboBox*>("energyTargetSection");
        QVERIFY(combo);
        combo->setCurrentIndex(0);
        QString t = panel.inspectionText();
        QVERIFY2(t.startsWith("verse (section 1, bars 1-2)"), qPrintable(t));
        QVERIFY(t.contains("over 2 of 2 bars with material"));
        QVERIFY(t.contains("bar 1: ") && t.contains("bar 2: "));
        QVERIFY(t.contains("the busiest bar of the song (raw "));
        combo->setCurrentIndex(1);
        t = panel.inspectionText();
        QVERIFY2(t.startsWith("chorus (section 2, bars 3-4)"), qPrintable(t));
        QVERIFY(t.contains("bar 4: 1.00"));  // the busiest bar (highest velocity) is the scale
    }
};

MG_QTEST_MAIN(test_energy_curve_panel, TestEnergyCurvePanel)
#include "test_energy_curve_panel.moc"
