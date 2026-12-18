// MG-3635 (F26): the experiment monitor panel, offscreen. A synthetic experiment folder (three runs, two stored
// revisions with charts, one private pointer) drives: queue filters and keyboard navigation, title details with the
// revision tree, protected diff, score explanations and evidence links, a slow source that must not block the event
// loop, a newer refresh that wins over an older slow answer (stale data), a vanished folder and its reconnect, Cancel
// (confirmed, declined, refused for a finished run) and Rollback (applied, then refused as stale and with no earlier
// selection). No network, no provider, no DAW.
#include "mg_test_main.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#include "experiment_monitor_panel.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/revision_store.h"

using namespace mg;
using namespace mg::gui;
namespace fs = std::filesystem;

namespace {
const std::string kRunning = "0123456789abcdef0123456789abcdef";
const std::string kRetained = "fedcba9876543210fedcba9876543210";
const std::string kFailed = "00000000000000000000000000000124";

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

void makeRun(const fs::path& root, const std::string& id, const std::string& title, const std::string& resultJson) {
    const fs::path d = root / ("experiment-" + id);
    write(d / "experiment.json", "{\"run_id\":\"" + id + "\",\"plan\":\"p\"}");
    write(d / "plan.json", "{\"title\":\"" + title + "\",\"question\":\"Does the bass lift " + title +
                               "?\",\"plan\":{\"locks\":[\"DRUMS\",{\"lane\":\"LEAD\"}]}}");
    if (!resultJson.empty()) write(d / "result.json", resultJson);
}

fs::path makeFolder(const QTemporaryDir& tmp) {
    const fs::path root = tmp.path().toStdString();
    makeRun(root, kRunning, "146",
            R"({"schema":"mg.experiment.result/1","stop":"running","decision":"retain","promoted":false,"decisions":[
              {"id":"bass-up","state":"completed","delta":{"chart":0.012,"midi":0.010},"delta_from_original":{"chart":0.02,"midi":0.018},
               "eligible":true,"useful":true,"terms":{"groove":0.81,"contour":0.77},"proof":"p1","manifest":"0000"},
              {"id":"bass-up-again","state":"alias","alias":"bass-up"},
              {"id":"drums-off","state":"pending","control":true}]})");
    makeRun(root, kRetained, "073", R"({"stop":"round complete","state":"retained","decision":"retain","decisions":[]})");
    makeRun(root, kFailed, "124", R"({"stop":"required comparison failed","decision":"retain","decisions":[{"id":"x","state":"failed","reason":"reader drift"}]})");
    write(root / ("experiment-" + kRunning) / "work" / "p1" / "manifest.json", "{}");
    const std::string before = "TITLE t\nDRUMS x . x .\nBASS c . e .\nLEAD g a b c\n";
    const std::string after = "TITLE t\nDRUMS x x x .\nBASS c . f .\nLEAD g a b c\n";
    write(root / "charts" / "r1.mgchart", before);
    write(root / "charts" / "r2.mgchart", after);
    write(root / "revisions" / "r1.json", "{\"id\":\"r1\",\"title\":\"146\",\"label\":\"installed\",\"chart\":\"charts/r1.mgchart\",\"verified\":true,"
                                          "\"source_sha256\":\"" + sha256Hex(before) + "\"}");
    write(root / "revisions" / "r2.json", "{\"id\":\"r2\",\"parent\":\"r1\",\"title\":\"146\",\"label\":\"private step\",\"chart\":\"charts/r2.mgchart\","
                                          "\"verified\":true,\"source_sha256\":\"" + sha256Hex(after) + "\"}");
    write(root / "pointers" / "146.json", R"({"title":"146","revision":"r2","generation":4,"prior":["r1"]})");
    return root;
}

// Wraps a source and delays every listRuns call, to prove reads never run on the UI thread.
class SlowSource : public monitor::MonitorSource {
public:
    SlowSource(std::shared_ptr<monitor::MonitorSource> inner, int ms) : inner_(std::move(inner)) { delayMs = ms; }
    std::atomic<int> delayMs{0};
    Result<std::vector<monitor::RunRow>> listRuns() override {
        const int delay = delayMs.load();
        auto rows = inner_->listRuns();  // read first, answer late: a slow answer carries the older state
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        return rows;
    }
    Result<monitor::RunDetail> detail(const std::string& id) override { return inner_->detail(id); }
    Result<std::vector<monitor::DiffLine>> diff(const std::string& r, const std::string& a, const std::string& b) override { return inner_->diff(r, a, b); }
    Status requestCancel(const std::string& id) override { return inner_->requestCancel(id); }
    Result<monitor::PointerState> rollback(const std::string& t, std::int64_t g) override { return inner_->rollback(t, g); }

private:
    std::shared_ptr<monitor::MonitorSource> inner_;
};

