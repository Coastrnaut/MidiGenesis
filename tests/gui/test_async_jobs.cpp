// MG-547 async jobs in the studio: the job list runs on the bounded scheduler (never more than its workers at once,
// honest queued/running states, a refused start shown as failed, cancel of a queued job never runs it, cancel of a
// running job ends cancelled, destruction drains), the UI event loop stays responsive while every worker is busy
// (turnaround measured and printed), the guarded transport refuses on the registered UI thread before any network
// object exists, song generation records UI-thread entries, and the compose job plus an off-UI-thread durable edit
// leave zero violations. Measurements are printed as evidence (this host, load not controlled here).
#include "mg_test_main.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

#include "document.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/transport_counters.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
double pct(std::vector<double> v, double q) {
    std::sort(v.begin(), v.end());
    const std::size_t rank = static_cast<std::size_t>(std::max(1.0, std::ceil(q * double(v.size()))));
    return v[std::min(rank, v.size()) - 1];
}
// A job body that waits for `release` (or its cancel flag), polling every millisecond.
JobManager::JobFn blocking(std::shared_ptr<std::atomic<bool>> release, std::shared_ptr<std::atomic<int>> ran = {}) {
    return [release, ran](JobContext ctx) -> QString {
        if (ran) ++*ran;
        while (!release->load() && !ctx.cancel->load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return {};
    };
}
gen::ComposeRequest smallRequest() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "verse:2";
    r.seed = 7;
    return r;
}
}  // namespace

class TestAsyncJobs : public QObject {
    Q_OBJECT
private slots:
    void cleanup() {
        jobs::unregisterUiThread();
        jobs::resetUiThreadViolations();
    }

    void boundedWorkersAndResponsiveUi() {
        JobManager m(nullptr, {3, 64});
        QCOMPARE(m.workerCount(), std::size_t(3));
        auto release = std::make_shared<std::atomic<bool>>(false);
        std::vector<int> ids;
        for (int i = 0; i < 6; ++i) ids.push_back(m.start(QStringLiteral("block %1").arg(i), blocking(release)));
        QTRY_COMPARE(m.schedulerStats().running, std::size_t(3));
        QTRY_COMPARE(int(m.states().count(QStringLiteral("running"))), 3);
        QCOMPARE(int(m.states().count(QStringLiteral("queued"))), 3);  // waiting, honestly not "running"
        // UI turnaround while every worker is busy: a zero-timer posted and delivered by the event loop.
        std::vector<double> turn;
        for (int i = 0; i < 200; ++i) {
            QElapsedTimer t;
            t.start();
            bool fired = false;
            QTimer::singleShot(0, &m, [&] { fired = true; });
            while (!fired) QCoreApplication::processEvents(QEventLoop::AllEvents);
            turn.push_back(double(t.nsecsElapsed()) / 1e6);
        }
        std::printf("MG-547 UI turnaround with 3/3 workers busy and 3 waiting (200 samples): p50 %.3f ms, p95 %.3f ms, max %.3f ms\n",
                    pct(turn, 0.5), pct(turn, 0.95), *std::max_element(turn.begin(), turn.end()));
        QVERIFY(pct(turn, 0.95) < 100.0);
        release->store(true);
        for (int id : ids) QVERIFY(m.waitFor(id, 10000));
        for (int id : ids) QCOMPARE(m.state(id), QStringLiteral("done"));
        QCOMPARE(m.schedulerStats().peakRunning, std::size_t(3));
        std::printf("MG-547 job list: peak running %zu of 3 workers, peak waiting %zu\n", m.schedulerStats().peakRunning,
                    m.schedulerStats().peakQueued);
    }

    void fullQueueIsRefusedAsFailed() {
        JobManager m(nullptr, {1, 1});
        auto release = std::make_shared<std::atomic<bool>>(false);
        const int a = m.start("a", blocking(release));
        QTRY_COMPARE(m.state(a), QStringLiteral("running"));
        const int b = m.start("b", blocking(release));
        const int c = m.start("c", blocking(release));
        QTRY_COMPARE(m.state(c), QStringLiteral("failed"));
        QVERIFY(m.errorText(c).contains(QStringLiteral("Too many jobs are waiting")));
        QCOMPARE(m.state(b), QStringLiteral("queued"));
        release->store(true);
        QVERIFY(m.waitFor(a, 10000) && m.waitFor(b, 10000));
        QCOMPARE(m.state(b), QStringLiteral("done"));
    }

    void cancelQueuedAndRunning() {
        JobManager m(nullptr, {1, 64});
        auto release = std::make_shared<std::atomic<bool>>(false);
        auto ranQueued = std::make_shared<std::atomic<int>>(0);
        const int running = m.start("running", blocking(release));
        QTRY_COMPARE(m.state(running), QStringLiteral("running"));
        const int queued = m.start("queued", blocking(release, ranQueued));
        QCOMPARE(m.state(queued), QStringLiteral("queued"));
        m.cancel(queued);
        QTRY_COMPARE(m.state(queued), QStringLiteral("cancelled"));
        // A running job: cancelled, and its (empty = success) result is discarded.
        QElapsedTimer t;
        t.start();
        m.cancel(running);
        QTRY_COMPARE(m.state(running), QStringLiteral("cancelled"));
        std::printf("MG-547 job list: cancel of a running job shown as cancelled after %.1f ms\n", double(t.nsecsElapsed()) / 1e6);
        release->store(true);
        QTest::qWait(50);
        QCOMPARE(ranQueued->load(), 0);  // the cancelled waiting job never ran
    }

