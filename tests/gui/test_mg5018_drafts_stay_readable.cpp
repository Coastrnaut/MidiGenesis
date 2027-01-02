// MG-5018: what the song takes of the typed texts, it gives back at the next opening. A line break takes two bytes in the stored
// form, so texts of less than 4 MiB can be too long together; then the window says so and keeps the text.
#include "mg_test_main.h"
#include <QDir>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kPlan = QStringLiteral("MGL 1\nCOMPOSITION \"kept\"\n# für dich\n");
const std::string kLines(ws::kMaxDraftTextBytes, '\n');  // 2 MiB when stored

struct Song {
    QTemporaryDir d;
    QString dir() const { return d.filePath("song.mgworkspace"); }
    // A song whose main branch has these drafts, stored as an earlier version did: whatever their length.
    void make(const std::map<std::string, std::string>& texts) {
        QVERIFY(QDir().mkpath(dir()));
        auto store = ws::SqliteWorkspaceStore::open(QDir(dir()).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toUtf8().toStdString());
        QVERIFY(store.ok());
        auto song = ws::WorkspaceService::create(*store.value(), "Drafts");
        QVERIFY(song.ok());
        Json drafts = Json::object(), bundle = Json::object();
        for (const auto& [key, text] : texts) drafts[key] = Json(text);
        bundle["schema"] = Json(ws::kDraftBundleSchema);
        bundle["drafts"] = std::move(drafts);
        QVERIFY(song->checkpoint("main", ws::CheckpointReason::Manual, bundle.dump(), ws::Actor::user()).ok());
    }
    std::unique_ptr<MainWindow> window() const {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir();
        o.workspaceRecoveryPrompt = false;
        return std::make_unique<MainWindow>(o);
    }
};
std::string stored(MainWindow& w, const char* key) {
    const auto read = ws::latestDrafts(*w.document()->workspaceService(), "main");  // without any draft when it can't be read
    return read.ok() ? read.value().get(key).value_or("-") : std::string("no answer");
}
void type(MainWindow& w, const QString& text) { w.mglEditor()->textEdit()->setPlainText(text); }
}  // namespace

class TestMg5018DraftsStayReadable : public QObject {
    Q_OBJECT
private slots:
    // The fault as found: less than 4 MiB of text was stored and gone at the next opening.
    void aTextThatFitsComesBackAndOneThatDoesNotIsRefused() {
        Song s;
        s.make({{"full.1", kLines}, {"full.2", kLines.substr(4000)}});  // room for less than 8000 bytes
        const QString later = kPlan + QStringLiteral("# later\n").repeated(1000);
        {
            auto w = s.window();
            QVERIFY(w->document()->workspaceService());
            type(*w, kPlan);
            QVERIFY(!w->mglEditor()->planStateText().contains(QStringLiteral("Not stored")));
            QVERIFY(w->document()->checkpointStage().ok());
            type(*w, later);
            const QString said = w->mglEditor()->planStateText();
            QVERIFY2(said.contains(QStringLiteral("Not stored with the song: the texts of this branch would need more than 4 MiB when stored")) &&
                         said.contains(QStringLiteral("only in this window")),
                     qPrintable(said));
            QVERIFY(w->document()->checkpointStage().ok());
            QCOMPARE(stored(*w, "mgl.source"), kPlan.toStdString());  // what was stored before stays
            QCOMPARE(w->mglEditor()->planText(), later);
            QVERIFY(w->close());
        }
        auto w = s.window();
        QVERIFY(w->document()->workspaceService());
        QCOMPARE(w->mglEditor()->planText(), kPlan);
        QCOMPARE(stored(*w, "full.1"), kLines);
        QCOMPARE(stored(*w, "full.2"), kLines.substr(4000));
    }

    // Stored by an earlier version above the limit: shown again, also after this version has saved the branch.
    void draftsFromBeforeAreShown() {
        Song s;
        s.make({{"mgl.source", kPlan.toStdString()}, {"full.1", kLines}, {"full.2", kLines}, {"full.3", kLines}});
        const QString shorter = QStringLiteral("MGL 1\n# shorter\n");
        for (const QString& expected : {kPlan, kPlan}) {  // opening and closing store the branch again
            auto w = s.window();
            QVERIFY(w->document()->workspaceService());
            QCOMPARE(w->mglEditor()->planText(), expected);
            QCOMPARE(stored(*w, "full.3"), kLines);
            QVERIFY(w->close());
        }
        auto w = s.window();
        type(*w, kPlan + QStringLiteral("# longer\n"));
        QVERIFY(w->mglEditor()->planStateText().contains(QStringLiteral("Not stored with the song")));
        type(*w, shorter);
        QVERIFY(!w->mglEditor()->planStateText().contains(QStringLiteral("Not stored")));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "mgl.source"), shorter.toStdString());
        QCOMPARE(stored(*w, "full.3"), kLines);
    }
};

MG_QTEST_MAIN(test_mg5018_drafts_stay_readable, TestMg5018DraftsStayReadable)
#include "test_mg5018_drafts_stay_readable.moc"