QTreeWidget* queueOf(ExperimentMonitorPanel& p) { return p.findChild<QTreeWidget*>(QStringLiteral("monitorQueue")); }
int visible(QTreeWidget* t) {
    int n = 0;
    for (int i = 0; i < t->topLevelItemCount(); ++i) n += t->topLevelItem(i)->isHidden() ? 0 : 1;
    return n;
}
bool loadRuns(ExperimentMonitorPanel& p) {
    QSignalSpy spy(&p, &ExperimentMonitorPanel::runsLoaded);
    p.refresh();
    return spy.wait(10000);
}
bool select(ExperimentMonitorPanel& p, const std::string& runId) {
    auto* q = queueOf(p);
    for (int i = 0; i < q->topLevelItemCount(); ++i)
        if (q->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString() == runId) {
            q->setCurrentItem(q->topLevelItem(i));
            return true;
        }
    return false;
}
bool openDetail(ExperimentMonitorPanel& p) {
    QSignalSpy spy(&p, &ExperimentMonitorPanel::detailLoaded);
    p.openSelected();
    return spy.wait(10000);
}
}  // namespace

class TestExperimentMonitor : public QObject {
    Q_OBJECT
private slots:
    void queueFiltersAndKeyboard();
    void detailsRevisionsDiffScoresEvidence();
    void longReadsDoNotBlock();
    void staleAnswerIsDropped();
    void reconnectAfterFolderReturns();
    void cancelIsConfirmedAndBounded();
    void rollbackChecksGeneration();
    void storeStatesAndDiff();
    void lifecycleWorkspacesListed();
    void rollbackThroughRevisionStore();
};

void TestExperimentMonitor::queueFiltersAndKeyboard() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    panel.resize(900, 600);
    panel.show();
    QVERIFY(loadRuns(panel));
    auto* q = queueOf(panel);
    QCOMPARE(q->topLevelItemCount(), 3);
    QVERIFY(panel.connected());
    auto* filter = panel.findChild<QLineEdit*>(QStringLiteral("monitorFilter"));
    auto* state = panel.findChild<QComboBox*>(QStringLiteral("monitorStateFilter"));
    filter->setText(QStringLiteral("146"));
    QCOMPARE(visible(q), 1);
    filter->clear();
    state->setCurrentIndex(state->findData(QStringLiteral("failed")));
    QCOMPARE(visible(q), 1);
    state->setCurrentIndex(state->findData(QStringLiteral("retained")));
    QCOMPARE(visible(q), 1);
    state->setCurrentIndex(0);
    QCOMPARE(visible(q), 3);
    // Keyboard: Ctrl+F reaches the filter, Escape clears it, arrows move in the queue, Return opens details.
    panel.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&panel));
    q->setFocus();
    QTest::keyClick(q, Qt::Key_F, Qt::ControlModifier);
    QTRY_VERIFY(filter->hasFocus());
    QTest::keyClicks(filter, QStringLiteral("124"));
    QCOMPARE(visible(q), 1);
    QTest::keyClick(filter, Qt::Key_Escape);
    QCOMPARE(filter->text(), QString());
    QCOMPARE(visible(q), 3);
    q->setFocus();
    q->setCurrentItem(q->topLevelItem(0));
    QTest::keyClick(q, Qt::Key_Down);
    QCOMPARE(q->currentItem(), q->topLevelItem(1));
    QSignalSpy detail(&panel, &ExperimentMonitorPanel::detailLoaded);
    QTest::keyClick(q, Qt::Key_Return);
    QVERIFY(detail.wait(10000));
    QVERIFY(panel.detail().has_value());
    QCOMPARE(QString::fromStdString(panel.detail()->row.runId), panel.selectedRunId());
}

