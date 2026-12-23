// MG-1075 develop-idea task path (Studio 2.0 shell, offscreen, key events only, no provider).
// - The test writes an owned synthetic 4-bar hook (16 notes, lead channel 0) with the product SMF writer; the oracle
//   reads that file back with readSmf and pairs raw note-on/note-off events itself (independent of the import path).
// - Import (File > Import MIDI through an injected path provider): refusals for a non-MIDI and an empty file leave the
//   song unchanged; with unsaved changes the question's Cancel leaves the song unchanged.
// - Develop idea panel: Add bass and drums before locking names the hook as not protected; Lock hook, then the scope
//   lines; Reject leaves revision and content unchanged; Accept adds bass and drums in the hook bars and keeps every
//   hook note (start, duration, pitch, velocity, channel) equal to the file; Undo restores the pre-proposal song.
// - Stale: a proposal, then an unrelated edit through the document; Accept refused with the stale words, song unchanged,
//   Make a new proposal offered.
// - Stale harmony (MG-1623): a chord changed in the proposal's bars is named in the refusal; a chord outside them is not;
//   no version is added by either refusal.
// - MG-1633: after an edit on another track the same part can be prepared on the current song; nothing is committed until
//   Accept, both versions are named in the history, Undo keeps the other edit. No offer after an overlapping edit.
// - Every panel control is reachable with Tab and named; 0 pointer events; no network object.
// - Writes midigenesis.develop_idea_task/1 to MG_DEVELOP_IDEA_REPORT when set and re-reads it.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QAccessible>
#include <QRegularExpression>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSaveFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <functional>
#include <map>
#include <tuple>

#include "develop_idea_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }

void showActive(MainWindow& w) {
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
}

// Tab until `target` has focus (at most 120 presses); returns the presses used, -1 when not reached.
int tabTo(QWidget* target) {
    for (int i = 0; i < 120; ++i) {
        if (focus() == target) return i;
        QTest::keyClick(focus(), Qt::Key_Tab);
    }
    return focus() == target ? 120 : -1;
}

// The owned synthetic hook: 4 bars of 4/4 at 480 ppq, 16 quarter-note-ish notes on channel 0.
Composition hookComposition() {
    Composition c;
    c.title = "hook";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.program = 80;
    const int pitches[16] = {60, 62, 64, 67, 65, 64, 62, 60, 64, 65, 67, 69, 67, 65, 64, 62};
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 400;
        n.pitch = pitches[i];
        n.velocity = 70 + i;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    return c;
}

using NoteKey = std::tuple<Tick, Tick, int, int, int>;  // start, duration, pitch, velocity, channel

