// MG-3779: a located finding is auditioned before and after its repair, at its location, with the existing A/B audition
// (offscreen; the TransportService runs without an output device). Evidence class [LOGICAL]: the loaded material, the
// side labels, the start bar, the loop bars and the positions; no listening is claimed.
// Slot beforeAfterAtLocation (gui.critique.finding_audition_before_after): a hanging note in bar 3 with its repair
// preview; the panel loads A = the song and B = the repaired copy, both at bar 3, loops bars 3-4 with one bar either side,
// only that note's end differs, a switch keeps the position, the song is unchanged; a locked note and a song-wide finding
// are refused in words and the earlier audition stays; an empty song disables the button.
// Slot openedFromTheStudioMenu (gui.critique.finding_audition_in_the_studio): in the real window, a MIDI file whose note
// never ends is imported, View > Roles > Finding audition is opened, and the finding is chosen and auditioned with the
// keyboard through the studio's one transport; an edit marks the audition out of date and lists the findings again.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <string>
#include <vector>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "document.h"
#include "finding_audition_panel.h"
#include "mainwindow.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;
using exporter::AbSide;

namespace {

// 8 bars of quarter notes (bass and lead) at 120 BPM; lead note 9 (bar 3, beat 1) held to the end of bar 6: "hanging".
Composition song() {
    Composition c;
    c.title = "Finding audition";
    Track bass;
    bass.id = 1;
    bass.name = "Bass";
    bass.channel = 1;
    bass.role = TrackRole::Bass;
    Track lead;
    lead.id = 2;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    StableId id = 10;
    for (int i = 0; i < 32; ++i) {
        bass.notes.push_back({id++, Tick(i) * 480, 400, 40 + i % 5, 90});
        if (i < 8 || i > 8) lead.notes.push_back({id++, Tick(i) * 480, 400, 72 + i % 3, 90});
    }
    Note hanging{500, Tick(8) * 480, Tick(16) * 480, 76, 90};  // bar 3 beat 1 to the end of bar 6
    lead.notes.insert(lead.notes.begin() + 8, hanging);
    c.tracks = {bass, lead};
    c.nextId = 600;
    return c;
}

// The MG-1055 finding with its repair preview: end the note at bar 4 beat 1 (the repair touches bars 3-4).
analysis::Finding hangingFinding(const Composition& c) {
    analysis::Finding f;
    f.code = "note.hanging";
    f.severity = analysis::FindingSeverity::Hard;
    f.location = analysis::locateNotes(c, 1, {500}, Tick(8) * 480, Tick(16) * 480);
    f.message = "the note is held to the end of the track";
    f.extra["repair"] = Json(JsonObject{{"kind", Json("set_end")}, {"note_id", Json(std::int64_t(500))}, {"end_tick", Json(std::int64_t(12 * 480))},
                                        {"text", Json("end at bar 4 beat 1")}});
    return f;
}

bool atBarStart(const Composition& c, double seconds, int bar1) {
    const auto pos = c.timeMap.positionAtSeconds(seconds + 1e-4);
    return pos.bar + 1 == bar1 && pos.beat == 0;
}

// A type 0 file: quarter notes over four bars of 4/4 and a note at bar 3 beat 1 that has no note-off.
std::vector<std::uint8_t> fileWithHangingNote() {
    std::vector<std::uint8_t> track;
    const auto delta = [&](int ticks) {
        if (ticks >= 128) track.push_back(static_cast<std::uint8_t>(0x80 | (ticks >> 7)));
        track.push_back(static_cast<std::uint8_t>(ticks & 0x7f));
    };
    const auto event = [&](int ticks, int status, int pitch, int velocity) {
        delta(ticks);
        for (int byte : {status, pitch, velocity}) track.push_back(static_cast<std::uint8_t>(byte));
    };
    int wait = 0;
    for (int beat = 0; beat < 16; ++beat) {
        if (beat == 8) {
            event(wait, 0x90, 76, 90);
            wait = 480;
            continue;
        }
        event(wait, 0x90, 60 + beat % 5, 90);
        event(400, 0x80, 60 + beat % 5, 0);
        wait = 80;
    }
    delta(80);
    for (int byte : {0xff, 0x2f, 0x00}) track.push_back(static_cast<std::uint8_t>(byte));
    std::vector<std::uint8_t> file{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0xe0, 'M', 'T', 'r', 'k', 0, 0,
                                   static_cast<std::uint8_t>(track.size() >> 8), static_cast<std::uint8_t>(track.size() & 0xff)};
    file.insert(file.end(), track.begin(), track.end());
    return file;
}

const Note* noteById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

}  // namespace

