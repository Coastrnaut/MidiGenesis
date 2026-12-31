// MG-5266 (specs/5266-mg-5266-waiting-edit-proposals): a proposal is made on the song WITH the edit that still waits to be stored.
// Asking for the song's version stores the waiting edit, and the song shown is then another object. Two commands kept the
// old one (repaired by e314ebe710 and 971ef4f776). Each case edits a note and starts the command at once:
//   1. Generate into selected track (extension): the extension works from the lowest note of the track, and that is the edited one.
//   2. Answer motif: the answer is the changed motif, 5 semitones up.
// Offscreen, no provider, no network. No event is handled between edit and command, so the program's timer can't store first.
#include <QAction>
#include <QDir>
#include <QFile>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>
#include <algorithm>
#include <memory>
#include <vector>

#include "develop_idea_panel.h"
#include "editors.h"
#include "mg1564_window.h"
#include "mg_test_main.h"
#include "midigenesis/generators/edit.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;
using mg1564::addNote;
using mg1564::addTrack;

namespace {
// A window that shows `song` in a song folder and holds every later edit back from storing.
struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;

    Rig() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        const QString sample = o.extensionDir + "/sample_extension";
        QDir().mkpath(sample);
        (void)QFile::copy(QString(MG_SAMPLE_EXTENSION), sample + "/sample_extension.exe");
        (void)QFile::copy(QString(MG_FIXTURE_DIR) + "/../../plugins/sample_extension/extension.json", sample + "/extension.json");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
    }
    StudioDocument& doc() const { return *w->document(); }
    const Track& track() const { return doc().comp().tracks.at(0); }
    bool open(const Composition& song) {
        if (!doc().attachWorkspace(dir.filePath("song")).ok() || !doc().loadSong(song, QStringLiteral("fixture")).ok()) return false;
        doc().setOffThreadStoreAllowed(false);  // stored on this thread, as when a command needs the version
        ws::AutosaveOptions later;
        later.debounceMs = ws::kMaxAutosaveDebounceMs;
        if (!doc().setAutosaveOptions(later).ok()) return false;
        QCoreApplication::processEvents();
        return doc().attached() && !doc().hasPendingEdits();
    }
    // The person's edit: the first note gets another pitch. True when it is shown and still waits.
    bool editFirstNote(int pitch) {
        return doc().apply(QStringLiteral("Move note"), [pitch](Composition& c) { c.tracks[0].notes[0].pitch = pitch; return okStatus(); }) &&
               doc().hasPendingEdits() && track().notes.at(0).pitch == pitch;
    }
};

bool has(const Track& t, Tick start, int pitch) {
    return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start == start && n.pitch == pitch; });
}
std::vector<int> pitchesFrom(const Track& t, Tick from) {
    std::vector<int> out;
    for (const auto& n : t.notes)
        if (n.start >= from) out.push_back(n.pitch);
    std::sort(out.begin(), out.end());
    return out;
}
}  // namespace

class TestMg5266WaitingEditProposals : public QObject {
    Q_OBJECT
private slots:
    void extensionWorksOnTheWaitingEdit() {
        Composition song;
        song.timeMap.setTempo(0, 120);
        Track& bass = addTrack(song, "Bass", TrackRole::Bass);
        for (int n = 0; n < 8; ++n) addNote(song, bass, Tick(n) * 480, 400, 45 + n % 4);
        Rig r;
        QVERIFY(r.open(song));
        const StableId id = r.track().id;
        r.w->pianoRoll()->setTrack(id);
        (void)r.w->studioShell()->rollEditor()->setActiveTrack(id);
        r.w->timeline()->setSelection(0, r.doc().comp().timeMap.barToTick(2));
        auto* dialog = r.w->extensionsDialog();
        for (int i = 0; i < dialog->rows(); ++i)
            if (dialog->idAt(i) == "sample_extension") QVERIFY(dialog->enableRow(i).ok());
        auto* command = r.w->findChild<QAction*>("actionGenerateExtension");
        QVERIFY(command);
        command->trigger();  // once before the edit: the extension's program is running now and answers at once
        QVERIFY(r.w->hasSelectionProposal());
        r.w->discardSelectionProposal();

        QVERIFY(r.editFirstNote(40));
        command->trigger();
        QVERIFY(!r.doc().hasPendingEdits());
        QVERIFY(r.w->hasSelectionProposal());
        QCOMPARE(r.w->selectionProposalTrack(), id);
        QVERIFY(has(r.track(), 0, 40));
        const auto accepted = r.w->acceptSelectionProposal();  // refused when it was made on another version
        QVERIFY2(accepted.ok(), accepted.ok() ? "" : accepted.error().message.c_str());
        QVERIFY(has(r.track(), 0, 40));     // the edit
        QVERIFY(has(r.track(), 480, 46));   // the person's other notes
        QVERIFY(has(r.track(), 240, 42));   // the extension's second note: the lowest note, 40, and 2
        QVERIFY(!has(r.track(), 240, 47));  // that would be the one from before the edit: 45 and 2
    }

    void answerFollowsTheWaitingEdit() {
        Composition song;
        song.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
        Track& lead = addTrack(song, "Lead", TrackRole::Lead);
        for (int i = 0; i < 3; ++i) addNote(song, lead, Tick(i) * 480, 480, std::vector<int>{60, 65, 71}[std::size_t(i)]);
        Rig r;
        QVERIFY(r.open(song));
        DevelopIdeaPanel* panel = r.w->studioShell()->developIdeaPanel();
        QVERIFY(panel);
        for (const auto& [name, value] : std::vector<std::pair<const char*, int>>{
                 {"developAnswerFrom", 1}, {"developAnswerTo", 1}, {"developAnswerAt", 3}, {"developAnswerInterval", 5}}) {
            auto* box = panel->findChild<QSpinBox*>(name);
            QVERIFY2(box, name);
            box->setValue(value);
        }
        auto* answer = panel->findChild<QPushButton*>("developAnswer");
        QVERIFY(answer && answer->isEnabled());

        QVERIFY(r.editFirstNote(62));
        answer->click();
        QVERIFY(!r.doc().hasPendingEdits());
        QVERIFY2(panel->proposalState() == QStringLiteral("pending"), qPrintable(panel->statusLabel()->text()));
        QVERIFY(panel->proposal());
        QCOMPARE(QString::fromStdString(panel->proposal()->baseToken), r.doc().revisionToken());
        QCOMPARE(panel->proposal()->base.tracks.at(0).notes.at(0).pitch, 62);
        QVERIFY(panel->acceptProposal());
        QVERIFY(has(r.track(), 0, 62));
        QCOMPARE(pitchesFrom(r.track(), 1920), (std::vector<int>{67, 70, 76}));  // before the edit it would be 65, 70, 76
    }
};

MG_QTEST_MAIN(test_mg5266_waiting_edit_proposals, TestMg5266WaitingEditProposals)
#include "test_mg5266_waiting_edit_proposals.moc"
