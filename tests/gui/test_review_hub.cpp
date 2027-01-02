// MG-600 Review hub in a Studio 2.0 window (offscreen) over a real temporary song workspace.
// - Default and preference: Approvals first; the chosen section is stored per user and restored; unknown -> Approvals.
// - Reachability (SC-001/SC-002): every item homed on Review in resources/ux/ia-catalogue.json is walked from a
//   freshly shown hub with key presses only (Alt+section, then the action letter) and its view, inner tab or command
//   button is shown after at most 2 steps; 0 pointer events. Commands that open modal dialogs are not pressed here: the
//   button is checked to be shown and bound to the window's own action; the key path of a command is checked on a bare
//   hub with a test action.
// - Inbox: Approve/Reject/Compare say why they are disabled when nothing is selected; no decision is made.
// - History: showHistory (Ctrl+5 seam) shows History; buttons mirror the window commands' enabled state.
// - Moves: views are the window's widgets (same objects, no copies); a view taken by another parent shows a placeholder
//   and "Show here" brings the same object back; docks keep a "Moved to Review" placeholder.
// - Restart (MG-600 follow-up 2026-12-02): the section chosen in the shell's hub (list, Ctrl+5, Ctrl+4) is stored in
//   the window's settings file (ui/review/section) and restored by a new window over the same settings; at the Simple
//   level Ctrl+5 reveals History, the level presenter keeps it shown, and a restart reopens Review > History.
// - Invariants: revision unchanged across every section switch; no network object; accessible names and descriptions.
// - Level seam (MG-602): Simple hides non-Simple sections and actions only; an explicit request reveals a section.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "approval_inbox_panel.h"
#include "ab_audition_panel.h"
#include "compare_dock.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/shell/review_hub.h"
#include "review_hub.h"
#include "review_hub_wiring.h"
#include "role_views_host.h"
#include "shell_presentation.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace rv = mg::shell::review;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace) {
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

QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }

struct PointerCounter : QObject {
    int count = 0;
    bool eventFilter(QObject*, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
                ++count;
                break;
            default:
                break;
        }
        return false;
    }
};

QStringList reviewItems() {
    QFile f(QStringLiteral(MG_SOURCE_DIR "/resources/ux/ia-catalogue.json"));
    if (!f.open(QIODevice::ReadOnly)) return {};
    const auto doc = QJsonDocument::fromJson(f.readAll());
    QStringList out;
    for (const auto& v : doc.object().value("items").toArray()) {
        const auto o = v.toObject();
        const QString target = o.value("home").toObject().value("target").toString();
        if (target.section('/', 0, 0) == QLatin1String("review")) out << o.value("id").toString();
    }
    return out;
}

// The view itself or the panel inside its scroll area (studio docks wrap panels in a scroll area).
template <class T>
T* inside(QWidget* w) {
    if (auto* t = qobject_cast<T*>(w)) return t;
    return w ? w->findChild<T*>() : nullptr;
}

// Presses a key on the widget that has focus (or the hub) and lets the event loop run.
void press(QWidget* hub, int key, Qt::KeyboardModifiers mods = Qt::NoModifier) {
    QWidget* target = QApplication::focusWidget() ? QApplication::focusWidget() : hub;
    QTest::keyClick(target, Qt::Key(key), mods);
    QCoreApplication::processEvents();
}
}  // namespace

namespace {
// MG-596 join: the shell builds the hub on the Review page (buildReviewHub with adoptPages). Shows the window on the
// Review page at the Professional level (every section and view shown, as before the level rule) and focuses the hub.
ReviewHub* shellHub(MainWindow& w) {
    StudioShell* s = w.studioShell();
    if (!s || !s->reviewHub()) return nullptr;
    (void)s->setLevel(mg::shell::Level::Professional);
    w.resize(1600, 1000);
    w.show();
    w.activateWindow();
    (void)QTest::qWaitForWindowActive(&w);
    (void)s->switchTo(mg::shell::Workspace::Analyze);
    QCoreApplication::processEvents();
    s->reviewHub()->sectionList()->setFocus();
    return s->reviewHub();
}
}  // namespace