void TestExperimentMonitor::detailsRevisionsDiffScoresEvidence() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    QVERIFY(loadRuns(panel));
    QVERIFY(select(panel, kRunning));
    QVERIFY(openDetail(panel));
    const auto& d = *panel.detail();
    QCOMPARE(QString::fromStdString(d.row.title), QStringLiteral("146"));
    QCOMPARE(QString::fromStdString(d.row.state), QStringLiteral("running"));
    QVERIFY(d.protectedLanes == (std::vector<std::string>{"DRUMS", "LEAD"}));
    QVERIFY(d.pointer && d.pointer->revision == "r2" && d.pointer->generation == 4);
    // Revision tree: r1 -> r2 (current) -> candidate bass-up; aliases and controls are not candidates.
    auto* rev = panel.findChild<QTreeWidget*>(QStringLiteral("monitorRevisions"));
    QCOMPARE(rev->topLevelItemCount(), 1);
    auto* r1 = rev->topLevelItem(0);
    QCOMPARE(r1->data(0, Qt::UserRole).toString(), QStringLiteral("r1"));
    QCOMPARE(r1->childCount(), 1);
    auto* r2 = r1->child(0);
    QCOMPARE(r2->text(3), QStringLiteral("current"));
    QCOMPARE(r2->childCount(), 1);
    QVERIFY(r2->child(0)->text(0).contains(QStringLiteral("bass-up")));
    // Protected diff between r1 and r2: the DRUMS line changed (protected), the BASS line changed (free).
    QSignalSpy diffSpy(&panel, &ExperimentMonitorPanel::diffLoaded);
    emit rev->itemActivated(r2, 0);
    QVERIFY(diffSpy.wait(10000));
    const QString diff = panel.findChild<QPlainTextEdit*>(QStringLiteral("monitorDiff"))->toPlainText();
    QVERIFY2(diff.contains(QStringLiteral("2 protected-lane change(s)")), qPrintable(diff));
    QVERIFY(diff.contains(QStringLiteral("-! DRUMS x . x .")));
    QVERIFY(diff.contains(QStringLiteral("+  BASS c . f .")));
    // Score explanations: deltas, distance from the original, named terms, alias and control reasons.
    auto* scores = panel.findChild<QTableWidget*>(QStringLiteral("monitorScores"));
    QCOMPARE(scores->rowCount(), 3);
    QCOMPARE(scores->item(0, 2)->text(), QStringLiteral("0.012000"));
    QVERIFY(scores->item(0, 4)->text().contains(QStringLiteral("0.020000")));
    QVERIFY(scores->item(0, 6)->text().contains(QStringLiteral("groove=0.8100")));
    QVERIFY(scores->item(1, 6)->text().contains(QStringLiteral("same request as bass-up")));
    QVERIFY(scores->item(2, 6)->text().startsWith(QStringLiteral("control")));
    QCOMPARE(scores->item(2, 2)->text(), QStringLiteral("unknown"));
    // Evidence: run records, the proof manifest (recorded digest differs from the file) and both charts (match).
    auto* ev = panel.findChild<QListWidget*>(QStringLiteral("monitorEvidence"));
    QStringList all;
    for (int i = 0; i < ev->count(); ++i) all << ev->item(i)->text();
    const QString text = all.join(QLatin1Char('\n'));
    QVERIFY2(text.contains(QStringLiteral("result.json")) && text.contains(QStringLiteral("plan.json")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("bass-up proof")) && text.contains(QStringLiteral("digest differs")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("charts/r1.mgchart")) && text.contains(QStringLiteral("charts/r2.mgchart")), qPrintable(text));
    for (int i = 0; i < ev->count(); ++i)
        if (ev->item(i)->text().contains(QStringLiteral("chart  charts/"))) QVERIFY(!ev->item(i)->text().contains(QStringLiteral("differs")));
}

void TestExperimentMonitor::longReadsDoNotBlock() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    auto slow = std::make_shared<SlowSource>(std::make_shared<monitor::FolderMonitorSource>(root), 0);
    slow->delayMs = 1500;
    ExperimentMonitorPanel panel(slow);
    QSignalSpy loaded(&panel, &ExperimentMonitorPanel::runsLoaded);
    QElapsedTimer clock;
    clock.start();
    panel.refresh();
    QVERIFY(clock.elapsed() < 200);  // refresh returns at once
    QVERIFY(panel.loading());
    QVERIFY(panel.statusText().startsWith(QStringLiteral("Loading")));
    bool ticked = false;
    QTimer::singleShot(50, [&] { ticked = true; });
    QTRY_VERIFY_WITH_TIMEOUT(ticked, 500);  // the event loop keeps running during the read
    QVERIFY(loaded.isEmpty());
    QVERIFY(loaded.wait(10000));
    QVERIFY(!panel.loading());
    QCOMPARE(static_cast<int>(panel.rows().size()), 3);
}