class TestFindingAudition : public QObject {
    Q_OBJECT
private slots:
    void beforeAfterAtLocation() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        FindingAuditionPanel panel(&ab);

        // Empty song: nothing to audition, the button is disabled.
        QVERIFY(!panel.auditionButton()->isEnabled());
        QVERIFY(panel.resultText().contains("nothing to audition"));

        const Composition s = song();
        const std::string before = toJson(s).dump();
        const analysis::Finding f = hangingFinding(s);
        QCOMPARE(f.location.position.substr(0, 2), std::string("3."));  // located in bar 3
        analysis::Finding wide = f;
        wide.location = analysis::songLocation(s);
        wide.location.startTick = wide.location.endTick = 0;  // song-wide, no ticks
        panel.setSong(s, {f, wide});
        QCOMPARE(panel.findingsList()->count(), 2);
        QVERIFY(panel.findingsList()->item(0)->text().contains("note.hanging") &&
                panel.findingsList()->item(0)->text().contains(QString::fromStdString(analysis::locationText(f.location))));
        QVERIFY(!panel.auditionButton()->isEnabled());
        panel.selectFinding(0);
        QVERIFY(panel.auditionButton()->isEnabled());

        // Audition: A = the song, B = the repaired copy, labelled, at bar 3, looping bars 3-4 with one bar either side.
        QTest::mouseClick(panel.auditionButton(), Qt::LeftButton);
        QVERIFY2(ab.loaded() && !ab.stale(), qPrintable(panel.resultText()));
        QCOMPARE(ab.sideLabel(AbSide::A), QString("before repair"));
        QCOMPARE(ab.sideLabel(AbSide::B), QString("after repair"));
        QCOMPARE(ab.active(), AbSide::A);
        QCOMPARE(toJson(ab.pair()->a).dump(), toJson(s).dump());
        const Note* na = noteById(ab.pair()->a, 500);
        const Note* nb = noteById(ab.pair()->b, 500);
        QVERIFY(na && nb && na->duration == Tick(16) * 480 && nb->start + nb->duration == Tick(12) * 480);
        {  // only the finding's note differs between the sides
            Composition b = ab.pair()->b;
            for (auto& tr : b.tracks)
                for (auto& n : tr.notes)
                    if (n.id == 500) n.duration = na->duration;
            QVERIFY(b.tracks.size() == ab.pair()->a.tracks.size());
            QVERIFY(b.tracks[0].notes == ab.pair()->a.tracks[0].notes);
            QVERIFY(b.tracks[1].notes == ab.pair()->a.tracks[1].notes);
        }
        QCOMPARE(ab.startBar(), 3);
        QVERIFY(atBarStart(s, ab.position(), 3));
        QCOMPARE(panel.loopFromBar(), 3);
        QCOMPARE(panel.loopToBar(), 4);
        QVERIFY(ab.loopRegion().has_value() && ab.loopRegion()->fromBar == 3 && ab.loopRegion()->toBar == 4 &&
                ab.loopRegion()->contextFromBar == 2 && ab.loopRegion()->contextToBar == 5);
        QVERIFY(panel.resultText().contains("note.hanging") && panel.resultText().contains("bars 3-4") &&
                panel.resultText().contains("before repair") && panel.resultText().contains("after repair"));
        qInfo().noquote() << "[LOGICAL]" << panel.resultText() << "|" << ab.describe();

        // Switch to B and back: the position stays at the finding's bar.
        const double pos = ab.position();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(ab.active(), AbSide::B);
        QVERIFY(std::abs(ab.position() - pos) < 1e-6 && atBarStart(ab.pair()->b, ab.position(), 3));
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(std::abs(ab.position() - pos) < 1e-6);

