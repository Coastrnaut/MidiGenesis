// MG-3946 album panel boundary range playback (offscreen): the boundary list of the selected album track equals the
// core MG-1422 boundary report entry by entry; selecting a row loads the core excerpt of that boundary's play range into
// the studio transport (logical playback, no sound) as the "album-boundary" audition, plays it from 0 and stops at the
// range's length; losing the transport ends the watch in words; with no audio output nothing is loaded and the refusal
// is stated. The focus alone, by Tab or when the window opens, chooses no track and plays nothing.
// The song is an original MGL plan written here; no provider, no network, nothing written to the album.
// The album header comes first: it uses the word "slots", which Qt's headers define as a keyword macro.
#include "midigenesis/workspace/album_store.h"

#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <optional>

#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include "accessible_naming.h"
#include "album_panel.h"
#include "document.h"
#include "midigenesis/analysis/boundary_report.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;

namespace {

// Four sections of four bars: three declared boundaries (bars 5, 9 and 13).
const char* const kPlan = R"mgl(MGL 1
COMPOSITION "Boundary Walk"
KEY A_MINOR
TEMPO 100
METER 4/4
SECTION OPEN_A 4 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION LIFT_B 4 BARS { TYPE CHORUS; ENERGY 0.7 }
SECTION OPEN_C 4 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION LIFT_D 4 BARS { TYPE CHORUS; ENERGY 0.8 }
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
)mgl";

const QString kRefused =
    "Not played: no audio output device is available. Connect or turn on an audio output, then select the boundary again.";

bool writePlan(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    return f.write(kPlan) > 0;
}

// The song `studio album boundaries --track one` reads.
std::optional<Composition> trackSong(StudioDocument& doc) {
    ws::AlbumService albums(*doc.workspaceService());
    auto head = albums.head();
    if (!head.ok() || !head.value()) return std::nullopt;
    auto inputs = albums.exportInputs(head.value()->album);
    if (!inputs.ok() || inputs->empty() || !inputs.value()[0].score) return std::nullopt;
    return *inputs.value()[0].score;
}

struct Album {
    QTemporaryDir tmp;
    StudioDocument doc;
    bool ready = false;
    Album() {
        const QString project = tmp.filePath("ws");
        const QString plan = tmp.filePath("walk.mgl");
        ready = tmp.isValid() && writePlan(plan) && doc.attachWorkspace(project).ok();
        if (!ready) return;
        AlbumPanel setup(&doc, project);
        ready = setup.createAlbum("Walk", "A_minor,C_major") && setup.addTrack(plan, "one");
        if (!ready) qWarning() << setup.message();
    }
    QString project() const { return tmp.filePath("ws"); }
};

const QStringList kNoTrack{"Select an album track to list its boundaries."};

bool shownWithFocus(QWidget& window, QWidget* first) {
    window.show();
    window.activateWindow();
    if (!QTest::qWaitForWindowActive(&window)) return false;
    first->setFocus(Qt::TabFocusReason);
    return QTest::qWaitFor([&] { return first->hasFocus(); });
}

// Tab from `from` must arrive in `list`.
bool tabInto(QWidget* from, QListWidget* list) {
    QTest::keyClick(from, Qt::Key_Tab);
    return QTest::qWaitFor([&] { return list->hasFocus(); });
}

bool nothingChosen(const QListWidget* list) { return list->currentRow() == -1 && list->selectedItems().isEmpty(); }

}  // namespace

class TestAlbumRangePlayback : public QObject {
    Q_OBJECT
private slots:
    void rowsMatchTheCoreReport() {
        Album a;
        QVERIFY(a.ready);
        AlbumPanel panel(&a.doc, a.project());
        auto* tracks = panel.findChild<QListWidget*>("albumTrackList");
        QVERIFY(tracks && tracks->count() == 1);
        // The window is open and the track list has the focus: no track is chosen for the person.
        QVERIFY(shownWithFocus(panel, tracks));
        QCOMPARE(panel.boundaryRows(), kNoTrack);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(!panel.selectTrack("missing"));

        // Choosing the track in the track list lists its boundaries.
        tracks->setCurrentRow(0);
        const auto song = trackSong(a.doc);
        QVERIFY(song.has_value());
        const auto report = analysis::boundaryReport(*song);
        QVERIFY(report.declared >= 3);
        QStringList expected;
        for (const auto& e : report.boundaries) expected << AlbumPanel::boundaryRowText(e);
        QCOMPARE(panel.boundaryRows(), expected);
        QVERIFY(expected.front().startsWith("1. "));
        bool sawDeclared = false;
        for (const auto& e : report.boundaries)
            if (e.kind == "declared") {
                sawDeclared = true;
                QVERIFY(AlbumPanel::boundaryRowText(e).contains(QString::fromStdString(e.sectionBefore) + " to " +
                                                                QString::fromStdString(e.sectionAfter)));
            }
        QVERIFY(sawDeclared);
    }