void TestExperimentMonitor::staleAnswerIsDropped() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    auto slow = std::make_shared<SlowSource>(std::make_shared<monitor::FolderMonitorSource>(root), 0);
    ExperimentMonitorPanel panel(slow);
    slow->delayMs = 1200;
    QSignalSpy loaded(&panel, &ExperimentMonitorPanel::runsLoaded);
    panel.refresh();  // slow, reads 3 runs
    QTest::qWait(100);
    fs::remove_all(root / ("experiment-" + kFailed));
    slow->delayMs = 0;
    panel.refresh();  // fast, reads 2 runs; the slow answer arrives later and must not replace it
    QVERIFY(loaded.wait(10000));
    QCOMPARE(static_cast<int>(panel.rows().size()), 2);
    QTest::qWait(1500);
    QCOMPARE(loaded.count(), 1);
    QCOMPARE(static_cast<int>(panel.rows().size()), 2);
    // A running run whose record has not changed for longer than the stale window is marked.
    ExperimentMonitorPanel strict(std::make_shared<monitor::FolderMonitorSource>(root, -1));
    QVERIFY(loadRuns(strict));
    bool marked = false;
    for (const auto& r : strict.rows()) marked = marked || (r.runId == kRunning && r.stale);
    QVERIFY(marked);
    QVERIFY(queueOf(strict)->findItems(QStringLiteral("running (no update)"), Qt::MatchExactly, 2).size() == 1);
}

void TestExperimentMonitor::reconnectAfterFolderReturns() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    const fs::path moved = root.string() + "-away";
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    QVERIFY(loadRuns(panel));
    QVERIFY(panel.connected());
    fs::rename(root, moved);
    QVERIFY(loadRuns(panel));
    QVERIFY(!panel.connected());
    QVERIFY(panel.statusText().startsWith(QStringLiteral("Disconnected")));
    QCOMPARE(static_cast<int>(panel.rows().size()), 3);  // last rows kept, marked stale
    QVERIFY(queueOf(panel)->topLevelItem(0)->text(2).contains(QStringLiteral("(stale)")));
    QVERIFY(!panel.findChild<QPushButton*>(QStringLiteral("monitorCancel"))->isEnabled());
    fs::rename(moved, root);
    QVERIFY(loadRuns(panel));
    QVERIFY(panel.connected());
    QVERIFY(panel.statusText().startsWith(QStringLiteral("Connected")));
    QVERIFY(!queueOf(panel)->topLevelItem(0)->text(2).contains(QStringLiteral("(stale)")));
}

void TestExperimentMonitor::cancelIsConfirmedAndBounded() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    QVERIFY(loadRuns(panel));
    auto* cancel = panel.findChild<QPushButton*>(QStringLiteral("monitorCancel"));
    const fs::path flag = root / ("experiment-" + kRunning) / "cancel";
    QVERIFY(select(panel, kRetained));
    QVERIFY(!cancel->isEnabled());  // a finished run cannot be cancelled
    QVERIFY(select(panel, kRunning));
    QVERIFY(cancel->isEnabled());
    panel.setConfirm([](const QString&, const QString&) { return false; });
    QSignalSpy done(&panel, &ExperimentMonitorPanel::actionFinished);
    cancel->click();
    QCOMPARE(done.count(), 1);
    QCOMPARE(done.at(0).at(0).toBool(), false);
    QVERIFY(!fs::exists(flag));
    panel.setConfirm([](const QString&, const QString&) { return true; });
    cancel->click();
    QCOMPARE(done.count(), 2);
    QVERIFY(done.at(1).at(0).toBool());
    QVERIFY(fs::exists(flag));
    // The shared service refuses a finished run even when called directly.
    monitor::FolderMonitorSource direct(root);
    const auto refused = direct.requestCancel(kRetained);
    QVERIFY(!refused.ok() && refused.error().code == "monitor.cancel.not_running");
    QVERIFY(!direct.requestCancel("../../etc").ok());
}

