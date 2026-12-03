// MG-548 memory budget measurement (evidence tool; CTest runs a smoke pass). Process private bytes (Windows
// PROCESS_MEMORY_COUNTERS_EX::PrivateUsage) are read before and after each action in this process:
//   song_copy                one copy of the MG-543 case: estimateBytes vs measured delta (factor = measured / estimate)
//   scene                    roll::Scene::build of the case (kept alive), measured delta
//   workspace_versions       StudioDocument on a durable workspace (pause 0: each edit stored at once): private bytes
//                            after each of N stored versions; least-squares slope over the second half (heap retention of transient serialization buffers makes the first half step up) vs one song copy / 10
//   legacy_history_uncapped  StudioDocument without a workspace, history cap 64 GB: private bytes after each of N edits
//   legacy_history_capped    same with a cap of max(16 MB, 3.5 copies): history bytes after every edit vs the cap
//   render_audio (song160)   rendered samples of the song (bytes per minute) and a 16 MB render cache refusing it
// Usage: memory_budget_bench --out FILE [--cases a,b] [--versions N] [--versions-1m N] [--edits N] [--edits-1m N]
//        exit 0 ok, 1 a check failed, 2 usage, 3 FILE exists
#include "mg_test_main.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStringList>
#include <QSysInfo>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#include <psapi.h>

#include "document.h"
#include "midigenesis/core/memory_budget.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/render_cache.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/stress.h"

#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)
#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif

using namespace mg;

