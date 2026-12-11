// MG-1074 first-song task path audit (Studio 2.0 shell, offscreen, key events only).
// - recordSurface: with MG1074_RECORD_SURFACE=<path> set, writes the Professional surface list (every named QAction,
//   every QDockWidget and every "objectName<TAB>shortcut" pair) to <path>; otherwise skipped. The committed list was
//   recorded before any MG-1074 product change.
// - professionalSurfaceKept (SC-003): the current Professional surface contains every recorded line.
// - pageAndMenuRoutes (FR-001..004, FR-008, FR-009, SC-001, SC-002, SC-004): the first song is described, created and
//   exported from the Compose page (page key, folder from an injected provider), then the same song is exported through
//   File > Export production MIDI (access keys); both files are byte-identical, parse as SMF and carry the song's notes;
//   page interactions <= menu interactions; song, revision and locks unchanged; 0 pointer events; no network object.
//   Writes the midigenesis.first_song_task/1 log to MG_FIRST_SONG_REPORT when set and re-reads it.
// - exportRefusals: cancelled folder, existing destination (repeat export) and missing folder write nothing; export is
//   hidden before a song exists and refused while a job runs.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkAccessManager>

#include <tuple>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <map>

#include "document.h"
#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/shell/levels.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;
using mg::shell::Level;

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

// The Professional surface: sorted, unique lines "action\t<name>", "dock\t<name>" and "shortcut\t<name>\t<key>".
QStringList professionalSurface(MainWindow& w) {
    QStringList lines;
    for (QAction* a : w.findChildren<QAction*>()) {
        if (a->objectName().isEmpty() || a->objectName().startsWith(QStringLiteral("_q_"))) continue;  // Qt-internal actions
        lines << QStringLiteral("action\t%1").arg(a->objectName());
        for (const QKeySequence& k : a->shortcuts())
            if (!k.isEmpty()) lines << QStringLiteral("shortcut\t%1\t%2").arg(a->objectName(), k.toString(QKeySequence::PortableText));
    }
    for (QDockWidget* dk : w.findChildren<QDockWidget*>())
        if (!dk->objectName().isEmpty()) lines << QStringLiteral("dock\t%1").arg(dk->objectName());
    lines.removeDuplicates();
    std::sort(lines.begin(), lines.end());
    return lines;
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
            case QEvent::TabletPress:
            case QEvent::TabletRelease:
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
            case QEvent::NonClientAreaMouseButtonPress:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
#ifndef Q_OS_MACOS  // MAC-R8-005: only the non-macOS case below calls it
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
#endif

bool waitFor(const std::function<bool()>& f, int ms) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}

void showActive(MainWindow& w) {
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
}

// One step of a route: interactions counted, time measured, outcome recorded.
struct Step {
    QString id;
    int interactions = 0;
    double elapsedMs = 0;
    QString outcome = QStringLiteral("passed");
    QString detail;
};
struct Route {
    QString id;
    QList<Step> steps;
    int pointer = 0;
    bool completed = false;
    double elapsedMs = 0;
    QStringList friction;
    int interactions() const {
        int n = 0;
        for (const auto& s : steps) n += s.interactions;
        return n;
    }
};

// Counts key presses into the current step.
struct Keys {
    Step* step = nullptr;
    void click(Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) {
        QTest::keyClick(focus(), k, m);
        if (step) ++step->interactions;
    }
};

QJsonObject routeJson(const Route& r) {
    QJsonArray steps;
    for (const auto& s : r.steps)
        steps.append(QJsonObject{{"id", s.id}, {"interactions", s.interactions}, {"elapsed_ms", s.elapsedMs}, {"outcome", s.outcome}, {"detail", s.detail}});
    QJsonArray friction;
    for (const auto& f : r.friction) friction.append(f);
    return QJsonObject{{"id", r.id}, {"interactions", r.interactions()}, {"pointer_events", r.pointer}, {"outbound_connections", 0},
                       {"steps", steps}, {"completed", r.completed}, {"elapsed_ms", r.elapsedMs}, {"friction", friction}};
}

// The (pitch, onset, duration, channel) multiset of every note, sorted; used to compare the song with the parsed file
// (FR-009).
using NoteKey = std::tuple<int, Tick, Tick, int>;
std::vector<NoteKey> noteKeys(const Composition& c) {
    std::vector<NoteKey> v;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) v.emplace_back(n.pitch, n.start, n.duration, t.channel);
    std::sort(v.begin(), v.end());
    return v;
}

