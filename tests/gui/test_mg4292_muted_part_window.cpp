// MG-4292 (US1): the studio window names each muted part where it shows the export's result (offscreen, scratch
// folders, no provider). Song: Lead (2 notes), Pad (muted, 1 note).
//   bundle      File > Export bundle: the status bar message ends with the line of
//               specs/4292-mg-4292-muted-part-named-everywhere/contracts/muted-parts.md; with "Leave out muted tracks"
//               (bo.excludeMuted) the line says it is left out;
//   notation    MG-1529: the same message names a mistake in the notation of the score;
//   production  File > Export production MIDI: the same line at the end of its message;
//   planned     File > Export MIDI file: the same line; a 32-lane song split over files names its muted lane once;
//   unmuted     the same song with nothing muted: no message names a muted part;
//   bytes       every written .mid equals the one of the same song unmuted (the mute flag is not written into MIDI);
//   candidate   the candidate panel's result text names the muted part of the exported candidate;
//   guided      File > Guided export names it in its status text, as left out when "Leave out muted tracks" is ticked.
// Planted fault "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-window-silent.patch makes each check fail.
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include "candidate_decisions_panel.h"
#include "export_assistant_dialog.h"
#include "mainwindow.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/export/package.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kIn = QStringLiteral("track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there");
const QString kOut = QStringLiteral("track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)");
const QString kAny = QStringLiteral("is muted in the song");

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}

Composition twoParts(bool padMuted) {
    Composition c;
    c.title = "Muted parts";
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 2, 0.5, 0.5, false}};
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    lead.notes.push_back({c.allocateId(), 480, 480, 62, 90});
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    pad.channel = 1;
    pad.muted = padMuted;
    pad.notes.push_back({c.allocateId(), 0, 3840, 48, 80});
    c.tracks.push_back(lead);
    c.tracks.push_back(pad);
    return c;
}

// The planned export test's 32-lane song, lane 3 muted.
Composition lanes32MutedLane3() {
    Composition c;
    c.title = "Lanes";
    c.timeMap.setTempo(0, 120);
    std::vector<LaneSpec> specs;
    for (int k = 1; k <= 32; ++k)
        specs.push_back({k == 1 ? "Kit" : (k == 31 || k == 32 ? "Horn" : "Lane " + std::to_string(k)), k == 1 ? TrackRole::Drums : TrackRole::Other, k == 1 ? 0 : k});
    (void)declareLanes(c, specs);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (i == 5 || i == 19) continue;
        c.tracks[i].notes.push_back({c.allocateId(), 0, 240, i == 0 ? 36 : 40 + static_cast<int>(i), 90});
    }
    c.tracks[2].muted = true;
    return c;
}

QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

QString message(MainWindow& w) { return w.statusBar()->currentMessage(); }
}  // namespace