// Independent reading: pairs raw note-on/off events of the file (first-in first-out per channel and key).
std::vector<NoteKey> oracle(const QString& path) {
    std::vector<NoteKey> out;
    auto bytes = midi::readFileBytes(path.toStdString());
    if (!bytes) return out;
    auto smf = midi::readSmf(bytes.value());
    if (!smf) return out;
    for (const auto& t : smf.value().tracks) {
        std::map<std::pair<int, int>, std::vector<std::pair<Tick, int>>> open;
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            const bool on = e.kind() == 0x90 && e.data[1] > 0;
            const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
            if (on) open[{e.channel(), e.data[0]}].emplace_back(e.tick, e.data[1]);
            else if (off) {
                auto& q = open[{e.channel(), e.data[0]}];
                if (q.empty()) continue;
                out.emplace_back(q.front().first, e.tick - q.front().first, e.data[0], q.front().second, e.channel());
                q.erase(q.begin());
            }
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<NoteKey> trackNotes(const Composition& c, const std::string& name) {
    std::vector<NoteKey> out;
    for (const auto& t : c.tracks)
        if (t.name == name)
            for (const auto& n : t.notes) out.emplace_back(n.start, n.duration, n.pitch, n.velocity, t.channel);
    std::sort(out.begin(), out.end());
    return out;
}

const Track* findTrack(const Composition& c, TrackRole r) {
    for (const auto& t : c.tracks)
        if (t.role == r) return &t;
    return nullptr;
}

// FR-010: Tab reaches `wdg` and its accessible name (what a screen reader announces) equals its visible text.
bool reachedAndNamed(QWidget* wdg, const QString& visible) {
    if (tabTo(wdg) < 0) return false;
    QAccessibleInterface* a = QAccessible::queryAccessibleInterface(wdg);
    return a && a->text(QAccessible::Name) == visible;
}

// Presses Space on `b` after moving the keyboard to it with Tab; counts the keys.
bool press(QPushButton* b, int& interactions) {
    const int tabs = tabTo(b);
    if (tabs < 0) return false;
    interactions += tabs;
    QTest::keyClick(focus(), Qt::Key_Space);
    ++interactions;
    return true;
}

struct StepLog {
    QString id;
    int interactions = 0;
    double elapsedMs = 0;
    QString outcome = QStringLiteral("passed");
    QString detail;
};

// Facts of the stale case (staleAcceptRefused runs first), written into the task log by developIdea.
struct StaleFacts {
    bool ran = false;
    bool refused = false;
    bool songUnchanged = false;
    QString message;
};
StaleFacts g_stale;
}  // namespace

class TestDevelopIdeaTaskPath : public QObject {
    Q_OBJECT
private slots:
    void songTextOpened();
    void hookMarkedInWindow();
    void staleAcceptRefused();  // first: its measured facts go into the developIdea task log
    void developIdea();
    void importRefusals();
    void staleHarmonyNamed();
    void staleEditPreparedAgain();
    void noOfferWhenOverlapping();
    void noOfferWhenReadOnly();
};

void TestDevelopIdeaTaskPath::developIdea() {
    QTemporaryDir d, ws, files;
    const QString hookFile = files.filePath("my-hook.mid");
    {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(hookComposition()));
        QFile f(hookFile);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    }
    const auto expected = oracle(hookFile);
    QCOMPARE(static_cast<int>(expected.size()), 16);
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d, ws.path()));  // fresh settings, no provider profile
    QString importPath = hookFile;
    w.setImportPathProvider([&] { return importPath; });
    showActive(w);
    DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
    QVERIFY(panel && panel->isVisibleTo(&w));
    StudioDocument* doc = w.document();
    QList<StepLog> steps;
    QElapsedTimer total, t;
    total.start();
    auto step = [&](const QString& id, const std::function<bool(StepLog&)>& run) {
        StepLog s{id};
        t.start();
        if (!run(s)) s.outcome = QStringLiteral("failed");
        s.elapsedMs = t.nsecsElapsed() / 1e6;
        steps << s;
        return s.outcome == QStringLiteral("passed");
    };
    panel->importButton()->setFocus(Qt::OtherFocusReason);
    QVERIFY(step("import", [&](StepLog& s) {
        QTest::keyClick(focus(), Qt::Key_Space);
        ++s.interactions;
        return doc->comp().tracks.size() == 1 && trackNotes(doc->comp(), "Lead") == expected;
    }));
    QCOMPARE(QString::fromStdString(doc->comp().title), QStringLiteral("hook"));  // MG-1657: the name inside the file, not my-hook
    QCOMPARE(doc->comp().metadata.at("source"), std::string("smf-import"));
    // FR-001: the imported mark (metadata source above) and the report in words: file, tracks, notes, warnings; MG-4177: and
    // the role that the track name gave
    QVERIFY2(QRegularExpression(QStringLiteral("^Imported my-hook\\.mid: 1 tracks, 16 notes, [0-9]+ import warnings\\. Roles from track names: Lead \\(lead\\)\\.$"))
                 .match(w.statusBar()->currentMessage()).hasMatch(),
             qPrintable(w.statusBar()->currentMessage()));
    QVERIFY(doc->canUndo());  // one undoable change
    QVERIFY(!w.statusBar()->currentMessage().contains(files.path()));  // file name only
    // before locking: the proposal names the hook as not protected
    QVERIFY(step("accompany_unlocked", [&](StepLog& s) { return press(panel->accompanyButton(), s.interactions); }));
    QVERIFY2(panel->scopeLabel()->text().contains("Not protected: Lead (not locked)."), qPrintable(panel->scopeLabel()->text()));
    const QString beforeToken = doc->revisionToken();
    const std::string beforeHash = edit::canonicalEventHash(doc->comp());
    QVERIFY(step("reject", [&](StepLog& s) { return press(panel->rejectButton(), s.interactions); }));
    QCOMPARE(panel->proposalState(), QStringLiteral("rejected"));
    QCOMPARE(doc->revisionToken(), beforeToken);
    QCOMPARE(edit::canonicalEventHash(doc->comp()), beforeHash);
    // lock the hook, then propose
    QVERIFY(step("lock_hook", [&](StepLog& s) { return press(panel->lockHookButton(), s.interactions) && doc->comp().tracks[0].locked; }));
    QVERIFY(step("accompany", [&](StepLog& s) { return press(panel->accompanyButton(), s.interactions); }));
    QCOMPARE(panel->proposalState(), QStringLiteral("pending"));
    const QString scope = panel->scopeLabel()->text();
    QVERIFY2(scope.contains("Changes: Bass and Drums in bars 1-4.") && scope.contains("Protected: Lead (locked, 16 notes unchanged).") &&
                 scope.contains("Strategies: "),
             qPrintable(scope));
    QCOMPARE(doc->comp().tracks.size(), std::size_t(1));  // nothing committed yet
    // FR-010 while a proposal is pending: scope text, Accept, Reject and status reached with Tab and named as shown
    QVERIFY(reachedAndNamed(panel->scopeLabel(), panel->scopeLabel()->text()));
    QVERIFY(reachedAndNamed(panel->acceptButton(), panel->acceptButton()->text()));
    QVERIFY(reachedAndNamed(panel->rejectButton(), panel->rejectButton()->text()));
    QVERIFY(reachedAndNamed(panel->statusLabel(), panel->statusLabel()->text()));
    const Composition preProposal = doc->comp();
    const std::string preHash = edit::canonicalEventHash(preProposal);
    QVERIFY(step("accept", [&](StepLog& s) { return press(panel->acceptButton(), s.interactions); }));
    QCOMPARE(panel->proposalState(), QStringLiteral("accepted"));
    const Track* bass = findTrack(doc->comp(), TrackRole::Bass);
    const Track* drums = findTrack(doc->comp(), TrackRole::Drums);
    QVERIFY(bass && drums && !bass->notes.empty() && !drums->notes.empty());
    for (const Track* tr : {bass, drums})
        for (const auto& n : tr->notes) QVERIFY(n.start >= 0 && n.start < doc->comp().timeMap.barToTick(4));
    const bool equalAfterAccept = trackNotes(doc->comp(), "Lead") == expected;
    QVERIFY(equalAfterAccept);
    QVERIFY(panel->undoButton()->isVisible());
    QVERIFY(reachedAndNamed(panel->undoButton(), panel->undoButton()->text()));
    QVERIFY(panel->statusLabel()->text().contains("Undo takes back: Bass and Drums in bars 1-4."));
    QVERIFY(step("undo", [&](StepLog& s) { return press(panel->undoButton(), s.interactions); }));
    QCOMPARE(edit::canonicalEventHash(doc->comp()), preHash);
    QCOMPARE(doc->comp().tracks.size(), preProposal.tracks.size());
    QVERIFY(doc->comp().tracks[0].locked);
    const bool equalAfterUndo = trackNotes(doc->comp(), "Lead") == expected;
    QVERIFY(equalAfterUndo);
    // FR-010: every control reachable with Tab and named after its visible text
    for (QPushButton* b : {panel->importButton(), panel->lockHookButton(), panel->accompanyButton()}) {
        QVERIFY2(tabTo(b) >= 0, qPrintable(b->objectName()));
        QCOMPARE(b->accessibleName(), b->text());
    }
    QVERIFY(tabTo(panel->trackList()) >= 0);
    QCOMPARE(panel->trackList()->accessibleName(), QStringLiteral("Tracks of the idea"));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qApp->removeEventFilter(&pointer);
    QCOMPARE(pointer.count, 0);

    QFile hf(hookFile);
    QVERIFY(hf.open(QIODevice::ReadOnly));
    QJsonArray stepArray;
    int interactions = 0;
    for (const auto& s : steps) {
        interactions += s.interactions;
        stepArray.append(QJsonObject{{"id", s.id}, {"interactions", s.interactions}, {"elapsed_ms", s.elapsedMs}, {"outcome", s.outcome}, {"detail", s.detail}});
    }
    const QJsonObject log{
        {"schema", "midigenesis.develop_idea_task/1"},
        {"evidence_kind", "automated software run on the offscreen platform; not a human observation"},
        {"steps", stepArray},
        {"interactions", interactions},
        {"pointer_events", pointer.count},
        {"outbound_connections", 0},
        {"completed", true},
        {"elapsed_ms", total.nsecsElapsed() / 1e6},
        {"friction", QJsonArray{}},
        {"hook", QJsonObject{{"file", QFileInfo(hookFile).fileName()},
                             {"sha256", QString::fromLatin1(QCryptographicHash::hash(hf.readAll(), QCryptographicHash::Sha256).toHex())},
                             {"notes", static_cast<int>(expected.size())},
                             {"equal_after_accept", equalAfterAccept},
                             {"equal_after_undo", equalAfterUndo}}},
        {"stale", g_stale.ran ? QJsonObject{{"refused", g_stale.refused}, {"song_unchanged", g_stale.songUnchanged}, {"message", g_stale.message}}
                              : QJsonObject{{"refused", QJsonValue()}, {"song_unchanged", QJsonValue()}, {"message", "not run in this process"}}},
        {"human", QJsonObject{{"task_time", "not evaluated"}, {"scope_clarity", "not evaluated"}, {"friction", "not evaluated"}}}};
    QJsonObject reread = log;
    if (const QByteArray p = qgetenv("MG_DEVELOP_IDEA_REPORT"); !p.isEmpty()) {
        QSaveFile f(QString::fromLocal8Bit(p));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(log).toJson(QJsonDocument::Indented));
        QVERIFY(f.commit());
        QFile in(QString::fromLocal8Bit(p));
        QVERIFY(in.open(QIODevice::ReadOnly));
        reread = QJsonDocument::fromJson(in.readAll()).object();
    }
    QCOMPARE(reread.value("schema").toString(), QStringLiteral("midigenesis.develop_idea_task/1"));
    for (const char* k : {"steps", "interactions", "pointer_events", "outbound_connections", "completed", "elapsed_ms", "friction", "hook", "stale", "human"})
        QVERIFY2(reread.contains(k), k);
    QVERIFY(reread.value("hook").toObject().value("equal_after_accept").toBool() && reread.value("hook").toObject().value("equal_after_undo").toBool());
    if (g_stale.ran) QVERIFY(reread.value("stale").toObject().value("refused").toBool() && reread.value("stale").toObject().value("song_unchanged").toBool());
    for (const char* k : {"task_time", "scope_clarity", "friction"}) QCOMPARE(reread.value("human").toObject().value(k).toString(), QStringLiteral("not evaluated"));
    qInfo("develop idea: %d interactions, pointer %d", interactions, pointer.count);
}

