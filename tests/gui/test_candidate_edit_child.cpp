// MG-4145: a person can edit a kept candidate as a child, in the studio window (offscreen)
// (specs/4145-mg-4145-kept-candidate-edited-as-child). Kept candidate 1 raises bars 2-3 of Lead (one locked note kept);
// kept record 2 is damaged. In the Kept candidates tab, Edit as child opens the candidate edit window on a copy of
// candidate 1's notes; a change there (the window's document stands in for the roll gesture) and Keep as child add a child
// that names candidate 1, with candidate 1 and the song unchanged. A change of the locked note or outside the scope is
// refused in the window and keeps nothing. The damaged row does not offer Edit as child. Planted: keepEdit not called, or
// keep with a proposal made from the head; these slots fail.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <optional>
#include <string>

#include "../core_standalone/damaged_candidate_plant.h"
#include "candidate_edit_window.h"
#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "pianoroll_raster.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr Tick kLockedStart = 2400;

Composition song() {
    Composition c;
    c.title = "child edit";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int beat = 0; beat < 16; ++beat) {
        Note n{c.allocateId(), beat * 480, 400, 64 + beat % 5, 90};
        n.locked = n.start == kLockedStart;
        t.notes.push_back(n);
    }
    c.tracks = {t};
    return c;
}

// Kept candidate 1, then a damaged kept record 2.
std::optional<std::string> plantSong(const QString& folder) {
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
    auto head = svc->snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840 && !n.locked) n.pitch += 2;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    auto p = edit::makeScopedProposal(base, head.token.str(), r, s);
    if (!p.ok()) return std::nullopt;
    auto fl = orch::CandidateFlow::open(svc.value(), "main");
    if (!fl.ok()) return std::nullopt;
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.seed = 1;
    auto a = fl.value().keep(p.value(), d, orch::CandidateSource::Tool);
    if (!a.ok()) return std::nullopt;
    if (!test4186::plantKept(svc.value(), fl.value().find(a.value())->branch, "kept-damaged-2", R"({"schema":"mg.candidate/2"})")) return std::nullopt;
    return a.value();
}

MainWindow::Options studio(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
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

int rowOfId(CandidateFlowPanel& p, const std::string& id) {
    for (int r = 0; r < p.rowCount(); ++r)
        if (p.idAt(r) == QString::fromStdString(id)) return r;
    return -1;
}

// The window's notes with the note at `start` raised a semitone (the roll gesture's result).
void raiseInWindow(CandidateEditWindow& win, Tick start) {
    Composition c = win.document()->comp();
    for (auto& n : c.tracks[0].notes)
        if (n.start == start) n.pitch += 1;
    win.document()->setComposition(c, "edit");
}

// Reader W fault 3: a song with Lead and Bass, and one kept candidate that raises bars 2-3 of Bass (the second track).
std::optional<std::string> plantBassSong(const QString& folder) {
    {
        Composition c = song();
        Track bass;
        bass.id = c.allocateId();
        bass.name = "Bass";
        for (int beat = 0; beat < 16; ++beat) bass.notes.push_back({c.allocateId(), beat * 480, 400, 40 + beat % 3, 90});
        c.tracks.push_back(bass);
        StudioDocument doc;
        if (!doc.attachWorkspace(folder).ok()) return std::nullopt;
        doc.setComposition(c, "seed");
        if (!doc.shutdown().ok()) return std::nullopt;
    }
    auto store = ws::sqliteStoreOpener()((folder + "/" + ws::kDatabaseFileName).toStdString(), false);
    if (!store.ok()) return std::nullopt;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return std::nullopt;
    auto head = svc->snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[1].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += 2;
    edit::RegenScope s;
    s.tracks = {base.tracks[1].id};
    s.begin = 1920;
    s.end = 3840;
    auto p = edit::makeScopedProposal(base, head.token.str(), r, s);
    if (!p.ok()) return std::nullopt;
    auto fl = orch::CandidateFlow::open(svc.value(), "main");
    if (!fl.ok()) return std::nullopt;
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.seed = 1;
    auto a = fl.value().keep(p.value(), d, orch::CandidateSource::Tool);
    if (!a.ok()) return std::nullopt;
    return a.value();
}

const Note* noteAt(const Composition& c, std::size_t track, Tick start) {
    if (track >= c.tracks.size()) return nullptr;
    for (const Note& n : c.tracks[track].notes)
        if (n.start == start) return &n;
    return nullptr;
}

std::string headOf(MainWindow& w) { return w.document()->workspaceService()->snapshot("main").value().revision.id.str(); }

}  // namespace