class TestReviewHub : public QObject {
    Q_OBJECT
private slots:
    void defaultsAndPreference();
    void reachabilityByKeyboard();
    void inboxAndHistoryCommands();
    void movesAndPlaceholders();
    void commandKeyPathAndLevel();
    void shellSectionSurvivesRestart();
    void simpleLevelHistoryByCtrl5();
    void acceptedCandidateIsShown();
    void hubButtonsDecideAStoredItem();
};

// MG-1382: after Yes in the A/B panel the studio window itself holds the new version; No leaves it as it was.
void TestReviewHub::acceptedCandidateIsShown() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    auto* doc = w.document();
    doc->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
    auto& stored = *doc->workspaceService();
    const auto snap = stored.snapshot("main").value();
    orch::NotePatch patch;
    patch.add = {orch::NoteAdd{"Bass", 43, 2 * 1920 + 960, 240, 90}};
    const auto checked = orch::checkNotePatch(snap.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
    const auto candidate = orch::storeIngestedCandidate(stored, ws::processIdGenerator(), ws::processIdGenerator().next<ws::IdKind::Task>().take(),
                                                        orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, snap, checked,
                                                        ws::UtcTime{1700000000000})
                               .take();
    auto* compare = w.studioShell()->compareDock();
    QVERIFY2(compare->openCandidate(QString::fromStdString(candidate.recordHash)), qPrintable(compare->statusText()));
    const std::size_t before = doc->comp().tracks.front().notes.size();
    compare->setConfirmer([](const QString&) { return false; });
    compare->abPanel()->requestAccept();
    QCOMPARE(doc->comp().tracks.front().notes.size(), before);
    compare->setConfirmer([](const QString&) { return true; });
    compare->abPanel()->requestAccept();
    QVERIFY2(compare->abPanel()->outcomeText().contains("accepted as version"), qPrintable(compare->abPanel()->outcomeText()));
    QCOMPARE(doc->comp().tracks.front().notes.size(), before + 1);
    QCOMPARE(doc->displayToken(), doc->committedRevisionToken());
}

