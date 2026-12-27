// MG-107..MG-119, MG-122 studio tests (offscreen). Note: these GUI tests were written after the widget code.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QStatusBar>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "mainwindow.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/qt/extensions.h"
#include "midigenesis/qt/worker.h"

using namespace mg;
using namespace mg::gui;

namespace {
gen::ComposeRequest shortSong(std::uint64_t seed = 5) { gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:8,chorus:8,outro:4"; r.seed = seed; return r; }
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;  // transport logic only; the real device is exercised by the MG-099 smoke
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }

// FAKE local endpoint for tests only: a QTcpServer on 127.0.0.1 that answers every HTTP request with a fixed
// OpenAI-compatible JSON body. It is not a model; it only proves the studio's gated code path talks to loopback.
class FakeLlmServer : public QObject {
public:
    explicit FakeLlmServer(QByteArray body) : body_(std::move(body)) {
        server_.listen(QHostAddress::LocalHost, 0);
        mg::ai::registerPlantedStandInPort(server_.serverPort());  // MG-3774: a planted stand-in, not a live model
        connect(&server_, &QTcpServer::newConnection, this, [this] {
            while (auto* s = server_.nextPendingConnection()) {
                auto buf = std::make_shared<QByteArray>();
                connect(s, &QTcpSocket::readyRead, s, [this, s, buf] {
                    *buf += s->readAll();
                    auto hdr = buf->indexOf("\r\n\r\n");
                    if (hdr < 0) return;
                    qsizetype len = 0;
                    for (const auto& line : buf->left(hdr).split('\n'))
                        if (line.toLower().startsWith("content-length:")) len = line.mid(15).trimmed().toLongLong();
                    if (buf->size() < hdr + 4 + len) return;
                    ++requests;
                    s->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body_.size()) + "\r\n\r\n" + body_);
                    s->disconnectFromHost();
                });
                connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
    }
    QString url() const { return QString("http://127.0.0.1:%1/v1").arg(server_.serverPort()); }
    int requests = 0;

private:
    QTcpServer server_;
    QByteArray body_;
};

}  // namespace

class TestStudio : public QObject {
    Q_OBJECT
private slots:
    void launchRoutingAndLayout() {  // MG-107
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        for (const char* a : {"actionNew", "actionOpen", "actionSave", "actionExportBundle", "actionUndo", "actionRedo", "actionCompose", "actionRegenerate", "actionThemeDark", "actionThemeHighContrast", "actionAbout"})
            QVERIFY2(w.findChild<QAction*>(a), a);
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "test");
        auto before = w.document()->comp().tracks.size();
        w.setNewSongDecider([] { return 1; });  // MG-1672: the unsaved song is discarded on purpose (Undo below)
        w.findChild<QAction*>("actionNew")->trigger();
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(0));
        w.findChild<QAction*>("actionUndo")->trigger();
        QCOMPARE(w.document()->comp().tracks.size(), before);   // routed to the document undo
        w.findChild<QAction*>("actionThemeDark")->trigger();
        QCOMPARE(w.theme(), QString("dark"));
        w.resize(700, 500);
        auto* dockQ = w.findChild<QDockWidget*>("dockQuality");
        QVERIFY(dockQ);
        dockQ->hide();
        QSize saved = w.size();
        w.saveLayout();
        MainWindow w2(opts(d));
        w2.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w2));
        QVERIFY(w2.restoreLayout());
        QCOMPARE(w2.theme(), QString("dark"));
        QCOMPARE(w2.size(), saved);                                         // geometry restored
        QVERIFY(!w2.findChild<QDockWidget*>("dockQuality")->isVisible());   // dock state restored
    }
    void wizardValidation() {  // MG-108
        CompositionWizard wz;
        wz.tempoBox()->setValue(300);
        QVERIFY(!wz.validate().isEmpty());
        wz.tempoBox()->setValue(128);
        wz.durationBox()->setValue(300);
        QVERIFY(wz.validate().isEmpty());
        QVERIFY(wz.barEstimateText().contains("approximate"));
        QVERIFY(wz.barEstimateText().contains("160"));
        wz.promptEdit()->setPlainText("calm ambient at 70 bpm in C major, 2 minutes, with piano");
        wz.applyPrompt();
        QCOMPARE(wz.tempoBox()->value(), 70);
        QCOMPARE(wz.durationBox()->value(), 120);
        QCOMPARE(wz.genreBox()->currentData().toString(), QString("ambient"));
        auto req = wz.request();
        QCOMPARE(req.preset, std::string("ambient"));
        QVERIFY(std::abs(*req.tempo - 70.0) < 1e-9);
        wz.promptEdit()->setPlainText("ambient at 190 bpm");
        wz.applyPrompt();
        QVERIFY(!wz.conflicts().isEmpty());  // conflicting request flagged
        // MG-634: a prompt resolving to a newer preset selects it; a prompt with no genre word is announced.
        wz.promptEdit()->setPlainText("lofi hip hop for late night study");
        wz.applyPrompt();
        QCOMPARE(wz.genreBox()->currentData().toString(), QString("lofi_hiphop"));
        QVERIFY2(wz.presetNoteLabel()->text().contains("lofi_hiphop"), qPrintable(wz.presetNoteLabel()->text()));
        wz.promptEdit()->setPlainText("a song about the sea");
        wz.applyPrompt();
        QCOMPARE(wz.genreBox()->currentData().toString(), QString("lofi_hiphop"));  // left as it is, and said so
        QVERIFY2(wz.presetNoteLabel()->text().contains("No genre word"), qPrintable(wz.presetNoteLabel()->text()));
        QCOMPARE(wz.genreBox()->count(), int(gen::genreProfiles().size()));
    }
    void timelineExactTicks() {  // MG-109
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        auto* tl = w.timeline();
        tl->resize(1000, 150);
        tl->setPixelsPerBar(40);
        for (Tick t : {Tick(0), Tick(1920), Tick(3840 * 3), Tick(480 * 7)}) QCOMPARE(tl->xToTick(tl->tickToX(t)), t);
        tl->setScrollX(80);
        QCOMPARE(tl->xToTick(0), Tick(3840));  // scrolled two bars
        tl->setScrollX(0);
        QTest::mousePress(tl, Qt::LeftButton, {}, QPoint(int(tl->tickToX(1920 * 2)), 50));
        QMouseEvent move(QEvent::MouseMove, QPointF(tl->tickToX(1920 * 6), 50), tl->mapToGlobal(QPointF(tl->tickToX(1920 * 6), 50)), Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(tl, &move);
        QTest::mouseRelease(tl, Qt::LeftButton, {}, QPoint(int(tl->tickToX(1920 * 6)), 50));
        QCOMPARE(tl->selectionStart(), Tick(1920 * 2));
        QCOMPARE(tl->selectionEnd(), Tick(1920 * 6));
        QTest::keyClick(tl, Qt::Key_Right);
        QCOMPARE(tl->selectionStart(), Tick(1920 * 3));
        double z = tl->pixelsPerBar();
        QTest::keyClick(tl, Qt::Key_Plus);
        QVERIFY(tl->pixelsPerBar() > z);
        tl->addMarker(1920 * 8);
        QCOMPARE(tl->markers().size(), std::size_t(1));
    }
    void pianoRollEditsAndLocks() {  // MG-110
        QTemporaryDir d;
        MainWindow w(opts(d));
        Composition c;
        Track t; t.id = c.allocateId(); t.role = TrackRole::Lead; t.channel = 0; t.name = "lead";
        c.tracks.push_back(t);
        w.document()->setComposition(c, "t");
        auto* roll = w.pianoRoll();
        roll->resize(1200, 500);
        roll->setTrack(w.document()->comp().tracks[0].id);
        roll->setSnap(120);
        QPointF at = roll->notePos(970, 72) + QPointF(0, 2);
        QTest::mouseDClick(roll, Qt::LeftButton, {}, at.toPoint());
        QCOMPARE(w.document()->comp().tracks[0].notes.size(), std::size_t(1));
        const Note n = w.document()->comp().tracks[0].notes[0];
        QCOMPARE(n.start, Tick(960));  // snapped
        QCOMPARE(n.pitch, 72);
        QTest::keyClick(roll, Qt::Key_Up);
        QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 73);
        QTest::keyClick(roll, Qt::Key_Right);
        QCOMPARE(w.document()->comp().tracks[0].notes[0].start, Tick(1080));
        QTest::keyClick(roll, Qt::Key_Minus);
        QCOMPARE(w.document()->comp().tracks[0].notes[0].velocity, 88);
        // drag to move by one beat
        QPointF from = roll->notePos(1080, 73) + QPointF(2, 2);
        QTest::mousePress(roll, Qt::LeftButton, {}, from.toPoint());
        QTest::mouseRelease(roll, Qt::LeftButton, {}, (from + QPointF(480 * roll->pxPerTick(), 0)).toPoint());
        QCOMPARE(w.document()->comp().tracks[0].notes[0].start, Tick(1560));
        w.document()->undo();
        QCOMPARE(w.document()->comp().tracks[0].notes[0].start, Tick(1080));
        // locked note cannot be edited from the UI
        w.document()->apply("lock", [](Composition& cc) { cc.tracks[0].notes[0].locked = true; return okStatus(); });
        roll->select(w.document()->comp().tracks[0].notes[0].id);
        QTest::keyClick(roll, Qt::Key_Delete);
        QCOMPARE(w.document()->comp().tracks[0].notes.size(), std::size_t(1));
        QVERIFY(!roll->lastError().isEmpty());
    }
    // MG-568 follow-up (KJ-F1/F2): the classic piano roll gets the MG-530 keyboard model of the layered roll: a note
    // cursor (Ctrl+Right/Left in time order, start then pitch descending; Ctrl+Up/Down within a chord; Esc clears)
    // that selects the note for the existing note keys, and Alt+Down/Alt+Up to the next/previous editable track
    // (song order, wrapping, locked tracks skipped), announced to the Tracks panel.
    void classicRollKeyboardCursorAndTrackSwitch() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Composition c;
        auto addTrack = [&c](const char* name, bool locked) -> Track& {
            Track t; t.id = c.allocateId(); t.name = name; t.locked = locked; c.tracks.push_back(t); return c.tracks.back();
        };
        Track& a = addTrack("a", false);
        a.notes.push_back({c.allocateId(), 0, 480, 60, 90});
        a.notes.push_back({c.allocateId(), 0, 480, 64, 90});    // chord with the first note
        a.notes.push_back({c.allocateId(), 960, 480, 62, 90});
        addTrack("locked", true).notes.push_back({c.allocateId(), 0, 480, 50, 90});
        addTrack("c", false).notes.push_back({c.allocateId(), 480, 480, 55, 90});
        w.document()->setComposition(c, "t");
        settle();
        const Composition& s = w.document()->comp();
        auto* roll = w.pianoRoll();
        roll->setTrack(s.tracks[0].id);
        QCOMPARE(roll->selected(), StableId(0));
        QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);  // first note: start 0, highest pitch first
        QCOMPARE(roll->selected(), s.tracks[0].notes[1].id);
        QTest::keyClick(roll, Qt::Key_Down, Qt::ControlModifier);   // within the chord: the lower note
        QCOMPARE(roll->selected(), s.tracks[0].notes[0].id);
        QTest::keyClick(roll, Qt::Key_Up, Qt::ControlModifier);
        QCOMPARE(roll->selected(), s.tracks[0].notes[1].id);
        QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(roll->selected(), s.tracks[0].notes[0].id);
        QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(roll->selected(), s.tracks[0].notes[2].id);
        QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);  // stops at the last note
        QCOMPARE(roll->selected(), s.tracks[0].notes[2].id);
        QTest::keyClick(roll, Qt::Key_Left, Qt::ControlModifier);
        QCOMPARE(roll->selected(), s.tracks[0].notes[0].id);
        // the existing note keys act on the cursor note: one edit each
        QTest::keyClick(roll, Qt::Key_Up);
        QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 61);
        QVERIFY(roll->accessibleDescription().contains(QStringLiteral("Ctrl+Right")));
        QTest::keyClick(roll, Qt::Key_Escape);
        QCOMPARE(roll->selected(), StableId(0));
        // Alt+Down / Alt+Up switch the active track, skipping the locked one and wrapping
        QSignalSpy spy(roll, &PianoRollWidget::activeTrackChanged);
        QTest::keyClick(roll, Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(roll->track(), s.tracks[2].id);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(w.trackPanel()->currentRow(), 2);
        QTest::keyClick(roll, Qt::Key_Down, Qt::AltModifier);  // wraps
        QCOMPARE(roll->track(), s.tracks[0].id);
        QTest::keyClick(roll, Qt::Key_Up, Qt::AltModifier);
        QCOMPARE(roll->track(), s.tracks[2].id);
        QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 61);  // switching never edits
        QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(roll->selected(), s.tracks[2].notes[0].id);
    }
    void chordEditorAuthorizesRegion() {  // MG-111
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        settle();
        auto* ce = w.chordEditor();
        QSignalSpy spy(ce, &ChordEditor::regenerationAuthorized);
        auto before = w.document()->comp().chords;
        ce->item(2, 1)->setText("Gm7");
        QCOMPARE(w.document()->comp().chords[2].symbol, std::string("Gm7"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(ce->lastAuthorizedRegion().startBar, w.document()->comp().timeMap.tickToBar(before[2].start).bar);
        for (std::size_t i = 0; i < before.size(); ++i) if (i != 2) QCOMPARE(w.document()->comp().chords[i], before[i]);
        settle();
        ce->item(3, 1)->setText("Qz9");
        settle();
        QCOMPARE(w.document()->comp().chords[3], before[3]);
        QVERIFY(!ce->lastError().isEmpty());
        QCOMPARE(ce->item(3, 1)->text().toStdString(), before[3].symbol);  // reverted
    }
    void trackControlsAndRegeneration() {  // MG-112, MG-113
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        settle();
        auto* tp = w.trackPanel();
        auto* mute = qobject_cast<QAbstractButton*>(tp->cellWidget(1, TrackPanel::Mute));
        QVERIFY(mute);
        mute->click();
        settle();
        QVERIFY(w.document()->comp().tracks[1].muted);
        QCOMPARE(edit::audibleTracks(w.document()->comp()).size(), w.document()->comp().tracks.size() - 1);
        StableId leadId = 0;
        for (auto& t : w.document()->comp().tracks) if (t.role == TrackRole::Lead) leadId = t.id;
        w.pianoRoll()->setTrack(leadId);
        w.timeline()->setSelection(w.document()->comp().timeMap.barToTick(8), w.document()->comp().timeMap.barToTick(12));
        auto before = w.document()->comp();
        QVERIFY(w.regenerateSelection(99).ok());
        // MG-3575: Ctrl+R makes a proposal; the song changes only when the person accepts it.
        QVERIFY(w.hasSelectionProposal());
        QVERIFY(w.selectionProposalText().contains("Nothing is changed until you accept it."));
        QCOMPARE(toJson(w.document()->comp()).dump(), toJson(before).dump());
        w.discardSelectionProposal();
        QVERIFY(!w.hasSelectionProposal());
        QCOMPARE(toJson(w.document()->comp()).dump(), toJson(before).dump());
        QVERIFY(w.regenerateSelection(99).ok());
        QVERIFY(w.acceptSelectionProposal().ok());
        Tick a = before.timeMap.barToTick(8), b = before.timeMap.barToTick(12);
        for (std::size_t i = 0; i < before.tracks.size(); ++i) {
            auto keep = [&](const Track& t) { std::vector<Note> v; for (auto& n : t.notes) if (t.id != leadId || n.start < a || n.start >= b) v.push_back(n); return v; };
            QCOMPARE(keep(w.document()->comp().tracks[i]), keep(before.tracks[i]));
        }
        int leadRow = 0;
        for (int i = 0; i < tp->rowCount(); ++i) if (w.document()->comp().tracks[static_cast<std::size_t>(i)].id == leadId) leadRow = i;
        qobject_cast<QAbstractButton*>(tp->cellWidget(leadRow, TrackPanel::Lock))->click();
        settle();
        QVERIFY(!w.regenerateSelection(100).ok());  // regeneration obeys the lock
        w.document()->undo();
        // MG-3575: a hand edit after the proposal makes it stale; the edit stays.
        QVERIFY(!w.document()->comp().tracks[static_cast<std::size_t>(leadRow)].locked);
        QVERIFY(w.regenerateSelection(101).ok());
        QVERIFY(w.document()->apply("hand edit", [&](Composition& c) {
            auto& v = c.tracks[static_cast<std::size_t>(leadRow)].notes.front().velocity;
            v = v == 33 ? 34 : 33;
            return okStatus();
        }));
        const auto edited = toJson(w.document()->comp()).dump();
        auto stale = w.acceptSelectionProposal();
        QVERIFY(!stale.ok());
        QCOMPARE(QString::fromStdString(stale.error().code), QString("selection.stale"));
        QVERIFY(!w.hasSelectionProposal());
        QCOMPARE(toJson(w.document()->comp()).dump(), edited);
        w.document()->undo();
        QVERIFY(!w.document()->comp().tracks[static_cast<std::size_t>(leadRow)].locked);
    }
    void variationsAndDashboard() {  // MG-114, MG-115
        QTemporaryDir d;
        MainWindow w(opts(d));
        evo::BatchConfig bc; bc.count = 3; bc.baseSeed = 4;
        auto cands = evo::generateBatch(shortSong(), bc, [](const Composition& c) { return analysis::compositeScore(analysis::computeMetrics(c), analysis::weightProfileFor("synthwave").value()).score; }).candidates;
        w.variations()->setCandidates(cands);
        QVERIFY(!w.variations()->compare(0, 1).empty());
        auto source = w.variations()->candidates()[1].comp;
        // MG-3576: these candidates were not made from the open (empty) song, so using one is refused.
        auto refused = w.variations()->useCandidate(1);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QString("variant.other_song"));
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(0));
        QVERIFY(!w.variations()->statusText().isEmpty());
        w.document()->setComposition(source, "open the candidate as a song");
        QCOMPARE(w.document()->comp().tracks.size(), source.tracks.size());
        QCOMPARE(w.variations()->candidates()[1].comp.tracks[0].notes, source.tracks[0].notes);  // source untouched
        settle();
        QVERIFY(w.quality()->playingText().contains("rests"));  // MG-3056: how the parts are played
        w.document()->undo();
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(0));
        settle();
        QCOMPARE(w.quality()->metricRows(), int(analysis::metricCatalog().size()));
        QVERIFY(w.quality()->playingText().isEmpty());
        QVERIFY(w.quality()->unknownWarnings() > 0);  // empty document: warnings, not zeros
        std::vector<evo::Candidate> pool = cands;
        auto notesBefore = pool[0].comp.tracks[0].notes;
        w.quality()->setCandidates(&pool);
        auto r1 = w.quality()->ranking();
        for (const auto& [k, v] : w.quality()->profile().weights) w.quality()->setWeight(k, 0.0);
        w.quality()->setWeight("rhythm.syncopation", 1.0);
        auto r2 = w.quality()->ranking();
        QCOMPARE(r1.size(), r2.size());
        QCOMPARE(pool[0].comp.tracks[0].notes, notesBefore);  // weights never alter notes
    }
    void jobsResponsiveCancelTimeoutRetry() {  // MG-116
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto docBefore = toJson(w.document()->comp()).dump();
        int ticks = 0;
        QTimer heartbeat;
        QObject::connect(&heartbeat, &QTimer::timeout, [&] { ++ticks; });
        heartbeat.start(10);
        int id = w.jobs()->start("busy", [](JobContext ctx) -> QString {
            for (int i = 0; i < 1000 && !ctx.cancel->load(); ++i) { ctx.progress->store(i / 10); QThread::msleep(5); }
            return QString();
        });
        // Event loop stays responsive while the job runs. Load-robust (chore C8, 2026-12-06): the heartbeat count is
        // awaited (bounded, 5 s) instead of sampled once after 150 ms, which a busy machine could miss; a loop blocked
        // by the job still never reaches 6 ticks.
        QTRY_VERIFY_WITH_TIMEOUT(ticks > 5, 5000);
        // Under machine load the worker may not have reached 10 iterations in 150 ms: wait (bounded) for its first
        // progress report instead of sampling once; the loop must still stay responsive meanwhile.
        QTRY_VERIFY_WITH_TIMEOUT(w.jobs()->progress(id) > 0, 5000);
        w.jobs()->cancel(id);
        QVERIFY(w.jobs()->waitFor(id, 5000));
        QCOMPARE(w.jobs()->state(id), QString("cancelled"));
        QCOMPARE(toJson(w.document()->comp()).dump(), docBefore);  // no corrupted state
        int t = w.jobs()->start("slow", [](JobContext ctx) -> QString { while (!ctx.cancel->load()) QThread::msleep(5); return QString(); }, 100);
        QVERIFY(w.jobs()->waitFor(t, 5000));
        QCOMPARE(w.jobs()->state(t), QString("timeout"));
        auto attempts = std::make_shared<std::atomic<int>>(0);
        int r = w.jobs()->start("flaky", [attempts](JobContext) -> QString { return ++*attempts < 2 ? QString("transient") : QString(); }, 0, 2);
        QVERIFY(w.jobs()->waitFor(r, 5000));
        QTRY_COMPARE(w.jobs()->state(r), QString("done"));
        QCOMPARE(attempts->load(), 2);
        int c = w.composeAsync(shortSong());
        QVERIFY(w.jobs()->waitFor(c, 30000));
        // Load-robust (chore C8): the result reaches the document through the event loop; wait for it (bounded).
        QTRY_VERIFY_WITH_TIMEOUT(!w.document()->comp().tracks.empty(), 10000);
    }
    void modelManagerNoNetworkAndGating() {  // MG-117
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* mm = w.models();
        QVERIFY(mm->engineCount() >= 118);  // baseline catalog; round 2 adds strategies
        // MG-138: no specialized neural adapters; the repository model manifest table was removed (owner 2026-12-03).
        QVERIFY(!mm->findChild<QTableWidget*>());
        for (auto* b : mm->findChildren<QAbstractButton*>()) QVERIFY2(!b->objectName().startsWith("connect_"), b->objectName().toUtf8().constData());
        mm->setEndpoint("https://api.example.com/v1");
        QVERIFY(mm->endpointStatus().startsWith("Rejected"));
        mm->setEndpoint("http://127.0.0.1:1234/v1");
        QVERIFY(mm->endpointStatus().contains("Not contacted"));
        QCOMPARE(w.findChildren<QNetworkAccessManager*>().size(), qsizetype(0));  // no network objects exist
        // MG-139: networking is off by default; the mode is an explicit, persisted user choice.
        QCOMPARE(int(mm->networkSettings().mode), int(qt::NetworkMode::Offline));
        QVERIFY(mm->findChild<QComboBox*>("networkMode"));
        QVERIFY(mm->llmGateReason().contains("no network mode was chosen yet"));  // MG-4436
        mm->setNetworkMode(qt::NetworkMode::Offline);
        QVERIFY(mm->llmGateReason().contains("networking is off"));
        mm->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(mm->llmGateReason().isEmpty());
        {
            ModelManager again(d.filePath("settings.ini"));
            QCOMPARE(int(again.networkSettings().mode), int(qt::NetworkMode::LocalOnly));
        }
        mm->addKnownProvider("api.anthropic.com");
        QCOMPARE(mm->networkSettings().allowlist.size(), std::size_t(1));
        QVERIFY(!mm->addCustomHost("http://plain.example", 80));  // remote hosts must be HTTPS
        QVERIFY(mm->addCustomHost("llm.example.org", 8443));
        // MG-139 FR-011: the same through the panel controls.
        auto* hostEdit = mm->findChild<QLineEdit*>("customProviderHost");
        auto* portBox = mm->findChild<QSpinBox*>("customProviderPort");
        auto* addHost = mm->findChild<QPushButton*>("addCustomProvider");
        QVERIFY(hostEdit && portBox && addHost);
        hostEdit->setText("10.0.0.5");  // private literal: refused
        addHost->click();
        QCOMPARE(mm->networkSettings().allowlist.size(), std::size_t(2));
        hostEdit->setText("second.example.org");
        portBox->setValue(443);
        addHost->click();
        QCOMPARE(mm->networkSettings().allowlist.size(), std::size_t(3));
        mm->removeAllowlistEntry(2);
        QCOMPARE(mm->networkSettings().allowlist.size(), std::size_t(2));
        mm->removeAllowlistEntry(0);
        QCOMPARE(mm->networkSettings().allowlist.size(), std::size_t(1));
        mm->setNetworkMode(qt::NetworkMode::Offline);
        QCOMPARE(w.findChildren<QNetworkAccessManager*>().size(), qsizetype(0));
    }
    void libraryPanelConfirmation() {  // MG-118
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(w.library());
        qt::LibraryDb db;
        QVERIFY(db.open(d.filePath("lib2.sqlite")).ok());
        for (int i = 0; i < 3; ++i) { qt::LibraryEntry e; e.id = QString("s%1").arg(i); e.title = QString("Song %1").arg(i); e.preset = "jazz"; e.path = "p"; QVERIFY(db.add(e).ok()); }
        LibraryPanel panel(&db);
        QCOMPARE(panel.rows(), 3);
        panel.search("Song 1");
        QCOMPARE(panel.rows(), 1);
        panel.toggleFavorite(0);
        qt::LibraryQuery fav; fav.favoritesOnly = true;
        QCOMPARE(db.search(fav).value().size(), std::size_t(1));
        panel.setConfirm([](const QString&) { return false; });
        QVERIFY(!panel.deleteSelected(0));
        QCOMPARE(db.count(), 3);
        panel.setConfirm([](const QString&) { return true; });
        QVERIFY(panel.deleteSelected(0));
        QCOMPARE(db.count(), 2);
    }
    void transportPreview() {  // MG-123 deployment gap: studio preview uses the MG-099 player and obeys mute
        QTemporaryDir d;
        MainWindow w(opts(d));
        gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:4"; r.seed = 4;
        w.document()->setComposition(gen::composeSong(r).value(), "compose");
        auto* play = w.findChild<QAction*>("actionPlay");
        auto* stop = w.findChild<QAction*>("actionStop");
        QVERIFY(play && stop);
        QCOMPARE(play->shortcut(), QKeySequence(Qt::Key_Space));
        play->trigger();
        QVERIFY(w.player()->isPlaying());
        QVERIFY(w.player()->duration() > 10.0);
        w.player()->seek(3.0);
        play->trigger();  // toggles to pause
        QVERIFY(!w.player()->isPlaying());
        QVERIFY(w.player()->position() >= 3.0);
        stop->trigger();
        QVERIFY(!w.player()->isPlaying());
        QCOMPARE(w.player()->position(), 0.0);
        auto c = w.document()->comp();
        for (auto& t : c.tracks) t.muted = true;
        w.document()->setComposition(c, "mute all");
        play->trigger();  // everything muted -> nothing to preview, refused with a message
        QVERIFY(!w.player()->isPlaying());
    }
    void transportOwnership() {  // MG-512: one transport; a new owner preempts the previous one, document untouched
        QTemporaryDir d;
        MainWindow w(opts(d));
        gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:4"; r.seed = 4;
        w.document()->setComposition(gen::composeSong(r).value(), "compose");
        const Composition before = w.document()->comp();
        const bool undoBefore = w.document()->canUndo();
        auto* t = w.transport();
        QSignalSpy pre(t, &qt::TransportService::preempted);
        QVERIFY(w.instrumentPreview()->preview());
        QCOMPARE(t->snapshot().owner, transport::TransportOwner::InstrumentPreview);
        QVERIFY(t->isPlaying());
        w.findChild<QAction*>("actionPlay")->trigger();  // main Play claims the song
        QCOMPARE(t->snapshot().owner, transport::TransportOwner::Song);
        QVERIFY(t->isPlaying());
        QCOMPARE(pre.count(), 1);
        QCOMPARE(pre.at(0).at(0).toInt(), int(transport::TransportOwner::InstrumentPreview));
        QVERIFY(w.statusBar()->currentMessage().contains("song"));
        QVERIFY(w.instrumentPreview()->statusText().contains("another source took over"));  // the preview was told
        w.instrumentPreview()->stop();  // not the owner: the song keeps playing
        QVERIFY(t->isPlaying());
        // pause, then Play resumes the same fresh song material without re-rendering
        w.findChild<QAction*>("actionPlay")->trigger();
        QCOMPARE(t->snapshot().state, transport::PlayState::Paused);
        const int renders = t->renderCount();
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(t->isPlaying());
        QCOMPARE(t->renderCount(), renders);
        // a document edit makes the song stale and stops it; the next Play renders the current song
        auto c = w.document()->comp();
        c.title = "edited";
        w.document()->setComposition(c, "edit");
        QVERIFY(!t->isPlaying());
        QVERIFY(t->snapshot().stale);
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(t->isPlaying());
        QCOMPARE(t->renderCount(), renders + 1);
        w.findChild<QAction*>("actionStop")->trigger();
        QCOMPARE(t->snapshot().state, transport::PlayState::Stopped);
        // FR-009: transport use never changed the document (only the explicit edit above did)
        QCOMPARE(w.document()->comp().tracks, before.tracks);
        QVERIFY(undoBefore || w.document()->canUndo());
    }
    void accessibilitySmoke() {  // MG-119
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        settle();
        CompositionWizard wz;
        int checked = 0;
        for (QWidget* root : std::initializer_list<QWidget*>{&w, &wz, w.extensionsDialog()}) {
            for (QWidget* c : root->findChildren<QWidget*>()) {
                bool interactive = qobject_cast<QAbstractButton*>(c) || qobject_cast<QLineEdit*>(c) || qobject_cast<QAbstractSpinBox*>(c) || qobject_cast<QComboBox*>(c) ||
                                   qobject_cast<QAbstractSlider*>(c) || qobject_cast<QPlainTextEdit*>(c) || c->objectName() == "timeline" || c->objectName() == "pianoRoll";
                if (!interactive || c->objectName().startsWith("qt_") || c->inherits("QScrollBar") || qobject_cast<QAbstractSpinBox*>(c->parentWidget()) || qobject_cast<QComboBox*>(c->parentWidget()) || !c->isVisibleTo(root) || c->parent()->inherits("QTabBar") || c->inherits("QDockWidgetTitleButton")) continue;
                QString name = c->accessibleName();
                if (auto* b = qobject_cast<QAbstractButton*>(c)) if (name.isEmpty()) name = b->text();
                QVERIFY2(!name.isEmpty(), (c->metaObject()->className() + QString(" ") + c->objectName()).toUtf8().constData());
                ++checked;
            }
        }
        QVERIFY(checked > 20);
        // MG-529: the spoken names (what Qt exposes to assistive technology) pass the accessible naming scan.
        for (QWidget* root : std::initializer_list<QWidget*>{&w, &wz, w.extensionsDialog()}) {
            QStringList defects;
            for (const auto& nd : namingDefects(root)) {
                // Deferred to the instrument-preview owner (concurrent playback work); tracked in test_accessible_naming.
                if (nd.rule == "label.hidden" && nd.path.startsWith("dock:instrumentPreviewDock/")) continue;
                defects << nd.rule + " " + nd.path + " '" + nd.name + "'";
            }
            QVERIFY2(defects.isEmpty(), qPrintable(defects.join("\n")));
        }
        int corners = 0;  // MG-142: Qt 6.8 leaves the table corner button unnamed unless the studio names it
        for (QAbstractButton* b : w.findChildren<QAbstractButton*>())
            if (b->inherits("QTableCornerButton")) { QVERIFY2(!b->accessibleName().isEmpty(), "unnamed table corner button"); ++corners; }
        QVERIFY(corners >= 1);
        QCOMPARE(w.timeline()->focusPolicy(), Qt::StrongFocus);
        QCOMPARE(w.pianoRoll()->focusPolicy(), Qt::StrongFocus);
        w.applyTheme("high-contrast");
        QCOMPARE(w.palette().color(QPalette::Base), QColor(Qt::black));
        w.setReducedMotion(true);
        QVERIFY(w.reducedMotion());
        QVERIFY(!w.isAnimated());
    }
    void sessionResilience() {  // MG-122
        QTemporaryDir d;
        auto o = opts(d);
        {
            MainWindow w(o);
            w.document()->setComposition(gen::composeSong(shortSong()).value(), "work");
            QVERIFY(w.document()->autosave().ok());
            // simulated crash: the window is destroyed without closeEvent
        }
        MainWindow w2(o);
        w2.setRecoveryDecider([] { return true; });
        QVERIFY(w2.checkRecovery());
        QVERIFY(!w2.document()->comp().tracks.empty());
        QFile bad(d.filePath("corrupt.mgproj"));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("{\"format\":\"midigenesis.project\"}\nnot json");
        bad.close();
        auto before = w2.document()->comp().tracks.size();
        QVERIFY(!w2.openProject(d.filePath("corrupt.mgproj")).ok());
        QCOMPARE(w2.document()->comp().tracks.size(), before);   // invalid project handled, document intact
        QVERIFY(w2.statusText().contains("Could not open"));
        w2.setCloseDecider([] { return 2; });
        QVERIFY(!w2.close());                                     // cancel keeps the window
        w2.setCloseDecider([] { return 1; });
        QVERIFY(w2.close());                                      // discard closes cleanly
        QVERIFY(!QFile::exists(o.journalPath));                   // journal cleared on clean shutdown
        QVERIFY(QFile::exists(d.filePath("library.sqlite")));
    }
    void startupOffersRecovery() {  // MG-122: the production startup helper offers recovery (not in smoke mode)
        QTemporaryDir d;
        auto o = opts(d);
        {
            MainWindow w(o);
            w.document()->setComposition(gen::composeSong(shortSong()).value(), "work");
            QVERIFY(w.document()->autosave().ok());
        }
        {
            auto smoke = MainWindow::launch(o, true);
            int asked = 0;
            smoke->setRecoveryDecider([&] { ++asked; return true; });
            QTest::qWait(50);
            QCOMPARE(asked, 0);                               // --smoke-test stays non-interactive
            QVERIFY(smoke->document()->comp().tracks.empty());
            QVERIFY(QFile::exists(o.journalPath));
        }
        auto w = MainWindow::launch(o, false);
        QVERIFY(w->isVisible());
        int asked = 0;
        w->setRecoveryDecider([&] { ++asked; return true; });
        QTRY_COMPARE(asked, 1);
        QVERIFY(!w->document()->comp().tracks.empty());      // restored from the journal
    }
    void makeVariationsAction() {  // MG-114: the Generate menu fills the browser from the core variation API
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* a = w.findChild<QAction*>("actionMakeVariations");
        QVERIFY(a);
        a->trigger();
        QCOMPARE(w.variations()->candidates().size(), std::size_t(0));  // empty document: nothing to vary
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        const auto before = toJson(w.document()->comp()).dump();
        a->trigger();
        QVERIFY(w.variations()->candidates().size() >= 2);
        QCOMPARE(toJson(w.document()->comp()).dump(), before);          // making variations never edits the document
        for (const auto& c : w.variations()->candidates()) QVERIFY(!c.lineage.empty());
        QVERIFY(w.variations()->useCandidate(0).ok());
        QVERIFY(toJson(w.document()->comp()).dump() != before);
        QVERIFY(w.document()->comp().metadata.count("lineage") == 0);    // MG-3576: only notes are taken
        w.document()->undo();
        QCOMPARE(toJson(w.document()->comp()).dump(), before);          // applying stays undoable
        // MG-3576: a hand edit after the variations were made makes them stale; the edit stays.
        a->trigger();
        QVERIFY(w.document()->apply("hand edit", [](Composition& c) {
            for (auto& t : c.tracks)
                if (!t.notes.empty()) {
                    t.notes.front().velocity = t.notes.front().velocity == 33 ? 34 : 33;
                    return okStatus();
                }
            return Status::fail("test.no_note", "no note to edit");
        }));
        const auto edited = toJson(w.document()->comp()).dump();
        auto stale = w.variations()->useCandidate(0);
        QVERIFY(!stale.ok());
        QCOMPARE(QString::fromStdString(stale.error().code), QString("variant.stale"));
        QCOMPARE(toJson(w.document()->comp()).dump(), edited);
    }
    void librarySaveExportAndOpen() {  // MG-118: save/export add or update a row; opening a row opens the project
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(w.library());
        QCOMPARE(w.library()->rows(), 0);
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        const QString proj = d.filePath("song.mgproj");
        QVERIFY(w.saveProjectAs(proj).ok());
        QCOMPARE(w.library()->rows(), 1);
        QCOMPARE(w.library()->pathAt(0), proj);
        w.findChild<QAction*>("actionSave")->trigger();  // document has a path: no dialog, same entry updated
        QCOMPARE(w.library()->rows(), 1);
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        QVERIFY(w.exportBundleTo(d.path(), "song_bundle", bo).ok());
        QCOMPARE(w.library()->rows(), 1);                 // export of a saved project updates its entry
        w.findChild<QAction*>("actionNew")->trigger();
        QVERIFY(w.document()->comp().tracks.empty());
        w.library()->openRow(0);
        QCOMPARE(w.document()->path(), proj);
        QVERIFY(!w.document()->comp().tracks.empty());
        w.findChild<QAction*>("actionNew")->trigger();   // an unsaved document's export is indexed by its bundle
        w.document()->setComposition(gen::composeSong(shortSong(8)).value(), "t2");
        QVERIFY(w.exportBundleTo(d.path(), "unsaved_bundle", bo).ok());
        QCOMPARE(w.library()->rows(), 2);
    }
    void exportProductionMidi() {  // MG-295: one accessible File action; defaults; project untouched
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* a = w.findChild<QAction*>("actionExportProductionMidi");
        QVERIFY(a);
        QVERIFY(!a->text().isEmpty());
        QVERIFY(!a->statusTip().isEmpty());
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        const auto before = toJson(w.document()->comp()).dump();
        QVERIFY(w.exportProductionMidiTo(d.path(), "prod").ok());
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        QVERIFY(QFileInfo::exists(d.filePath("prod/prod.mid")));
        QVERIFY(QFileInfo::exists(d.filePath("prod/stems.json")));
        QVERIFY(QFileInfo::exists(d.filePath("prod/daw_import_checklist.md")));
        QVERIFY(!w.exportProductionMidiTo(d.path(), "prod").ok());  // existing folder refused
    }
    void exportBundleReproducible() {  // MG-103/MG-106: the studio export carries the compose request
        QTemporaryDir d;
        MainWindow w(opts(d));
        int id = w.composeAsync(shortSong());
        QVERIFY(w.jobs()->waitFor(id, 30000));
        // Load-robust (chore C8): the result reaches the document through the event loop; wait for it (bounded).
        QTRY_VERIFY_WITH_TIMEOUT(w.document()->composeRequest().has_value(), 10000);
        QVERIFY(w.document()->comp().metadata.count("request"));    // persisted with the project like the CLI
        QVERIFY(w.saveProjectAs(d.filePath("r.mgproj")).ok());
        w.findChild<QAction*>("actionNew")->trigger();
        QVERIFY(!w.document()->composeRequest().has_value());
        QVERIFY(w.openProject(d.filePath("r.mgproj")).ok());
        QVERIFY(w.document()->composeRequest().has_value());        // survives save/load
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        QVERIFY(w.exportBundleTo(d.path(), "repro", bo).ok());
        auto text = readText(d.filePath("repro/generation_settings.json").toStdString());
        QVERIFY(text.ok());
        auto m = Json::parse(text.value());
        QVERIFY(m.ok());
        QVERIFY(m.value().contains("request"));
        auto r = exporter::reproduce(m.value(), m.value()["midiSha256"].asString());
        QVERIFY2(r.identical, r.reason.c_str());
        // MG-1533 (CAP-0178 AC-5, AC-6): the export report view has one row per export_report.json item, in the same order,
        // shown in the status bar's tool tip and accessible description; the register check's line is beside the success message.
        auto rep = readText(d.filePath("repro/export_report.json").toStdString());
        QVERIFY(rep.ok());
        auto rj = Json::parse(rep.value());
        QVERIFY(rj.ok());
        const auto& items = rj.value()["items"].asArray();
        QCOMPARE(w.exportReportView().size(), static_cast<qsizetype>(items.size()));
        for (qsizetype i = 0; i < w.exportReportView().size(); ++i)
            QVERIFY(w.exportReportView()[i].startsWith(QString::fromStdString(items[static_cast<std::size_t>(i)]["target"].asString() + " | " +
                                                                               items[static_cast<std::size_t>(i)]["kind"].asString() + " | ")));
        for (const auto& row : w.exportReportView()) QVERIFY(w.statusBar()->toolTip().contains(row));
        QCOMPARE(w.statusBar()->accessibleDescription(), w.statusBar()->toolTip());
        QVERIFY(w.statusBar()->currentMessage().contains("register check: "));
    }
    void localLlmGating() {  // MG-062..066: disabled by default; only a loopback endpoint is ever contacted
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            auto* test = w.findChild<QPushButton*>("testLlmConnection");
            QVERIFY(test);
            QVERIFY(!test->isEnabled());
            w.models()->setEndpoint("http://127.0.0.1:1234/v1");
            QVERIFY(!test->isEnabled());                      // configured, but networking is off by default
            QVERIFY(!w.models()->approvedLlm().has_value());
            CompositionWizard wz;
            w.configureWizard(wz);
            QVERIFY(wz.llmCheck());
            QVERIFY(!wz.llmCheck()->isEnabled());
            QCOMPARE(w.composeWithLocalLlm("ambient at 70 bpm", 3), -1);  // refused: no job, no network
            QCOMPARE(w.findChildren<QNetworkAccessManager*>().size(), qsizetype(0));
        }
        auto o = opts(d);
        MainWindow w(o);
        auto* test = w.findChild<QPushButton*>("testLlmConnection");
        QVERIFY(!test->isEnabled());                          // no endpoint configured yet
        w.models()->setEndpoint("https://api.example.com/v1");
        QVERIFY(!test->isEnabled());                          // never a remote endpoint
        FakeLlmServer fake(R"({"model":"fake-model","choices":[{"message":{"content":"this is not a plan"}}]})");
        w.models()->setEndpoint(fake.url());
        QVERIFY(!test->isEnabled());                          // MG-139: networking is off until the user selects a mode
        w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(test->isEnabled());
        QVERIFY(w.models()->approvedLlm().has_value());
        CompositionWizard wz;
        w.configureWizard(wz);
        QVERIFY(wz.llmCheck()->isEnabled());
        QString res = w.models()->testConnection();
        // MG-178: no built-in default model; nothing is sent until the user selects one.
        QVERIFY2(res.contains("compatible.model_missing"), qPrintable(res));
        QCOMPARE(fake.requests, 0);
        w.models()->setModelName("fake-model");
        res = w.models()->testConnection();
        QVERIFY2(res.contains("fake-model"), qPrintable(res));
        QVERIFY(fake.requests >= 1);
        int id = w.composeWithLocalLlm("ambient at 70 bpm in C major, 2 minutes", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        settle();
        QCOMPARE(w.jobs()->state(id), QString("done"));
        const auto& md = w.document()->comp().metadata;
        QVERIFY(md.count("planProvenance"));
        QCOMPARE(QString::fromStdString(md.at("planProvenance")), QString("algorithmic"));  // fake reply is not a plan
        QVERIFY(QString::fromStdString(md.at("planNote")).contains("fallback"));
        QVERIFY(fake.requests >= 2);
    }
    void extensionsDialogExplicitEnable() {  // MG-120: discovered, explicitly enabled, generates into the selection
        QTemporaryDir d;
        auto o = opts(d);
        o.extensionDir = d.filePath("extensions");
        QDir().mkpath(o.extensionDir + "/sample_extension");
        QVERIFY(QFile::copy(QString(MG_SAMPLE_EXTENSION), o.extensionDir + "/sample_extension/sample_extension.exe"));
        QVERIFY(QFile::copy(QString(MG_FIXTURE_DIR) + "/../../plugins/sample_extension/extension.json", o.extensionDir + "/sample_extension/extension.json"));
        QDir().mkpath(o.extensionDir + "/future_api");
        {
            QFile f(o.extensionDir + "/future_api/extension.json");
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({"schema":"midigenesis.extension","id":"future_api","name":"F","version":"1","apiVersion":2,"license":"MIT","capabilities":["generator"],"executable":"x.exe"})");
        }
        MainWindow w(o);
        QVERIFY(w.findChild<QAction*>("actionExtensions"));
        QVERIFY(w.findChild<QAction*>("actionGenerateExtension"));
        auto* dlg = w.extensionsDialog();
        QVERIFY(dlg);
        QCOMPARE(dlg->rows(), 2);
        const int sample = dlg->idAt(0) == "sample_extension" ? 0 : 1, bad = 1 - sample;
        QCOMPARE(dlg->idAt(sample), QString("sample_extension"));
        QVERIFY(dlg->problemAt(bad).contains("API"));
        QVERIFY(dlg->problemAt(sample).isEmpty());
        QVERIFY(!w.extensionHost().enabled("sample_extension"));    // nothing enabled automatically
        QVERIFY(!dlg->enableRow(bad).ok());
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        settle();
        StableId lead = 0;
        for (auto& t : w.document()->comp().tracks) if (t.role == TrackRole::Lead) lead = t.id;
        w.pianoRoll()->setTrack(lead);
        const Tick a = w.document()->comp().timeMap.barToTick(4), b = w.document()->comp().timeMap.barToTick(6);
        w.timeline()->setSelection(a, b);
        QVERIFY(!w.generateFromExtension("sample_extension").ok());  // not enabled -> refused
        QVERIFY(dlg->enableRow(sample).ok());
        QVERIFY(w.extensionHost().enabled("sample_extension"));
        const auto before = w.document()->comp();
        w.findChild<QAction*>("actionGenerateExtension")->trigger();  // the single enabled extension is used
        // MG-3575: a proposal beside the track's notes; nothing is written until accepted, nothing erased after.
        QVERIFY(w.hasSelectionProposal());
        QCOMPARE(toJson(w.document()->comp()).dump(), toJson(before).dump());
        auto* acceptButton = w.findChild<QPushButton*>("acceptSelectionProposal");
        QVERIFY(acceptButton && acceptButton->isVisibleTo(&w));
        acceptButton->click();
        QVERIFY(!w.hasSelectionProposal());
        const auto& after = w.document()->comp();
        for (const auto& t : before.tracks)
            for (const auto& n : t.notes) {
                bool kept = false;
                for (const auto& u : after.tracks)
                    if (u.id == t.id) kept = std::find(u.notes.begin(), u.notes.end(), n) != u.notes.end();
                QVERIFY(kept);
            }
        QVERIFY(toJson(after).dump() != toJson(before).dump());
        for (std::size_t i = 0; i < before.tracks.size(); ++i) {
            auto outside = [&](const Track& t) { std::vector<Note> v; for (auto& n : t.notes) if (t.id != lead || n.start < a || n.start >= b) v.push_back(n); return v; };
            QCOMPARE(outside(after.tracks[i]), outside(before.tracks[i]));
        }
        w.document()->undo();
        QCOMPARE(toJson(w.document()->comp()).dump(), toJson(before).dump());
        dlg->disableRow(sample);
        QVERIFY(!w.extensionHost().enabled("sample_extension"));
    }
};

MG_QTEST_MAIN(test_studio, TestStudio)
#include "test_studio.moc"
