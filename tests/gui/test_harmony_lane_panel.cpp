// MG-439 harmony lane panel (offscreen): spoken names; the lane lists chords by bar and beat; keyboard select, edit,
// preview and commit is one undo step equal to the core preview; an outside edit drops the pending preview so a stale
// reference is never committed; locked chords are refused with a reason.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "harmony_lane_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    const char* syms[] = {"C", "Am", "F", "G7"};
    for (int i = 0; i < 4; ++i) {
        ChordEvent e;
        e.start = Tick(i) * 1920;
        e.duration = 1920;
        e.symbol = syms[i];
        c.chords.push_back(e);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "keys";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(t);
    return c;
}
int rowOfChord(QListWidget* list, int index) {
    for (int r = 0; r < list->count(); ++r)
        if (list->item(r)->data(Qt::UserRole).toInt() == 0 && list->item(r)->data(Qt::UserRole + 1).toInt() == index) return r;
    return -1;
}
}  // namespace

class TestHarmonyLanePanel : public QObject {
    Q_OBJECT
private slots:
    void namesLaneAndKeyboardCommit() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        HarmonyLanePanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.laneText().contains("bar 2 beat 1, Am"));
        QVERIFY(panel.laneText().contains("Song key C major"));

        auto* list = panel.findChild<QListWidget*>("harmonyLaneList");
        list->setFocus();
        list->setCurrentRow(rowOfChord(list, 1));
        auto* symbol = panel.findChild<QLineEdit*>("harmonySymbol");
        symbol->setFocus();
        symbol->selectAll();
        QTest::keyClicks(symbol, "Am7");
        auto* preview = panel.findChild<QPushButton*>("harmonyPreview");
        QTest::keyClick(preview, Qt::Key_Space);
        QVERIFY(panel.hasValidPreview());
        QVERIFY(panel.summaryText().contains("bars 2-2"));
        const Composition before = doc.comp();
        const auto expected = arrange::previewHarmonyEdit(before, panel.currentEdit());
        QVERIFY(expected.ok());
        QTest::keyClick(panel.findChild<QPushButton*>("harmonyCommit"), Qt::Key_Space);
        QCOMPARE(dump(doc.comp()), dump(expected->result));
        QVERIFY(panel.statusText().contains("one undo step"));
        QCOMPARE(QString::fromStdString(doc.comp().chords[1].symbol), QString("Am7"));
        doc.undo();
        QCOMPARE(dump(doc.comp()), dump(before));
    }

    void outsideEditDropsPreview() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        HarmonyLanePanel panel(&doc);
        auto* list = panel.findChild<QListWidget*>("harmonyLaneList");
        list->setCurrentRow(rowOfChord(list, 2));
        panel.findChild<QLineEdit*>("harmonySymbol")->setText("Fmaj7");
        QVERIFY(panel.preview());
        // Another edit deletes chord 1 (indices shift): the preview is dropped, a commit is refused.
        QVERIFY(doc.apply("delete", [](Composition& c) { c.chords.erase(c.chords.begin() + 1); return okStatus(); }));
        QVERIFY(!panel.hasValidPreview());
        QVERIFY(!panel.findChild<QPushButton*>("harmonyCommit")->isEnabled());
        const std::string now = dump(doc.comp());
        QVERIFY(!panel.commit());
        QCOMPARE(dump(doc.comp()), now);
        // The selection survived by identity (F is now index 1) and a fresh preview works.
        QCOMPARE(list->currentItem()->data(Qt::UserRole + 1).toInt(), 1);
        auto* symbol = panel.findChild<QLineEdit*>("harmonySymbol");
        QCOMPARE(symbol->text(), QString("F"));  // the inspector shows the chord as it is now
        symbol->setText("Fmaj7");
        QVERIFY(panel.preview());
        QVERIFY(panel.commit());
        QCOMPARE(QString::fromStdString(doc.comp().chords[1].symbol), QString("Fmaj7"));
    }

    void lockedChordRefused() {
        StudioDocument doc;
        Composition c = song();
        c.chords[0].locked = true;
        doc.setComposition(c, "load");
        HarmonyLanePanel panel(&doc);
        auto* list = panel.findChild<QListWidget*>("harmonyLaneList");
        list->setCurrentRow(rowOfChord(list, 0));
        QVERIFY(panel.laneText().contains("locked"));
        panel.findChild<QLineEdit*>("harmonySymbol")->setText("Cmaj7");
        QVERIFY(!panel.preview());
        QVERIFY(panel.summaryText().contains("harmony.locked"));
        QVERIFY(!panel.findChild<QPushButton*>("harmonyCommit")->isEnabled());
        QCOMPARE(dump(doc.comp()), dump(c));
        // Unlocking is allowed.
        panel.findChild<QComboBox*>("harmonyEditKind")->setCurrentIndex(4);
        list->setCurrentRow(rowOfChord(list, 0));
        auto* lock = panel.findChild<QCheckBox*>("harmonyLock");
        lock->setChecked(false);
        QVERIFY(panel.preview());
        QVERIFY(panel.commit());
        QVERIFY(!doc.comp().chords[0].locked);
    }
};

MG_QTEST_MAIN(test_harmony_lane_panel, TestHarmonyLanePanel)
#include "test_harmony_lane_panel.moc"
