// MG-457: candidate generation panel (offscreen) over a real SQLite project file. Generate stores the job before any
// variant runs and lists stored candidates; the limits text names every limit before and after the job; closing and
// reopening the project in a new store instance lists the same job and rows without calling any generator; Continue
// runs only variants without a result; read-only projects show jobs with generation disabled and the reason; every
// control is keyboard reachable with an accessible name and description; states are stated in text. Generators are the
// offline native engine and a scripted counter: nothing is sent to any provider. Automated offscreen checks only.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "variant_generation_panel.h"

using namespace mg;
using namespace mg::ws;
using mg::gui::VariantGenerationPanel;

namespace {

struct Project {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<orch::VariantJobService> jobs;
    bool open(const QString& path, bool create, bool readOnly = false) {
        SqliteOptions o;
        o.readOnly = readOnly;
        auto s = SqliteWorkspaceStore::open(path.toStdString(), o);
        if (!s.ok()) return false;
        store = std::move(s).take();
        if (create) {
            auto ws = WorkspaceService::create(*store, "panel");
            if (!ws.ok()) return false;
            song.emplace(std::move(ws).take());
        } else {
            auto ws = WorkspaceService::open(*store);
            if (!ws.ok()) return false;
            song.emplace(std::move(ws).take());
        }
        sessions.emplace(*store);
        jobs.emplace(*song, *sessions);
        return true;
    }
};

bool waitIdle(VariantGenerationPanel& p) {
    QElapsedTimer t;
    t.start();
    while (p.busy() && t.elapsed() < 20000) QTest::qWait(10);
    return !p.busy();
}

}  // namespace

class TestVariantGenerationPanel : public QObject {
    Q_OBJECT
private slots:
    void generatePersistReopenContinue() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        TaskId task;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            task = mgtest::taskId(*p.sessions, sid, "bass@s02");
            const auto head = p.song->snapshot("main").value().revision.id;

            VariantGenerationPanel panel(*p.jobs);
            panel.setTask(task, "bass, verse, bars 5-12", {"Bass"});
            auto* count = panel.findChild<QSpinBox*>("variantCount");
            auto* seed = panel.findChild<QSpinBox*>("variantSeed");
            QVERIFY(count && seed);
            count->setValue(3);
            seed->setValue(11);
            QVERIFY(panel.limitsText().contains("3 variants, seeds 11..13"));
            QVERIFY(panel.limitsText().contains("no provider request"));
            QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
            QVERIFY(waitIdle(panel));
            QCOMPARE(panel.jobCount(), 1);
            QCOMPARE(panel.rowCount(), 3);
            QVERIFY(panel.rowText(0, 1) == "11" && panel.rowText(2, 1) == "13");
            QVERIFY(panel.statusText().contains("stored"));
            QVERIFY(panel.limitsText().contains("of 3 variants stored"));
            QCOMPARE(p.song->snapshot("main").value().revision.id, head);  // accepted song unchanged