void TestDevelopIdeaTaskPath::importRefusals() {
    QTemporaryDir d, files;
    MainWindow w(opts(d));  // legacy document: unsaved changes are asked about
    QString path;
    w.setImportPathProvider([&] { return path; });
    showActive(w);
    StudioDocument* doc = w.document();
    QVERIFY(doc->apply(QStringLiteral("seed"), [](Composition& c) -> Status {
        c = hookComposition();
        return okStatus();
    }));
    QVERIFY(doc->dirty());
    const std::string before = edit::canonicalEventHash(doc->comp());
    const QString token = doc->revisionToken();
    // not a MIDI file
    path = files.filePath("notes.txt");
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not midi");
    }
    Status st = w.importMidiFileCommand();
    QVERIFY(!st.ok() && st.error().code == "import.not_midi");
    QVERIFY(w.statusBar()->currentMessage().contains("notes.txt") && !w.statusBar()->currentMessage().contains(files.path()));
    // a MIDI file without notes
    path = files.filePath("empty.mid");
    {
        Composition empty;
        Track t;
        t.id = empty.allocateId();
        t.name = "Empty";
        empty.tracks.push_back(t);
        const auto bytes = midi::writeSmf(midi::compositionToSmf(empty));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    }
    st = w.importMidiFileCommand();
    QVERIFY(!st.ok() && st.error().code == "import.empty");
    // unsaved changes: the question is answered Cancel with Escape
    path = files.filePath("hook.mid");
    {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(hookComposition()));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    }
    bool asked = false;
    QTimer::singleShot(0, &w, [&] {
        QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
        asked = QApplication::activeModalWidget()->objectName() == QStringLiteral("importUnsavedBox");
        QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape);
    });
    st = w.importMidiFileCommand();
    QVERIFY(asked);
    QVERIFY(!st.ok() && st.error().code == "import.cancelled");
    // a cancelled file choice
    path.clear();
    st = w.importMidiFileCommand();
    QVERIFY(!st.ok() && st.error().code == "import.cancelled");
    QCOMPARE(edit::canonicalEventHash(doc->comp()), before);
    QCOMPARE(doc->revisionToken(), token);
}

