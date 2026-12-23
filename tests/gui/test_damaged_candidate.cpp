// MG-4186: in the studio window (offscreen), the Kept candidates tab of a song whose kept candidate 2 is damaged lists
// candidates 1 and 3, names "kept candidate 2" with its code and words, applies candidate 3 as usual, and keeps Apply and
// Discard off for the damaged row; nothing stored is removed (specs/4186-mg-4186-damaged-kept-candidate-named). Synthetic
// song, no provider. Planted: the reading stops at the first damaged record (the tab shows nothing usable) or the
// damaged row's buttons stay on; these slots fail.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../core_standalone/damaged_candidate_plant.h"
#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

Composition song() {
    Composition c;
    c.title = "damaged kept";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int beat = 0; beat < 16; ++beat) t.notes.push_back({c.allocateId(), beat * 480, 400, 64 + beat % 5, 90});
    c.tracks = {t};
    return c;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    return edit::makeScopedProposal(base, head.token.str(), r, s).value();
}

struct Planted {
    std::string first, third, resultHash3;
    std::vector<std::string> events;
};

// A song folder with kept candidates 1 and 3 and a damaged kept record 2.
std::optional<Planted> plantSong(const QString& folder) {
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
    auto fl = orch::CandidateFlow::open(svc.value(), "main");
    if (!fl.ok()) return std::nullopt;
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.seed = 1;
    Planted p;
    auto a = fl.value().keep(proposal(svc.value(), 2), d, orch::CandidateSource::Tool);
    if (!a.ok()) return std::nullopt;
    p.first = a.value();
    const std::string branchId = fl.value().find(p.first)->branch;
    if (!test4186::plantKept(svc.value(), branchId, "kept-damaged-2", R"({"schema":"mg.candidate/2"})")) return std::nullopt;
    d.seed = 2;
    auto b = fl.value().keep(proposal(svc.value(), 4), d, orch::CandidateSource::Tool);
    if (!b.ok()) return std::nullopt;
    p.third = b.value();
    p.resultHash3 = fl.value().find(p.third)->record.resultHash;
    p.events = test4186::eventIds(svc.value());
    return p;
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

int rowOf(CandidateFlowPanel& p, const QString& start) {
    for (int r = 0; r < p.rowCount(); ++r)
        if (p.rowText(r).startsWith(start)) return r;
    return -1;
}

QPushButton* button(CandidateFlowPanel& p, const QString& text) {
    for (auto* b : p.findChildren<QPushButton*>())
        if (b->text() == text) return b;
    return nullptr;
}

std::vector<std::pair<std::string, std::string>> eventsOf(const QString& folder) {
    auto store = ws::sqliteStoreOpener()((folder + "/" + ws::kDatabaseFileName).toStdString(), true);
    if (!store.ok()) return {};
    auto svc = ws::WorkspaceService::open(*store.value());
    return svc.ok() ? test4186::eventsWithKind(svc.value()) : std::vector<std::pair<std::string, std::string>>{};
}

// FR-004 in the window: every planted event is still stored, in order, and the events the window added (opening a
// song may record its own) include no kept-candidate event. Returns the problem, or an empty string.
std::string readingChanged(const std::vector<std::pair<std::string, std::string>>& after, const std::vector<std::string>& planted) {
    std::vector<std::string> kept;
    std::string added;
    for (const auto& [id, kind] : after) {
        if (std::find(planted.begin(), planted.end(), id) != planted.end()) {
            kept.push_back(id);
            continue;
        }
        added += (added.empty() ? "" : ", ") + kind;
        if (kind.rfind("candidate.", 0) == 0) return "the window added a candidate event: " + kind;
    }
    if (!added.empty()) qInfo("events the window added: %s", added.c_str());
    return kept == planted ? std::string() : std::string("a planted event was removed or reordered");
}

}  // namespace

class TestDamagedCandidate : public QObject {
    Q_OBJECT
private slots:
    // AC: the tab lists the readable ones and names the damaged one by number and reason.
    void tabNamesDamaged() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        auto planted = plantSong(folder);
        QVERIFY(planted);
        {
            MainWindow w(studio(d, folder));
            w.show();
            auto* tab = keptTab(w);
            QVERIFY2(tab, "no Kept candidates tab");
            QCOMPARE(tab->rowCount(), 3);
            QVERIFY(tab->idAt(0).toStdString() == planted->first && tab->idAt(1).toStdString() == planted->third);
            QCOMPARE(tab->damagedCount(), 1);
            const int dr = rowOf(*tab, QStringLiteral("kept candidate 2"));
            QCOMPARE(dr, 2);
            QVERIFY2(tab->rowText(dr).contains(QStringLiteral("candidate.record")) && tab->rowText(dr).endsWith(QStringLiteral("damaged")),
                     qPrintable(tab->rowText(dr)));
            QVERIFY2(tab->statusText().contains(QStringLiteral("1 kept candidate(s) cannot be read")), qPrintable(tab->statusText()));
            tab->selectRow(dr);
            QVERIFY2(tab->statusText().contains(QStringLiteral("Kept candidate 2 cannot be read (candidate.record)")), qPrintable(tab->statusText()));
            QVERIFY(!tab->statusText().contains(QStringLiteral("mg.candidate")));
        }
        const std::string changed = readingChanged(eventsOf(folder), planted->events);  // reading removed and added nothing
        QVERIFY2(changed.empty(), changed.c_str());
    }

    // AC: a readable candidate applies as usual; the damaged one cannot be applied or discarded.
    void damagedNotApplied() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        auto planted = plantSong(folder);
        QVERIFY(planted);
        MainWindow w(studio(d, folder));
        w.show();
        auto* tab = keptTab(w);
        QVERIFY(tab);
        const int dr = rowOf(*tab, QStringLiteral("kept candidate 2"));
        QVERIFY(dr >= 0);
        tab->selectRow(dr);
        auto* apply = button(*tab, QObject::tr("&Apply..."));
        auto* discard = button(*tab, QObject::tr("&Discard"));
        QVERIFY(apply && discard);
        QVERIFY(!apply->isEnabled() && !discard->isEnabled());
        const std::string before = edit::canonicalEventHash(w.document()->comp());
        QVERIFY(!tab->requestApply());
        QVERIFY(!tab->discardSelected());
        QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
        QCOMPARE(tab->damagedCount(), 1);

        tab->selectRow(1);  // candidate 3
        QVERIFY(apply->isEnabled() && discard->isEnabled());
        QVERIFY2(tab->requestApply(), qPrintable(tab->statusText()));
        QVERIFY2(tab->confirmApply(), qPrintable(tab->statusText()));
        QTRY_COMPARE(edit::canonicalEventHash(w.document()->comp()), planted->resultHash3);
        QCOMPARE(tab->damagedCount(), 1);  // still named after the apply
    }
};

MG_QTEST_MAIN(test_damaged_candidate, TestDamagedCandidate)
#include "test_damaged_candidate.moc"
