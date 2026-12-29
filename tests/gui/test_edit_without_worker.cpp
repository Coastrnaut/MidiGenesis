// MG-1741 (CAP-0272, backlog.cap_0272.ac01_edit_without_worker): the real sample extension is enabled in a temporary
// extensions folder, then its worker process is ended (the state after a crash). Score edits still apply and undo; the
// Tools command names itself unavailable with the reason and the way back; using it is refused with that reason and the
// score stays the same; the Extensions window row says so. Nothing restarts the worker: only enabling it again does.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QFile>
#include <QMenu>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/extensions.h"
#include "midigenesis/workspace/service.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
gen::ComposeRequest shortSong() { gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:8"; r.seed = 5; return r; }
MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
// Copies the sample extension under `id` (a second copy gets its own id) into the extensions folder.
bool plantExtension(const QString& dir, const QString& id, bool withProgram = true) {
    const QString to = dir + "/" + id;
    QDir().mkpath(to);
    if (withProgram && !QFile::copy(QString(MG_SAMPLE_EXTENSION), to + "/sample_extension.exe")) return false;
    QFile in(QString(MG_FIXTURE_DIR) + "/../../plugins/sample_extension/extension.json");
    if (!in.open(QIODevice::ReadOnly)) return false;
    QByteArray m = in.readAll();
    m.replace("\"sample_extension\"", "\"" + id.toUtf8() + "\"");
    QFile out(to + "/extension.json");
    return out.open(QIODevice::WriteOnly) && out.write(m) == m.size();
}
int rowOf(ExtensionsDialog* d, const QString& id) {
    for (int i = 0; i < d->rows(); ++i) if (d->idAt(i) == id) return i;
    return -1;
}
QString statusOf(ExtensionsDialog* d, const QString& id) {
    auto* t = d->findChild<QTableWidget*>("extensionsTable");
    const int r = rowOf(d, id);
    return t && r >= 0 && t->item(r, 4) ? t->item(r, 4)->text() : QString();
}
bool editVelocity(StudioDocument& doc) {
    return doc.apply(QStringLiteral("edit"), [](Composition& c) {
        for (auto& t : c.tracks) if (!t.notes.empty()) { t.notes[0].velocity = t.notes[0].velocity == 33 ? 34 : 33; return okStatus(); }
        return Status::fail("test.empty", "no note");
    });
}
}  // namespace

class TestEditWithoutWorker : public QObject {
    Q_OBJECT
private slots:
    void editsGoOnAndTheCommandSaysWhy() {
        QTemporaryDir d;
        auto o = opts(d);
        QVERIFY(plantExtension(o.extensionDir, "sample_extension"));
        QVERIFY(plantExtension(o.extensionDir, "second_copy"));
        QVERIFY(plantExtension(o.extensionDir, "no_program", false));
        MainWindow w(o);
        w.document()->setComposition(gen::composeSong(shortSong()).value(), "t");
        auto* dlg = w.extensionsDialog();
        auto* gen = w.findChild<QAction*>("actionGenerateExtension");
        QVERIFY(gen);
        const QString plain = gen->text();
        QVERIFY(dlg->enableRow(rowOf(dlg, "sample_extension")).ok());

        // could not start: the row names why; the command is not affected by it
        QVERIFY(!dlg->enableRow(rowOf(dlg, "no_program")).ok());
        QVERIFY2(statusOf(dlg, "no_program").startsWith("disabled (could not start:"), qPrintable(statusOf(dlg, "no_program")));

        // the worker stops; nothing restarts it
        w.extensionHost().endWorker("sample_extension");
        QVERIFY(w.extensionHost().workerStopped("sample_extension"));
        QVERIFY(!w.extensionHost().enabled("sample_extension"));

        // score edits still apply and undo
        const auto before = toJson(w.document()->comp()).dump();
        QVERIFY(editVelocity(*w.document()));
        QVERIFY(toJson(w.document()->comp()).dump() != before);
        QVERIFY(editVelocity(*w.document()));
        w.document()->undo();
        QVERIFY(toJson(w.document()->comp()).dump() != before);
        w.document()->undo();
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        QVERIFY(editVelocity(*w.document()));
        const auto edited = toJson(w.document()->comp()).dump();

        // the command names itself unavailable, with the reason and the way back, in text
        auto* tools = qobject_cast<QMenu*>(gen->parent());
        QVERIFY(tools);
        emit tools->aboutToShow();
        QCOMPARE(gen->text(), plain + " - unavailable");
        QVERIFY(gen->statusTip().contains("worker process of extension sample_extension stopped"));
        QVERIFY(gen->statusTip().contains("Enable it again in Tools > Extensions"));
        QCOMPARE(gen->toolTip(), gen->statusTip());
        QVERIFY(gen->isEnabled());  // usable, so it can say why

        // used anyway: refused with the reason, no proposal, the score unchanged
        auto st = w.generateFromExtension("sample_extension");
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QString("extension.worker_unavailable"));
        gen->trigger();
        QVERIFY2(w.statusBar()->currentMessage().contains("worker process stopped"), qPrintable(w.statusBar()->currentMessage()));
        QVERIFY(!w.hasSelectionProposal());
        QCOMPARE(toJson(w.document()->comp()).dump(), edited);
        auto direct = w.extensionHost().generate("sample_extension", 0, 960, 48, 72);
        QCOMPARE(QString::fromStdString(direct.error().code), QString("extension.worker_unavailable"));
        QVERIFY(!w.extensionHost().enabled("sample_extension"));  // asking did not restart it