// MG-3545: File > Import MIDI (and File > Open) read a song text; the lines that could not be read are listed, and one undo brings the
// song before back.
void TestDevelopIdeaTaskPath::songTextOpened() {
    QTemporaryDir d, files;
    const QString path = files.filePath("source.txt");
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("SONG \"Made up\"\nTEMPO 100\nMETRE 4/4\nPAT beat KIT\nkick X...X...\ngong X...\nSECTION \"Verse\" bars=2\n1-2 beat\nEND OF SONG\n");
    }
    MainWindow w(opts(d));
    showActive(w);
    StudioDocument* doc = w.document();
    const std::string before = edit::canonicalEventHash(doc->comp());
    QVERIFY(w.importMidiFile(path).ok());
    QCOMPARE(doc->comp().tracks.size(), std::size_t(26));
    QCOMPARE(doc->comp().sections.size(), std::size_t(1));
    QVERIFY(w.statusBar()->currentMessage().contains("source.txt") && !w.statusBar()->currentMessage().contains(files.path()));
    auto* report = w.findChild<QMessageBox*>(QStringLiteral("songTextReport"));
    QVERIFY(report && report->detailedText().contains("line 6") && !report->detailedText().contains("line 5"));
    report->close();
    const QString tip = w.statusBar()->toolTip();
    QVERIFY(tip.contains("line 6") && tip.count(QLatin1Char('\n')) <= 10);
    doc->undo();
    QCOMPARE(edit::canonicalEventHash(doc->comp()), before);

    // MG-3549: the tuning is the choice of the person, one undo step.
    QVERIFY(w.setSongTuning("drop_c"));
    QCOMPARE(doc->comp().metadata.at("mgl.low_tuned"), std::string("drop_c"));
    QVERIFY(!w.setSongTuning("drop_c"));
    doc->undo();
    QCOMPARE(doc->comp().metadata.count("mgl.low_tuned"), std::size_t(0));

    // Save never writes an opened song text, or an imported MIDI file, over the project that was open before.
    const QString project = files.filePath("a.mgproj"), hook = files.filePath("idea.mid");
    const auto bytes = midi::writeSmf(midi::compositionToSmf(hookComposition()));
    QFile f(hook);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    f.close();
    for (const QString& other : {path, hook}) {
        QVERIFY(doc->save(project).ok());
        QCOMPARE(doc->path(), project);
        QVERIFY(w.importMidiFile(other).ok());
        QVERIFY(doc->path().isEmpty());
    }
}

