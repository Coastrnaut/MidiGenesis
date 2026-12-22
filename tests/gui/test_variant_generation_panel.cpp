// MG-457: candidate generation panel (offscreen) over a real SQLite project file. Generate stores the job before any
// variant runs and lists stored candidates; the limits text names every limit before and after the job; closing and
// reopening the project in a new store instance lists the same job and rows without calling any generator; Continue
// runs only variants without a result; read-only projects show jobs with generation disabled and the reason; every
// control is keyboard reachable with an accessible name and description; states are stated in text. Generators are the
// offline native engine and a scripted counter: nothing is sent to any provider. Automated offscreen checks only.
// MG-1073: Duplicate and Difference columns and the distinct summary for a dev job with one planted duplicate
// (R8F20-AC02 display); the refusal journey (R8F20-AC05 UI part): with the provider unavailable or consent denied the
// counting mock generator is called 0 times and no job record is written; a provider error and a mid-job refusal stop
// the job with no further call; the offline engine only by the person's explicit action. The X06 transport-spy
// assertion (zero bytes on the network transport) is MG-1078's follow-up.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QMutex>
#include <QPushButton>
#include <QShortcut>
#include <QSpinBox>
#include <QHeaderView>
#include <QSemaphore>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_store.h"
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

// MG-1073: bars 5-12 task; index 0 adds A then B, index 1 adds A and a note in bar 6, index 2 adds B then A (the same
// notes as index 0 in another order: another patch and candidate, an equal MG-1072 key).
orch::VariantGenerator planted() {
    return [](const orch::VariantWork& w) -> Result<orch::VariantProduct> {
        const Tick bar5 = 4 * mgtest::kModeBar;
        const orch::NoteAdd a{"Bass", 41, bar5 + 240, 240, 90}, b{"Bass", 45, bar5 + 240, 240, 90},
            c{"Bass", 47, bar5 + mgtest::kModeBar + 480, 240, 90};
        orch::NotePatch p;
        if (w.index == 0) p.add = {a, b};
        else if (w.index == 1) p.add = {a, c};
        else p.add = {b, a};
        orch::VariantProduct out;
        out.roleResult = orch::roleResultDocument("planted", {}, p);
        out.tokens = 0;
        return out;
    };
}

// A provider-like scripted result (one note, one request) for the bars 1-4 task.
Result<orch::VariantProduct> scripted(const orch::VariantWork& w) {
    orch::NotePatch patch;
    patch.add = {orch::NoteAdd{"Bass", 40 + static_cast<int>(w.seed % 7), 240 + static_cast<Tick>(w.seed) * 10, 240, 90}};
    orch::VariantProduct out;
    out.roleResult = orch::roleResultDocument("scripted", {}, patch);
    out.requests = 1;
    return out;
}

struct MemoryWorld {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<orch::VariantJobService> jobs;
    SessionId sid;
    bool ok = false;
    MemoryWorld() {
        song.emplace(WorkspaceService::create(store, "mg1073").take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) return;
        sessions.emplace(store);
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, "main");
        if (!s.ok()) return;
        sid = s.value();
        jobs.emplace(*song, *sessions);
        ok = true;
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
        const char* names[] = {"variantCount",       "variantSeed",     "variantTracks",   "variantMaxRequests", "variantMaxTokens",
                               "variantMaxSeconds",  "variantAcknowledge", "variantGenerate", "variantContinue", "variantCancel",
                               "variantUseOffline", "variantJobs",     "variantResults",  "variantTrySeed"};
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