void TestReviewHub::defaultsAndPreference() {
    QTemporaryDir d;
    const QString ini = d.filePath("prefs.ini");
    auto prefs = [ini] { return std::make_unique<QSettings>(ini, QSettings::IniFormat); };
    {
        ReviewHub hub(prefs);
        QCOMPARE(hub.currentSection(), QStringLiteral("approvals"));
        QVERIFY(hub.showSection("compare"));
        QVERIFY(!hub.showSection("nope"));
    }
    {
        ReviewHub hub(prefs);
        QCOMPARE(hub.currentSection(), QStringLiteral("compare"));
    }
    QSettings(ini, QSettings::IniFormat).setValue(qs(rv::kReviewSectionKey), QStringLiteral("garbage"));
    ReviewHub hub(prefs);
    QCOMPARE(hub.currentSection(), QStringLiteral("approvals"));
    // Every section, action and view tab is named in words.
    QCOMPARE(hub.sectionList()->count(), 7);
    for (int i = 0; i < hub.sectionList()->count(); ++i) {
        QVERIFY(!hub.sectionList()->item(i)->text().isEmpty());
        QVERIFY(!hub.sectionList()->item(i)->data(Qt::AccessibleDescriptionRole).toString().isEmpty());
    }
    for (const auto& a : rv::actions()) {
        auto* b = hub.actionButton(qs(a.id));
        QVERIFY2(b, a.id.data());
        QVERIFY(!b->accessibleName().isEmpty());
        QVERIFY(!b->accessibleDescription().isEmpty());
        QVERIFY(b->text().startsWith(QStringLiteral("[%1] ").arg(QChar(a.letter))));
    }
    for (const auto& s : rv::sections()) {
        QVERIFY(hub.actionBar(qs(s.id)) && !hub.actionBar(qs(s.id))->accessibleName().isEmpty());
        QVERIFY(hub.viewTabs(qs(s.id)) && !hub.viewTabs(qs(s.id))->accessibleName().isEmpty());
    }
    QVERIFY(hub.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestReviewHub::reachabilityByKeyboard() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    QVERIFY(w.document()->workspaceService());
    // A stored song session (MG-359), so the session views of the AI roles exist (no provider is involved).
    {
        orch::SessionService sessions(w.document()->workspaceService()->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto created = sessions.create(cfg, orch::planSongDag({{"whole", 1, 8}}).take(), orch::TaskActor::user());
        QVERIFY(created.ok());
    }
    if (auto* roles = w.findChild<RoleViewsHost*>()) roles->rebuild();
    // MG-596 join: the hub is the Review page's content (built by the shell); Professional shows every section and view.
    ReviewHub* hub = shellHub(w);
    QVERIFY(hub);
    const QString revision = w.presentation()->revision();

    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    const QStringList items = reviewItems();
    QCOMPARE(items.size(), 48);  // with Salvage report (review/history)
    int reached = 0, maxSteps = 0;
    for (const QString& item : items) {
        auto r = rv::routeFor(item.toStdString());
        QVERIFY2(r.has_value(), qPrintable(item));
        // Fresh start: a section other than the target, chosen without counting (as if Review was just opened there).
        QVERIFY(hub->showSection(r->section == "approvals" ? "history" : "approvals"));
        const rv::Section* s = rv::findSection(r->section);
        int steps = 0;
        press(hub, Qt::Key_0 + s->key, Qt::AltModifier);
        ++steps;
        QVERIFY2(hub->currentSection() == qs(s->id), qPrintable(item + " section " + hub->currentSection()));
        QWidget* bar = hub->actionBar(qs(s->id));
        QVERIFY2(QApplication::focusWidget() && (QApplication::focusWidget() == bar || bar->isAncestorOf(QApplication::focusWidget())),
                 qPrintable(item + " focus not in the action bar"));
        const rv::Action* a = r->action.empty() ? nullptr : rv::findAction(r->action);
        if (a && a->kind != rv::ActionKind::Command) {
            press(hub, Qt::Key_A + (a->letter - 'A'));
            ++steps;
        } else if (a) {
            ++steps;  // running the command is the second step; the button is shown and bound (modal dialogs not opened)
            auto* b = hub->actionButton(qs(a->id));
            QVERIFY2(b && b->isVisible(), qPrintable(item));
            QVERIFY2(b->property("mgCommand").toString() == qs(a->target), qPrintable(item));
            QVERIFY2(w.findChild<QAction*>(qs(a->target)), qPrintable(item + " command missing in window"));
        }
        if (!r->view.empty()) {
            QWidget* v = hub->view(qs(r->view));
            QVERIFY2(v && v->isVisible(), qPrintable(item + " view not shown"));
            QCOMPARE(hub->currentView(qs(s->id)), qs(r->view));
        }
        if (a && !a->subview.empty()) {
            if (r->view == "compare") {
                auto* cmp = inside<CompareDock>(hub->view("compare"));
                QVERIFY(cmp);
                QCOMPARE(cmp->tabs()->currentWidget()->property("mgTab").toString(), qs(a->subview));
            } else {
                auto* roles = inside<RoleViewsHost>(hub->view("roles"));
                QVERIFY(roles);
                QVERIFY2(roles->currentViewId() == qs(a->subview), qPrintable(item + " role view " + roles->currentViewId()));
            }
        }
        QVERIFY(steps <= rv::kMaxReviewSteps);
        maxSteps = std::max(maxSteps, steps);
        ++reached;
    }
    qApp->removeEventFilter(&pointer);
    QCOMPARE(reached, 48);
    QCOMPARE(pointer.count, 0);
    QVERIFY(maxSteps <= 2);
    QCOMPARE(w.presentation()->revision(), revision);  // no section switch changed the song
    QVERIFY(hub->findChildren<QNetworkAccessManager*>().isEmpty());
    qInfo("reachability: %d/48 Review items within %d steps by keyboard, %d pointer events", reached, maxSteps, pointer.count);
}

void TestReviewHub::inboxAndHistoryCommands() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    ReviewHub* hub = shellHub(w);
    QVERIFY(hub);
    QVERIFY(hub->showSection("approvals"));
    hub->refreshActions();
    for (const char* id : {"review.approvals.approve", "review.approvals.reject", "review.approvals.compare"}) {
        auto* b = hub->actionButton(id);
        QVERIFY(b);
        QVERIFY2(!b->isEnabled(), id);
        QVERIFY(!hub->actionReason(id).isEmpty());
        QVERIFY(!hub->trigger(id));
    }
    QVERIFY(hub->actionButton("review.approvals.refresh")->isEnabled());
    QVERIFY(hub->trigger("review.approvals.refresh"));
    // History (Ctrl+5 seam) and command mirroring.
    QVERIFY(hub->showHistory());
    QCOMPARE(hub->currentSection(), QStringLiteral("history"));
    for (const auto* a : rv::actionsOf("history")) {
        if (a->kind != rv::ActionKind::Command) continue;
        auto* act = w.findChild<QAction*>(qs(a->target));
        QVERIFY2(act, a->target.data());
        auto* b = hub->actionButton(qs(a->id));
        QVERIFY(b->isVisible());
        QCOMPARE(b->isEnabled(), act->isEnabled());
        act->setEnabled(!act->isEnabled());
        QCOMPARE(b->isEnabled(), act->isEnabled());
        act->setEnabled(!act->isEnabled());
    }
}

void TestReviewHub::movesAndPlaceholders() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    auto* cmpBefore = w.studioShell()->compareDock();
    ReviewHub* hub = shellHub(w);  // MG-596 join: built by the shell with adoptPages
    QVERIFY(hub);
    // Same objects moved in, docks keep a placeholder.
    QCOMPARE(inside<CompareDock>(hub->view("compare")), cmpBefore);
    for (const char* dock : {"dockCompare", "dockQuality", "dockEvaluation", "dockVariations", "dockRoles"}) {
        auto* dw = w.findChild<QDockWidget*>(dock);
        QVERIFY2(dw, dock);
        auto* ph = qobject_cast<QLabel*>(dw->widget());
        QVERIFY2(ph && ph->text().contains("Review"), dock);
    }
    auto* composer = w.findChild<QTabWidget*>("composerTabs");
    QVERIFY(composer);
    for (int i = 0; i < composer->count(); ++i)
        for (const char* t : {"approvals", "workbench", "proposal", "variants"})
            QVERIFY2(composer->widget(i)->property("mgTab").toString() != QLatin1String(t), t);
    QVERIFY(hub->view("timeline"));
    QVERIFY(hub->view("summary") && hub->view("versions"));
    // Taken elsewhere (as the Panels tab would): placeholder with Show here, then the same object comes back.
    QWidget elsewhere;
    QWidget* cmp = hub->view("compare");
    cmp->setParent(&elsewhere);
    QCoreApplication::processEvents();
    QVERIFY(!hub->viewHere("compare"));
    auto* ph = hub->findChild<QWidget*>("reviewPlaceholder_compare");
    QVERIFY(ph);
    QVERIFY(hub->showView("compare"));
    QVERIFY(hub->viewHere("compare"));
    QCOMPARE(hub->view("compare"), cmp);
    // Roles host survives a rebuild (another song).
    auto* roles = inside<RoleViewsHost>(hub->view("roles"));
    QVERIFY(roles);
    roles->rebuild();
    QVERIFY(hub->viewHere("roles"));
}

