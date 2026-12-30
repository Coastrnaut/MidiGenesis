// MG-4428: a person edits a model's kept candidate and applies it in the studio window (offscreen, the person's way). The
// roll shows the notes they changed as theirs and the untouched ones as the model's; the export and the history name the
// model (specs/4428-mg-4428-edited-candidate-marks). The candidate of a stand-in model is planted in the song folder; no
// provider, no network. Slots:
//   ac01 windowEditHasTwoAuthors: Edit as child, a key press in the roll, Keep as child, Apply; a new window; undo.
//   ac01 redoAndDiscardKeepTheMarks: Edit > Undo and Redo; the tab's Undo, Discard, the applied version restored.
//   ac02 fileEditHasTwoAuthors: `candidate export`, a changed file, `candidate edit`, Apply in the window.
//   ac03 exportAndHistoryNameModel: `studio export --ai-provenance` and `studio revision show`.
//   ac04 offlineVariantStaysPersons: the same edit of an offline engine's candidate names no model.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "candidate_edit_window.h"
#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "pianoroll_raster.h"
#include "studio_core.h"
#include "studio_shell.h"
#include "ws_cli.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr Tick kBegin = 1920, kEnd = 3840;  // bars 2-3 of a song with one note on each beat
constexpr const char* kModel = "Stand-In-Model";

Composition song() {
    Composition c;
    c.title = "two authors";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int beat = 0; beat < 16; ++beat) t.notes.push_back({c.allocateId(), beat * 480, 200, 64 + beat % 5, 90});
    c.tracks = {t};
    return c;
}

// The song in `folder` with one kept candidate: the four notes of the bar from tick 1920 raised a tone and one added.
std::optional<std::string> plantSong(const QString& folder, orch::CandidateSource source, bool named) {
    {
        StudioDocument doc;
        if (!doc.attachWorkspace(folder).ok()) return std::nullopt;
        doc.setComposition(song(), "seed");
        if (!doc.shutdown().ok()) return std::nullopt;
    }
    auto store = ws::sqliteStoreOpener()((folder + "/" + ws::kDatabaseFileName).toStdString(), false);
    if (!store.ok()) return std::nullopt;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return std::nullopt;
    const auto head = svc->snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= kBegin && n.start < kEnd) n.pitch += 2;
    r.tracks[0].notes.push_back({r.allocateId(), 2160, 200, 76, 80});
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = kBegin;
    s.end = kEnd;
    auto p = edit::makeScopedProposal(base, head.token.str(), r, s);
    if (!p.ok()) return std::nullopt;
    auto flow = orch::CandidateFlow::open(svc.value(), "main");
    if (!flow.ok()) return std::nullopt;
    edit::CandidateDetails d;
    d.tool = "planted.section_edit";
    if (named) d.parameters["provider"] = kModel;
    auto id = flow->keep(p.value(), d, source);
    if (!id.ok()) return std::nullopt;
    return id.value();
}

MainWindow::Options options(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = folder;
    return o;
}

CandidateFlowPanel* keptTab(MainWindow& w) {
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    auto* tabs = dock ? dock->findChild<QTabWidget*>("composerTabs") : nullptr;
    if (!tabs) return nullptr;
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("kept_candidates")) {
            auto* host = qobject_cast<WorkspacePanelHost*>(tabs->widget(i));
            QWidget* panel = host ? host->ensurePanel() : nullptr;
            return panel ? panel->findChild<CandidateFlowPanel*>() : nullptr;
        }
    return nullptr;
}

bool selectId(CandidateFlowPanel& tab, const std::string& id) {
    for (int r = 0; r < tab.rowCount(); ++r)
        if (tab.idAt(r) == QString::fromStdString(id)) {
            tab.selectRow(r);
            return true;
        }
    qWarning() << "candidate not listed" << id.c_str();
    return false;
}

// Edit as child, the fifth note (tick 1920) one semitone up with the roll's keys, Keep as child. The child's id.
std::string editInWindow(CandidateFlowPanel& tab, const std::string& parent) {
    if (!selectId(tab, parent)) return {};
    std::set<QString> before;
    for (int r = 0; r < tab.rowCount(); ++r) before.insert(tab.idAt(r));
    QTest::mouseClick(tab.editButton(), Qt::LeftButton);
    CandidateEditWindow* win = tab.editWindow();
    if (!win || !QTest::qWaitForWindowExposed(win)) return {};
    win->roll()->setFocus();
    for (int i = 0; i < 5; ++i) QTest::keyClick(win->roll(), Qt::Key_Right, Qt::ControlModifier);
    QTest::keyClick(win->roll(), Qt::Key_Up);
    QTest::mouseClick(win->keepButton(), Qt::LeftButton);
    if (!win->statusText().startsWith(QStringLiteral("Kept candidate "))) qWarning() << win->statusText();
    win->closeButton()->click();
    for (int r = 0; r < tab.rowCount(); ++r)
        if (!before.count(tab.idAt(r))) return tab.idAt(r).toStdString();
    return {};
}

