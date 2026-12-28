// MG-4362 US8 (MG-4077): another song is opened while the window asks about locked material, and the person answers yes. The
// harmony lane then says that nothing was changed, and nobody is asked a second time. Offscreen, real window and real box.
#include "mg_test_main.h"
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <map>
#include <memory>

#include "document.h"
#include "harmony_lane_panel.h"
#include "mainwindow.h"
#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/credentials.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;

class NoKeys : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "the test store"; }
};

// Eight bars of C with a locked bass from bar 6, so that a key change at bar 5 is asked about.
Composition songWithLockedBass(const char* title) {
    Composition c;
    c.title = title;
    for (const bool bass : {false, true}) {
        Track t;
        t.id = c.allocateId();
        t.name = bass ? "Bass" : "Lead";
        t.role = bass ? TrackRole::Bass : TrackRole::Lead;
        t.channel = bass ? 1 : 0;
        t.locked = bass;
        for (int b = bass ? 5 : 0; b < 8; ++b) t.notes.push_back({c.allocateId(), b * kBar, kBar, bass ? 36 : 72, 90});
        c.tracks.push_back(t);
    }
    for (int b = 0; b < 8; ++b) {
        ChordEvent e;
        e.start = b * kBar;
        e.duration = kBar;
        e.symbol = "C";
        e.pitchClasses = {0, 4, 7};
        c.chords.push_back(e);
    }
    return c;
}
}  // namespace

class TestMg4362SongChangedRefusal : public QObject {
    Q_OBJECT
private slots:
    void refusalIsShownOnce();
};

// Planted faults: 4362-asks-again, 4362-refusal-without-its-reason.
void TestMg4362SongChangedRefusal::refusalIsShownOnce() {
    QTemporaryDir d;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = "studio2";
    o.credentialStore = std::make_shared<NoKeys>();
    MainWindow w(o);
    w.show();
    StudioDocument* doc = w.document();
    doc->loadSong(songWithLockedBass("Old"), "load");
    auto* lane = w.findChild<HarmonyLanePanel*>();
    QVERIFY(lane);
    auto* kind = lane->findChild<QComboBox*>("harmonyEditKind");
    kind->setCurrentIndex(kind->findData(static_cast<int>(arrange::HarmonyEditKind::SetKeyChange)));
    lane->findChild<QSpinBox*>("harmonyBar")->setValue(5);
    lane->findChild<QComboBox*>("harmonyKeyTonic")->setCurrentIndex(2);
    QVERIFY2(lane->preview(), qPrintable(lane->statusText()));

    const Composition newer = songWithLockedBass("Newer");
    int boxes = 0;
    QTimer person;
    connect(&person, &QTimer::timeout, &person, [&] {
        for (QWidget* top : QApplication::topLevelWidgets()) {
            auto* box = qobject_cast<QMessageBox*>(top);
            if (!box || !box->isVisible()) continue;
            if (++boxes == 1) doc->loadSong(newer, "load");  // another song is opened behind the question
            auto* change = box->findChild<QPushButton*>("lockWarningChange");
            if (change) change->click();
            else box->reject();
            return;
        }
    });
    person.start(10);
    lane->findChild<QPushButton*>("harmonyCommit")->click();
    QTest::qWait(200);  // a second question would come now
    person.stop();

    QCOMPARE(boxes, 1);
    QCOMPARE(lane->findChild<QLabel*>("harmonyStatus")->text(),
             QString("Not committed: Not changed: another song or version was opened while you were asked. Look at it and make the change again if you still want it."));
    QCOMPARE(QString::fromStdString(toJson(doc->comp()).dump()), QString::fromStdString(toJson(newer).dump()));
}

MG_QTEST_MAIN(test_mg4362_song_changed_refusal, TestMg4362SongChangedRefusal)
#include "test_mg4362_song_changed_refusal.moc"
