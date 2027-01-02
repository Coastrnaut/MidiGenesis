// MG-2587 (R8-314, extends MG-608): four accessibility gaps of the Round 4 gate, offscreen. Qt's accessibility update
// handler stands in for a screen reader (no screen reader is involved). MOCK connection flows contact nothing.
// - startScreenAnnounces: a failed connection on the start screen is raised as an assertive announcement equal to the
//   visible announcement (focus on Compose offline), again on a second failure; Compose offline raises a polite one equal to
//   the status bar; with accessibility off nothing is raised.
// - enterInNamedViews: Return and the number pad's Enter activate the current row of the track list, the agent findings
//   table, the AI activity tree, the MGL diagnostics list and the role task cards list, once each; Return in an open cell
//   editor activates nothing; a view that swallows Enter (planted) is refused by the same helper.
// - comboNames: a drop-down named directly or through its label's buddy is spoken by that name; one with only a current
//   text has no name and is the one naming defect of its dialog (planted).
// - dialogButtonsContrast: OK, Cancel and Close reach 4.5:1 in the light, dark and high-contrast themes; a planted Cancel
//   that does not is reported by its text.
#include "mg_test_main.h"
#include <QAccessible>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <functional>
#include <memory>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_alerts.h"
#include "accessible_naming.h"
#include "agent_findings_panel.h"
#include "ai_activity_view.h"
#include "ai_connection_flow.h"
#include "contrast_probe.h"
#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/ai/online_offer.h"
#include "role_task_cards_panel.h"
#include "start_screen.h"
#include "studio_shell.h"

#include "mac_enter_activates.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Event {
    QString text;
    bool assertive = false;
};
std::vector<Event>* g_events = nullptr;
void record(QAccessibleEvent* e) {
    if (!g_events) return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (e->type() == QAccessible::Announcement) {
        auto* a = static_cast<QAccessibleAnnouncementEvent*>(e);
        g_events->push_back({a->message(), a->politeness() == QAccessible::AnnouncementPoliteness::Assertive});
    }
#else
    if (e->type() == QAccessible::NameChanged && e->object() && e->object()->isWidgetType())
        g_events->push_back({static_cast<QWidget*>(e->object())->accessibleName(), false});
#endif
}
QPlatformAccessibility* platformAccessibility() {
    QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
    return integration ? integration->accessibility() : nullptr;
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

// MOCK connection flow that fails at once. Contacts nothing.
class FailingFlow final : public AiConnectionFlow {
public:
    QString name() const override { return QStringLiteral("mock"); }
    void start(QWidget*, mg::ai::OnlineOfferPolicy&, std::function<void(const ConnectionOutcome&)> done) override {
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Failed;
        o.reason = mg::ai::FallbackReason::ConnectionFailed;
        done(o);
    }
};

StartScreenDialog* launchScreen(MainWindow& w) {
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return nullptr;
    StartScreenDialog* d = w.studioShell()->showStartScreenOnLaunch(false);
    if (!d || !QTest::qWaitForWindowExposed(d)) return nullptr;
    d->activateWindow();
    if (!QTest::qWaitForWindowActive(d)) return nullptr;
    return d;
}

// Presses `key` once on the view (shown, focused, a current row): true when that activated the current row exactly once.
bool enterActivatesOnce(QAbstractItemView* view, Qt::Key key) {
    QWidget* top = view->window();
    top->show();
    if (!QTest::qWaitForWindowExposed(top)) return false;
    top->activateWindow();
    (void)QTest::qWaitForWindowActive(top);
    view->setFocus();
    if (!view->currentIndex().isValid()) return false;
    int runs = 0;
    const auto c = QObject::connect(view, &QAbstractItemView::activated, view, [&runs] { ++runs; });
    QTest::keyClick(view, key, key == Qt::Key_Enter ? Qt::KeypadModifier : Qt::NoModifier);
    QTest::qWait(50);
    QObject::disconnect(c);
    return runs == 1;
}
// Return inside an open cell editor: an edit, not an activation (only for views whose current cell can be edited).
int activationsWhileEditing(QAbstractItemView* view) {
    const QModelIndex i = view->currentIndex();
    if (view->editTriggers() == QAbstractItemView::NoEditTriggers || !(i.flags() & Qt::ItemIsEditable)) return -1;
    int runs = 0;
    const auto c = QObject::connect(view, &QAbstractItemView::activated, view, [&runs, view] {
        ++runs;
        QWidget* f = QApplication::focusWidget();
        std::printf("activation while editing: view focus %d, focus %s\n", int(view->hasFocus()),
                    f ? f->metaObject()->className() : "none");
    });
    view->edit(i);
    // the cell's own text editor lies directly in the viewport; a cell widget (the track list's boxes) does not count
    auto* editor = view->viewport()->findChild<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly);
    if (!editor) {
        QObject::disconnect(c);
        return -2;
    }
    editor->setFocus();
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::qWait(50);
    QObject::disconnect(c);
    return runs;
}

