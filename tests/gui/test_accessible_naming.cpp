// MG-529 accessible naming: widget-tree scan of the studio window (every tabbed panel raised) and the studio dialogs
// for actionable spoken names, planted defects for every rule, live status names and spoken track rows with colour
// words (offscreen; RUN_SERIAL). The scan reads the names Qt exposes to assistive technology; no screen reader is run.
#include <QAccessible>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include "accessible_naming.h"
#include "consentdialog.h"
#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/pianoroll/naming.h"
#include "midigenesis/pianoroll/palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
void loadSong(MainWindow& w) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "verse:4,chorus:4";
    r.seed = 3;
    w.document()->setComposition(gen::composeSong(r).value(), "t");
    settle();
}
QStringList rules(const QList<NamingDefect>& ds) {
    QStringList out;
    for (const auto& d : ds) out << d.rule;
    return out;
}
QString render(const QList<NamingDefect>& ds) {
    QStringList out;
    for (const auto& d : ds) out << QString("%1 %2 '%3' %4").arg(d.rule, d.path, d.name, d.detail);
    return out.join("\n");
}
// Defects in files owned by the concurrent playback/instrument-preview work (not edited by MG-529). Each entry must
// still match a defect, so a fixed defect makes the exclusion stale and fails the test.
struct Exclusion {
    const char* rule;
    const char* pathFragment;
    const char* owner;
};
const Exclusion kExclusions[] = {
    // The instrument preview's own test asserts its old caption name, so the label naming policy defers this dock to
    // its owner (concurrent playback/instrument-preview work) instead of editing that test.
    {"label.hidden", "dock:instrumentPreviewDock/QLabel:backendStatus", "instrument preview owner (MG-512..MG-526 playback work)"},
    {nullptr, nullptr, nullptr},  // sentinel
};
}  // namespace