// Every lock in the song (track, note and chord), as one comparable string (FR-002: export changes no lock).
QString lockState(const Composition& c) {
    QString out;
    for (const auto& t : c.tracks) {
        out += t.locked ? QLatin1Char('T') : QLatin1Char('t');
        for (const auto& n : t.notes) out += n.locked ? QLatin1Char('N') : QLatin1Char('n');
        out += QLatin1Char('|');
    }
    for (const auto& ch : c.chords) out += ch.locked ? QLatin1Char('C') : QLatin1Char('c');
    return out;
}

// Every file under `root` as "relative path<TAB>size<TAB>sha256" (sorted): a byte-level listing.
QStringList listing(const QString& root) {
    QStringList out;
    QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        QFile f(p);
        QByteArray hash;
        if (f.open(QIODevice::ReadOnly)) hash = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
        out << QStringLiteral("%1\t%2\t%3").arg(QDir(root).relativeFilePath(p)).arg(QFileInfo(p).size()).arg(QString::fromLatin1(hash));
    }
    out.sort();
    return out;
}

QString songFileOf(const QString& parent, MainWindow& w) {
    const QString stem = QString::fromStdString(exporter::safeFileName(w.document()->comp().title));
    return QDir(parent).filePath(stem + QLatin1Char('/') + stem + QStringLiteral(".mid"));
}

#ifndef Q_OS_MACOS
// Opens File > Export production MIDI with access keys (Alt+F, then M); counts every key sent. Linux offscreen may only
// highlight the menu title on Alt+F; Down then opens it, as on a desktop menu bar (the MG-527 test helper's rule).
bool fileExportProductionByKeys(MainWindow& w, Step& step) {
    QTest::keyClick(w.menuBar(), Qt::Key_F, Qt::AltModifier);
    ++step.interactions;
    settle();
    if (!QApplication::activePopupWidget() && w.menuBar()->activeAction()) {
        QTest::keyClick(w.menuBar(), Qt::Key_Down);
        ++step.interactions;
        settle();
    }
    QWidget* popup = QApplication::activePopupWidget();
    if (!popup) return false;
    QTest::keyClick(popup, Qt::Key_M);
    ++step.interactions;
    settle();
    return !QApplication::activePopupWidget();
}
#endif
}  // namespace

class TestFirstSongTaskPath : public QObject {
    Q_OBJECT
private slots:
    void recordSurface();
    void professionalSurfaceKept();
    void pageAndMenuRoutes();
    void exportRefusals();
};

void TestFirstSongTaskPath::recordSurface() {
    const QByteArray target = qgetenv("MG1074_RECORD_SURFACE");
    if (target.isEmpty()) QSKIP("recording mode only (MG1074_RECORD_SURFACE unset)");
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.studioShell()->setLevel(Level::Professional));
    const QStringList lines = professionalSurface(w);
    QVERIFY(lines.size() > 50);
    QSaveFile f(QString::fromLocal8Bit(target));
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
    f.write(lines.join('\n').toUtf8() + '\n');
    QVERIFY(f.commit());
    qInfo("recorded %lld surface lines", static_cast<long long>(lines.size()));
}

void TestFirstSongTaskPath::professionalSurfaceKept() {
    QFile f(QStringLiteral(MG_MG1074_FIXTURES "/professional_surface_before.txt"));
    QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
    QStringList before = QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts);
    for (auto& l : before) l = l.trimmed();
    QVERIFY(before.size() > 50);
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.studioShell()->setLevel(Level::Professional));
    const QStringList now = professionalSurface(w);
    QStringList missing;
    for (const auto& l : before)
        if (!now.contains(l)) missing << l;
    QVERIFY2(missing.isEmpty(), qPrintable("removed from the Professional surface: " + missing.join(", ")));
    qInfo("professional surface: %lld recorded lines kept, %lld now", static_cast<long long>(before.size()), static_cast<long long>(now.size()));
}