    // The focus alone chooses nothing and plays nothing; the keys and a click do.
    void focusChoosesNothing() {
        // Planted: a list of Qt's own kind. Tab into it makes the first row the current one, which would start its range.
        {
            QWidget window;
            auto* layout = new QVBoxLayout(&window);
            auto* before = new QLineEdit(&window);
            auto* plain = new QListWidget(&window);
            layout->addWidget(before);
            layout->addWidget(plain);
            plain->addItems({"1", "2", "3"});
            int started = 0;
            connect(plain, &QListWidget::currentRowChanged, &window, [&started](int) { ++started; });
            QVERIFY(shownWithFocus(window, before));
            QVERIFY(tabInto(before, plain));
            QVERIFY2(!nothingChosen(plain), "the planted list must be caught");
            QCOMPARE(plain->currentRow(), 0);
            QCOMPARE(started, 1);
        }

        Album a;
        QVERIFY(a.ready);
        qt::TransportService transport(false);
        AlbumPanel panel(&a.doc, a.project());
        panel.setTransport(&transport);
        panel.resize(700, 900);
        auto* tracks = panel.findChild<QListWidget*>("albumTrackList");
        auto* list = panel.findChild<QListWidget*>("albumBoundaryList");
        QVERIFY(tracks && list);
        const auto played = [&] { return panel.playedRange().has_value() ? panel.playedRange()->index : 0; };

        // The window opens with the focus in the track list.
        QVERIFY(shownWithFocus(panel, tracks));
        QVERIFY(nothingChosen(tracks));
        QCOMPARE(panel.boundaryRows(), kNoTrack);
        QCOMPARE(spokenName(tracks), QString("Album tracks in order"));
        // An arrow key chooses the first track. Nothing plays yet.
        QTest::keyClick(tracks, Qt::Key_Down);
        QCOMPARE(tracks->currentRow(), 0);
        const int rows = list->count();
        QVERIFY(rows >= 3);
        QCOMPARE(transport.loadCount(), 0);

        // Tab into the boundary list: no row is chosen, nothing is loaded, the message stays.
        const QString message = panel.message();
        QVERIFY(tabInto(tracks, list));
        QVERIFY(nothingChosen(list));
        QCOMPARE(transport.loadCount(), 0);
        QVERIFY(!transport.isPlaying());
        QCOMPARE(played(), 0);
        QCOMPARE(panel.message(), message);
        QCOMPARE(spokenName(list), QString("Section boundaries of the selected track"));
        QTest::keyClick(list, Qt::Key_Return);  // no row to play
        QCOMPARE(transport.loadCount(), 0);

        // The keys choose and play: End the last row, Home the first, Down the second, Enter the same one again.
        QTest::keyClick(list, Qt::Key_End);
        QCOMPARE(list->currentRow(), rows - 1);
        QCOMPARE(played(), rows);
        QVERIFY(transport.isPlaying());
        QTest::keyClick(list, Qt::Key_Home);
        QCOMPARE(played(), 1);
        QTest::keyClick(list, Qt::Key_Down);
        QCOMPARE(played(), 2);
        transport.stop();
        QVERIFY(!transport.isPlaying());
        QTest::keyClick(list, Qt::Key_Return);
        QCOMPARE(played(), 2);
        QVERIFY(transport.isPlaying());

        // The arrow key and a click also reach the first row of a list where none was chosen.
        QVERIFY(panel.selectTrack("one"));
        QVERIFY(nothingChosen(list));
        QVERIFY(!transport.isPlaying());
        QTest::keyClick(list, Qt::Key_Down);
        QCOMPARE(played(), 1);
        QVERIFY(panel.selectTrack("one"));
        tracks->setFocus(Qt::OtherFocusReason);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, list->visualItemRect(list->item(0)).center());
        QCOMPARE(list->currentRow(), 0);
        QCOMPARE(played(), 1);
        QVERIFY(transport.isPlaying());
    }

    void selectingARowPlaysItsRange() {
        Album a;
        QVERIFY(a.ready);
        qt::TransportService transport(false);  // logical playback: nothing is heard
        AlbumPanel panel(&a.doc, a.project());
        panel.setTransport(&transport);
        QVERIFY(panel.selectTrack("one"));
        const auto song = trackSong(a.doc);
        QVERIFY(song.has_value());
        const auto report = analysis::boundaryReport(*song);
        auto* list = panel.findChild<QListWidget*>("albumBoundaryList");
        QVERIFY(list && list->count() == int(report.boundaries.size()));

        for (int k = 1; k <= int(report.boundaries.size()); ++k) {
            list->setCurrentRow(k - 1);
            const auto core = analysis::boundaryPlayRange(*song, report, k).take();
            QVERIFY(transport.isOwner(transport::TransportOwner::CandidateAudition));
            QCOMPARE(QString::fromStdString(transport.snapshot().label), QString("album-boundary"));
            QVERIFY(transport.isPlaying());
            const auto played = panel.playedRange();
            QVERIFY(played.has_value());
            QCOMPARE(played->index, core.index);
            QCOMPARE(played->bar, core.bar);
            QCOMPARE(played->around, analysis::kBoundaryAroundDefault);
            QCOMPARE(played->clamped, core.clamped);
            QCOMPARE(played->region.contextFromBar, core.region.contextFromBar);
            QCOMPARE(played->region.contextToBar, core.region.contextToBar);
            QCOMPARE(played->region.contextStartSeconds, core.region.contextStartSeconds);
            QCOMPARE(played->region.contextEndSeconds, core.region.contextEndSeconds);
            const double length = core.region.contextEndSeconds - core.region.contextStartSeconds;
            QCOMPARE(panel.rangeLength(), length);
            // The loaded material is the core excerpt: its last note ends where the excerpt's does.
            const double excerptEnd = qt::contentEndSeconds(analysis::boundaryExcerpt(*song, core));
            QVERIFY(std::abs(transport.snapshot().contentEnd - excerptEnd) < 1e-6);
            QVERIFY(panel.message().startsWith(QString("Playing boundary %1: bars %2 to %3 of track one.")
                                                   .arg(k)
                                                   .arg(core.region.contextFromBar)
                                                   .arg(core.region.contextToBar)));
            // Before the end it keeps playing; at the range length it stops.
            QVERIFY(!panel.checkRangeEnd());
            transport.seek(std::min(length, transport.snapshot().duration));
            QVERIFY(panel.checkRangeEnd());
            QVERIFY(!transport.isPlaying());
        }

        // Another part of the studio takes the player: the watch ends in words.
        list->setCurrentRow(0);
        QVERIFY(transport.isPlaying());
        transport.release(transport::TransportOwner::CandidateAudition);
        QVERIFY(!panel.checkRangeEnd());
        QCOMPARE(panel.message(), QString("Stopped: another part of the studio is using the player."));
    }

    void noDeviceLoadsNothing() {
        Album a;
        QVERIFY(a.ready);
        qt::TransportService transport(false);
        AlbumPanel panel(&a.doc, a.project());
        panel.setTransport(&transport);
        panel.setAudioDeviceCheck([] { return false; });
        QVERIFY(panel.selectTrack("one"));
        QVERIFY(!panel.playBoundary(1));
        QCOMPARE(panel.message(), kRefused);
        QCOMPARE(transport.loadCount(), 0);
        QVERIFY(transport.snapshot().owner == transport::TransportOwner::None);
        QVERIFY(!panel.playedRange().has_value());

        // No studio player at all: the same refusal.
        AlbumPanel bare(&a.doc, a.project());
        QVERIFY(bare.selectTrack("one"));
        QVERIFY(!bare.playBoundary(1));
        QCOMPARE(bare.message(), kRefused);
    }
};

MG_QTEST_MAIN(test_album_range_playback, TestAlbumRangePlayback)
#include "test_album_range_playback.moc"