class TestCandidateEditChild : public QObject {
    Q_OBJECT
private slots:
    // AC-1 in the Kept candidates tab.
    void studioChild() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder);
        QVERIFY(parent);
        MainWindow w(studio(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const std::string head = headOf(w);
        const int rows = tab->rowCount();
        const int pr = rowOfId(*tab, *parent);
        QVERIFY(pr >= 0);
        const QString parentRow = tab->rowText(pr);
        tab->selectRow(pr);
        QVERIFY(tab->editButton()->isEnabled());
        QVERIFY2(tab->editButton()->text().contains(QLatin1Char('&')), qPrintable(tab->editButton()->text()));  // FR-009: a mnemonic
        QVERIFY(!tab->editButton()->accessibleName().isEmpty());
        QVERIFY(tab->editSelectedAsChild());
        CandidateEditWindow* win = tab->editWindow();
        QVERIFY(win);
        QVERIFY(win->windowTitle().contains(QStringLiteral("as a child")));
        QVERIFY(win->keepButton()->text().contains(QLatin1Char('&')) && !win->keepButton()->accessibleName().isEmpty());
        QVERIFY(win->closeButton()->text().contains(QLatin1Char('&')) && !win->closeButton()->accessibleName().isEmpty());
        QCOMPARE(win->document()->comp().tracks.size(), std::size_t(1));  // a copy of the candidate's notes
        raiseInWindow(*win, 1920);
        win->keepButton()->click();
        QVERIFY2(win->statusText().startsWith(QStringLiteral("Kept candidate ")), qPrintable(win->statusText()));
        QCOMPARE(tab->rowCount(), rows + 1);
        int childRow = -1;
        for (int r = 0; r < tab->rowCount(); ++r)
            if (auto* it = tab->findChild<QTableWidget*>("candidateFlowTable")->item(r, 0); it && it->toolTip() == QStringLiteral("child of kept candidate 1"))
                childRow = r;
        QVERIFY2(childRow >= 0, "no row names its parent");
        {  // FR-006: recorded as the person's edit in the studio
            auto flow = orch::CandidateFlow::open(*w.document()->workspaceService(), "main");
            QVERIFY(flow.ok());
            const auto* child = flow->find(tab->idAt(childRow).toStdString());
            QVERIFY(child);
            QCOMPARE(QString::fromStdString(child->record.details.tool), QStringLiteral("person.edit"));
            const auto& ps = child->record.details.parameters;
            QVERIFY2(ps.count("surface") && ps.at("surface") == "studio", "the child does not name the studio");
        }
        QCOMPARE(tab->rowText(rowOfId(*tab, *parent)), parentRow);  // the parent is unchanged
        QCOMPARE(QString::fromStdString(headOf(w)), QString::fromStdString(head));  // the song is unchanged
        // the same candidate again raises the open window; the damaged row offers nothing
        QVERIFY(tab->editSelectedAsChild());
        QCOMPARE(tab->editWindow(), win);
        for (int r = 0; r < tab->rowCount(); ++r)
            if (tab->rowText(r).startsWith(QStringLiteral("kept candidate 2"))) {
                tab->selectRow(r);
                QVERIFY(!tab->editButton()->isEnabled());
                QVERIFY(tab->editButton()->toolTip().contains(QStringLiteral("cannot be read")));
            }
    }

    // Reader W faults 3 and the window test: the person's way with the mouse and the roll's keys. The candidate changes
    // Bass (the second track); Edit as child (clicked) opens on Bass, so Ctrl+Right to the fifth note (bar 2) and Up
    // raise a Bass note, and a click on Keep as child keeps the child. After Alt+Up (to Lead) an edit there is refused,
    // and the refusal says how to switch the track back.
    void secondTrackByKeysAndClicks() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantBassSong(folder);
        QVERIFY(parent);
        MainWindow w(studio(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const int rows = tab->rowCount();
        const int pr = rowOfId(*tab, *parent);
        QVERIFY(pr >= 0);
        tab->selectRow(pr);
        QTest::mouseClick(tab->editButton(), Qt::LeftButton);
        CandidateEditWindow* win = tab->editWindow();
        QVERIFY2(win, "a click on Edit as child opened no window");
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QVERIFY2(win->statusText().contains(QStringLiteral("track Bass")) && win->statusText().contains(QStringLiteral("Alt+Up")),
                 qPrintable(win->statusText()));
        const Composition before = win->document()->comp();
        const Note* was = noteAt(before, 1, 1920);
        QVERIFY(was);
        const int pitch = was->pitch;
        win->roll()->setFocus();
        QTest::keyClick(win->roll(), Qt::Key_Right, Qt::ControlModifier);  // the note cursor on the first note of the active track
        for (int i = 0; i < 4; ++i) QTest::keyClick(win->roll(), Qt::Key_Right, Qt::ControlModifier);  // to beat 5, bar 2
        QTest::keyClick(win->roll(), Qt::Key_Up);
        const Note* now = noteAt(win->document()->comp(), 1, 1920);
        QVERIFY(now);
        QCOMPARE(now->pitch, pitch + 1);  // the roll edited Bass, the candidate's track
        QCOMPARE(win->document()->comp().tracks[0].notes, before.tracks[0].notes);  // Lead untouched
        QTest::mouseClick(win->keepButton(), Qt::LeftButton);
        QVERIFY2(win->statusText().startsWith(QStringLiteral("Kept candidate ")), qPrintable(win->statusText()));
        QCOMPARE(tab->rowCount(), rows + 1);
        // Alt+Up makes Lead active; an edit there lies outside the candidate's scope and is refused, naming the keys
        QTest::keyClick(win->roll(), Qt::Key_Up, Qt::AltModifier);
        for (int i = 0; i < 20; ++i) QTest::keyClick(win->roll(), Qt::Key_Left, Qt::ControlModifier);  // to Lead's first note (bar 1)
        QTest::keyClick(win->roll(), Qt::Key_Up);
        QVERIFY(win->document()->comp().tracks[0].notes != before.tracks[0].notes);  // the roll edited Lead now
        QTest::mouseClick(win->keepButton(), Qt::LeftButton);
        QVERIFY2(win->statusText().startsWith(QStringLiteral("Not kept (")) && win->statusText().contains(QStringLiteral("Alt+Up and Alt+Down")),
                 qPrintable(win->statusText()));
        QCOMPARE(tab->rowCount(), rows + 1);
    }

    // AC-2: locks and scope hold for the child.
    void studioLocksScope() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder);
        QVERIFY(parent);
        MainWindow w(studio(d, folder));
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const std::string head = headOf(w);
        const int rows = tab->rowCount();
        tab->selectRow(rowOfId(*tab, *parent));
        QVERIFY(tab->editSelectedAsChild());
        CandidateEditWindow* win = tab->editWindow();
        QVERIFY(win);
        const Composition start = win->document()->comp();
        raiseInWindow(*win, kLockedStart);
        win->keepButton()->click();
        QVERIFY2(win->statusText().startsWith(QStringLiteral("Not kept (")), qPrintable(win->statusText()));
        QCOMPARE(tab->rowCount(), rows);
        win->document()->setComposition(start, "back");
        raiseInWindow(*win, 0);  // outside the scope (bar 1)
        win->keepButton()->click();
        QVERIFY2(win->statusText().startsWith(QStringLiteral("Not kept (")), qPrintable(win->statusText()));
        QCOMPARE(tab->rowCount(), rows);
        QCOMPARE(QString::fromStdString(headOf(w)), QString::fromStdString(head));
    }
    // FR-007 (T011, converge on paper 2026-12-23): Edit as child is not offered for an older (legacy) candidate record
    // or on a song opened read-only because another session holds it.
    void notOfferedLegacyReadOnly() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto parent = plantSong(folder);
        QVERIFY(parent);
        {  // an older candidate record, stored the way MG-363 stored them
            auto store = ws::sqliteStoreOpener()((folder + "/" + ws::kDatabaseFileName).toStdString(), false);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto base = svc->snapshot("main");
            QVERIFY(base.ok());
            ws::IdGenerator ids;
            auto task = ids.next<ws::IdKind::Task>();
            QVERIFY(task.ok());
            orch::NotePatch patch;
            patch.add.push_back(orch::NoteAdd{"Lead", 96, 0, 240, 90});
            const auto r = orch::checkNotePatch(base.value().envelope.score, orch::IngestScope::bars("melody_specialist", 1, 4, {"Lead"}), patch);
            QVERIFY(r.outcome == orch::IngestOutcome::Accepted);
            auto s = orch::storeIngestedCandidate(svc.value(), ids, task.value(),
                                                  orch::CandidateProvenance{"melody_specialist", "fixture", "scripted-fixture", true}, base.value(), r,
                                                  ws::UtcTime{1700000005000});
            QVERIFY2(s.ok(), s.ok() ? "" : s.error().message.c_str());
        }
        {
            MainWindow w(studio(d, folder));
            w.show();
            CandidateFlowPanel* tab = keptTab(w);
            QVERIFY(tab);
            int legacyRows = 0;
            for (int r = 0; r < tab->rowCount(); ++r) {
                const std::string id = tab->idAt(r).toStdString();
                if (id == *parent || id == "kept-damaged-2" || tab->rowText(r).startsWith(QStringLiteral("kept candidate 2"))) continue;
                tab->selectRow(r);
                QVERIFY2(!tab->editButton()->isEnabled(), qPrintable(tab->rowText(r)));
                QVERIFY2(tab->editButton()->toolTip().contains(QStringLiteral("older candidate record")), qPrintable(tab->editButton()->toolTip()));
                ++legacyRows;
            }
            QCOMPARE(legacyRows, 1);
        }
        auto held = ws::ProjectLock::tryAcquire(folder.toStdString(), "studio-under-test");
        QVERIFY(held.ok() && held->lock);
        MainWindow w(studio(d, folder));  // opens read-only (MG-325)
        w.show();
        CandidateFlowPanel* tab = keptTab(w);
        QVERIFY(tab);
        const int pr = rowOfId(*tab, *parent);
        QVERIFY(pr >= 0);
        tab->selectRow(pr);
        QVERIFY(!tab->editButton()->isEnabled());
        QVERIFY2(tab->editButton()->toolTip().contains(QStringLiteral("read-only")), qPrintable(tab->editButton()->toolTip()));
        QVERIFY(!tab->editSelectedAsChild());
    }
};

MG_QTEST_MAIN(test_candidate_edit_child, TestCandidateEditChild)
#include "test_candidate_edit_child.moc"
