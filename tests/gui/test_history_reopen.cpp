// MG-2255 AC-1 (CAP-0614, backlog.cap_0614.ac01_show_revision_across_reopen): on a real temporary workspace (SQLite),
// a branch with more than 1,000 versions is closed and reopened; the studio's version list (Edit > Restore version)
// lists every version, newest first, each once, numbers strictly decreasing by one; restoring the oldest appends exactly
// one version with the restored content and leaves every earlier entry unchanged. A short history and an explicit
// limit keep their behaviour, and the service's paged read refuses a bad limit and a version off the branch's line.
// No provider here.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(const char* title) {
    Composition c;
    c.title = title;
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 4; ++i) {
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
bool contiguous(const QList<StudioDocument::HistoryEntry>& h) {
    for (int i = 1; i < h.size(); ++i)
        if (h[i].number != h[i - 1].number - 1) return false;
    return true;
}
}  // namespace

class TestHistoryReopen : public QObject {
    Q_OBJECT
private slots:
    void everyVersionAfterReopen();
    void shortHistoryAndLimits();
};

void TestHistoryReopen::everyVersionAfterReopen() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    constexpr int kEdits = 1005;
    QList<StudioDocument::HistoryEntry> before;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed("Long"), "seed");
        for (int i = 0; i < kEdits; ++i)
            QVERIFY(doc.apply(QStringLiteral("edit %1").arg(i), [i](Composition& c) {
                c.tracks[0].notes[static_cast<std::size_t>(i % 4)].velocity = 20 + (i % 100);
                return okStatus();
            }));
        before = doc.historyEntries();
        QVERIFY(doc.shutdown().ok());
    }
    QVERIFY2(before.size() > 1000, qPrintable(QString::number(before.size())));
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    QElapsedTimer t;
    t.start();
    const auto h = again.historyEntries();
    qInfo("listed %lld versions in %lld ms", static_cast<long long>(h.size()), static_cast<long long>(t.elapsed()));
    QCOMPARE(h.size(), before.size());                                  // FR-003: the same list after reopening
    QVERIFY(h.size() >= kEdits + 1);                                    // FR-001: every edit plus the seed
    QVERIFY(contiguous(h));                                             // newest first, each once
    for (int i = 0; i < h.size(); ++i) QCOMPARE(h[i].revision, before[i].revision);
    auto graph = again.workspaceService()->graph();
    QVERIFY(graph.ok());
    QCOMPARE(static_cast<qsizetype>(graph.value().records().size()), h.size());  // one branch: the list is the graph
    QCOMPARE(again.historyEntries(1).size(), 1);                        // FR-002
    QCOMPARE(again.historyEntries(5000).size(), 1000);

    const auto oldest = h.back();
    const auto oldScore = again.workspaceService()->snapshotAt(oldest.revision.toStdString());
    QVERIFY(oldScore.ok());
    const auto lastScore = again.workspaceService()->snapshotAt(h.front().revision.toStdString());
    QVERIFY(lastScore.ok());
    QString err;
    QVERIFY2(again.restoreVersion(oldest.revision, &err), qPrintable(err));
    const auto after = again.historyEntries();
    QCOMPARE(after.size(), h.size() + 1);                               // FR-004: exactly one appended
    QVERIFY(contiguous(after));
    for (int i = 0; i < h.size(); ++i) QCOMPARE(after[i + 1].revision, h[i].revision);
    const auto top = again.workspaceService()->snapshotAt(after.front().revision.toStdString());
    QVERIFY(top.ok());
    // The oldest version is the workspace's empty start, so the whole songs are compared, not their first part.
    QVERIFY(toJson(top->envelope.score).dump() == toJson(oldScore->envelope.score).dump());
    QVERIFY(toJson(lastScore->envelope.score).dump() != toJson(oldScore->envelope.score).dump());  // the restore changed the head

    auto& svc = *again.workspaceService();
    const std::string branch = "main";
    QCOMPARE(svc.historyFrom(branch, h[1].revision.toStdString(), 0).error().code, std::string("ws.service.limit"));
    QCOMPARE(svc.historyFrom(branch, "rev_not_here", 10).error().code, std::string("ws.service.revision"));
    auto page = svc.historyFrom(branch, h[1].revision.toStdString(), 3);
    QVERIFY(page.ok());
    QCOMPARE(page->size(), std::size_t{3});
    QCOMPARE(QString::fromStdString(page->front().record.id.str()), h[1].revision);
    QVERIFY(again.shutdown().ok());
}

void TestHistoryReopen::shortHistoryAndLimits() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    int n = 0;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed("Short"), "seed");
        QVERIFY(doc.apply("one", [](Composition& c) { c.tracks[0].notes[0].pitch += 1; return okStatus(); }));
        n = doc.historyEntries().size();
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    const auto h = again.historyEntries();
    QCOMPARE(h.size(), n);
    QCOMPARE(n, 3);  // the empty start, the seed and one edit
    QVERIFY(contiguous(h));
    QCOMPARE(again.historyEntries(1).size(), 1);
    QVERIFY(again.shutdown().ok());
}

MG_QTEST_MAIN(test_history_reopen, TestHistoryReopen)
#include "test_history_reopen.moc"
