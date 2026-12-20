// MG-443 region lock panel (offscreen): spoken names; adding a lock from each scope with a reason maps to exact ticks and
// is one undo step that never changes the music; an empty reason is refused; removing is one undo step; the list shows
// bars, tracks, protected kinds and reason with a non-colour lock glyph; a refusal is explained with the lock's reason;
// in a workspace the lock is a person's lock_change version and an edit inside the region is refused.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/service.h"
#include "region_lock_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string musicDump(Composition c) {
    c.metadata.erase(kRegionLocksKey);
    return toJson(c).dump();
}
Composition song() {
    Composition c;
    const char* labels[] = {"verse", "chorus"};
    for (int i = 0; i < 2; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        for (int b = 0; b < 8; ++b) tr.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b - 24 * t, 80});
        c.tracks.push_back(tr);
    }
    ChordEvent ch;
    ch.start = 0;
    ch.duration = 8 * 1920;
    ch.symbol = "C";
    c.chords.push_back(ch);
    return c;
}
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestRegionLockPanel : public QObject {
    Q_OBJECT
private slots:
    void addRemoveAndNames() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        RegionLockPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        const std::string music = musicDump(doc.comp());
        const int depth = undoDepth(doc);
        auto* scope = panel.findChild<QComboBox*>("regionLockScope");
        auto* reason = panel.findChild<QLineEdit*>("regionLockReason");
        auto* add = panel.findChild<QPushButton*>("regionLockAdd");
        // empty reason refused
        scope->setCurrentIndex(0);  // section
        panel.findChild<QComboBox*>("regionLockSection")->setCurrentIndex(1);  // chorus
        add->setFocus();
        QTest::keyClick(add, Qt::Key_Space);
        QVERIFY(panel.statusText().contains("reason"));
        QVERIFY(regionLocksOf(doc.comp()).value().empty());
        // section lock by keyboard
        reason->setFocus();
        QTest::keyClicks(reason, "final chorus");
        add->setFocus();
        QTest::keyClick(add, Qt::Key_Space);
        auto locks = regionLocksOf(doc.comp()).value();
        QCOMPARE(int(locks.size()), 1);
        QCOMPARE(locks[0].start, Tick(4 * 1920));
        QCOMPARE(locks[0].end, Tick(8 * 1920));
        QVERIFY(locks[0].tracks.empty());
        QCOMPARE(musicDump(doc.comp()), music);  // locks never change the music
        QCOMPARE(undoDepth(doc), depth + 1);
        QVERIFY(panel.lockLines().join("\n").contains("bars 5.1-8.4"));
        QVERIFY(panel.lockLines().join("\n").contains("reason: final chorus"));
        QVERIFY(panel.lockLines().front().startsWith(QString::fromUtf8("\xF0\x9F\x94\x92")));  // lock glyph, not colour
        // notes of the bass over bars 1-2
        scope->setCurrentIndex(3);
        panel.findChild<QSpinBox*>("regionLockStartBar")->setValue(1);
        panel.findChild<QSpinBox*>("regionLockEndBar")->setValue(2);
        panel.findChild<QComboBox*>("regionLockTrack")->setCurrentIndex(2);  // bass
        reason->setText("bass intro");
        QVERIFY(panel.addLock());
        locks = regionLocksOf(doc.comp()).value();
        QCOMPARE(int(locks.size()), 2);
        QCOMPARE(locks[1].kinds, std::uint8_t(kRegionNotes));
        QCOMPARE(locks[1].tracks, std::vector<StableId>{doc.comp().tracks[1].id});
        QCOMPARE(locks[1].end, Tick(2 * 1920));
        // chords over bars 3-4
        scope->setCurrentIndex(2);
        panel.findChild<QSpinBox*>("regionLockStartBar")->setValue(3);
        panel.findChild<QSpinBox*>("regionLockEndBar")->setValue(4);
        reason->setText("harmony");
        QVERIFY(panel.addLock());
        QCOMPARE(regionLocksOf(doc.comp()).value()[2].kinds, std::uint8_t(kRegionChords));
        // explanation of a refusal names the reason
        QVERIFY(panel.explain({"region:rl1"}).contains("final chorus"));
        // remove the first lock: one undo step
        const int d2 = undoDepth(doc);
        panel.findChild<QListWidget*>("regionLockList")->setCurrentRow(0);
        QTest::keyClick(panel.findChild<QPushButton*>("regionLockRemove"), Qt::Key_Space);
        QCOMPARE(int(regionLocksOf(doc.comp()).value().size()), 2);
        QCOMPARE(undoDepth(doc), d2 + 1);
        QCOMPARE(musicDump(doc.comp()), music);
    }

    // MG-1559: the "Protects" choice adds a time or edit lock; the list says which; a time lock on chords is refused.
    void timeAndEditLocks() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        RegionLockPanel panel(&doc);
        auto* scope = panel.findChild<QComboBox*>("regionLockScope");
        auto* aspect = panel.findChild<QComboBox*>("regionLockAspect");
        QVERIFY(aspect && aspect->count() == 3);
        QCOMPARE(aspect->currentData().toString(), QStringLiteral("all"));  // default: everything, as before
        auto* reason = panel.findChild<QLineEdit*>("regionLockReason");
        scope->setCurrentIndex(4);  // bars, all tracks
        panel.findChild<QSpinBox*>("regionLockStartBar")->setValue(1);
        panel.findChild<QSpinBox*>("regionLockEndBar")->setValue(2);
        aspect->setCurrentIndex(1);  // time only
        reason->setText("groove approved");
        QVERIFY(panel.addLock());
        auto locks = regionLocksOf(doc.comp()).value();
        QCOMPARE(int(locks.size()), 1);
        QCOMPARE(QString::fromStdString(locks[0].aspect), QStringLiteral("time"));
        QCOMPARE(locks[0].kinds, std::uint8_t(kRegionNotes));
        QVERIFY(panel.lockLines().front().contains("time lock: protects note start and length"));
        aspect->setCurrentIndex(2);  // edits only
        reason->setText("pitches approved");
        QVERIFY(panel.addLock());
        QVERIFY(panel.lockLines().at(1).contains("edit lock"));
        scope->setCurrentIndex(2);  // chords: a time lock there is refused, nothing added
        aspect->setCurrentIndex(1);
        reason->setText("no");
        QVERIFY(!panel.addLock());
        QCOMPARE(int(regionLocksOf(doc.comp()).value().size()), 2);
    }
    void workspaceLockIsPersonsAndEnforced() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song();
            return okStatus();
        }));
        RegionLockPanel panel(&doc);
        panel.findChild<QComboBox*>("regionLockScope")->setCurrentIndex(0);
        panel.findChild<QComboBox*>("regionLockSection")->setCurrentIndex(0);
        panel.findChild<QLineEdit*>("regionLockReason")->setText("approved verse");
        QVERIFY2(panel.addLock(), qPrintable(panel.statusText()));
        auto hist = doc.workspaceService()->history("main", 1);
        QVERIFY(hist.ok());
        QCOMPARE(hist->front().record.author, std::string("user"));
        QVERIFY(!doc.workspaceService()->snapshot("main").value().envelope.locks.regions.empty());
        // an edit inside the locked region is refused by the workspace; outside is fine
        QString err;
        QVERIFY(!doc.apply("inside", [](Composition& c) {
            c.tracks[0].notes[1].pitch += 1;
            return okStatus();
        }, &err));
        QVERIFY(err.contains("region:rl1"));
        QVERIFY(panel.explain({"region:rl1"}).contains("approved verse"));
        QVERIFY(doc.apply("outside", [](Composition& c) {
            c.tracks[0].notes[5].pitch += 1;
            return okStatus();
        }));
    }
};

MG_QTEST_MAIN(test_region_lock_panel, TestRegionLockPanel)
#include "test_region_lock_panel.moc"
