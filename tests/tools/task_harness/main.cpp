// task_success_harness: MG-552 scripted journeys through the real studio (Studio 2.0 shell) on a real song workspace.
// Scripted automation of the UI; not a usability result.
//
//   task_success_harness --plan PLAN.mgl --out FILE [--runs N] [--journeys a,b] [--counts-only] [--timeout-s S]
//                        [--revision SHA]
//   task_success_harness --check-dialogs     the harness's own rules for dialogs, on empty dialogs; no studio, no report
//
// Exit codes: 0 ok, 1 a journey failed / counts differ between runs / network object, 2 usage or not offscreen,
// 3 FILE exists, 4 another benchmark or harness process runs (timed runs only), 5 timeout.
#include "mg_test_main.h"
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <thread>

#include "midigenesis/core/platform.h"

// The access-violation trace below is a Windows-only diagnostic of this test tool (no report or output change).
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "harness.h"

#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif
#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)

using namespace mg::harness;

namespace {

constexpr const char* kLabel = "scripted automation of the UI; not a usability result";
constexpr const char* kMethod =
    "Each journey run opens the real studio window (Studio 2.0 shell, offscreen platform) on a new song workspace folder "
    "with temporary settings, an empty credential store, no audio device and no network; preconditions are prepared "
    "untimed by direct calls; the timed part delivers synthetic QTest mouse and key events to the real controls and "
    "answers modal dialogs inside their own event loop; oracles read the committed workspace state. Counts follow the "
    "MG-303/MG-314 conventions. Timing is a monotonic clock from the first counted step to the end of the oracles.";

// Busy fraction of all processors over `millis` through the platform seam (chore C47a); -1 when unknown.
double busyFraction(int millis) {
    return mg::platform::hostCpuLoad(std::chrono::milliseconds(millis)).value_or(-1.0);
}

// Other benchmark or harness processes (chore C47a: the platform seam lists process executable names; on Windows they
// carry ".exe", elsewhere no suffix).
QStringList otherBenchmarks() {
    QStringList names;
    for (const char* base : {"studio_baseline", "frame_budget_bench", "interaction_latency_bench", "workspace_scale_bench",
                             "roll_render_bench", "task_success_harness"})
        names << QString::fromLatin1(base) + QString::fromLatin1(mg::platform::kExecutableSuffix.data(),
                                                                 qsizetype(mg::platform::kExecutableSuffix.size()));
    QStringList found;
    for (const std::string& exe : mg::platform::otherProcessExeNames()) {
        const QString name = QString::fromStdString(exe);
        if (names.contains(name)) found << name;
    }
    return found;
}

// Windows: the registry's processor name, as before. Elsewhere: the platform seam's CPU brand (chore C47a).
QString cpuName() {
    if constexpr (mg::platform::kWindows) {
        QSettings s(QStringLiteral("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0"), QSettings::NativeFormat);
        return s.value(QStringLiteral("ProcessorNameString")).toString().simplified();
    } else {
        return QString::fromStdString(mg::platform::cpuBrand().value_or(std::string())).simplified();
    }
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

QJsonObject journeyJson(const Journey& j, const std::vector<RunRecord>& runs, bool countsOnly, bool* stable, bool* allCompleted) {
    QJsonArray runArr, gaps;
    int completed = 0, attempted = 0, errors = 0, refused = 0, gapSteps = 0;
    QJsonObject first;
    bool same = true;
    std::vector<double> times;
    std::map<QString, bool> gapSeen;
    for (const auto& r : runs) {
        const QJsonObject rj = toJson(r);
        runArr.append(rj);
        if (r.outcome != QLatin1String("failed")) ++completed;
        for (const auto& s : r.steps) {
            if (s.outcome == QLatin1String("gap")) {
                ++gapSteps;
                if (!gapSeen[s.id]) {
                    gapSeen[s.id] = true;
                    gaps.append(QJsonObject{{"step", s.id}, {"missing", s.missing}, {"owner", s.owner}});
                }
                continue;
            }
            ++attempted;
            if (s.outcome == QLatin1String("error")) ++errors;
            if (s.outcome == QLatin1String("refused_expected")) ++refused;
        }
        if (first.isEmpty()) first = rj.value("totals").toObject();
        else if (rj.value("totals").toObject() != first) same = false;
        if (r.elapsedMs) times.push_back(*r.elapsedMs);
    }
    *stable = *stable && same;
    *allCompleted = *allCompleted && completed == static_cast<int>(runs.size());
    const int n = static_cast<int>(runs.size());
    QJsonObject stats{{"runs", n},
                      {"completed", completed},
                      {"completion_rate", n ? static_cast<double>(completed) / n : 0.0},
                      {"attempted_steps", attempted},
                      {"error_steps", errors},
                      {"step_error_rate", attempted ? static_cast<double>(errors) / attempted : 0.0},
                      {"refused_expected", refused},
                      {"gap_steps", gapSteps},
                      {"counts_stable", same},
                      {"interactions", first}};
    if (countsOnly || times.size() != runs.size()) stats["time_ms"] = QJsonValue();
    else stats["time_ms"] = QJsonObject{{"median", median(times)}, {"min", *std::min_element(times.begin(), times.end())},
                                        {"max", *std::max_element(times.begin(), times.end())}};
    return {{"id", j.id}, {"title", j.title}, {"goal", j.goal}, {"feature", j.feature}, {"runs", runArr}, {"gaps", gaps}, {"stats", stats}};
}

// MG-5296: which dialog goes to which handler, and which one is unexpected.
int checkDialogs() {
    const QString start = QStringLiteral("startScreen"), question = QStringLiteral("localLookQuestion");
    const auto show = [](const QString& name) {
        auto d = std::make_unique<QDialog>();
        d->setObjectName(name);
        d->setWindowTitle(name);
        d->open();
        return d;
    };
    const auto polled = [] { QTest::qWait(50); };
    QWidget* taken = nullptr;
    const auto take = [&taken](QWidget* w) { taken = w; };
    const QString second = QStringLiteral("unexpected dialog QDialog 'startScreen'");
    struct Case {
        const char* name;
        std::function<void(Harness&)> run;
        QStringList errors;
    };
    const std::vector<Case> cases{
        {"the own dialog comes back", [&](Harness& h) {
             h.ownDialog(start);
             const auto s = show(start);
             polled();
             const auto q = show(QStringLiteral("other"));  // no handler: unexpected, and closed
             polled();
             s->hide();
             s->open();
             polled();
         }, {QStringLiteral("unexpected dialog QDialog 'other'")}},
        {"a second one with the own name", [&](Harness& h) {
             h.ownDialog(start);
             const auto s = show(start);
             polled();
             const auto again = show(start);
             polled();
         }, {second}},
        {"a new one after the own dialog is gone", [&](Harness& h) {
             h.ownDialog(start);
             auto s = show(start);
             polled();
             s.reset();
             const auto again = show(start);
             polled();
         }, {second}},
        {"the own dialog is covered before the poll sees it, then a second one opens", [&](Harness& h) {
             h.ownDialog(start);
             h.expectDialog(take, question);
             const auto s = show(start);
             h.ownDialog(s.get());
             const auto q = show(question);
             polled();
             if (taken != q.get()) h.error(QStringLiteral("the question didn't reach its handler"));
             q->close();
             const auto again = show(start);
             polled();
         }, {second}},
        {"another dialog instead of the named one", [&](Harness& h) {
             h.expectDialog(take, question);
             const auto other = show(QStringLiteral("other"));
             polled();
             if (taken) h.error(QStringLiteral("the handler took another dialog"));
         }, {QStringLiteral("unexpected dialog QDialog 'other'"), QStringLiteral("1 expected dialog(s) never opened")}},
    };
    Harness h;
    int bad = 0;
    for (const Case& c : cases) {
        taken = nullptr;
        const RunRecord r = h.runJourney({QStringLiteral("dialogs"), {}, {}, {}, {}, c.run, Launch::Timed}, 0, false);
        const bool same = r.errors == c.errors;
        bad += same ? 0 : 1;
        std::printf("dialogs %s: %s%s\n", same ? "ok" : "FAILED", c.name, same ? "" : qPrintable(QStringLiteral(" (got: %1)").arg(r.errors.join(QStringLiteral("; ")))));
    }
    std::printf("task_success_harness: dialogs %s\n", bad ? "FAIL" : "OK");
    return bad ? 1 : 0;
}

}  // namespace

#if defined(_WIN32)
static LONG WINAPI mgVeh(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)e->ExceptionRecord->ExceptionAddress, &m);
    wchar_t name[MAX_PATH] = {0};
    GetModuleFileNameW(m, name, MAX_PATH);
    std::fprintf(stderr, "AV at %ls +0x%llx\n", name, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)m));
    void* frames[32];
    USHORT n = CaptureStackBackTrace(0, 32, frames, nullptr);
    for (USHORT i = 0; i < n; ++i) {
        HMODULE fm = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)frames[i], &fm);
        wchar_t fn[MAX_PATH] = {0};
        GetModuleFileNameW(fm, fn, MAX_PATH);
        std::fprintf(stderr, "  %ls +0x%llx\n", fn, (unsigned long long)((char*)frames[i] - (char*)fm));
    }
    std::fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