void TestReviewHub::commandKeyPathAndLevel() {
    ReviewHub hub;
    QAction backup(QStringLiteral("Back up now"));
    backup.setObjectName("actionBackupNow");
    hub.bindCommand("actionBackupNow", &backup);
    QSignalSpy ran(&backup, &QAction::triggered);
    hub.show();
    hub.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&hub));
    hub.sectionList()->setFocus();
    press(&hub, Qt::Key_7, Qt::AltModifier);
    QCOMPARE(hub.currentSection(), QStringLiteral("history"));
    press(&hub, Qt::Key_B);
    QCOMPARE(ran.count(), 1);
    backup.setEnabled(false);
    press(&hub, Qt::Key_B);
    QCOMPARE(ran.count(), 1);  // a disabled command never runs
    QVERIFY(!hub.actionReason("review.history.backupNow").isEmpty());
    // Unbound command: disabled with a reason.
    QVERIFY(!hub.actionButton("review.history.restore")->isEnabled());
    QVERIFY(!hub.trigger("review.history.restore"));

    // Level seam: Simple = approvals and the workbench, compare browser and quality items in this fixture rule.
    const QSet<QString> simple{"tab:dockComposer/approvals", "tab:dockComposer/workbench", "dock:dockCompare",
                               "tab:dockCompare/browser", "dock:dockQuality"};
    hub.setSimpleItems([simple](const QString& item) { return simple.contains(item); });
    hub.setLevel(shell::Level::Simple);
    QVERIFY(hub.sectionVisible("approvals") && hub.sectionVisible("proposals") && hub.sectionVisible("compare") && hub.sectionVisible("analysis"));
    QVERIFY(!hub.sectionVisible("alternatives") && !hub.sectionVisible("findings") && !hub.sectionVisible("history"));
    QVERIFY(hub.actionVisible("review.compare.browser") && !hub.actionVisible("review.compare.diff"));
    QVERIFY(hub.actionVisible("review.approvals.approve"));  // inbox verbs follow their view
    QVERIFY(!hub.actionVisible("review.proposals.proposal"));
    QVERIFY(hub.showHistory());  // explicit request reveals
    QVERIFY(hub.sectionVisible("history"));
    hub.setLevel(shell::Level::Professional);
    for (const auto& s : rv::sections()) QVERIFY(hub.sectionVisible(qs(s.id)));
    for (const auto& a : rv::actions()) QVERIFY(hub.actionVisible(qs(a.id)));
}