// The planted fault: a list that swallows Return and Enter.
class DeafList : public QListWidget {
protected:
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() != Qt::Key_Return && e->key() != Qt::Key_Enter) QListWidget::keyPressEvent(e);
    }
};

Composition oneTrack() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMg2587A11y : public QObject {
    Q_OBJECT
private slots:
    void startScreenAnnounces() {
        QPlatformAccessibility* platform = platformAccessibility();
        QVERIFY(platform);
        platform->setActive(true);
        QVERIFY(QAccessible::isActive());
        std::vector<Event> events;
        g_events = &events;
        QAccessible::installUpdateHandler(record);
        struct Off {
            QPlatformAccessibility* p;
            ~Off() {
                QAccessible::installUpdateHandler(nullptr);
                g_events = nullptr;
                p->setActive(false);
            }
        } off{platform};
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.studioShell()->setConnectionFlow(std::make_unique<FailingFlow>());  // MOCK
        StartScreenDialog* s = launchScreen(w);
        QVERIFY(s);
        QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(s->composeAiButton()));
        events.clear();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QVERIFY(s->isVisible() && s->announcementLabel()->isVisible());
        const QString shown = s->announcementLabel()->text();
        QVERIFY(!shown.isEmpty());
        int assertive = 0;
        for (const Event& e : events)
            if (e.assertive) {
                ++assertive;
                QCOMPARE(e.text, shown);
            }
        QCOMPARE(assertive, 1);
        QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(s->composeOfflineButton()));
        // a second failure with the same reason is raised again
        events.clear();
        s->composeAiButton()->setFocus();
        QTest::keyClick(s->composeAiButton(), Qt::Key_Return);
        QCOMPARE(int(std::count_if(events.begin(), events.end(), [](const Event& e) { return e.assertive; })), 1);
        // a hint (no recent song is selected): polite, the same text as the visible line
        events.clear();
        QVERIFY(!s->openSelectedRecent());
        QCOMPARE(int(events.size()), 1);
        QVERIFY(!events.front().assertive);
        QCOMPARE(events.front().text, s->announcementLabel()->text());
        // Compose offline: one polite announcement equal to the status bar
        events.clear();
        s->composeOfflineButton()->setFocus();
        QTest::keyClick(s->composeOfflineButton(), Qt::Key_Return);
        const QString status = w.statusBar()->currentMessage();
        QVERIFY(!status.isEmpty());
        int polite = 0;
        for (const Event& e : events)
            if (!e.assertive && e.text == status) ++polite;
        QVERIFY(!s->isVisible());
        QVERIFY2(polite == 1, qPrintable(QString("%1 polite announcement(s) of '%2'").arg(polite).arg(status)));
        // accessibility off: nothing is raised
        platform->setActive(false);
        QVERIFY(!QAccessible::isActive());
        events.clear();
        QLabel label;
        announce(&label, AlertLevel::Assertive, QStringLiteral("not heard"));
        QVERIFY(events.empty());
    }

    void enterInNamedViews() {
        StudioDocument doc;
        doc.setComposition(oneTrack(), "seed");
        // the five views as their panels make them
        TrackPanel tracks(&doc);
        tracks.resize(400, 200);
        MglEditorPanel mgl(&doc);
        RoleTaskCardsPanel cards(&doc);
        AiActivityView activity([]() -> ws::WorkspaceService* { return nullptr; });
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "findings", ids).take();
        orch::SessionService sessions(store, ids, mgtest::StepClock{});
        AgentFindingsPanel findings(song, sessions);

        struct Named {
            const char* name;
            QAbstractItemView* view;
        };
        auto* diag = mgl.findChild<QListWidget*>("mglDiagnostics");
        auto* cardList = cards.findChild<QListWidget*>("taskCardsList");
        auto* table = findings.findChild<QTableWidget*>("agentFindingsTable");
        QTreeWidget* tree = activity.tree();
        QVERIFY(diag && cardList && table && tree);
        // one current row in each
        if (tracks.rowCount() == 0) tracks.setRowCount(1);
        if (!tracks.item(0, 0)) tracks.setItem(0, 0, new QTableWidgetItem("Keys"));
        tracks.setCurrentCell(0, 0);
        diag->addItem("1:1 error: example");
        diag->setCurrentRow(0);
        cardList->addItem("melody: queued");
        cardList->setCurrentRow(0);
        if (table->rowCount() == 0) table->setRowCount(1);
        for (int c = 0; c < table->columnCount(); ++c)
            if (!table->item(0, c)) table->setItem(0, c, new QTableWidgetItem("finding"));
        table->setCurrentCell(0, 0);
        tree->addTopLevelItem(new QTreeWidgetItem(QStringList{"request"}));
        tree->setCurrentItem(tree->topLevelItem(0));
        const std::vector<Named> views = {{"track list", &tracks},
                                          {"agent findings table", table},
                                          {"AI activity tree", tree},
                                          {"MGL diagnostics list", diag},
                                          {"role task cards list", cardList}};
        int edited = 0;  // views whose cell editor really opened
        for (const Named& v : views)
            for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
                QVERIFY2(enterActivatesOnce(v.view, key), qPrintable(QString("%1: %2 did not activate the current row once")
                                                                         .arg(v.name, key == Qt::Key_Return ? "Return" : "Enter")));
                // showing the track list moves the current cell to its first box (Mute); the name cell is the one with text to edit
                if (v.view == &tracks) tracks.setCurrentCell(0, TrackPanel::Name);
                const int editing = activationsWhileEditing(v.view);
                QVERIFY2(editing <= 0, qPrintable(QString("%1: Return in the cell editor activated %2 time(s)").arg(v.name).arg(editing)));
                if (editing == 0) ++edited;
                v.view->setFocus();
            }
        QVERIFY2(edited > 0, "no cell editor opened: the editor case was not measured");
        // the planted view that swallows Enter is refused by the same helper
        DeafList deaf;
        deaf.addItem("row");
        deaf.setCurrentRow(0);
        QVERIFY(!enterActivatesOnce(&deaf, Qt::Key_Return));
        QVERIFY(!enterActivatesOnce(&deaf, Qt::Key_Enter));
    }

    void comboNames() {
        QDialog dialog;
        dialog.setObjectName("comboNamesDialog");
        auto* form = new QFormLayout(&dialog);
        auto* tonic = new QComboBox(&dialog);
        tonic->setObjectName("keyTonic");
        tonic->setAccessibleName("Key tonic");
        tonic->addItem("C");
        form->addRow(tonic);
        auto* tempoLabel = new QLabel("&Tempo", &dialog);
        auto* tempo = new QComboBox(&dialog);
        tempo->setObjectName("tempo");
        tempo->addItem("120");
        tempoLabel->setBuddy(tempo);
        form->addRow(tempoLabel, tempo);
        auto* bare = new QComboBox(&dialog);  // the planted one: only a current text
        bare->setObjectName("bareCombo");
        bare->addItem("D");
        form->addRow(bare);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QCOMPARE(spokenName(tonic), QString("Key tonic"));
        QCOMPARE(spokenName(tempo), QString("Tempo"));
        QVERIFY2(spokenName(bare).isEmpty(), qPrintable(spokenName(bare)));
        QStringList combos;
        for (const NamingDefect& n : namingDefects(&dialog))
            if (n.path.contains("QComboBox")) combos << n.path;
        QVERIFY2(combos.size() == 1 && combos.front().contains("bareCombo"), qPrintable(combos.join("; ")));
    }

    void dialogButtonsContrast() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QStringList failures;
        int checked = 0;
        for (const QString& theme : {QString("light"), QString("dark"), QString("high-contrast")}) {
            w.applyTheme(theme);
            QDialog dlg(&w);
            auto* lay = new QVBoxLayout(&dlg);
            auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Close, &dlg);
            lay->addWidget(box);
            dlg.show();
            QVERIFY(QTest::qWaitForWindowExposed(&dlg));
            for (QAbstractButton* b : box->buttons()) {
                QString detail;
                const double ratio = mgtest::renderedTextContrast(b, &detail);
                ++checked;
                if (!(ratio >= 4.5)) failures << QString("theme %1, '%2': %3:1 (%4)").arg(theme, b->text()).arg(ratio, 0, 'f', 2).arg(detail);
            }
            // the planted Cancel: the 1.49:1 of the Linux run (macos.md)
            if (theme == "light") {
                QAbstractButton* cancel = box->button(QDialogButtonBox::Cancel);
                cancel->setStyleSheet("QPushButton { color: #959595; background: #777777; border: none; }");
                QString detail;
                const double planted = mgtest::renderedTextContrast(cancel, &detail);
                const QString row = QString("planted, '%1': %2:1 (%3)").arg(cancel->text()).arg(planted, 0, 'f', 2).arg(detail);
                QVERIFY2(planted > 1.4 && planted < 1.6 && row.contains("Cancel"), qPrintable(row));
                std::printf("planted low-contrast Cancel: reported (%s)\n", qPrintable(row));
            }
        }
        QCOMPARE(checked, 9);
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join("\n")));
    }
};

MG_QTEST_MAIN(test_mg2587_a11y, TestMg2587A11y)
#include "test_mg2587_a11y.moc"