bool applyInTab(CandidateFlowPanel& tab, const std::string& id) {
    const bool ok = selectId(tab, id) && tab.requestApply() && tab.confirmApply();
    if (!ok) qWarning() << tab.statusText();
    return ok;
}

// The main roll's marks in the order of the notes' starts, 480 ticks a beat: P the person, A the model, ? unknown.
std::string marks(MainWindow& w) {
    const LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    if (!roll) return "no roll";
    const auto& who = roll->noteAuthorship();
    std::vector<Note> notes = w.document()->comp().tracks.at(0).notes;
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    std::string out;
    for (const auto& n : notes) {
        const auto a = who.of(n.id);
        out += a == roll::NoteAuthor::Model ? 'A' : a == roll::NoteAuthor::Person ? 'P' : '?';
    }
    return out;
}

// Beats 1 to 4, the edited bar (tick 1920, 2160, 2400, 2880, 3360), beats 9 to 16.
std::string expected(const std::string& bar) { return "PPPP" + bar + "PPPPPPPP"; }

// The studio command line in process on the window's song.
Json studioCli(MainWindow& w, std::vector<std::string> args) {
    auto opened = w.document()->workerStoreFactory()();
    if (!opened.ok()) return Json();
    std::shared_ptr<ws::WorkspaceStore> store(std::move(opened).take());
    studio::Host h;
    h.program = "test_mg4428_edited_candidate_marks";
    h.openProject = [store](const std::string&, bool, bool) -> Result<studio::ProjectAccess> {
        studio::ProjectAccess a;
        a.store = store;
        return a;
    };
    args.insert(args.begin(), "studio");
    for (const char* a : {"--project", "song", "--json"}) args.push_back(a);
    std::ostringstream out, err;
    std::istringstream in;
    const int rc = studio::run(args, h, out, err, in);
    if (rc != 0) qWarning() << rc << (out.str() + err.str()).substr(0, 600).c_str();
    auto j = Json::parse(out.str());
    return rc == 0 && j.ok() ? j.value()["result"] : Json();
}
Json exportMark(MainWindow& w, const QString& out) {
    QDir().mkpath(out);
    return studioCli(w, {"export", "--format", "mid", "--out", out.toStdString(), "--ai-provenance"})["ai_provenance"];
}
Json shownHead(MainWindow& w) {
    return studioCli(w, {"revision", "show", "--revision", w.document()->workspaceService()->snapshot("main").value().revision.id.str()});
}

struct Out {
    int code = -1;
    std::string text;
};
Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.text = o.str() + e.str();
    return r;
}

}  // namespace

