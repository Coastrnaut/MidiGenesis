// MG-388 candidate promotion in the studio on real temporary workspaces (SQLite): an assistant's saved candidate is
// listed with its role and provider, kept as a named alternative (main's head unchanged, the alternative's head is the
// candidate with the same content hash), then staged and accepted into main (one new version whose second parent is the
// candidate); after closing and reopening the workspace the alternative, the name and the candidate's hash are intact;
// the window's Promote candidate command exists with an access key and runs the same path. No provider exists here.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Promote";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.program = 33;
    for (int i = 0; i < 6; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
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
// Saves an assistant candidate (notes changed from `from`) through the shared candidate path.
ws::SavedCandidate saveOne(StudioDocument& doc, int from) {
    auto& svc = *doc.workspaceService();
    auto head = svc.snapshot(doc.activeBranch().toStdString()).value();
    Composition c = head.envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(from)].pitch += 7;
    return ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "darker bass", "", ws::ProviderRef{"local-qwen", "qwen3"})
        .value();
}
}  // namespace

class TestStudioPromotion : public QObject {
    Q_OBJECT
private slots:
    void alternativeAndStagedPatch();
    void windowCommand();
};

void TestStudioPromotion::alternativeAndStagedPatch() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    QString candRev, candHash;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed(), "seed");
        const auto saved = saveOne(doc, 4);
        candRev = QString::fromStdString(saved.revision.str());
        candHash = QString::fromStdString(saved.hash);
        const auto entries = doc.candidateEntries();
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.front().revision, candRev);
        QVERIFY(entries.front().text.contains("bass") && entries.front().text.contains("local-qwen"));
        const QString mainHead = QString::fromStdString(doc.bridge()->head().token.str());
        QString why;
        QVERIFY2(doc.promoteToAlternative(candRev, candHash, "Darker bass", "Darker bass take", &why), qPrintable(why));
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.str()), mainHead);  // main untouched
        QVERIFY(!doc.promoteToAlternative(candRev, QString(64, 'a'), "Other", "", &why));
        QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.promote.hash"));
        auto staged = doc.stagePromotion(candRev, candHash, &why);
        QVERIFY2(staged.has_value(), qPrintable(why));
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.str()), mainHead);  // staging writes nothing
        const auto oldHead = doc.bridge()->head().revision.id;
        QVERIFY2(doc.acceptPromotion(*staged, "take it", &why), qPrintable(why));
        const auto& head = doc.bridge()->head();
        QCOMPARE(head.revision.parents.size(), std::size_t(2));
        QVERIFY(head.revision.parents[0] == oldHead);
        QCOMPARE(QString::fromStdString(head.revision.parents[1].str()), candRev);
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    auto alt = again.workspaceService()->snapshot("Darker bass");
    QVERIFY(alt.ok());
    QCOMPARE(QString::fromStdString(alt->revision.id.str()), candRev);
    QCOMPARE(QString::fromStdString(alt->token.contentHash), candHash);
    QCOMPARE(QString::fromStdString(again.workspaceService()->findVersionName("Darker bass take")->revision.str()), candRev);
    QVERIFY(again.workspaceService()->verifyGraph(true).take().ok());
}

void TestStudioPromotion::windowCommand() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    auto* promote = w.findChild<QAction*>("actionPromoteCandidate");
    QVERIFY(promote);
    QVERIFY(promote->text().contains('&'));
    auto* doc = w.document();
    QVERIFY(doc->attached());
    QVERIFY(doc->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 5000);  // the window stores the gesture after its debounce
    QCOMPARE(doc->workspaceService()->snapshot("main")->envelope.score.tracks.size(), std::size_t(1));
    const auto saved = saveOne(*doc, 2);
    const QString mainHead = QString::fromStdString(doc->bridge()->head().token.str());
    QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(saved.revision.str()), "alternative", "Window alternative"));
    QCOMPARE(QString::fromStdString(doc->bridge()->head().token.str()), mainHead);
    QVERIFY(doc->workspaceService()->snapshot("Window alternative").ok());
    QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(saved.revision.str()), "stage"));
    QVERIFY(QString::fromStdString(doc->bridge()->head().token.str()) != mainHead);
}

MG_QTEST_MAIN(test_studio_promotion, TestStudioPromotion)
#include "test_studio_promotion.moc"