MG_TEST_MAIN_ARGS(task_success_harness, int argc, char** argv) {
#if defined(_WIN32)
    AddVectoredExceptionHandler(1, mgVeh);
#endif
    QApplication app(argc, argv);
    QString planPath, out, revision = QStringLiteral("unknown");
    QStringList only;
    int runs = 3, timeoutS = 900;
    bool countsOnly = false, dialogsOnly = false;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString& a = args[i];
        const bool hasNext = i + 1 < args.size();
        if (a == "--plan" && hasNext) planPath = args[++i];
        else if (a == "--out" && hasNext) out = args[++i];
        else if (a == "--runs" && hasNext) runs = args[++i].toInt();
        else if (a == "--journeys" && hasNext) only = args[++i].split(',', Qt::SkipEmptyParts);
        else if (a == "--timeout-s" && hasNext) timeoutS = args[++i].toInt();
        else if (a == "--revision" && hasNext) revision = args[++i];
        else if (a == "--counts-only") countsOnly = true;
        else if (a == "--check-dialogs") dialogsOnly = true;
        else {
            std::fprintf(stderr, "ERROR usage: task_success_harness --plan PLAN.mgl --out FILE [--runs N] [--journeys a,b] [--counts-only] [--timeout-s S] [--revision SHA]\n");
            return 2;
        }
    }
    if (dialogsOnly && QGuiApplication::platformName() == QStringLiteral("offscreen")) return checkDialogs();
    if (planPath.isEmpty() || out.isEmpty() || runs < 1 || runs > 20 || timeoutS < 10) {
        std::fprintf(stderr, "ERROR usage: --plan and --out are required; runs 1..20; timeout >= 10 s\n");
        return 2;
    }
    if (QGuiApplication::platformName() != QStringLiteral("offscreen")) {
        std::fprintf(stderr, "ERROR the harness runs on the offscreen platform only (set QT_QPA_PLATFORM=offscreen)\n");
        return 2;
    }
    if (QFile::exists(out)) {
        std::fprintf(stderr, "ERROR %s exists\n", qPrintable(out));
        return 3;
    }
    QFile pf(planPath);
    if (!pf.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "ERROR cannot read the plan\n");
        return 2;
    }
    std::vector<Journey> all;
    registerBaseJourneys(all);
    registerNewUserJourneys(all);
    registerProfessionalJourneys(all);
    registerGuidedJourneys(all);
    registerCollaborativeJourneys(all);
    registerAutonomousJourneys(all);
    registerRound4Journeys(all);
    std::vector<Journey> chosen;
    for (const auto& j : all)
        if (only.isEmpty() || only.contains(j.id)) chosen.push_back(j);
    for (const QString& id : only)
        if (std::none_of(all.begin(), all.end(), [&](const Journey& j) { return j.id == id; })) {
            std::fprintf(stderr, "ERROR unknown journey %s\n", qPrintable(id));
            return 2;
        }
    double busy = -1;
    QString loadNote;
    if (!countsOnly) {
        const QStringList others = otherBenchmarks();
        if (!others.isEmpty()) {
            std::fprintf(stderr, "ERROR another benchmark or harness process runs (%s); timed run refused\n", qPrintable(others.join(", ")));
            return 4;
        }
        busy = busyFraction(1000);
        loadNote = QStringLiteral("busy fraction of all processors over 1 s before the timed runs; other checkouts may build "
                                  "concurrently on this host, so times carry that load");
    }
    QTimer::singleShot(timeoutS * 1000, [timeoutS] {
        std::fprintf(stderr, "ERROR timeout after %d s; no report written\n", timeoutS);
        std::fflush(stderr);
        mg::platform::terminateNow(5);
    });

    Harness h;
    h.setPlanText(QString::fromUtf8(pf.readAll()).remove(QLatin1Char('\r')));
    QJsonArray journeys;
    bool stable = true, allCompleted = true;
    for (const auto& j : chosen) {
        std::vector<RunRecord> recs;
        for (int r = 0; r < runs; ++r) {
            recs.push_back(h.runJourney(j, r, !countsOnly));
            const auto& rec = recs.back();
            std::printf("journey %s run %d: %s%s\n", qPrintable(j.id), r, qPrintable(rec.outcome),
                        rec.errors.isEmpty() ? "" : qPrintable(QStringLiteral(" (") + rec.errors.join(QStringLiteral("; ")) + QStringLiteral(")")));
            for (const auto& o : rec.oracles)
                if (!o.ok) std::printf("  oracle failed: %s %s\n", qPrintable(o.name), qPrintable(o.detail));
            std::fflush(stdout);
        }
        journeys.append(journeyJson(j, recs, countsOnly, &stable, &allCompleted));
    }
    QJsonObject host{{"cpu", cpuName()},
                     {"logical_cpus", static_cast<int>(std::thread::hardware_concurrency())},
                     {"busy_fraction_before", busy >= 0 ? QJsonValue(busy) : QJsonValue()},
                     {"load_note", countsOnly ? QStringLiteral("counts-only run: not timed") : loadNote}};
    QJsonObject rep{{"schema", "mg.task.success.v1"},
                    {"label", kLabel},
                    {"scripted", true},
                    {"method", kMethod},
                    {"build_config", QStringLiteral(MG_STR(MG_BUILD_CONFIG))},
                    {"source_revision", revision},
                    {"platform", QGuiApplication::platformName()},
                    {"qt_version", QString::fromLatin1(qVersion())},
                    {"host", host},
                    {"runs", runs},
                    {"counts_only", countsOnly},
                    {"journeys", journeys}};
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(rep).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) {
        std::fprintf(stderr, "ERROR cannot write the report\n");
        return 1;
    }
    std::printf("task_success_harness: %s journeys=%lld runs=%d stable=%s (%s)\n", allCompleted && stable ? "OK" : "FAIL",
                static_cast<long long>(journeys.size()), runs, stable ? "yes" : "no", kLabel);
    return allCompleted && stable ? 0 : 1;
}