        // A song-wide finding is refused in words; the earlier audition stays loaded as it was.
        const std::string pairA = toJson(ab.pair()->a).dump(), pairB = toJson(ab.pair()->b).dump();
        panel.selectFinding(1);
        auto refused = panel.auditionSelected();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("finding.no_location"));
        QVERIFY(panel.resultText().contains("Nothing was loaded"));
        QVERIFY(ab.loaded() && toJson(ab.pair()->a).dump() == pairA && toJson(ab.pair()->b).dump() == pairB && ab.startBar() == 3);

        // A locked note: the repair's refusal (repair.locked), stated, nothing loaded.
        Composition locked = s;
        for (auto& n : locked.tracks[1].notes)
            if (n.id == 500) n.locked = true;
        panel.setSong(locked, {hangingFinding(locked)});
        panel.selectFinding(0);
        refused = panel.auditionSelected();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("repair.locked"));
        QVERIFY(panel.resultText().contains("repair.locked") && panel.resultText().contains("Nothing was loaded"));
        QVERIFY(toJson(ab.pair()->b).dump() == pairB);

        // The song itself never changed.
        QCOMPARE(toJson(s).dump(), before);
    }

    void openedFromTheStudioMenu() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        const QString path = d.filePath("hanging.mid");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        const auto bytes = fileWithHangingNote();
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
        f.close();
        QVERIFY(w.importMidiFile(path).ok());
        const std::string imported = toJson(w.document()->comp()).dump();

        // View > Roles > Finding audition, through the menu.
        auto* roles = w.findChild<QMenu*>("menuRoles");
        auto* open = w.findChild<QAction*>("actionShowFindingAudition");
        QVERIFY(roles && open && roles->actions().contains(open));
        open->trigger();
        QCoreApplication::processEvents();
        auto* panel = w.findChild<FindingAuditionPanel*>("findingAuditionPanel");
        QVERIFY2(panel && panel->isVisible(), "the finding audition panel is not shown by its menu command");
        QVERIFY2(panel->findingsList()->count() >= 1, "the studio gave the panel no findings");
        QVERIFY(panel->findingsList()->item(0)->text().contains("note.hanging"));
        QVERIFY(!panel->auditionButton()->isEnabled());

        // Keyboard only: the list, then the button.
        panel->findingsList()->setFocus();
        QTest::keyClick(panel->findingsList(), Qt::Key_Home);
        QTest::keyClick(panel->findingsList(), Qt::Key_Space);
        QCOMPARE(panel->selectedFinding(), 0);
        QVERIFY(panel->auditionButton()->isEnabled());
        panel->auditionButton()->setFocus();
        QTest::keyClick(panel->auditionButton(), Qt::Key_Space);
        auto* ab = panel->abPanel()->controller();
        QVERIFY2(ab->loaded(), qPrintable(panel->resultText()));
        QCOMPARE(ab->startBar(), 3);
        QCOMPARE(toJson(ab->pair()->a).dump(), imported);
        QVERIFY(toJson(ab->pair()->b).dump() != imported);
        QCOMPARE(w.transport()->snapshot().owner, transport::TransportOwner::CandidateAudition);  // the studio's one transport
        QVERIFY(ab->switchTo(AbSide::B).ok());
        QCOMPARE(ab->startBar(), 3);
        QCOMPARE(toJson(w.document()->comp()).dump(), imported);  // hearing a repair never changes the song
        QVERIFY(!panel->findChild<QPushButton*>("abAuditionAccept")->isEnabled());

        // An edit: the audition is out of date, the findings follow the song.
        QVERIFY(w.document()->apply("Rename", [](Composition& c) {
            c.tracks[0].name = "Renamed";
            return okStatus();
        }));
        QVERIFY(ab->stale());
        QVERIFY(panel->resultText().contains("song changed"));
        QCOMPARE(panel->selectedFinding(), 0);
        QVERIFY(panel->auditionSelected().ok());
        QVERIFY(!ab->stale());

        // Another song: its own findings, not those of the imported file.
        w.document()->loadSong(song(), "Another song");
        for (int i = 0; i < panel->findingsList()->count(); ++i)
            QVERIFY(!panel->findingsList()->item(i)->text().contains("had no note-off"));
        w.document()->undo();
        QVERIFY(panel->findingsList()->count() >= 1 && panel->findingsList()->item(0)->text().contains("had no note-off"));
    }
};

MG_QTEST_MAIN(test_finding_audition, TestFindingAudition)
#include "test_finding_audition.moc"