class TestAccessibleNaming : public QObject {
    Q_OBJECT
private slots:
    void plantedDefectsAreReported() {
        QDialog root;  // untitled dialog: dialog.title
        auto* lay = new QVBoxLayout(&root);
        auto* unnamed = new QPushButton(&root);  // name.missing (no text, no name)
        unnamed->setObjectName("plantedUnnamed");
        auto* symbol = new QPushButton("+", &root);  // name.weak
        symbol->setObjectName("plantedSymbol");
        auto* role = new QPushButton("Save button", &root);  // name.role
        auto* dupA = new QPushButton("Apply", &root);  // name.duplicate
        auto* dupB = new QPushButton("apply", &root);
        auto* mnemonic = new QPushButton("Go", &root);
        mnemonic->setAccessibleName("&Go");  // name.mnemonic
        auto* table = new QTableWidget(2, 2, &root);  // view.name, view.heading
        table->setHorizontalHeaderLabels({"Bar", ""});
        auto* status = new QLabel("Running role 3 of 5", &root);  // label.hidden
        status->setAccessibleName("Session status");
        auto* fine = new QPushButton("Export the song as MIDI", &root);
        auto* toggle = new QCheckBox("Stream answers", &root);
        for (QWidget* x : std::initializer_list<QWidget*>{unnamed, symbol, role, dupA, dupB, mnemonic, table, status, fine, toggle}) lay->addWidget(x);
        root.show();
        QVERIFY(QTest::qWaitForWindowExposed(&root));
        const auto ds = namingDefects(&root);
        const QStringList r = rules(ds);
        for (const char* expected : {"dialog.title", "name.missing", "name.weak", "name.role", "name.duplicate", "name.mnemonic", "view.name",
                                     "view.heading", "label.hidden"})
            QVERIFY2(r.contains(expected), qPrintable(QString("missing %1 in:\n%2").arg(expected, render(ds))));
        for (const auto& d : ds) {
            QVERIFY2(!d.path.contains("Export the song"), qPrintable(render(ds)));  // good names are not flagged
            QVERIFY2(!d.path.contains("Stream answers"), qPrintable(render(ds)));
        }
        // Fixing the planted defects clears them.
        root.setWindowTitle("Planted");
        unnamed->setText("Open the plan");
        symbol->setAccessibleName("Add a track");
        role->setText("Save");
        dupB->setText("Apply to all tracks");
        mnemonic->setAccessibleName("Go to bar");
        table->setAccessibleName("Bars");
        table->setHorizontalHeaderLabels({"Bar", "Chord"});
        status->setAccessibleName(QString());
        status->setAccessibleDescription("Session status");
        QVERIFY2(namingDefects(&root).isEmpty(), qPrintable(render(namingDefects(&root))));
        QCOMPARE(spokenName(status), QString("Running role 3 of 5"));  // the live text is what is spoken
    }
    void windowScanHasNoDefects() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        loadSong(w);
        QList<NamingDefect> all = namingDefects(&w);
        int scanned = countActionable(&w);
        for (auto* dock : w.findChildren<QDockWidget*>()) {
            if (w.tabifiedDockWidgets(dock).isEmpty()) continue;
            dock->raise();
            settle();
            all += namingDefects(dock);
            scanned += countActionable(dock);
        }
        checkAgainstExclusions(all);
        QVERIFY(scanned > 150);
        qInfo("window naming scan: %d actionable controls checked", scanned);
    }
    void dialogScanHasNoDefects() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        CompositionWizard wizard(&w);
        KeyboardShortcutsDialog shortcuts(w.keyActionMap(), &w);
        qt::ConsentRequest req;
        req.providerName = "claude@api.anthropic.com";
        req.destination = "https://api.anthropic.com:443";
        req.dataCategories = qt::defaultDataCategories();
        req.model = "test-model-id";
        ConsentDialog consent(req, &w);
        int scanned = 0;
        QList<NamingDefect> all;
        for (QDialog* dlg : std::initializer_list<QDialog*>{&wizard, w.extensionsDialog(), &shortcuts, &consent}) {
            dlg->show();
            QVERIFY(QTest::qWaitForWindowExposed(dlg));
            all += namingDefects(dlg);
            scanned += countActionable(dlg);
            dlg->hide();
        }
        checkAgainstExclusions(all, false);  // the exclusions concern window panels only
        qInfo("dialog naming scan: %d actionable controls checked", scanned);
    }
    void statusLabelsSpeakTheirText() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto* status = w.composerSession()->findChild<QLabel*>("sessionStatus");
        QVERIFY(status);
        QVERIFY(!status->text().isEmpty());
        QCOMPARE(spokenName(status), status->text().simplified());
        QVERIFY(!status->accessibleDescription().isEmpty());  // the caption moved to the description
    }
    void trackRowsAreSpoken() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        loadSong(w);
        TrackPanel* tp = w.trackPanel();
        const auto& tracks = w.document()->comp().tracks;
        QCOMPARE(tp->rowCount(), static_cast<int>(tracks.size()));
        auto check = [&](roll::Theme theme) {
            for (int i = 0; i < tp->rowCount(); ++i) {
                const Track& t = w.document()->comp().tracks[static_cast<std::size_t>(i)];
                const roll::TrackStyle st = roll::trackStyle(roll::TrackPalette::builtin(), t.id, theme);
                QTableWidgetItem* it = tp->item(i, 0);
                QVERIFY(it);
                const QString spoken = it->data(Qt::AccessibleTextRole).toString();
                QVERIFY2(spoken.startsWith(QString("Track %1, ").arg(QString::fromStdString(st.label))), qPrintable(spoken));
                QVERIFY2(spoken.contains(QString::fromStdString(t.name)), qPrintable(spoken));
                QVERIFY2(spoken.contains("colour " + QString::fromStdString(roll::colorWords(st.color))), qPrintable(spoken));
                QVERIFY2(spoken.contains(QString::fromUtf8(roll::patternName(st.pattern).data()) + " pattern"), qPrintable(spoken));
                QVERIFY2(spoken.contains("role "), qPrintable(spoken));
                const QColor swatch = it->data(Qt::DecorationRole).value<QColor>();
                QCOMPARE(swatch, QColor(st.color.r, st.color.g, st.color.b));
            }
        };
        check(roll::Theme::Light);
        w.applyTheme("dark");
        settle();
        check(roll::Theme::Dark);
        // States follow edits: mute track 0 through its check box.
        auto* mute = qobject_cast<QCheckBox*>(tp->cellWidget(0, TrackPanel::Mute));
        QVERIFY(mute);
        // US1/AC3: the toggle's on/off state is exposed as an accessible state, not only drawn.
        QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(mute);
        QVERIFY(ai && ai->state().checkable && !ai->state().checked);
        QVERIFY(spokenName(mute).startsWith("Mute "));
        mute->setChecked(true);
        QVERIFY(QAccessible::queryAccessibleInterface(mute)->state().checked);
        settle();
        QVERIFY2(tp->item(0, 0)->data(Qt::AccessibleTextRole).toString().endsWith("muted"), qPrintable(tp->item(0, 0)->data(Qt::AccessibleTextRole).toString()));
    }

private:
    static int countActionable(QWidget* root) {
        int n = 0;
        for (QWidget* c : root->findChildren<QWidget*>())
            if (c->window() == root->window() && c->isVisibleTo(root->window()) && isActionable(c)) ++n;
        return n;
    }
    static void checkAgainstExclusions(QList<NamingDefect> all, bool applyExclusions = true) {
        QStringList stale;
        for (const auto& e : kExclusions) {
            if (!e.rule || !applyExclusions) continue;
            const auto before = all.size();
            all.erase(std::remove_if(all.begin(), all.end(), [&](const NamingDefect& d) { return d.rule == e.rule && d.path.contains(e.pathFragment); }),
                      all.end());
            if (all.size() == before) stale << QString("%1 %2 (%3)").arg(e.rule, e.pathFragment, e.owner);
        }
        QVERIFY2(all.isEmpty(), qPrintable(render(all)));
        QVERIFY2(stale.isEmpty(), qPrintable("stale exclusions: " + stale.join("; ")));
    }
};

QTEST_MAIN(TestAccessibleNaming)
#include "test_accessible_naming.moc"