class TestMg4428EditedCandidateMarks : public QObject {
    Q_OBJECT
private slots:
    void windowEditHasTwoAuthors() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder, orch::CandidateSource::AiVerb, true);
        QVERIFY(parent);
        std::string child;
        {
            MainWindow w(options(d, folder));
            w.show();
            CandidateFlowPanel* tab = keptTab(w);
            QVERIFY(tab);
            QCOMPARE(marks(w), std::string(16, 'P'));
            child = editInWindow(*tab, *parent);
            QVERIFY(!child.empty());
            QCOMPARE(marks(w), std::string(16, 'P'));  // the song is unchanged until Apply
            QVERIFY(applyInTab(*tab, child));
            QCOMPARE(marks(w), expected("PAAAA"));
        }
        MainWindow again(options(d, folder));
        again.show();
        CandidateFlowPanel* tab = keptTab(again);
        QVERIFY(tab);
        QCOMPARE(marks(again), expected("PAAAA"));
        QVERIFY(selectId(*tab, child));
        QVERIFY2(tab->undoSelected(), qPrintable(tab->statusText()));
        QCOMPARE(marks(again), std::string(16, 'P'));
    }

    // FR-007 in the window: Edit > Undo and Redo, then Undo of the tab, Discard, and the applied version restored.
    void redoAndDiscardKeepTheMarks() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder, orch::CandidateSource::AiVerb, true);
        QVERIFY(parent);
        MainWindow w(options(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const std::string child = editInWindow(*tab, *parent);
        QVERIFY(!child.empty());
        QVERIFY(applyInTab(*tab, child));
        QCOMPARE(marks(w), expected("PAAAA"));
        const QString applied = QString::fromStdString(w.document()->workspaceService()->snapshot("main").value().revision.id.str());
        auto* undo = w.findChild<QAction*>("actionUndo");
        auto* redo = w.findChild<QAction*>("actionRedo");
        QVERIFY(undo && redo);
        undo->trigger();
        QCOMPARE(marks(w), std::string(16, 'P'));
        redo->trigger();
        QCOMPARE(marks(w), expected("PAAAA"));
        QVERIFY(tab->refresh());
        QVERIFY(selectId(*tab, child));
        QVERIFY2(tab->undoSelected(), qPrintable(tab->statusText()));
        QCOMPARE(marks(w), std::string(16, 'P'));
        QVERIFY(selectId(*tab, child));
        QVERIFY2(tab->discardSelected(), qPrintable(tab->statusText()));
        QVERIFY2(selectId(*tab, *parent) && tab->discardSelected(), qPrintable(tab->statusText()));
        QCOMPARE(tab->rowCount(), 0);
        QString why;
        QVERIFY2(w.document()->restoreVersion(applied, &why), qPrintable(why));
        QCOMPARE(marks(w), expected("PAAAA"));  // read from the discarded child
    }

    void fileEditHasTwoAuthors() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder, orch::CandidateSource::AiVerb, true);
        QVERIFY(parent);
        const std::string dir = folder.toStdString(), file = d.filePath("candidate.json").toStdString();
        const Out ex = runWs({"candidate", "export", dir, "--id", *parent, "--out", file});
        QVERIFY2(ex.code == 0, ex.text.c_str());
        QFile f(QString::fromStdString(file));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const auto read = Json::parse(f.readAll().toStdString());
        f.close();
        QVERIFY(read.ok());
        auto score = compositionFromJson(read.value());
        QVERIFY(score.ok());
        Composition c = score.value();
        for (auto& n : c.tracks[0].notes)
            if (n.start == 1920) n.pitch += 1;       // the change of the window's slot
            else if (n.start == 2880) n.velocity = 30;  // and one more
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(QByteArray::fromStdString(toJson(c).dump(1)));
        f.close();
        const Out ed = runWs({"candidate", "edit", dir, "--id", *parent, "--from", file, "--json"});
        QVERIFY2(ed.code == 0, ed.text.c_str());
        const auto kept = Json::parse(ed.text);
        QVERIFY2(kept.ok(), ed.text.c_str());
        MainWindow w(options(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        QVERIFY(applyInTab(*tab, kept.value()["child"].asString()));
        QCOMPARE(marks(w), expected("PAAPA"));
        QCOMPARE(shownHead(w)["provider"]["profile"].asString(), std::string("candidate.edited"));
    }

    void exportAndHistoryNameModel() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder, orch::CandidateSource::AiVerb, true);
        QVERIFY(parent);
        MainWindow w(options(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const std::string child = editInWindow(*tab, *parent);
        QVERIFY(!child.empty());
        QVERIFY(applyInTab(*tab, child));
        const Json mark = exportMark(w, d.filePath("out"));
        QVERIFY2(mark.isObject() && mark["marked"].asBool(), mark.dump().c_str());
        QVERIFY2(mark["text"].asString().find(kModel) != std::string::npos, mark.dump().c_str());
        const Json shown = shownHead(w);
        QCOMPARE(shown["author_type"].asString(), std::string("user"));
        QCOMPARE(shown["operation"].asString(), std::string("approval"));
        QCOMPARE(shown["provider"]["profile"].asString(), std::string("candidate.edited"));
        QCOMPARE(shown["provider"]["model"].asString(), std::string(kModel));
    }

    void offlineVariantStaysPersons() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder, orch::CandidateSource::Variant, false);
        QVERIFY(parent);
        MainWindow w(options(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const std::string child = editInWindow(*tab, *parent);
        QVERIFY(!child.empty());
        QVERIFY(applyInTab(*tab, child));
        QCOMPARE(marks(w), std::string(17, 'P'));
        QVERIFY(!shownHead(w).contains("provider"));
        const Json mark = exportMark(w, d.filePath("out"));
        QVERIFY2(mark.isObject() && !mark["marked"].asBool(), mark.dump().c_str());
        QCOMPARE(mark["reason"].asString(), std::string("no_model_written_version"));
    }
};

MG_QTEST_MAIN(test_mg4428_edited_candidate_marks, TestMg4428EditedCandidateMarks)
#include "test_mg4428_edited_candidate_marks.moc"