void TestExperimentMonitor::rollbackChecksGeneration() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    panel.setConfirm([](const QString&, const QString&) { return true; });
    QVERIFY(loadRuns(panel));
    QVERIFY(select(panel, kRunning));
    QVERIFY(openDetail(panel));
    auto* rollback = panel.findChild<QPushButton*>(QStringLiteral("monitorRollback"));
    QVERIFY(rollback->isEnabled());
    // Someone else changes the selection after the panel read it: the panel's rollback is refused as stale.
    write(root / "pointers" / "146.json", R"({"title":"146","revision":"r2","generation":5,"prior":["r1"]})");
    QSignalSpy done(&panel, &ExperimentMonitorPanel::actionFinished);
    rollback->click();
    QCOMPARE(done.count(), 1);
    QVERIFY(!done.at(0).at(0).toBool());
    QVERIFY(done.at(0).at(1).toString().contains(QStringLiteral("changed since it was read")));
    // After a fresh read the rollback applies: r1 selected, generation 6, the journal has the prior and proposed pointer.
    QVERIFY(openDetail(panel));
    QVERIFY(rollback->isEnabled());
    QSignalSpy reread(&panel, &ExperimentMonitorPanel::detailLoaded);
    rollback->click();
    QCOMPARE(done.count(), 2);
    QVERIFY2(done.at(1).at(0).toBool(), qPrintable(done.at(1).at(1).toString()));
    QVERIFY(reread.wait(10000));
    QVERIFY(panel.detail()->pointer && panel.detail()->pointer->revision == "r1" && panel.detail()->pointer->generation == 6);
    QVERIFY(fs::file_size(root / "pointers" / "146.journal") > 0);
    QVERIFY(!rollback->isEnabled());  // no earlier selection remains
    monitor::FolderMonitorSource direct(root);
    const auto none = direct.rollback("146", 6);
    QVERIFY(!none.ok() && none.error().code == "monitor.rollback.no_prior");
    QVERIFY(!direct.rollback("../146", 6).ok() && direct.rollback("../146", 6).error().code == "monitor.rollback.title");
    // An earlier selection without a verified revision record is never restored; the pointer stays as it was.
    write(root / "pointers" / "u1.json", R"({"title":"u1","revision":"r2","generation":1,"prior":["no-such-revision"]})");
    const auto unverified = direct.rollback("u1", 1);
    QVERIFY(!unverified.ok() && unverified.error().code == "monitor.rollback.unverified");
    QVERIFY(std::ifstream(root / "pointers" / "u1.json").good());
    QVERIFY(!fs::exists(root / "pointers" / "u1.journal"));
}

void TestExperimentMonitor::storeStatesAndDiff() {
    using monitor::runState;
    QCOMPARE(QString::fromStdString(runState(Json::object(), false)), QStringLiteral("queued"));
    auto j = [](const char* text) { return Json::parse(text).value(); };
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"running"})"), true)), QStringLiteral("running"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"cancelled"})"), true)), QStringLiteral("paused"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"budget"})"), true)), QStringLiteral("paused"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"reproof failed: drift"})"), true)), QStringLiteral("failed"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"done","decision":"retain"})"), true)), QStringLiteral("retained"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"done","decision":"select","promoted":true})"), true)), QStringLiteral("completed"));
    QCOMPARE(QString::fromStdString(runState(j(R"({"stop":"running","state":"paused"})"), true)), QStringLiteral("paused"));
    const auto d = monitor::lineDiff("A 1\nB 2\nC 3\n", "A 1\nB 9\nC 3\nD 4\n", {"B"});
    QCOMPARE(static_cast<int>(d.size()), 5);
    QCOMPARE(d[1].op, '-');
    QVERIFY(d[1].protectedLane);
    QCOMPARE(d[2].op, '+');
    QCOMPARE(d[4].op, '+');
    QVERIFY(!d[4].protectedLane);
    QVERIFY(monitor::validRunId(kRunning) && !monitor::validRunId("XYZ") && !monitor::validRunId(kRunning + "0"));
}