    // MG-3852: the offline engine's "Read context" and "Context section" controls. Keyboard route (mnemonics Alt+X and
    // Alt+T, Tab order), accessible names; the stored candidate's notes equal the library's regeneration with the context
    // arm and section 1; each refusal shows its code; the defaults keep the engine the host set; a provider engine
    // disables the controls.
    void contextSectionControls() {
        MemoryWorld w;
        QVERIFY(w.ok);
        const TaskId task = mgtest::taskId(*w.sessions, w.sid, "bass@s02");  // verse, bars 5-12; intro = section 1
        VariantGenerationPanel panel(*w.jobs);
        panel.setTask(task, "bass, verse, bars 5-12", {"Bass"});
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto* arm = panel.contextArmBox();
        auto* section = panel.contextSectionBox();
        QVERIFY(arm && section && arm->objectName() == "variantContextArm" && section->objectName() == "variantContextSection");
        QCOMPARE(arm->accessibleName(), QString("Read context"));
        QCOMPARE(section->accessibleName(), QString("Context section"));
        QVERIFY(!arm->accessibleDescription().isEmpty() && !section->accessibleDescription().isEmpty());
        QVERIFY((arm->focusPolicy() & Qt::TabFocus) && (section->focusPolicy() & Qt::TabFocus));
        QCOMPARE(section->specialValueText(), QString("none"));
        // Keys: mnemonics and panel shortcuts unique in the panel; Alt+X and Alt+T are shortcuts; not Alt+D, Alt+V or Alt+U.
        QStringList letters;
        for (auto* l : panel.findChildren<QLabel*>())
            if (const int at = l->text().indexOf('&'); at >= 0 && at + 1 < l->text().size()) letters << l->text().mid(at + 1, 1).toLower();
        for (auto* b : panel.findChildren<QAbstractButton*>())
            if (const int at = b->text().indexOf('&'); at >= 0 && at + 1 < b->text().size()) letters << b->text().mid(at + 1, 1).toLower();
        for (const QString& x : letters) QVERIFY2(letters.count(x) == 1, qPrintable("mnemonic used twice: " + x));
        for (auto* sc : panel.findChildren<QShortcut*>())
            if (sc->key().count() == 1 && sc->key()[0].keyboardModifiers() == Qt::AltModifier)
                letters << QKeySequence(sc->key()[0].key()).toString().toLower();
        for (const QString& x : letters) QVERIFY2(letters.count(x) == 1, qPrintable("key used twice: " + x));
        QVERIFY(letters.contains("x") && letters.contains("t") && !letters.contains("d") && !letters.contains("v"));
        // Keyboard: Alt+X ticks Read context, Alt+T moves to the section box, typing sets it.
        panel.findChild<QSpinBox*>("variantCount")->setFocus();
        QTRY_VERIFY(QApplication::focusWidget() != nullptr);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_X, Qt::AltModifier);
        QVERIFY(arm->isChecked());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_T, Qt::AltModifier);
        QTRY_VERIFY(section->hasFocus());
        section->selectAll();
        QTest::keyClicks(section, "1");
        QCOMPARE(section->value(), 1);
        QVERIFY(panel.engineText().contains("context section 1"));
        // Generate: the stored candidate equals the library's regeneration with the same options.
        panel.findChild<QSpinBox*>("variantCount")->setValue(1);
        QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.rowCount(), 1);
        QVERIFY2(panel.rowText(0, 2).startsWith("stored"), qPrintable(panel.rowText(0, 2)));
        auto views = w.jobs->list(task);
        QVERIFY(views.ok() && views->size() == 1);
        const auto& row = views->front().rows.front();
        QVERIFY(row.result && !row.result->candidate.empty());
        auto stored = orch::loadCandidate(*w.song, row.result->candidate);
        QVERIFY(stored.ok());
        auto main = w.song->snapshot("main");
        QVERIFY(main.ok());
        Composition lib = main.value().envelope.score;
        edit::RegenSpec spec;
        spec.tracks = {lib.tracks.front().id};
        spec.startBar = 4;
        spec.endBar = 12;
        spec.seed = row.seed;
        spec.contextAware = true;
        spec.contextSection = 1;
        auto rep = edit::regenerateRegion(lib, spec);
        QVERIFY(rep.ok() && rep.value().contextSection == 1);
        QCOMPARE(edit::canonicalEventHash(stored.value().envelope.score, spec.tracks), edit::canonicalEventHash(lib, spec.tracks));
        // Refusals show their code.
        section->setValue(2);  // the verse overlaps the bars
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QVERIFY2(panel.rowText(0, 2).contains("(regen.context_section)"), qPrintable(panel.rowText(0, 2)));
        section->setValue(9);
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QVERIFY2(panel.rowText(0, 2).contains("(regen.context_section)"), qPrintable(panel.rowText(0, 2)));
        arm->setChecked(false);
        section->setValue(1);
        QVERIFY(panel.engineText().contains("without Read context"));
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QVERIFY2(panel.rowText(0, 2).contains("(regen.context_required)"), qPrintable(panel.rowText(0, 2)));
        // Defaults: the engine the host set runs (a planted one here); a provider engine disables the controls.
        section->setValue(0);
        QCOMPARE(panel.engineText(), QString("offline native engine (no provider request)"));
        panel.setEngine("native", "offline", "native", false, 0, planted());
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QVERIFY2(panel.rowText(0, 2).startsWith("stored"), qPrintable(panel.rowText(0, 2)));
        panel.setEngine("claude", "profile", "model", true, 10, scripted);
        QVERIFY(!arm->isEnabled() && !section->isEnabled());
    }

    // MG-1073 US1 (R8F20-AC02 display): duplicate marks, difference words and the distinct summary.
    void duplicatesAndDifference() {
        MemoryWorld w;
        QVERIFY(w.ok);
        const TaskId task = mgtest::taskId(*w.sessions, w.sid, "bass@s02");
        VariantGenerationPanel panel(*w.jobs);
        panel.setEngine("native", "offline", "native", false, 0, planted());
        panel.setTask(task, "bass, verse, bars 5-12", {"Bass"});
        panel.findChild<QSpinBox*>("variantCount")->setValue(3);
        QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.rowCount(), 3);
        auto* table = panel.findChild<QTableWidget*>("variantResults");
        QCOMPARE(table->columnCount(), 6);
        QCOMPARE(table->horizontalHeaderItem(4)->text(), QString("Duplicate"));
        QCOMPARE(table->horizontalHeaderItem(5)->text(), QString("Difference"));
        QVERIFY(!table->horizontalHeaderItem(4)->data(Qt::AccessibleDescriptionRole).toString().isEmpty());
        QVERIFY(!table->horizontalHeaderItem(5)->data(Qt::AccessibleDescriptionRole).toString().isEmpty());
        QCOMPARE(panel.rowText(0, 4), QString("distinct"));
        QCOMPARE(panel.rowText(1, 4), QString("distinct"));
        // The Variant column counts from 1, so index 0 reads "variant 1".
        QCOMPARE(panel.rowText(0, 0), QString("1"));
        QCOMPARE(panel.rowText(2, 4), QString("duplicate of variant 1"));
        QCOMPARE(panel.summaryText(), QString("2 distinct of 3 stored"));
        auto views = w.jobs->list(task);
        QVERIFY(views.ok() && views->size() == 1);
        QCOMPARE(views->front().distinctCount(), 2);
        for (int r = 0; r < 3; ++r) {
            auto d = w.jobs->difference(*views->front().rows[static_cast<std::size_t>(r)].result);
            QVERIFY(d.ok());
            const QString expected = QString("+%1 -%2 ~%3 notes, bars %4-%5").arg(d->added).arg(d->removed).arg(d->modified).arg(d->fromBar).arg(d->toBar);
            QCOMPARE(panel.rowText(r, 5), expected);
            QVERIFY(panel.rowDescription(r, 5).contains(QString("%1 notes added, %2 removed, %3 changed").arg(d->added).arg(d->removed).arg(d->modified)));
        }
        QCOMPARE(panel.rowText(1, 5), QString("+2 -0 ~0 notes, bars 5-6"));
        // A failed (not stored) row has empty duplicate and difference cells and is not counted.
        panel.setEngine("native", "offline", "native", false, 0,
                        [](const orch::VariantWork&) -> Result<orch::VariantProduct> { return Error{"gen.failed", "planted failure"}; });
        panel.findChild<QSpinBox*>("variantCount")->setValue(1);
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QVERIFY(panel.rowText(0, 2).contains("failed"));
        QVERIFY(panel.rowText(0, 4).isEmpty() && panel.rowText(0, 5).isEmpty());
        QCOMPARE(panel.summaryText(), QString("0 distinct of 0 stored"));
        panel.selectJob(0);
        QStringList rows;
        for (int r = 0; r < panel.rowCount(); ++r) rows << QString("%1: %2; %3").arg(panel.rowText(r, 0), panel.rowText(r, 4), panel.rowText(r, 5));
        qInfo().noquote() << "R8F20-AC02 [LOGICAL] panel rows:" << rows.join(" | ") << "; summary:" << panel.summaryText();
        QCOMPARE(panel.summaryText(), QString("2 distinct of 3 stored"));
    }

    // MG-1614 (backlog.cap_0223.ac07): a duplicate row offers another seed, and the new variant has other notes.
    void tryAnotherSeed() {
        MemoryWorld w;
        QVERIFY(w.ok);
        const TaskId task = mgtest::taskId(*w.sessions, w.sid, "bass@s01");
        QMutex guard;
        QList<quint64> seeds;  // of every generator call
        int distinctPitches = 1000;
        // One note whose pitch is the seed modulo distinctPitches: 1 = the seed is ignored.
        auto engine = [&](const orch::VariantWork& work) -> Result<orch::VariantProduct> {
            QMutexLocker lock(&guard);
            seeds << work.seed;
            orch::NotePatch patch;
            patch.add = {orch::NoteAdd{"Bass", 40 + static_cast<int>(work.seed % static_cast<std::uint64_t>(distinctPitches)), 240, 240, 90}};
            orch::VariantProduct out;
            out.roleResult = orch::roleResultDocument("by seed", {}, patch);
            out.requests = work.remainingRequests > 0 ? 1 : 0;
            out.tokens = 0;
            return out;
        };
        VariantGenerationPanel panel(*w.jobs);
        auto* table = panel.findChild<QTableWidget*>("variantResults");
        auto* button = panel.findChild<QPushButton*>("variantTrySeed");
        auto* count = panel.findChild<QSpinBox*>("variantCount");
        auto* seed = panel.findChild<QSpinBox*>("variantSeed");
        QVERIFY(table && button && count && seed);
        panel.setEngine("native", "offline", "native", false, 0, engine);
        panel.setTask(task, "bass, intro, bars 1-4", {"Bass"});

        // Seeds 2, 3, 4 with two pitches: variant 3 repeats variant 1.
        distinctPitches = 2;
        count->setValue(3);
        seed->setValue(2);
        QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.rowText(2, 4), QString("duplicate of variant 1"));
        QVERIFY(!button->isEnabled());  // nothing selected
        table->selectRow(1);
        QVERIFY(!button->isEnabled());  // a distinct variant
        QVERIFY(!panel.tryAnotherSeed());
        table->selectRow(2);
        QVERIFY(button->isEnabled());
        const auto before = w.jobs->list(task)->front().rows;

        // Another seed gives other notes: one new job with one variant; the first job is unchanged.
        distinctPitches = 8;
        seeds.clear();
        auto* trackList = panel.findChild<QListWidget*>("variantTracks");
        QVERIFY(trackList && trackList->count() == 1);
        trackList->item(0)->setCheckState(Qt::Unchecked);  // the tracks of the duplicate's job count, not the window's
        QVERIFY(button->isEnabled());
        button->click();
        QVERIFY(panel.busy());
        QVERIFY(!button->isEnabled());
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({5}));
        QVERIFY2(panel.statusText().contains("Seed 5 gave a different variant"), qPrintable(panel.statusText()));
        auto jobs = w.jobs->list(task);
        QVERIFY(jobs.ok());
        QCOMPARE(jobs->size(), std::size_t(2));
        QCOMPARE(jobs->back().spec.count, 1);
        QCOMPARE(jobs->back().stored(), 1);
        QVERIFY(jobs->back().spec.tracks == std::vector<std::string>{"Bass"} && jobs->back().spec.engine == jobs->front().spec.engine);
        trackList->item(0)->setCheckState(Qt::Checked);
        QCOMPARE(panel.rowText(0, 1), QString("5"));
        for (std::size_t i = 0; i < before.size(); ++i) {
            QVERIFY(jobs->front().rows[i].result == before[i].result);
            QVERIFY(jobs->front().rows[i].result->distinctKey != jobs->back().rows[0].result->distinctKey);
        }

        // An engine that ignores the seed: exactly three tries in all, each with a new seed, then no more offers.
        distinctPitches = 1;
        seeds.clear();
        panel.selectJob(0);
        table->selectRow(2);
        QVERIFY(panel.tryAnotherSeed());
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({6, 7, 8}));
        QVERIFY2(panel.statusText().contains("may not use the seed"), qPrintable(panel.statusText()));
        QVERIFY2(panel.statusText().contains("variant 1 of job 1"), qPrintable(panel.statusText()));
        QCOMPARE(panel.rowText(2, 4), QString("duplicate of variant 1"));  // the duplicate is shown again
        QVERIFY(!button->isEnabled());
        QVERIFY(!panel.tryAnotherSeed());
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(5));

        // A job that ends at the largest seed: the search goes on from 0. Cancel stops after the running try.
        auto last = w.jobs->list(task)->front().spec;
        last.count = 2;
        last.baseSeed = orch::kMaxVariantSeed - 1;
        QVERIFY(w.jobs->request(last, orch::TaskActor::user()).ok());
        panel.refresh();
        panel.selectJob(5);
        QVERIFY(panel.continueJob());
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.rowText(1, 4), QString("duplicate of variant 1"));
        table->selectRow(1);
        seeds.clear();
        QVERIFY(panel.tryAnotherSeed());
        panel.cancel();
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({0}));
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(7));

        // A provider engine: the offline job's duplicate is not offered, and one press makes one request.
        panel.findChild<QSpinBox*>("variantMaxRequests")->setValue(5);
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, engine);
        QVERIFY(!button->isEnabled());
        QVERIFY(button->toolTip().contains("another engine"));
        count->setValue(2);
        seed->setValue(100);
        QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.rowText(1, 4), QString("duplicate of variant 1"));
        table->selectRow(1);
        QVERIFY(button->isEnabled());
        seeds.clear();
        panel.findChild<QSpinBox*>("variantMaxRequests")->setValue(4);  // the limits shown now
        QVERIFY(panel.tryAnotherSeed());
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({102}));
        QCOMPARE(static_cast<int>(w.jobs->list(task)->back().spec.limits.maxRequests), 4);
        QVERIFY2(panel.statusText().contains("You can try another seed"), qPrintable(panel.statusText()));
        QVERIFY(button->isEnabled());

        // Consent denied and read-only: not offered, nothing is called.
        seeds.clear();
        panel.setProviderState(VariantGenerationPanel::ProviderState::ConsentDenied, QString());
        QVERIFY(!button->isEnabled());
        panel.setProviderState(VariantGenerationPanel::ProviderState::Available, QString());
        QVERIFY(button->isEnabled());
        panel.setReadOnly(true, "the project is read-only");
        QVERIFY(!button->isEnabled());
        QVERIFY(!panel.tryAnotherSeed());
        panel.setReadOnly(false, QString());
        QVERIFY(seeds.isEmpty());

        // A failed try says so and is not repeated.
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&](const orch::VariantWork& work) -> Result<orch::VariantProduct> {
            QMutexLocker lock(&guard);
            seeds << work.seed;
            return Error{"provider.http_500", "mock provider error"};
        });
        QVERIFY(panel.tryAnotherSeed());
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({103}));
        QVERIFY2(panel.statusText().contains("seed 103 was not stored"), qPrintable(panel.statusText()));

        // The stored notes of the new variant cannot be read again: it says so instead of calling them new or the same. The
        // engine states no summary here, so no rationale is recorded (MG-455 reads the stored candidate for that, and would meet
        // the damaged copy before the comparison does).
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&](const orch::VariantWork& work) -> Result<orch::VariantProduct> {
            auto out = engine(work);
            if (out.ok()) {
                orch::NotePatch patch;
                patch.add = {orch::NoteAdd{"Bass", 40 + static_cast<int>(work.seed % static_cast<std::uint64_t>(distinctPitches)), 240, 240, 90}};
                out.value().roleResult = orch::roleResultDocument("", {}, patch);
            }
            return out;
        });
        panel.selectJob(7);
        table->selectRow(1);
        QVERIFY(button->isEnabled());
        auto now = w.jobs->list(task);
        QVERIFY(now.ok() && now->size() == 10);
        auto first = orch::loadCandidate(*w.song, now->at(7).rows[0].result->candidate);
        QVERIFY(first.ok());
        QVERIFY(w.store.corruptBlobForTest(first->record.patchHash, "damaged"));
        seeds.clear();
        QVERIFY(panel.tryAnotherSeed());
        QVERIFY(waitIdle(panel));
        QCOMPARE(seeds, QList<quint64>({104}));
        QVERIFY2(panel.statusText().contains("Seed 104 gave a variant that cannot be compared"), qPrintable(panel.statusText()));
    }

    // MG-1073 US3 (R8F20-AC05, UI part; the X06 transport-spy assertion is MG-1078's follow-up).
    void refusalJourney() {
        MemoryWorld w;
        QVERIFY(w.ok);
        const TaskId task = mgtest::taskId(*w.sessions, w.sid, "bass@s01");
        std::atomic<int> calls{0};
        VariantGenerationPanel panel(*w.jobs);
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&calls](const orch::VariantWork& work) {
            ++calls;
            return scripted(work);
        });
        panel.setTask(task, "bass, intro, bars 1-4", {"Bass"});
        panel.findChild<QSpinBox*>("variantCount")->setValue(3);
        panel.findChild<QSpinBox*>("variantMaxRequests")->setValue(3);
        auto* gen = panel.findChild<QPushButton*>("variantGenerate");
        auto* offline = panel.findChild<QPushButton*>("variantUseOffline");
        QVERIFY(gen && offline);
        QCOMPARE(offline->text(), QString("&Use offline engine"));
        // Unavailable: Generate disabled with the reason, nothing called, no job record.
        panel.setProviderState(VariantGenerationPanel::ProviderState::Unavailable, "not configured");
        QVERIFY(!panel.generationAllowed());
        QVERIFY(!gen->isEnabled());
        QVERIFY(offline->isEnabled());
        QVERIFY2(panel.statusText().contains("not configured"), qPrintable(panel.statusText()));
        QVERIFY(!panel.generate());
        QCOMPARE(calls.load(), 0);
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(0));
        // Consent denied: the same, with that reason.
        panel.setProviderState(VariantGenerationPanel::ProviderState::ConsentDenied, QString());
        QVERIFY(!gen->isEnabled());
        QVERIFY(panel.statusText().contains("consent denied"));
        QVERIFY(!panel.generate());
        QCOMPARE(calls.load(), 0);
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(0));
        // The read-only reason takes precedence over the provider reason.
        panel.setReadOnly(true, "the project is read-only");
        QVERIFY(panel.statusText().contains("read-only") && !panel.statusText().contains("consent"));
        panel.setReadOnly(false, QString());
        // Available again: nothing is sent until the person presses Generate.
        panel.setProviderState(VariantGenerationPanel::ProviderState::Available, QString());
        QVERIFY(gen->isEnabled());
        QTest::qWait(20);
        QCOMPARE(calls.load(), 0);

        // A provider error stops the job: the code on the row, no further call, no resend.
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&calls](const orch::VariantWork&) -> Result<orch::VariantProduct> {
            ++calls;
            return Error{"provider.http_500", "mock provider error"};
        });
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QCOMPARE(calls.load(), 1);
        QVERIFY2(panel.rowText(0, 2).contains("provider.http_500"), qPrintable(panel.rowText(0, 2)));
        QVERIFY(panel.rowText(1, 2).contains("cancelled") && panel.rowText(2, 2).contains("cancelled"));
        QVERIFY2(panel.statusText().contains("provider returned an error"), qPrintable(panel.statusText()));
        QVERIFY(offline->isEnabled());
        QTest::qWait(20);
        QCOMPARE(calls.load(), 1);

        // The host sets the provider unavailable while a job runs: the job stops before its next variant.
        QSemaphore started, release;
        panel.setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, [&](const orch::VariantWork& work) {
            ++calls;
            started.release();
            release.acquire();
            return scripted(work);
        });
        QVERIFY(panel.generate());
        QVERIFY(started.tryAcquire(1, 10000));
        panel.setProviderState(VariantGenerationPanel::ProviderState::Unavailable, "connection lost");
        release.release();
        QVERIFY(waitIdle(panel));
        QCOMPARE(calls.load(), 2);
        QVERIFY(panel.rowText(0, 2).contains("stored"));
        QVERIFY(panel.rowText(1, 2).contains("cancelled") && panel.rowText(2, 2).contains("cancelled"));
        QVERIFY2(panel.statusText().contains("connection lost"), qPrintable(panel.statusText()));
        QVERIFY(!gen->isEnabled());
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(2));

        // The person's explicit offline choice: announced; the next Generate uses the native engine (no call).
        QVERIFY(panel.useOfflineEngine());
        QCOMPARE(panel.engineText(), QString("offline native engine (no provider request)"));
        QVERIFY(panel.statusText().contains("by your choice"));
        QVERIFY(!offline->isEnabled());
        QVERIFY(gen->isEnabled());  // the provider state is ignored for the native engine
        QVERIFY(panel.generate());
        QVERIFY(waitIdle(panel));
        QCOMPARE(calls.load(), 2);
        QCOMPARE(w.jobs->list(task)->size(), std::size_t(3));
        QVERIFY(panel.rowText(0, 2).contains("stored"));
        qInfo().noquote() << QString("R8F20-AC05 [MOCK] refused states: 0 generator calls, 0 job records; provider error and mid-job refusal "
                                     "stopped after 1 call each; offline by the person's action. X06 follow-up: MG-1078 transport spy.");
    }
};

MG_QTEST_MAIN(test_variant_generation_panel, TestVariantGenerationPanel)
#include "test_variant_generation_panel.moc"