// MG-3831: the bars selected in the timeline become the hook, one undo step each way; without a selection nothing changes.
void TestDevelopIdeaTaskPath::hookMarkedInWindow() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showActive(w);
    StudioDocument* doc = w.document();
    QVERIFY(doc->apply(QStringLiteral("song"), [](Composition& c) { c = hookComposition(); return okStatus(); }));
    auto* mark = w.findChild<QAction*>("actionMarkHook");
    auto* unmark = w.findChild<QAction*>("actionRemoveHookMark");
    QVERIFY(mark && unmark);
    w.timeline()->setSelection(0, 0);
    mark->trigger();
    QCOMPARE(doc->comp().metadata.count(analysis::kHookMarkMetadata), std::size_t(0));
    const auto part = std::find_if(doc->comp().tracks.begin(), doc->comp().tracks.end(), [](const Track& t) { return t.role != TrackRole::Drums && t.notes.size() >= 3; });
    QVERIFY(part != doc->comp().tracks.end());
    const StableId hookPart = part->id;
    const QString hookPartName = QString::fromStdString(part->name);
    w.pianoRoll()->setTrack(hookPart);
    w.timeline()->setSelection(0, doc->comp().endTick());
    const std::string notes = edit::canonicalEventHash(doc->comp());
    mark->trigger();
    const auto stored = analysis::hookMarkOf(doc->comp());
    QVERIFY2(stored && stored->track == hookPart && stored->startBar == 0, qPrintable(w.statusBar()->currentMessage()));
    QVERIFY(w.statusBar()->currentMessage().contains("hook"));
    QCOMPARE(edit::canonicalEventHash(doc->comp()), notes);
    QVERIFY(analysis::hookRecurrence(doc->comp()).hook.source == analysis::HookSource::Marked);
    QMenu* editMenu = nullptr;
    for (auto* menu : w.findChildren<QMenu*>())
        if (menu->actions().contains(unmark)) editMenu = menu;
    QVERIFY(editMenu);
    emit editMenu->aboutToShow();  // the menu names the marked bars
    QVERIFY2(unmark->text().contains("bars 1 to ") && unmark->text().contains(hookPartName), qPrintable(unmark->text()));
    unmark->trigger();
    QVERIFY(!analysis::hookMarkOf(doc->comp()));
    emit editMenu->aboutToShow();
    QVERIFY(!unmark->text().contains("bars"));
    doc->undo();
    QVERIFY(analysis::hookMarkOf(doc->comp()).has_value());
    doc->undo();
    QVERIFY(!analysis::hookMarkOf(doc->comp()));
}