// MG-3635 gap (ledger note 2026-12-17): lifecycle controller workspaces (MG-3629 run.json, no experiment.json) are listed
// beside review-runner runs, open, and take the controller's own cancel request through the shared service.
void TestExperimentMonitor::lifecycleWorkspacesListed() {
    QTemporaryDir tmp;
    const auto root = makeFolder(tmp);
    write(root / "life-running" / "plan.json", R"({"schema":"mg.experiment.controller/1","title":"201","question":"Does the hook return?"})");
    write(root / "life-running" / "run.json", R"({"schema":"mg.experiment.run/1","title":"201","state":"running","stop":"",
        "nodes":{"a":{"state":"completed"},"b":{"state":"pending"}}})");
    write(root / "life-retained" / "plan.json", R"({"schema":"mg.experiment.controller/1","title":"202","question":"q"})");
    write(root / "life-retained" / "run.json", R"({"schema":"mg.experiment.run/1","title":"202","state":"retained","stop":"required set closed"})");
    write(root / "life-retained" / "result.json", R"({"schema":"mg.experiment.controller.result/1","title":"202","state":"retained",
        "stop":"required set closed","decision":"retain","nodes":[{"id":"a","state":"completed","reason":""},{"id":"c","state":"skipped","control":true}]})");
    write(root / "not-a-run" / "run.json", R"({"schema":"something.else/1","state":"running"})");
    const auto idOf = [](const std::string& folder) { return sha256Hex(folder).substr(0, 32); };
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    panel.setConfirm([](const QString&, const QString&) { return true; });
    QVERIFY(loadRuns(panel));
    QCOMPARE(static_cast<int>(panel.rows().size()), 5);  // three review-runner runs and two controller runs
    const monitor::RunRow* running = nullptr;
    const monitor::RunRow* retained = nullptr;
    for (const auto& r : panel.rows()) {
        if (r.runId == idOf("life-running")) running = &r;
        if (r.runId == idOf("life-retained")) retained = &r;
    }
    QVERIFY(running && retained);
    QCOMPARE(QString::fromStdString(running->title), QStringLiteral("201"));
    QCOMPARE(QString::fromStdString(running->question), QStringLiteral("Does the hook return?"));
    QCOMPARE(QString::fromStdString(running->state), QStringLiteral("running"));
    QCOMPARE(QString::fromStdString(retained->state), QStringLiteral("retained"));
    QCOMPARE(QString::fromStdString(retained->stop), QStringLiteral("required set closed"));
    QCOMPARE(QString::fromStdString(retained->decision), QStringLiteral("retain"));
    QCOMPARE(retained->completed, 1);
    QCOMPARE(retained->skipped, 1);
    // Details open; the decision record's nodes are the choices.
    QVERIFY(select(panel, idOf("life-retained")));
    QVERIFY(openDetail(panel));
    QCOMPARE(static_cast<int>(panel.detail()->choices.size()), 2);
    // Cancel: refused for the finished run, recorded as the controller's cancel request for the running one.
    auto* cancel = panel.findChild<QPushButton*>(QStringLiteral("monitorCancel"));
    QVERIFY(!cancel->isEnabled());
    QVERIFY(select(panel, idOf("life-running")));
    QVERIFY(cancel->isEnabled());
    QSignalSpy done(&panel, &ExperimentMonitorPanel::actionFinished);
    cancel->click();
    QCOMPARE(done.count(), 1);
    QVERIFY2(done.at(0).at(0).toBool(), qPrintable(done.at(0).at(1).toString()));
    QVERIFY(fs::exists(root / "life-running" / "cancel"));
    monitor::FolderMonitorSource direct(root);
    const auto refused = direct.requestCancel(idOf("life-retained"));
    QVERIFY(!refused.ok() && refused.error().code == "monitor.cancel.not_running");
    QVERIFY(!fs::exists(root / "life-retained" / "cancel"));
}