namespace {
// Delivers every posted event and pending zero-time work, five passes (MG-1204: posted events first, so a queued
// workspace or section change is applied before the test looks; the checks after a key press wait with QTRY_*).
void settle() {
    for (int i = 0; i < 5; ++i) {
        QCoreApplication::sendPostedEvents();
        QCoreApplication::processEvents();
    }
}
QString storedSection(const QTemporaryDir& d) {
    return QSettings(d.filePath("settings.ini"), QSettings::IniFormat).value(qs(rv::kReviewSectionKey)).toString();
}
void showWindow(MainWindow& w) {
    w.resize(1600, 1000);
    w.show();
    w.activateWindow();
    (void)QTest::qWaitForWindowActive(&w);
    settle();
}
}  // namespace

// MG-600 follow-up 2026-12-02: the shell builds the hub before window->studioShell() is set; the section must still be
// stored in the window's settings and restored by the next window.
void TestReviewHub::shellSectionSurvivesRestart() {
    QTemporaryDir d, song;
    const auto* compare = rv::findSection("compare");
    QVERIFY(compare);
    {
        MainWindow w(opts(d, song.filePath("song")));
        ReviewHub* hub = shellHub(w);
        QVERIFY(hub);
        hub->sectionList()->setCurrentRow(compare->key - 1);  // the person chooses Compare in the list
        settle();
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("compare"));
        QTRY_COMPARE(storedSection(d), QStringLiteral("compare"));
    }
    {
        MainWindow w(opts(d, song.filePath("song")));
        showWindow(w);
        ReviewHub* hub = w.studioShell()->reviewHub();
        QVERIFY(hub);
        QTRY_COMPARE(w.studioShell()->workspace(), mg::shell::Workspace::Analyze);
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("compare"));
        QTest::keyClick(&w, Qt::Key_5, Qt::ControlModifier);  // Ctrl+5: Review > History
        settle();
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("history"));
        QTRY_COMPARE(storedSection(d), QStringLiteral("history"));
    }
    {
        MainWindow w(opts(d, song.filePath("song")));
        showWindow(w);
        ReviewHub* hub = w.studioShell()->reviewHub();
        QTRY_COMPARE(w.studioShell()->workspace(), mg::shell::Workspace::History);
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("history"));
        QTest::keyClick(&w, Qt::Key_4, Qt::ControlModifier);  // Ctrl+4 from History: the hub's default section
        settle();
        QTRY_COMPARE(hub->currentSection(), qs(rv::defaultSection()));
        QTRY_COMPARE(storedSection(d), qs(rv::defaultSection()));
    }
    MainWindow w(opts(d, song.filePath("song")));
    showWindow(w);
    QTRY_COMPARE(w.studioShell()->reviewHub()->currentSection(), qs(rv::defaultSection()));
}