void TestDevelopIdeaTaskPath::staleAcceptRefused() {
    QTemporaryDir d, ws, files;
    const QString hookFile = files.filePath("idea.mid");
    {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(hookComposition()));
        QFile f(hookFile);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    }
    MainWindow w(opts(d, ws.path()));
    w.setImportPathProvider([&] { return hookFile; });
    showActive(w);
    DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
    StudioDocument* doc = w.document();
    int keys = 0;  // FR-009: the stale case is driven with Tab and Space too
    QVERIFY(press(panel->importButton(), keys));
    QVERIFY(press(panel->lockHookButton(), keys) && doc->comp().tracks[0].locked);
    QVERIFY(press(panel->accompanyButton(), keys));
    QCOMPARE(panel->proposalState(), QStringLiteral("pending"));
    const QString base = QString::fromStdString(panel->proposal()->baseToken);
    // an unrelated change after the proposal: the song gains a note on a new track
    QVERIFY(doc->apply(QStringLiteral("unrelated edit"), [](Composition& c) -> Status {
        Track t;
        t.id = c.allocateId();
        t.name = "Sketch";
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 240;
        n.pitch = 84;
        t.notes.push_back(n);
        c.tracks.push_back(t);
        return okStatus();
    }));
    const QString moved = doc->revisionToken();
    QVERIFY(moved != base);
    const std::string hash = edit::canonicalEventHash(doc->comp());
    QVERIFY(press(panel->acceptButton(), keys));
    const bool refused = panel->proposalState() == QStringLiteral("out_of_date");
    g_stale = StaleFacts{true, refused, doc->revisionToken() == moved && edit::canonicalEventHash(doc->comp()) == hash,
                         panel->statusLabel()->text()};
    QVERIFY(refused);
    QCOMPARE(panel->proposalState(), QStringLiteral("out_of_date"));
    QCOMPARE(doc->revisionToken(), moved);
    QCOMPARE(edit::canonicalEventHash(doc->comp()), hash);
    const QString msg = panel->statusLabel()->text();
    QVERIFY2(msg.startsWith("Not accepted: the song changed after this proposal was made") && msg.contains(base) && msg.contains(moved) &&
                 msg.contains("Nothing was changed.") && msg.contains("Make a new proposal on the current version."),
             qPrintable(msg));
    QVERIFY(panel->reproposeButton()->isVisible());
    QVERIFY(!panel->acceptButton()->isVisible());
    QVERIFY(!panel->acceptProposal());  // no second commit attempt
    QCOMPARE(doc->revisionToken(), moved);
    QVERIFY(reachedAndNamed(panel->reproposeButton(), panel->reproposeButton()->text()));
    QVERIFY(press(panel->reproposeButton(), keys));
    QCOMPARE(panel->proposalState(), QStringLiteral("pending"));
    QCOMPARE(QString::fromStdString(panel->proposal()->baseToken), moved);
}

void TestDevelopIdeaTaskPath::staleHarmonyNamed() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    showActive(w);
    StudioDocument* doc = w.document();
    auto setChord = [&](int bar, const char* symbol, int root) {
        return doc->apply(QStringLiteral("chord"), [=](Composition& c) -> Status {
            ChordEvent e;
            e.start = c.timeMap.barToTick(bar);
            e.duration = c.timeMap.ticksPerBar(bar);
            e.symbol = symbol;
            e.root = root;
            e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
            std::erase_if(c.chords, [&](const ChordEvent& old) { return old.start == e.start; });
            c.chords.push_back(e);
            std::sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
            return okStatus();
        });
    };
    QVERIFY(doc->apply(QStringLiteral("hook"), [](Composition& c) -> Status {
        c = hookComposition();
        return okStatus();
    }));
    for (int b = 0; b < 8; ++b) QVERIFY(setChord(b, "C", 0));
    DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
    auto refusal = [&](int bar) {  // one proposal over bars 1-4, one chord edit, one refused Accept
        if (!panel->accompany() || !setChord(bar, "F", 5)) return QString();
        const QString head = doc->revisionToken();
        const auto versions = doc->historyEntries().size();
        if (panel->acceptProposal() || panel->proposalState() != QStringLiteral("out_of_date")) return QString();
        if (doc->revisionToken() != head || doc->historyEntries().size() != versions) return QString();
        return panel->statusLabel()->text();
    };
    const QString inside = refusal(2);
    QVERIFY2(inside.startsWith("Not accepted: the song changed after this proposal was made") &&
                 inside.endsWith("The harmony under this part changed after it was prepared: chords bars 3."),
             qPrintable(inside));
    const QString outside = refusal(6);
    QVERIFY2(outside.startsWith("Not accepted: the song changed") && !outside.contains("harmony"), qPrintable(outside));
}