class TestMg4292MutedPartWindow : public QObject {
    Q_OBJECT
private slots:
    void bundle() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        QVERIFY(QDir(d.path()).mkpath("a") && QDir(d.path()).mkpath("b"));  // the same bundle name in two folders
        w.document()->setComposition(twoParts(true), "seed");
        QVERIFY2(w.exportBundleTo(d.filePath("a"), "song", bo).ok(), qPrintable(message(w)));
        QVERIFY2(message(w).endsWith(QStringLiteral("; ") + kIn), qPrintable(message(w)));
        QCOMPARE(message(w).count(kAny), 1);
        exporter::BundleOptions left = bo;
        left.excludeMuted = true;
        QVERIFY2(w.exportBundleTo(d.path(), "left", left).ok(), qPrintable(message(w)));
        QVERIFY2(message(w).endsWith(QStringLiteral("; ") + kOut), qPrintable(message(w)));
        w.document()->setComposition(twoParts(false), "seed");
        QVERIFY2(w.exportBundleTo(d.filePath("b"), "song", bo).ok(), qPrintable(message(w)));
        QVERIFY2(!message(w).contains(kAny), qPrintable(message(w)));
        const QByteArray muted = bytesOf(d.filePath("a/song/full_composition.mid"));
        QVERIFY(!muted.isEmpty());
        QCOMPARE(muted, bytesOf(d.filePath("b/song/full_composition.mid")));
    }

    // MG-1529: a mistake in the notation of the score. An E flat held from E flat major into E major keeps its name, where E major
    // has a D# (MG-5349); without the key change there is no mistake.
    void notation() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        Composition c = twoParts(false);
        c.tracks.pop_back();
        c.tracks[0].notes.resize(1);
        c.tracks[0].notes[0].pitch = 63;
        c.tracks[0].notes[0].duration = 3840;
        c.key = {3, "major"};
        c.keyChanges = {{1, {4, "major"}}};
        w.document()->setComposition(c, "seed");
        QVERIFY2(w.exportBundleTo(d.path(), "changes", bo).ok(), qPrintable(message(w)));
        QVERIFY2(message(w).contains(QStringLiteral("in the notation of the score, first: bar 2, part 1 \"Lead\": 1 note written as Eb instead of D#")), qPrintable(message(w)));
        c.keyChanges.clear();
        w.document()->setComposition(c, "seed");
        QVERIFY2(w.exportBundleTo(d.path(), "plain", bo).ok(), qPrintable(message(w)));
        QVERIFY2(!message(w).contains(QStringLiteral("in the notation of the score")), qPrintable(message(w)));
    }

    void production() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(QDir(d.path()).mkpath("a") && QDir(d.path()).mkpath("b"));
        w.document()->setComposition(twoParts(true), "seed");
        QVERIFY2(w.exportProductionMidiTo(d.filePath("a"), "song").ok(), qPrintable(message(w)));
        QVERIFY2(message(w).endsWith(QStringLiteral("; ") + kIn), qPrintable(message(w)));
        w.document()->setComposition(twoParts(false), "seed");
        QVERIFY2(w.exportProductionMidiTo(d.filePath("b"), "song").ok(), qPrintable(message(w)));
        QVERIFY2(!message(w).contains(kAny), qPrintable(message(w)));
        const QByteArray muted = bytesOf(d.filePath("a/song/song.mid"));
        QVERIFY(!muted.isEmpty());
        QCOMPARE(muted, bytesOf(d.filePath("b/song/song.mid")));
    }

    void planned() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(twoParts(true), "seed");
        QVERIFY2(w.exportPlannedMidiTo(d.filePath("muted.mid"), false).ok(), qPrintable(message(w)));
        QVERIFY2(message(w).endsWith(QStringLiteral("; ") + kIn), qPrintable(message(w)));
        w.document()->setComposition(twoParts(false), "seed");
        QVERIFY2(w.exportPlannedMidiTo(d.filePath("plain.mid"), false).ok(), qPrintable(message(w)));
        QVERIFY2(!message(w).contains(kAny), qPrintable(message(w)));
        QVERIFY(!bytesOf(d.filePath("muted.mid")).isEmpty());
        QCOMPARE(bytesOf(d.filePath("muted.mid")), bytesOf(d.filePath("plain.mid")));
        // Split over three files: the muted lane is named once, not once per file.
        w.document()->setComposition(lanes32MutedLane3(), "seed");
        QVERIFY2(w.exportPlannedMidiTo(d.filePath("lanes.mid"), true).ok(), qPrintable(message(w)));
        QCOMPARE(message(w).count(kAny), 1);
        QVERIFY2(message(w).endsWith(QStringLiteral("; track 3 'Lane 3' is muted in the song but is in the MIDI files with its 1 note, so it plays there")),
                 qPrintable(message(w)));
    }

    void guided() {
        QTemporaryDir d, out, out2, out3;
        MainWindow w(opts(d));
        w.document()->setComposition(twoParts(true), "seed");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        auto* box = dlg->findChild<QCheckBox*>("exportExcludeMuted");
        QVERIFY(box && !box->isChecked());
        QVERIFY(dlg->run().ok());
        QVERIFY2(dlg->planText().contains(kIn), qPrintable(dlg->planText()));
        QCOMPARE(dlg->planText().count(kAny), 1);
        box->setChecked(true);
        dlg->setFolder(out2.path());
        QVERIFY(dlg->run().ok());
        QVERIFY2(dlg->planText().contains(kOut), qPrintable(dlg->planText()));
        box->setChecked(false);
        w.document()->setComposition(twoParts(false), "seed");
        dlg->setFolder(out3.path());
        dlg->prepare();
        QVERIFY(dlg->run().ok());
        QVERIFY2(!dlg->planText().contains(kAny), qPrintable(dlg->planText()));
    }

    void candidate() {
        QTemporaryDir dir;
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "muted candidate").take();
        auto person = ws::DocumentBridge::attach(s).take();
        Composition c = twoParts(true);
        c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
        QVERIFY(person.edit(c, "seed").ok());
        const auto base = s.snapshot("main").value();
        orch::NotePatch p;
        p.add = {orch::NoteAdd{"Lead", 64, 2 * 1920 + 960, 240, 90}};
        const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("melody_specialist", 3, 6, {"Lead"}), p);
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        auto stored = orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                                   orch::CandidateProvenance{"melody_specialist", "pp_fake0123456789", "qwen-label", true}, base, r,
                                                   ws::UtcTime{1700000000000});
        QVERIFY(stored.ok());
        CandidateDecisionsPanel panel(s);
        panel.setExportFormats(true, false, false);
        panel.setExportFolder(dir.path());
        QCOMPARE(panel.candidateCount(), 1);
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setCurrentItem(
            panel.findChild<QTreeWidget*>("candidateDecisionsList")->topLevelItem(0));
        QVERIFY2(panel.exportSelected(), qPrintable(panel.statusText()));
        QVERIFY2(panel.detailText().contains(kIn), qPrintable(panel.detailText()));
        QCOMPARE(panel.detailText().count(kAny), 1);
    }
};

MG_QTEST_MAIN(test_mg4292_muted_part_window, TestMg4292MutedPartWindow)
#include "test_mg4292_muted_part_window.moc"