// Simple level: Ctrl+5 reveals History even when the level hides it; the level presenter (which hears every view-state
// change) keeps it shown; the choice survives a restart at the same level.
void TestReviewHub::simpleLevelHistoryByCtrl5() {
    QTemporaryDir d, song;
    {
        MainWindow w(opts(d, song.filePath("song")));
        showWindow(w);
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(mg::shell::Level::Simple));
        settle();
        ReviewHub* hub = s->reviewHub();
        QVERIFY(hub);
        QTRY_COMPARE(hub->level(), mg::shell::Level::Simple);
        QTest::keyClick(&w, Qt::Key_5, Qt::ControlModifier);
        settle();
        QTRY_COMPARE(s->workspace(), mg::shell::Workspace::History);
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("history"));
        QVERIFY(hub->sectionVisible(QStringLiteral("history")));
        QTRY_COMPARE(storedSection(d), QStringLiteral("history"));
        // Another view-state change reaches the level presenter: History stays revealed and in front.
        (void)s->switchTo(mg::shell::Workspace::History);
        settle();
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("history"));
        QVERIFY(hub->sectionVisible(QStringLiteral("history")));
    }
    MainWindow w(opts(d, song.filePath("song")));
    showWindow(w);
    StudioShell* s = w.studioShell();
    ReviewHub* hub = s->reviewHub();
    QTRY_COMPARE(hub->level(), mg::shell::Level::Simple);
    QTRY_COMPARE(s->workspace(), mg::shell::Workspace::History);
    QTRY_COMPARE(hub->currentSection(), QStringLiteral("history"));
    QVERIFY(hub->sectionVisible(QStringLiteral("history")));
    QTRY_COMPARE(storedSection(d), QStringLiteral("history"));
}

// FR-005: Approve and Reject of the hub act on the stored item that is selected in the inbox: one durable decision of the
// person each, on that item only.
void TestReviewHub::hubButtonsDecideAStoredItem() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    w.document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
    QString why;
    QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));
    auto& store = w.document()->workspaceService()->store();
    orch::SessionService sessions(store);
    const auto first = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    const auto second = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    QVERIFY(first.ok() && second.ok());
    ReviewHub* hub = shellHub(w);
    QVERIFY(hub);
    QVERIFY(hub->showSection("approvals") && hub->showView("approvals"));
    QVERIFY(hub->trigger("review.approvals.refresh"));
    auto* inbox = w.findChild<ApprovalInboxPanel*>();
    QVERIFY(inbox);
    const auto select = [&](const ws::SessionId& session) {
        for (std::size_t i = 0; i < inbox->items().size(); ++i)
            if (inbox->items()[i].session == session) return inbox->selectRow(int(i));
        return false;
    };
    const auto choices = [&](const ws::SessionId& session) {
        QStringList out;
        auto reader = store.read();
        if (!reader.ok()) return QStringList{QStringLiteral("unreadable")};
        const auto stored = orch::sessionDecisions(*reader.value(), session);
        if (!stored.ok()) return QStringList{QStringLiteral("unreadable")};
        for (const auto& x : stored.value()) out << QString::fromStdString(x.actor) + ' ' + qs(orch::decisionChoiceName(x.choice));
        return out;
    };
    const QString approved = QStringLiteral("user ") + qs(orch::decisionChoiceName(orch::DecisionChoice::Approve));
    const QString rejected = QStringLiteral("user ") + qs(orch::decisionChoiceName(orch::DecisionChoice::Reject));
    QVERIFY(select(second.value()));
    auto* reject = hub->actionButton("review.approvals.reject");
    QTRY_VERIFY(reject->isEnabled());
    reject->click();
    QCOMPARE(choices(second.value()), QStringList{rejected});
    QCOMPARE(choices(first.value()), QStringList{});
    QVERIFY(select(first.value()));
    auto* approve = hub->actionButton("review.approvals.approve");
    QTRY_VERIFY(approve->isEnabled());
    approve->click();
    QCOMPARE(choices(first.value()), QStringList{approved});
    QCOMPARE(choices(second.value()), QStringList{rejected});
}

MG_QTEST_MAIN(test_review_hub, TestReviewHub)
#include "test_review_hub.moc"