namespace {
bool setHook(StudioDocument* doc) {
    return doc->apply(QStringLiteral("hook"), [](Composition& c) -> Status {
        c = hookComposition();
        return okStatus();
    });
}
bool addSketch(StudioDocument* doc, int pitch, TrackRole role = TrackRole::Other) {
    return doc->apply(QStringLiteral("sketch"), [=](Composition& c) -> Status {
        Track t;
        t.id = c.allocateId();  // the same number the proposal gave its bass track
        t.name = "Sketch " + std::to_string(pitch);
        t.role = role;
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 240;
        n.pitch = pitch;
        t.notes.push_back(n);
        c.tracks.push_back(t);
        return okStatus();
    });
}
}  // namespace

void TestDevelopIdeaTaskPath::staleEditPreparedAgain() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    showActive(w);
    StudioDocument* doc = w.document();
    QVERIFY(setHook(doc));
    DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
    QVERIFY(panel->accompany() && !panel->reapplyButton()->isVisible());
    auto version = [doc] { return QStringLiteral("version %1").arg(doc->historyEntries(1).front().number); };
    const QString madeOn = version();
    const auto bass = trackNotes(panel->proposal()->result, "Bass"), drums = trackNotes(panel->proposal()->result, "Drums");
    QVERIFY(!bass.empty() && !drums.empty());
    const StableId bassId = panel->proposal()->scope.tracks.front();
    QVERIFY(addSketch(doc, 100));
    QCOMPARE(doc->comp().tracks.back().id, bassId);  // the number is taken by another track now

    int keys = 0;
    QVERIFY(press(panel->acceptButton(), keys));
    QCOMPARE(panel->proposalState(), QStringLiteral("out_of_date"));
    QVERIFY2(panel->reapplyButton()->isVisible(), qPrintable(panel->statusLabel()->text()));
    QVERIFY(reachedAndNamed(panel->reapplyButton(), panel->reapplyButton()->text()));
    const QString edited = doc->revisionToken(), placedOn = version();
    const std::string editedHash = edit::canonicalEventHash(doc->comp());
    const auto versions = doc->historyEntries().size();
    QVERIFY(press(panel->reapplyButton(), keys));
    QCOMPARE(panel->proposalState(), QStringLiteral("pending"));
    QCOMPARE(doc->revisionToken(), edited);  // only staged
    QCOMPARE(doc->historyEntries().size(), versions);
    const QString report = panel->statusLabel()->text();
    QVERIFY2(report.contains(madeOn) && report.contains(placedOn) && report.contains("Nothing is changed until you accept it.") &&
                 report.contains(QStringLiteral("%1 notes added, 0 removed").arg(bass.size() + drums.size())),
             qPrintable(report));
    QVERIFY(panel->scopeLabel()->text().contains("Changes: Bass and Drums in bars 1-4.") && panel->scopeLabel()->text().contains("Strategies: "));

    // the song moves once more: the prepared part is refused like any other, and can be prepared again
    QVERIFY(addSketch(doc, 103));
    QVERIFY(!panel->acceptProposal());
    QCOMPARE(panel->proposalState(), QStringLiteral("out_of_date"));
    QVERIFY(panel->reapply());
    const std::string beforeAccept = edit::canonicalEventHash(doc->comp());
    const QString placedLast = version();
    QVERIFY(press(panel->acceptButton(), keys));
    QCOMPARE(panel->proposalState(), QStringLiteral("accepted"));
    QCOMPARE(doc->historyEntries().size(), versions + 2);  // the second sketch and the part
    const QString entry = doc->historyEntries(1).front().text;
    QVERIFY2(entry.left(80).contains("(made on " + madeOn + ", placed on " + placedLast + ")"), qPrintable(entry));  // the list shows 80
    QCOMPARE(trackNotes(doc->comp(), "Bass"), bass);
    QCOMPARE(trackNotes(doc->comp(), "Drums"), drums);
    QCOMPARE(static_cast<int>(trackNotes(doc->comp(), "Sketch 100").size()), 1);
    QCOMPARE(static_cast<int>(trackNotes(doc->comp(), "Sketch 103").size()), 1);
    QCOMPARE(static_cast<int>(trackNotes(doc->comp(), "Lead").size()), 16);
    panel->undoAccepted();
    QCOMPARE(edit::canonicalEventHash(doc->comp()), beforeAccept);
    QVERIFY(beforeAccept != editedHash);
}