void TestFirstSongTaskPath::pageAndMenuRoutes() {
    QTemporaryDir d, ws, out;
    const QString pageDir = out.filePath("page"), menuDir = out.filePath("menu");
    QVERIFY(QDir().mkpath(pageDir) && QDir().mkpath(menuDir));
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d, ws.path()));  // fresh settings, no provider profile, no prior project
    int pageAsks = 0, windowAsks = 0;
    w.setExportFolderProvider([&] { ++windowAsks; return menuDir; });
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    p->setExportFolderProvider([&] { ++pageAsks; return pageDir; });
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Compose);
    QVERIFY(!p->exportButton()->isVisible());  // no song yet: no export offered

    Route page{QStringLiteral("page")};
    QElapsedTimer total;
    total.start();
    Keys keys;
    auto begin = [&](Route& r, const QString& id) -> Step& {
        r.steps.append(Step{id});
        keys.step = &r.steps.last();
        return r.steps.last();
    };
    QElapsedTimer t;
    // describe: typing the description counts as one interaction
    {
        Step& s = begin(page, QStringLiteral("describe"));
        t.start();
        QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
        QTest::keyClicks(focus(), "calm piano in c, about one minute");
        s.interactions = 1;
        s.elapsedMs = t.nsecsElapsed() / 1e6;
    }
    // create: Ctrl+Enter, then wait at most 120 s for the job (waiting is not an interaction)
    {
        Step& s = begin(page, QStringLiteral("create"));
        t.start();
        keys.click(Qt::Key_Return, Qt::ControlModifier);
        const bool done = waitFor([&] { return p->flow().state() != FlowState::Creating; }, 120000);
        s.elapsedMs = t.nsecsElapsed() / 1e6;
        if (!done || p->flow().state() != FlowState::Created) {
            s.outcome = QStringLiteral("failed");
            s.detail = done ? QString::fromStdString(p->flow().statusText()) : QStringLiteral("job did not end within 120 s");
        }
    }
    QCOMPARE(p->flow().state(), FlowState::Created);
    QVERIFY(p->flow().exportAvailable());
    QVERIFY(p->exportButton()->isVisible());
    QVERIFY(!w.transport()->isPlaying());  // never played: listening is optional
    if (!focus()) page.friction << QStringLiteral("focus_lost");
    const QString revision = w.document()->committedRevisionToken();
    const int noteCount = static_cast<int>(noteKeys(w.document()->comp()).size());
    QVERIFY(noteCount > 0);
    const QString locksBefore = lockState(w.document()->comp());
    const std::uint64_t selectionBefore = w.studioShell()->selection().serial();
    // export: the page key from the description (the guide names it)
    {
        Step& s = begin(page, QStringLiteral("export"));
        t.start();
        const KeyBinding* b = w.keyActionMap()->find(QStringLiteral("compose.export"));
        QVERIFY(b && !b->key.isEmpty());
        QVERIFY2(p->keyboardGuideLabel()->text().contains(b->key.toString(QKeySequence::NativeText)), qPrintable(p->keyboardGuideLabel()->text()));
        QVERIFY(p->keyboardGuideLabel()->text().contains(QStringLiteral("Tab to Export MIDI")));
        QTest::keySequence(focus(), b->key);
        ++s.interactions;
        s.elapsedMs = t.nsecsElapsed() / 1e6;
    }
    page.elapsedMs = total.nsecsElapsed() / 1e6;
    const QString pageFile = songFileOf(pageDir, w);
    page.completed = QFile::exists(pageFile);
    QVERIFY2(page.completed, qPrintable(p->exportStateLabel()->text()));
    QCOMPARE(pageAsks, 1);
    QCOMPARE(windowAsks, 0);
    QVERIFY2(p->exportStateLabel()->text() == QStringLiteral("Exported %1 to the folder you chose.").arg(QFileInfo(pageFile).fileName()),
             qPrintable(p->exportStateLabel()->text()));
    QVERIFY(!p->exportStateLabel()->text().contains(QDir::separator()) && !p->exportStateLabel()->text().contains('/'));
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Compose);  // never left Compose
    QCOMPARE(w.document()->committedRevisionToken(), revision);         // export changes nothing in the song
    QCOMPARE(static_cast<int>(noteKeys(w.document()->comp()).size()), noteCount);
    QCOMPARE(lockState(w.document()->comp()), locksBefore);                // FR-002: no lock changed
    QCOMPARE(w.studioShell()->selection().serial(), selectionBefore);       // FR-002: selection untouched

    // the replaced route: the same song through File > Export production MIDI (describe and create are shared)
    Route menu{QStringLiteral("menu")};
    menu.steps.append(page.steps[0]);
    menu.steps.append(page.steps[1]);
    bool menuMeasured = false;