// MG-3635 amendment 001 (T018): a title whose pointer belongs to the MG-3632 revision store rolls back through the
// store under the title lease; the panel never writes the store's pointer or journal itself.
void TestExperimentMonitor::rollbackThroughRevisionStore() {
    QTemporaryDir tmp;
    const fs::path root = tmp.path().toStdString();
    const std::string run = "abcdefabcdefabcdefabcdefabcdef01";
    makeRun(root, run, "301", R"({"schema":"mg.experiment.result/1","stop":"done","decision":"select","promoted":true,"decisions":[]})");
    const auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    rev::RevisionStore store(root);
    exper::DigestPair p1{store.putArtifact("TITLE 301\nBASS c\n").value(), store.putArtifact("MThd-1").value()};
    exper::DigestPair p2{store.putArtifact("TITLE 301\nBASS d\n").value(), store.putArtifact("MThd-2").value()};
    rev::Revision o;
    o.title = "301";
    o.kind = "original";
    o.pair = p1;
    auto orig = store.addRevision(o);
    QVERIFY2(orig.ok(), orig.ok() ? "" : orig.error().message.c_str());
    QVERIFY(store.setTrusted("301", orig.value().id).ok());
    rev::Revision st;
    st.title = "301";
    st.kind = "step";
    st.parent = orig.value().id;
    st.pair = p2;
    auto step = store.addRevision(st);
    QVERIFY(step.ok());
    QVERIFY(exper::takeLease(root, "301", "lead", now(), 3600).ok());
    rev::RevisionStore::Promotion pr;
    pr.title = "301";
    pr.candidate = step.value().id;
    pr.expectedParent = orig.value().id;
    pr.holder = "lead";
    pr.expectedGeneration = 0;
    auto promoted = store.promote(pr);
    QVERIFY2(promoted.ok(), promoted.ok() ? "" : promoted.error().message.c_str());
    const auto gen = store.pointer("301").value()->generation;
    monitor::FolderMonitorSource direct(root);
    // The details read the store pointer (one prior) and its mg.revision/1 records.
    auto d = direct.detail(run);
    QVERIFY(d.ok() && d.value().pointer && d.value().pointer->revision == step.value().id && d.value().pointer->generation == gen);
    QCOMPARE(static_cast<int>(d.value().pointer->prior.size()), 1);
    bool origVerified = false;
    for (const auto& n : d.value().revisions) origVerified = origVerified || (n.id == orig.value().id && n.verified);
    QVERIFY(origVerified);
    // A live lease of another writer: refused, nothing changes.
    auto held = direct.rollback("301", gen);
    QVERIFY(!held.ok() && held.error().code == "monitor.rollback.lease");
    QCOMPARE(QString::fromStdString(store.pointer("301").value()->revision), QString::fromStdString(step.value().id));
    QVERIFY(exper::releaseLease(root, "301", "lead").ok());
    // A stale generation: refused, nothing changes.
    auto stale = direct.rollback("301", gen - 1);
    QVERIFY(!stale.ok() && stale.error().code == "monitor.rollback.stale");
    QCOMPARE(QString::fromStdString(store.pointer("301").value()->revision), QString::fromStdString(step.value().id));
    // The rollback through the panel: the store restores the original, generation + 1, journalled; the lease is released.
    ExperimentMonitorPanel panel(std::make_shared<monitor::FolderMonitorSource>(root));
    panel.setConfirm([](const QString&, const QString&) { return true; });
    QVERIFY(loadRuns(panel));
    QVERIFY(select(panel, run));
    QVERIFY(openDetail(panel));
    auto* rollback = panel.findChild<QPushButton*>(QStringLiteral("monitorRollback"));
    QVERIFY(rollback->isEnabled());
    QSignalSpy done(&panel, &ExperimentMonitorPanel::actionFinished);
    rollback->click();
    QCOMPARE(done.count(), 1);
    QVERIFY2(done.at(0).at(0).toBool(), qPrintable(done.at(0).at(1).toString()));
    const auto after = store.pointer("301").value();
    QVERIFY(after && after->revision == orig.value().id && after->generation == gen + 1);
    auto journal = store.journal("301");
    QVERIFY(journal.ok());
    bool prepared = false, verified = false;
    for (const auto& e : journal.value()) {
        prepared = prepared || e["phase"].asString() == "rollback_prepared";
        verified = verified || (e["phase"].asString() == "verified" && e["revision"].asString() == orig.value().id);
    }
    QVERIFY(prepared && verified);
    auto lease = exper::readLease(root, "301");
    QVERIFY(lease.ok() && lease.value() && lease.value()->released);
    QVERIFY(!fs::exists(root / "pointers" / "301.journal"));  // never the folder-form journal
    auto none = direct.rollback("301", gen + 1);
    QVERIFY(!none.ok() && none.error().code == "monitor.rollback.no_prior");
}

MG_QTEST_MAIN(test_experiment_monitor, TestExperimentMonitor)
#include "test_experiment_monitor.moc"