    void destructionDrains() {
        auto release = std::make_shared<std::atomic<bool>>(false);  // never released: only cancellation ends them
        auto ranWaiting = std::make_shared<std::atomic<int>>(0);
        auto* m = new JobManager(nullptr, {2, 64});
        for (int i = 0; i < 2; ++i) m->start("long", blocking(release));
        QTRY_COMPARE(m->schedulerStats().running, std::size_t(2));
        for (int i = 0; i < 3; ++i) m->start("waiting", blocking(release, ranWaiting));
        QElapsedTimer t;
        t.start();
        delete m;  // cancels, drains and joins
        std::printf("MG-547 job list destroyed with 2 running and 3 waiting in %.1f ms\n", double(t.nsecsElapsed()) / 1e6);
        QCOMPARE(ranWaiting->load(), 0);
        QCoreApplication::processEvents();  // answers posted to the destroyed list are discarded
    }

    void transportRefusesOnUiThread() {
        jobs::registerUiThread();
        qt::GuardedHttpRequest r;
        r.url = QStringLiteral("http://127.0.0.1:9/v1/models");
        r.method = "GET";
        r.network.mode = qt::NetworkMode::LocalOnly;
        const auto before = qt::transportCounters();
        std::atomic<bool> cancel{false};
        const auto onUi = qt::guardedPostJson(r, cancel);
        const auto afterUi = qt::transportCounters();
        QVERIFY(!onUi.decision.allowed);
        QCOMPARE(onUi.decision.code, QStringLiteral("net.ui_thread"));
        QCOMPARE(afterUi.attempts, before.attempts + 1);
        QCOMPARE(afterUi.networkObjects, before.networkObjects);  // nothing created
        QCOMPARE(afterUi.hostLookups, before.hostLookups);
        // From a worker the same call is evaluated by the policy as before (not refused for the thread).
        QString workerCode;
        bool workerAllowed = true;
        qt::GuardedHttpRequest offline = r;
        offline.network.mode = qt::NetworkMode::Offline;
        std::thread([&] {
            std::atomic<bool> c{false};
            const auto res = qt::guardedPostJson(offline, c);
            workerAllowed = res.decision.allowed;
            workerCode = res.decision.code;
        }).join();
        QVERIFY(!workerAllowed);  // offline mode refuses, for its own reason
        QVERIFY(workerCode != QStringLiteral("net.ui_thread"));
        QCOMPARE(qt::transportCounters().networkObjects, before.networkObjects);
    }

    void generationOnUiThreadIsRecordedJobIsNot() {
        jobs::registerUiThread();
        JobManager m(nullptr, {2, 64});
        const int id = m.start("compose", [](JobContext) -> QString {
            auto c = gen::composeSong(smallRequest());
            return c.ok() ? QString() : QString::fromStdString(c.error().message);
        });
        QVERIFY(m.waitFor(id, 60000));
        QCOMPARE(m.state(id), QStringLiteral("done"));
        QCOMPARE(jobs::uiThreadViolations(), std::uint64_t(0));
        QVERIFY(gen::composeSong(smallRequest()).ok());  // the guard itself: an entry on the UI thread is recorded
        QCOMPARE(jobs::uiThreadViolations("generation.composeSong"), std::uint64_t(1));
    }

    // A drag-like edit stored off the UI thread while every job worker is busy: one version, honest badge, no
    // UI-thread generation or network entry.
    void durableEditUnderSaturatedWorkers() {
        jobs::registerUiThread();
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("song.mgworkspace")).ok());
        auto seed = gen::composeSong(smallRequest());  // test setup, recorded below and reset
        QVERIFY(seed.ok());
        jobs::resetUiThreadViolations();
        doc.setComposition(seed.value(), "seed");
        QVERIFY(doc.setAutosaveOptions({100, 2000}).ok());
        QVERIFY(doc.storesOffUiThread());
        JobManager m(nullptr, {2, 64});
        auto release = std::make_shared<std::atomic<bool>>(false);
        m.start("busy 1", blocking(release));
        m.start("busy 2", blocking(release));
        QTRY_COMPARE(m.schedulerStats().running, std::size_t(2));
        const QString before = doc.committedRevisionToken();
        QVERIFY(doc.apply("move", [](Composition& c) { c.tracks.front().notes.front().pitch += 1; return okStatus(); }));
        int dishonest = 0;
        QObject guard;
        connect(&doc, &StudioDocument::saveStateChanged, &guard, [&] {
            if (doc.hasPendingEdits() && doc.saveBadge().state == ws::BadgeState::Saved) ++dishonest;
        });
        QTRY_VERIFY_WITH_TIMEOUT(!doc.hasPendingEdits(), 10000);
        QCOMPARE(dishonest, 0);
        QCOMPARE(doc.committedRevisionToken().section('-', 1, 1).toLongLong(), before.section('-', 1, 1).toLongLong() + 1);
        QCOMPARE(jobs::uiThreadViolations(), std::uint64_t(0));
        release->store(true);
    }
};

MG_QTEST_MAIN(test_async_jobs, TestAsyncJobs)
#include "test_async_jobs.moc"