#ifndef Q_OS_MACOS
    {
        Step& s = begin(menu, QStringLiteral("export"));
        t.start();
        QVERIFY(fileExportProductionByKeys(w, s));
        s.elapsedMs = t.nsecsElapsed() / 1e6;
        menuMeasured = true;
    }
    QCOMPARE(windowAsks, 1);
    const QString menuFile = songFileOf(menuDir, w);
    menu.completed = QFile::exists(menuFile);
    QVERIFY(menu.completed);
    QFile a(pageFile), b(menuFile);
    QVERIFY(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
    QCOMPARE(a.readAll(), b.readAll());  // the page writes exactly what the menu command writes
    QCOMPARE(listing(pageDir).size(), listing(menuDir).size());
#else
    menu.steps.append(Step{QStringLiteral("export"), 0, 0, QStringLiteral("not_run"), QStringLiteral("macOS menus have no access keys")});
#endif
    for (auto& s : menu.steps) menu.elapsedMs += s.elapsedMs;
    // FR-009: the exported song parses as a standard MIDI file whose notes are the song's notes
    auto bytes = midi::readFileBytes(pageFile.toStdString());
    QVERIFY(bytes.ok());
    auto smf = midi::readSmf(bytes.value());
    QVERIFY(smf.ok());
    midi::ImportReport rep;
    auto parsed = midi::smfToComposition(smf.value(), rep);
    QVERIFY(parsed.ok());
    // The song's notes as the standard SMF export (version 3, same-key overlaps resolved) writes them, read back the same
    // way: the exported file carries exactly these notes.
    std::vector<NoteKey> expectedNotes;
    {
        auto again = midi::readSmf(midi::writeSmf(midi::compositionToSmf(w.document()->comp(), midi::SmfExportVersion::V3)));
        QVERIFY(again.ok());
        midi::ImportReport rep2;
        auto c2 = midi::smfToComposition(again.value(), rep2);
        QVERIFY(c2.ok());
        expectedNotes = noteKeys(c2.value());
    }
    const bool notesMatch = !expectedNotes.empty() && noteKeys(parsed.value()) == expectedNotes;
    if (!notesMatch)
        qWarning("notes: file %zu, expected %zu, song %zu", noteKeys(parsed.value()).size(), expectedNotes.size(), noteKeys(w.document()->comp()).size());
    QVERIFY(notesMatch);
    // SC-002: the page route needs no more interactions than the menu route it replaces
    if (menuMeasured) QVERIFY2(page.interactions() <= menu.interactions(), qPrintable(QStringLiteral("page %1 > menu %2").arg(page.interactions()).arg(menu.interactions())));
    // task_paths.json: the simple_compose counts are the ones measured here
    {
        QFile tf(QStringLiteral(MG_MG1074_FIXTURES "/task_paths.json"));
        QVERIFY(tf.open(QIODevice::ReadOnly));
        const QJsonObject paths = QJsonDocument::fromJson(tf.readAll()).object().value("paths").toObject();
        const QJsonObject sc = paths.value("simple_compose").toObject();
        QCOMPARE(sc.value("after").toInt(), page.interactions());
#ifdef Q_OS_WIN
        if (menuMeasured) QCOMPARE(sc.value("before").toInt(), menu.interactions());  // Linux offscreen adds a Down press
#endif
        for (const char* id : {"start_screen", "quick_start_wizard", "simple_compose", "level_switch"}) {
            const QJsonObject o = paths.value(id).toObject();
            QVERIFY2(o.contains("before") && o.contains("after") && o.value("after").toInt() <= o.value("before").toInt(), id);
        }
    }
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qApp->removeEventFilter(&pointer);
    page.pointer = menu.pointer = pointer.count;
    QCOMPARE(pointer.count, 0);

    // FR-008 / SC-004: the task log
    QFile song(pageFile);
    QVERIFY(song.open(QIODevice::ReadOnly));
    const QByteArray songBytes = song.readAll();
    const QJsonObject log{
        {"schema", "midigenesis.first_song_task/1"},
        {"evidence_kind", "automated software run on the offscreen platform; not a human observation"},
        {"routes", QJsonArray{routeJson(page), routeJson(menu)}},
        {"export", QJsonObject{{"file", QFileInfo(pageFile).fileName()},
                               {"sha256", QString::fromLatin1(QCryptographicHash::hash(songBytes, QCryptographicHash::Sha256).toHex())},
                               {"notes", static_cast<int>(noteKeys(parsed.value()).size())},
                               {"parsed", true},
                               {"notes_match_song", notesMatch}}},
        {"human", QJsonObject{{"task_time", "not evaluated"}, {"confusion", "not evaluated"}, {"friction", "not evaluated"}}}};
    const QByteArray reportPath = qgetenv("MG_FIRST_SONG_REPORT");
    QJsonObject reread = log;
    if (!reportPath.isEmpty()) {
        QSaveFile rf(QString::fromLocal8Bit(reportPath));
        QVERIFY(rf.open(QIODevice::WriteOnly));
        rf.write(QJsonDocument(log).toJson(QJsonDocument::Indented));
        QVERIFY(rf.commit());
        QFile in(QString::fromLocal8Bit(reportPath));
        QVERIFY(in.open(QIODevice::ReadOnly));
        reread = QJsonDocument::fromJson(in.readAll()).object();
    }
    QCOMPARE(reread.value("schema").toString(), QStringLiteral("midigenesis.first_song_task/1"));
    QCOMPARE(reread.value("routes").toArray().size(), 2);
    for (const auto& rv : reread.value("routes").toArray()) {
        const QJsonObject r = rv.toObject();
        for (const char* k : {"id", "interactions", "pointer_events", "outbound_connections", "steps", "completed", "elapsed_ms", "friction"})
            QVERIFY2(r.contains(k), k);
        QCOMPARE(r.value("pointer_events").toInt(), 0);
        QCOMPARE(r.value("outbound_connections").toInt(), 0);
        for (const auto& sv : r.value("steps").toArray())
            for (const char* k : {"id", "interactions", "elapsed_ms", "outcome", "detail"}) QVERIFY2(sv.toObject().contains(k), k);
    }
    const QJsonObject ex = reread.value("export").toObject();
    QVERIFY(ex.value("file").toString().endsWith(".mid") && ex.value("sha256").toString().size() == 64 && ex.value("notes").toInt() == noteCount &&
            ex.value("parsed").toBool() && ex.value("notes_match_song").toBool());
    for (const char* k : {"task_time", "confusion", "friction"}) QCOMPARE(reread.value("human").toObject().value(k).toString(), QStringLiteral("not evaluated"));
    qInfo("first song: page %d interactions (%.0f ms), menu %d interactions, %d notes, pointer %d", page.interactions(), page.elapsedMs,
          menu.interactions(), noteCount, pointer.count);
}