namespace {

std::int64_t privateBytes() {
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) return 0;
    return static_cast<std::int64_t>(pmc.PrivateUsage);
}
std::int64_t peakWorkingSet() {
    PROCESS_MEMORY_COUNTERS pmc{};
    pmc.cb = sizeof(pmc);
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return 0;
    return static_cast<std::int64_t>(pmc.PeakWorkingSetSize);
}
std::string cpuName() {
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) < 0x80000004u) return "unknown CPU";
    for (int i = 0; i < 3; ++i) {
        __cpuid(regs, int(0x80000002 + i));
        std::memcpy(brand + 16 * i, regs, 16);
    }
    std::string s = brand;
    s.erase(0, s.find_first_not_of(' '));
    s.erase(s.find_last_not_of(' ') + 1);
    return s;
}
std::uint64_t ft(const FILETIME& f) { return (std::uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime; }
double cpuLoad() {
    FILETIME i0, k0, u0, i1, k1, u1;
    if (!GetSystemTimes(&i0, &k0, &u0)) return 0;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (!GetSystemTimes(&i1, &k1, &u1)) return 0;
    const double total = double(ft(k1) - ft(k0)) + double(ft(u1) - ft(u0));
    return total > 0 ? std::clamp(1.0 - double(ft(i1) - ft(i0)) / total, 0.0, 1.0) : 0.0;
}
double r4(double v) { return std::round(v * 10000.0) / 10000.0; }
// Least-squares slope of ys over x = 0..n-1.
double slope(const std::vector<std::int64_t>& ys) {
    const double n = double(ys.size());
    if (n < 2) return 0;
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (std::size_t i = 0; i < ys.size(); ++i) {
        const double x = double(i), y = double(ys[i]);
        sx += x; sy += y; sxx += x * x; sxy += x * y;
    }
    return (n * sxy - sx * sy) / (n * sxx - sx * sx);
}
QJsonArray arr(const std::vector<std::int64_t>& v) {
    QJsonArray a;
    for (auto x : v) a.append(qint64(x));
    return a;
}
Status nudge(Composition& c, int i) {
    auto& n = c.tracks[std::size_t(i) % c.tracks.size()].notes;
    if (n.empty()) return okStatus();
    n[std::size_t(i * 7) % n.size()].velocity = 1 + (n[std::size_t(i * 7) % n.size()].velocity % 126);
    return okStatus();
}
int usage() {
    std::fprintf(stderr, "usage: memory_budget_bench --out FILE [--cases a,b] [--versions N] [--versions-1m N] [--edits N] [--edits-1m N]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(memory_budget_bench, int argc, char** argv) {
    QApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    QString out;
    int versions = 60, versions1m = 40, edits = 30, edits1m = 12;
    QStringList cases = {"song160", "notes100k", "notes1m"};
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        const int v = args[i + 1].toInt();
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--cases") cases = args[i + 1].split(QLatin1Char(','), Qt::SkipEmptyParts);
        else if (args[i] == "--versions") versions = std::max(12, v);
        else if (args[i] == "--versions-1m") versions1m = std::max(12, v);
        else if (args[i] == "--edits") edits = std::max(5, v);
        else if (args[i] == "--edits-1m") edits1m = std::max(5, v);
        else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty()) return usage();
    for (const QString& c : cases)
        if (!roll::findStressCase(c.toStdString())) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "memory_budget_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    const double loadBefore = cpuLoad();
    std::printf("memory_budget_bench: %s\n", cpuName().c_str());
    QJsonArray rows;
    bool failed = false;
    auto fail = [&](const QString& c, const char* what) {
        std::fprintf(stderr, "memory_budget_bench: %s: check failed: %s\n", qPrintable(c), what);
        failed = true;
    };
    for (const QString& caseName : cases) {
        const bool million = caseName == QLatin1String("notes1m");
        const int nVersions = million ? versions1m : versions;
        const int nEdits = million ? edits1m : edits;
        std::int64_t copyBytes = 0;
        {
            auto made = roll::makeStressCase(caseName.toStdString());
            if (!made.ok()) return 1;
            const Composition& song = made.value();
            std::size_t notes = 0;
            for (const auto& t : song.tracks) notes += t.notes.size();
            // song_copy
            const std::int64_t p0 = privateBytes();
            auto copy = std::make_unique<Composition>(song);
            const std::int64_t p1 = privateBytes();
            copyBytes = std::max<std::int64_t>(1, p1 - p0);
            const std::uint64_t est = estimateBytes(*copy);
            QJsonObject r;
            r["case"] = caseName;
            r["kind"] = "song_copy";
            r["notes"] = qint64(notes);
            r["estimate_bytes"] = qint64(est);
            r["measured_bytes"] = qint64(copyBytes);
            r["factor"] = r4(double(copyBytes) / double(est));
            rows.append(r);
            std::printf("%-9s song_copy  notes %zu estimate %llu B measured %lld B factor %.3f\n", qPrintable(caseName), notes,
                        static_cast<unsigned long long>(est), static_cast<long long>(copyBytes), double(copyBytes) / double(est));
            copy.reset();
            // scene
            const std::int64_t s0 = privateBytes();
            auto scene = roll::Scene::build(song);
            const std::int64_t s1 = privateBytes();
            if (!scene.ok()) fail(caseName, "scene build");
            QJsonObject sr;
            sr["case"] = caseName;
            sr["kind"] = "scene";
            sr["measured_bytes"] = qint64(s1 - s0);
            rows.append(sr);
            std::printf("%-9s scene      measured %lld B\n", qPrintable(caseName), static_cast<long long>(s1 - s0));
        }
        // workspace_versions
        {
            QTemporaryDir dir;
            gui::StudioDocument doc;
            if (!dir.isValid() || !doc.attachWorkspace(dir.path(), QStringLiteral("MG-548 memory")).ok()) return 1;
            auto made = roll::makeStressCase(caseName.toStdString());
            if (!made.ok()) return 1;
            doc.setComposition(made.value(), QStringLiteral("seed"));
            made = Error{"x", "released"};
            std::vector<std::int64_t> priv;
            QString err;
            for (int i = 0; i < nVersions; ++i) {
                if (!doc.apply(QStringLiteral("edit"), [i](Composition& c) { return nudge(c, i); }, &err) || !doc.flushAutosave(&err))
                    fail(caseName, "workspace edit not stored");
                priv.push_back(privateBytes());
            }
            const std::size_t half = priv.size() / 2;
            const std::vector<std::int64_t> tail(priv.begin() + std::ptrdiff_t(half), priv.end());
            const double sl = slope(tail);
            // Retained growth: the lowest private bytes of the second half minus the lowest of the first half. The series
            // is a sawtooth (transient serialization memory released every few versions), so the floor is the retained
            // part. Keeping one song copy per version would retain (versions / 2) copies over the second half; the check
            // requires less than a tenth of that.
            const std::int64_t floor1 = *std::min_element(priv.begin(), priv.begin() + std::ptrdiff_t(half));
            const std::int64_t floor2 = *std::min_element(tail.begin(), tail.end());
            const std::int64_t retained = floor2 - floor1;
            const double limit = double(nVersions - std::int64_t(half)) * double(copyBytes) / 10.0;
            QJsonObject r;
            r["case"] = caseName;
            r["kind"] = "workspace_versions";
            r["versions"] = nVersions;
            r["private_bytes"] = arr(priv);
            r["slope_bytes_per_version"] = r4(sl);
            r["copy_bytes"] = qint64(copyBytes);
            r["retained_growth_bytes"] = qint64(retained);
            r["peak_growth_bytes"] = qint64(*std::max_element(priv.begin(), priv.end()) - priv.front());
            r["retained_ok"] = double(retained) < limit;
            rows.append(r);
            std::printf("%-9s workspace  %d versions: retained growth %lld B (limit %.0f B = a tenth of one copy per version), peak %lld B, "
                        "second-half slope %.0f B/version%s\n",
                        qPrintable(caseName), nVersions, static_cast<long long>(retained), limit,
                        static_cast<long long>(*std::max_element(priv.begin(), priv.end()) - priv.front()), sl,
                        double(retained) < limit ? "" : " - RETAINS");
        }
        // legacy_history_uncapped / capped
        for (int capped = 0; capped < 2; ++capped) {
            gui::StudioDocument doc;  // legacy
            auto made = roll::makeStressCase(caseName.toStdString());
            if (!made.ok()) return 1;
            const std::uint64_t one = estimateBytes(made.value());
            MemoryBudget b;
            b.undoHistoryBytes = capped ? std::max<std::uint64_t>(kMinBudgetBytes, one * 3 + one / 2) : kMaxBudgetBytes;
            if (!doc.setMemoryBudget(b).ok()) return 1;
            doc.setComposition(made.value(), QStringLiteral("seed"));
            made = Error{"x", "released"};
            std::vector<std::int64_t> priv;
            std::uint64_t maxHistory = 0;
            int violations = 0;
            for (int i = 0; i < nEdits; ++i) {
                if (!doc.apply(QStringLiteral("edit"), [i](Composition& c) { return nudge(c, i); })) fail(caseName, "legacy edit");
                priv.push_back(privateBytes());
                maxHistory = std::max(maxHistory, doc.historyBytes());
                if (capped && doc.historyBytes() > b.undoHistoryBytes) ++violations;
            }
            QJsonObject r;
            r["case"] = caseName;
            r["kind"] = capped ? "legacy_history_capped" : "legacy_history_uncapped";
            r["edits"] = nEdits;
            r["private_bytes"] = arr(priv);
            r["history_bytes"] = qint64(doc.historyBytes());
            if (capped) {
                r["cap_bytes"] = qint64(b.undoHistoryBytes);
                r["history_bytes_max"] = qint64(maxHistory);
                r["cap_violations"] = violations;
                if (violations) fail(caseName, "history above the cap");
            }
            r["growth_bytes"] = qint64(priv.back() - priv.front());
            rows.append(r);
            std::printf("%-9s legacy %s %d edits: history %llu B, private growth %lld B%s\n", qPrintable(caseName),
                        capped ? "capped  " : "uncapped", nEdits, static_cast<unsigned long long>(doc.historyBytes()),
                        static_cast<long long>(priv.back() - priv.front()),
                        capped ? qPrintable(QStringLiteral(" (cap %1 B, violations %2)").arg(b.undoHistoryBytes).arg(violations)) : "");
        }
        // render_audio (song160 only)
        if (caseName == QLatin1String("song160")) {
            auto made = roll::makeStressCase("song160");
            if (!made.ok()) return 1;
            audio::RenderOptions opt;
            auto buf = audio::render(made.value(), opt);
            if (!buf.ok()) return 1;
            const double seconds = double(buf->samples.size()) / double(buf->channels) / double(buf->sampleRate);
            const std::int64_t bytes = std::int64_t(buf->samples.size() * sizeof(buf->samples[0]));
            exporter::RenderCache cache(static_cast<std::size_t>(kMinBudgetBytes));
            const auto key = exporter::makeRenderKey("song", made.value(), nullptr, opt);
            const bool kept = cache.insert(key, std::make_shared<const audio::Buffer>(std::move(buf.value())));
            const auto st = cache.stats();
            QJsonObject r;
            r["case"] = caseName;
            r["kind"] = "render_audio";
            r["seconds"] = r4(seconds);
            r["buffer_bytes"] = qint64(bytes);
            r["bytes_per_minute"] = r4(double(bytes) / (seconds / 60.0));
            r["cache_cap_bytes"] = qint64(kMinBudgetBytes);
            r["cache_refused"] = qint64(st.refused);
            if (bytes > std::int64_t(kMinBudgetBytes) && (kept || st.refused < 1)) fail(caseName, "oversized render kept");
            rows.append(r);
            std::printf("%-9s render     %.1f s of audio = %lld B (%.0f B/min); 16 MB cache refused %zu\n", qPrintable(caseName), seconds,
                        static_cast<long long>(bytes), double(bytes) / (seconds / 60.0), st.refused);
        }
    }
    const double loadAfter = cpuLoad();
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);
    QJsonObject meta;
    meta["cpu"] = QString::fromStdString(cpuName());
    meta["logical_processors"] = qint64(std::thread::hardware_concurrency());
    meta["physical_memory_bytes"] = qint64(mem.ullTotalPhys);
    meta["os"] = QSysInfo::prettyProductName() + QStringLiteral(" kernel ") + QSysInfo::kernelVersion();
    meta["compiler"] = QStringLiteral("MSVC %1").arg(_MSC_FULL_VER);
    meta["qt"] = QString::fromLatin1(qVersion());
    meta["build_config"] = QStringLiteral(MG_STR(MG_BUILD_CONFIG));
    meta["timestamp_utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    meta["load_before"] = r4(loadBefore);
    meta["load_after"] = r4(loadAfter);
    meta["loaded_host"] = loadBefore > 0.5 || loadAfter > 0.5;
    meta["peak_working_set_bytes"] = qint64(peakWorkingSet());
    QJsonObject report;
    report["schema"] = "mg.memory.budget.v1";
    report["metadata"] = meta;
    report["rows"] = rows;
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) return 1;
    std::printf("memory_budget_bench: report written (%d rows, load before %.2f after %.2f)%s\n", int(rows.size()), loadBefore, loadAfter,
                failed ? " WITH FAILED CHECKS" : "");
    return failed ? 1 : 0;
}