            // A second job is interrupted after its first variant has started (no result).
            auto spec = orch::VariantJobSpec{};
            spec.task = task;
            spec.count = 3;
            spec.baseSeed = 40;
            spec.tracks = {"Bass"};
            auto job = p.jobs->request(spec, orch::TaskActor::user());
            QVERIFY(job.ok());
            QVERIFY(p.jobs->next(job->id, orch::TaskActor::user()).ok());
        }
        // Reopen in a new store instance: the jobs are listed from records; no generator runs.
        Project p2;
        QVERIFY(p2.open(path, false));
        std::atomic<int> calls{0};
        const auto native = orch::nativeVariantGenerator();
        VariantGenerationPanel panel(*p2.jobs);
        panel.setEngine("native", "offline", "native", false, 0, [&calls, native](const orch::VariantWork& w) {
            ++calls;
            return native(w);
        });
        panel.setTask(task, "bass, verse, bars 5-12", {"Bass"});
        QCOMPARE(panel.jobCount(), 2);
        QCOMPARE(calls.load(), 0);
        panel.selectJob(1);
        QCOMPARE(panel.rowCount(), 3);
        QVERIFY(panel.rowText(0, 2).contains("interrupted"));
        QVERIFY(panel.rowText(1, 2).contains("not run yet"));
        QVERIFY(panel.statusText().contains("interrupted"));
        QTest::qWait(50);
        QCOMPARE(calls.load(), 0);
        auto* cont = panel.findChild<QPushButton*>("variantContinue");
        QVERIFY(cont && cont->isEnabled());
        QVERIFY(panel.continueJob());
        QVERIFY(waitIdle(panel));
        QCOMPARE(calls.load(), 3);
        for (int r = 0; r < 3; ++r) QVERIFY(!panel.rowText(r, 2).contains("not run yet") && !panel.rowText(r, 2).contains("interrupted"));
        QVERIFY(!cont->isEnabled());
        // The first job was not run again.
        panel.selectJob(0);
        QCOMPARE(calls.load(), 3);
    }

    void readOnlyAndProviderLimits() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        TaskId task;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            task = mgtest::taskId(*p.sessions, s.value(), "bass@s01");

            // Provider-like scripted engine with a request limit: limits text before and after; the stop is named.
            VariantGenerationPanel panel(*p.jobs);
            int calls = 0;
            panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&calls](const orch::VariantWork& w) {
                ++calls;
                orch::NotePatch patch;
                patch.add = {orch::NoteAdd{"Bass", 40 + static_cast<int>(w.seed % 7), 240 + static_cast<Tick>(w.seed) * 10, 240, 90}};
                orch::VariantProduct out;
                out.roleResult = orch::roleResultDocument("scripted", {}, patch);
                out.requests = 1;
                return Result<orch::VariantProduct>(out);
            });
            panel.setTask(task, "bass, intro, bars 1-4", {"Bass"});
            panel.findChild<QSpinBox*>("variantCount")->setValue(4);
            panel.findChild<QSpinBox*>("variantMaxRequests")->setValue(2);
            QVERIFY(panel.limitsText().contains("Requests: at most 2"));
            QVERIFY(panel.limitsText().contains("(mock)"));
            QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
            QVERIFY(waitIdle(panel));
            QCOMPARE(calls, 2);
            QVERIFY(panel.limitsText().contains("Requests 2 of 2"));
            QVERIFY(panel.limitsText().contains("unknown for 2 variant(s)"));
            QVERIFY(panel.statusText().contains("request limit"));
            QVERIFY(panel.rowText(3, 2).contains("request limit"));
        }
        Project ro;
        QVERIFY(ro.open(path, false, true));
        VariantGenerationPanel panel(*ro.jobs);
        panel.setTask(task, "bass, intro, bars 1-4", {"Bass"});
        QCOMPARE(panel.jobCount(), 1);
        auto* gen = panel.findChild<QPushButton*>("variantGenerate");
        QVERIFY(gen && !gen->isEnabled());
        QVERIFY(panel.statusText().contains("read-only"));
        QVERIFY(!panel.generate());
    }

    void keyboardAndNames() {
        MemoryWorkspaceStore store;
        auto song = WorkspaceService::create(store, "names").take();
        orch::SessionService sessions(store);
        orch::VariantJobService jobs(song, sessions);
        VariantGenerationPanel panel(jobs);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const char* names[] = {"variantCount", "variantSeed", "variantTracks", "variantMaxRequests", "variantMaxTokens", "variantMaxSeconds",
                               "variantAcknowledge", "variantGenerate", "variantContinue", "variantCancel", "variantJobs", "variantResults"};
        QWidget* previous = nullptr;
        for (const char* n : names) {
            auto* w = panel.findChild<QWidget*>(n);
            QVERIFY2(w, n);
            QVERIFY2(!w->accessibleName().isEmpty(), n);
            QVERIFY2(!w->accessibleDescription().isEmpty(), n);
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, n);
            if (previous) QVERIFY2(previous->nextInFocusChain() != nullptr, n);
            previous = w;
        }
        // Without a task nothing can be generated and the panel says why.
        QVERIFY(!panel.findChild<QPushButton*>("variantGenerate")->isEnabled());
        QVERIFY(panel.statusText().contains("Choose a task"));
        auto* limits = panel.findChild<QLabel*>("variantLimits");
        QVERIFY(limits && !limits->accessibleName().isEmpty());
    }
};

MG_QTEST_MAIN(test_variant_generation_panel, TestVariantGenerationPanel)
#include "test_variant_generation_panel.moc"