void TestFirstSongTaskPath::exportRefusals() {
    QTemporaryDir d, out;
    MainWindow w(opts(d));
    QString answer;
    int asks = 0;
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    p->setExportFolderProvider([&] { ++asks; return answer; });
    QVERIFY(!p->exportMidi());  // no song: refused, nothing asked
    QCOMPARE(asks, 0);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QTest::keyClicks(focus(), "bright pop in g major");
    QTest::keyClick(focus(), Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(p->flow().state(), FlowState::Creating);
    QVERIFY(!p->exportButton()->isVisible());
    QVERIFY(!p->exportMidi());  // refused while the job runs; the job is not touched
    QCOMPARE(asks, 0);
    QCOMPARE(p->flow().state(), FlowState::Creating);
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }, 120000));
    const QString revision = w.document()->revisionToken();
    const bool dirty = w.document()->dirty();
    // cancelled folder choice: nothing written
    answer.clear();
    QVERIFY(!p->exportMidi());
    QCOMPARE(p->exportStateLabel()->text(), QStringLiteral("Export cancelled; nothing was written."));
    QVERIFY(listing(out.path()).isEmpty());
    // missing folder: the writer's refusal, nothing written
    answer = out.filePath("no-such-folder");
    QVERIFY(!p->exportMidi());
    // MG-1077: the recovery catalogue's cause and action (folder name only)
    QCOMPARE(p->exportStateLabel()->text(), QStringLiteral("The folder no-such-folder does not exist. Choose an existing folder."));
    QVERIFY(!QDir(answer).exists());
    // first export, then a repeat into the same folder: refused, files byte-identical
    answer = out.path();
    QVERIFY(p->exportMidi());
    const QStringList first = listing(out.path());
    QVERIFY(!first.isEmpty());
    QVERIFY(!p->exportMidi());
    QVERIFY2(p->exportStateLabel()->text().endsWith(QStringLiteral("is already there, so nothing was replaced. Choose another folder or name.")),
             qPrintable(p->exportStateLabel()->text()));
    QCOMPARE(listing(out.path()), first);
    QCOMPARE(asks, 4);
    QCOMPARE(w.document()->revisionToken(), revision);
    QCOMPARE(w.document()->dirty(), dirty);
    // cancelled job: no export offered
    QTest::keyClick(p->promptEdit(), Qt::Key_Return, Qt::ControlModifier);
    if (p->flow().state() == FlowState::Creating) {
        p->cancelJob();
        QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }, 120000));
        if (p->flow().state() == FlowState::Cancelled) QVERIFY(!p->exportButton()->isVisible());
    }
}

MG_QTEST_MAIN(test_first_song_task_path, TestFirstSongTaskPath)
#include "test_first_song_task_path.moc"