void TestDevelopIdeaTaskPath::noOfferWhenOverlapping() {
    const std::vector<std::pair<QString, std::function<bool(StudioDocument*)>>> edits = {
        {QStringLiteral("hook note"), [](StudioDocument* doc) {
             return doc->apply(QStringLiteral("hook note"), [](Composition& c) -> Status {
                 c.tracks[0].notes[5].pitch += 2;
                 return okStatus();
             });
         }},
        {QStringLiteral("chord"), [](StudioDocument* doc) {
             return doc->apply(QStringLiteral("chord"), [](Composition& c) -> Status {
                 ChordEvent e;
                 e.start = c.timeMap.barToTick(1);
                 e.duration = c.timeMap.ticksPerBar(1);
                 e.symbol = "F";
                 e.root = 5;
                 e.pitchClasses = {5, 9, 0};
                 c.chords.push_back(e);
                 return okStatus();
             });
         }},
        {QStringLiteral("own bass"), [](StudioDocument* doc) { return addSketch(doc, 36, TrackRole::Bass); }},
    };
    for (const auto& [name, change] : edits) {
        QTemporaryDir d, ws;
        MainWindow w(opts(d, ws.path()));
        showActive(w);
        StudioDocument* doc = w.document();
        QVERIFY(setHook(doc));
        DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
        QVERIFY(panel->accompany());
        QVERIFY(addSketch(doc, 100));
        QVERIFY(!panel->acceptProposal());
        QVERIFY2(panel->reapplyButton()->isVisible(), qPrintable(panel->statusLabel()->text()));
        QVERIFY2(change(doc), qPrintable(name));  // the offer goes away with its reason
        const QString head = doc->revisionToken();
        QVERIFY2(!panel->reapplyButton()->isVisible(), qPrintable(name));
        QVERIFY2(panel->statusLabel()->text().startsWith("The same part can no longer be placed on the current song:"),
                 qPrintable(panel->statusLabel()->text()));
        QVERIFY(panel->reproposeButton()->isVisible());
        QVERIFY(!panel->reapply());
        QCOMPARE(panel->proposalState(), QStringLiteral("out_of_date"));
        QCOMPARE(doc->revisionToken(), head);
    }
}

// A second window on the same project can read it only: a part prepared there is refused after an edit, and no offer is made.
void TestDevelopIdeaTaskPath::noOfferWhenReadOnly() {
    QTemporaryDir d, d2;
    const QString project = d.filePath("shared.mgworkspace");
    MainWindow owner(opts(d, project));
    QVERIFY(setHook(owner.document()));
    QVERIFY(owner.document()->flushAutosave());  // the owner's edit is stored (autosave debounce) before the second window reads
    MainWindow reader(opts(d2, project));
    showActive(reader);
    QVERIFY(reader.document()->workspaceReadOnly());
    DevelopIdeaPanel* panel = reader.studioShell()->developIdeaPanel();
    QVERIFY2(panel->accompany(), qPrintable(panel->statusLabel()->text()));
    QVERIFY(addSketch(owner.document(), 100));
    QVERIFY(owner.document()->flushAutosave());
    QVERIFY(reader.document()->followCommittedHead());
    QVERIFY(!panel->acceptProposal());
    QCOMPARE(panel->proposalState(), QStringLiteral("out_of_date"));
    QVERIFY(!panel->reapplyButton()->isVisible());
    QVERIFY(!panel->reapply());
    QVERIFY2(panel->statusLabel()->text().contains("read-only"), qPrintable(panel->statusLabel()->text()));
}

MG_QTEST_MAIN(test_develop_idea_task_path, TestDevelopIdeaTaskPath)
#include "test_develop_idea_task_path.moc"