        // the window row says so
        dlg->rescan();
        QCOMPARE(statusOf(dlg, "sample_extension"), QString("unavailable: its worker process stopped; enable it again"));

        // a second, running extension stays usable and the command loses its remark
        QVERIFY(dlg->enableRow(rowOf(dlg, "second_copy")).ok());
        emit tools->aboutToShow();
        QCOMPARE(gen->text(), plain);
        QVERIFY(gen->statusTip().isEmpty());
        QVERIFY(w.generateFromExtension("sample_extension").error().code == "extension.worker_unavailable");
        dlg->disableRow(rowOf(dlg, "second_copy"));

        // enabling it again brings the command back without a remark
        QVERIFY(dlg->enableRow(rowOf(dlg, "sample_extension")).ok());
        emit tools->aboutToShow();
        QCOMPARE(gen->text(), plain);
        QCOMPARE(statusOf(dlg, "sample_extension"), QString("enabled (isolated process)"));
        dlg->disableRow(rowOf(dlg, "sample_extension"));
        QCOMPARE(statusOf(dlg, "sample_extension"), QString("disabled"));
    }
    void noExtensionStaysNoExtension() {  // edge: nothing enabled -> the old wording, nothing about workers
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* gen = w.findChild<QAction*>("actionGenerateExtension");
        const QString plain = gen->text();
        emit qobject_cast<QMenu*>(gen->parent())->aboutToShow();
        QCOMPARE(gen->text(), plain);
        gen->trigger();
        QVERIFY(w.statusBar()->currentMessage().startsWith("No extension is enabled"));
    }
    void editsAreStoredWithTheWorkerStopped() {  // FR-001, SC-001: every edit is a stored version, there after a reopen
        QTemporaryDir d;
        auto o = opts(d);
        o.workspaceDir = d.filePath("song.mgworkspace");
        QVERIFY(plantExtension(o.extensionDir, "sample_extension"));
        std::string edited;
        std::size_t versions = 0;
        {
            MainWindow w(o);
            auto* doc = w.document();
            QVERIFY(doc->attached());
            QVERIFY(doc->setComposition(gen::composeSong(shortSong()).value(), "t"));
            QVERIFY(w.extensionsDialog()->enableRow(rowOf(w.extensionsDialog(), "sample_extension")).ok());
            w.extensionHost().endWorker("sample_extension");
            QVERIFY(w.extensionHost().workerStopped("sample_extension"));
            QVERIFY(doc->flushAutosave());
            versions = doc->workspaceService()->history("main", ws::kMaxHistoryLimit).value().size();
            for (int i = 0; i < 3; ++i) QVERIFY(editVelocity(*doc));
            QVERIFY(doc->flushAutosave());
            QCOMPARE(doc->workspaceService()->history("main", ws::kMaxHistoryLimit).value().size(), versions + 3);
            edited = toJson(doc->comp()).dump();
            QVERIFY(w.close());
        }
        StudioDocument again;
        QVERIFY(again.attachWorkspace(o.workspaceDir).ok());
        QCOMPARE(toJson(again.comp()).dump(), edited);
        QVERIFY(again.workspaceService()->history("main", ws::kMaxHistoryLimit).value().size() >= versions + 3);
    }
};

MG_QTEST_MAIN(test_edit_without_worker, TestEditWithoutWorker)
#include "test_edit_without_worker.moc"
