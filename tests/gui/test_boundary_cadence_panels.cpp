// MG-1420 boundary cadence panel and punch join view (offscreen, read-only views over a StudioDocument):
//   selectJumps  the second boundary of a modulating song shows closing, HC and F major and asks for its bar; the Down
//                arrow moves the selection; every widget has a spoken name.
//   boundaryLeap after a punch edit (the scope's notes replaced through the document) the view shows both joins with
//                both neighbour pitches and the leaps; an emptied scope reads "undefined", never a leap of 0.
#include "mg_test_main.h"
#include <QListWidget>
#include <algorithm>
#include <QSignalSpy>
#include <QtTest>

#include "accessible_naming.h"
#include "boundary_cadence_panel.h"
#include "document.h"
#include "punch_join_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr Tick kBeat = 480;

void chord(Track& t, int beat, int beats, const std::vector<int>& pitches) {
    for (int p : pitches) {
        Note n;
        n.id = 1000 + t.notes.size();
        n.start = beat * kBeat;
        n.duration = beats * kBeat;
        n.pitch = p;
        t.notes.push_back(n);
    }
}

Composition song() {
    const std::vector<int> C = {48, 60, 64, 67, 72}, G = {43, 59, 62, 67, 74}, F = {41, 60, 65, 69, 77};
    Composition c;
    c.key.tonic = 0;
    KeySignature f;
    f.tonic = 5;
    KeySignature cm;
    c.keyChanges = {{2, f}, {4, cm}};
    Track t;
    t.id = 7;
    t.name = "piano";
    auto cad = [&](int bar, const std::vector<int>& a, const std::vector<int>& b, const std::vector<int>& d) {
        chord(t, bar * 4, 4, a);
        chord(t, bar * 4 + 4, 2, b);
        chord(t, bar * 4 + 6, 2, d);
    };
    cad(0, C, G, C);
    cad(2, F, G, C);
    cad(4, C, F, C);
    c.tracks.push_back(t);
    auto sec = [](const char* l, int s) {
        Section x;
        x.label = l;
        x.type = "custom";
        x.startBar = s;
        x.bars = 2;
        return x;
    };
    c.sections = {sec("A", 0), sec("B", 2), sec("C", 4)};
    return c;
}

}  // namespace

class TestBoundaryCadencePanels : public QObject {
    Q_OBJECT
private slots:
    void selectJumps() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        BoundaryCadencePanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(namingDefects(&panel).isEmpty());
        QCOMPARE(panel.rowCount(), 3);
        QSignalSpy spy(&panel, &BoundaryCadencePanel::barRequested);
        QVERIFY(panel.selectBoundary(1));
        QVERIFY(panel.detailText().contains("closing"));
        QVERIFY(panel.detailText().contains("Cadence: HC"));
        QVERIFY(panel.detailText().contains("Key: F major"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toInt(), 5);
        auto* list = panel.findChild<QListWidget*>("boundaryCadenceList");
        QVERIFY(list);
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Down);
        QCOMPARE(list->currentRow(), 2);
        QVERIFY(panel.detailText().contains("Cadence: PC"));
        QCOMPARE(spy.takeFirst().at(0).toInt(), 7);
        QVERIFY(!panel.selectBoundary(9));
    }

    void boundaryLeap() {
        StudioDocument doc;
        Composition c;
        Track t;
        t.id = 9;
        t.name = "lead";
        for (int i = 0; i < 6; ++i) {
            Note n;
            n.id = 100 + i;
            n.start = i * kBeat;
            n.duration = kBeat;
            n.pitch = 60 + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        doc.setComposition(c, "load");
        PunchJoinPanel view(&doc);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QVERIFY(namingDefects(&view).isEmpty());
        view.setScope(9, 2 * kBeat, 4 * kBeat);
        // Punch edit: the two notes of the scope are replaced by G4 and C5.
        QVERIFY(doc.apply("punch", [](Composition& s) {
            auto& n = s.tracks[0].notes;
            n.erase(std::remove_if(n.begin(), n.end(), [](const Note& x) { return x.start >= 2 * kBeat && x.start < 4 * kBeat; }), n.end());
            Note a;
            a.id = 200;
            a.start = 2 * kBeat;
            a.duration = kBeat;
            a.pitch = 67;
            Note b = a;
            b.id = 201;
            b.start = 3 * kBeat;
            b.pitch = 72;
            n.push_back(a);
            n.push_back(b);
            return okStatus();
        }));
        const QString text = view.joinText();
        QVERIFY2(text.contains("In join: outside C#4 (61), inside G4 (67), leap +6"), qPrintable(text));
        QVERIFY2(text.contains("Out join: inside C5 (72), outside E4 (64), leap -8"), qPrintable(text));
        // Punch out the scope entirely: both leaps undefined, never 0.
        QVERIFY(doc.apply("punch out", [](Composition& s) {
            auto& n = s.tracks[0].notes;
            n.erase(std::remove_if(n.begin(), n.end(), [](const Note& x) { return x.start >= 2 * kBeat && x.start < 4 * kBeat; }), n.end());
            return okStatus();
        }));
        const QString empty = view.joinText();
        QCOMPARE(empty.count("leap undefined (empty scope)"), 2);
        QVERIFY(!empty.contains("leap 0") && !empty.contains("leap +0"));
    }
};

MG_QTEST_MAIN(test_boundary_cadence_panels, TestBoundaryCadencePanels)
#include "test_boundary_cadence_panels.moc"
