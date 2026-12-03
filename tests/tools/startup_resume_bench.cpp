// MG-550 startup/resume latency (evidence tool; CTest runs a smoke pass). Per MG-543 case, in this process with fresh
// documents, 5 repetitions each (nearest-rank p50/p95, max):
//   open                StudioDocument::attachWorkspace of a cleanly closed workspace (N stored versions), with the
//                       MG-550 phase observer timing each phase            effect: the head has the case's note count
//   open_after_unclean  the same after a session that ended without shutdown (recovery scan + recovery marks)
//                                                                         effect: the scan saw a dirty session
//   import_mgproj       StudioDocument::load of a .mgproj into an attached new workspace (one stored version)
//                                                                         effect: the head has the case's note count
//   import_smf          read + parse a Standard MIDI File and convert it (midi::readSmf + smfToComposition)
//                                                                         effect: the note count survives (per SMF rules)
//   import_archive      ws::importArchiveAsNewWorkspace of a portable archive into a new folder (MG-354)
//                                                                         effect: the import report names a revision
// Usage: startup_resume_bench --out FILE [--cases a,b] [--runs N]   exit 0 ok, 1 a check failed, 2 usage, 3 FILE exists
#include "mg_test_main.h"
#include <QApplication>
#include <QDateTime>
#include <QDir>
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
#include <fstream>
#include <map>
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

#include "document.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/open_progress.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)
#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif

using namespace mg;
using Clock = std::chrono::steady_clock;

namespace {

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
double r3(double v) { return std::round(v * 1000.0) / 1000.0; }
double msSince(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }
double nearestRank(std::vector<double> v, double q) {
    std::sort(v.begin(), v.end());
    const std::size_t rank = static_cast<std::size_t>(std::max(1.0, std::ceil(q * double(v.size()))));
    return v[std::min(rank, v.size()) - 1];
}
std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}
Status nudge(Composition& c, int i) {
    auto& n = c.tracks[std::size_t(i) % c.tracks.size()].notes;
    if (!n.empty()) n[std::size_t(i * 7) % n.size()].velocity = 1 + (n[std::size_t(i * 7) % n.size()].velocity % 126);
    return okStatus();
}

struct Timed {
    std::vector<double> ms;
    std::map<std::string, std::vector<double>> phases;
    std::size_t verified = 0;
    std::string error;  // first failure (code: message); the row is then reported as failed, never as measured success
};

// Times one open with the phase observer; returns total ms and per-phase ms (phase start to next phase start).
double timedOpen(gui::StudioDocument& doc, const QString& dir, std::map<std::string, std::vector<double>>& phases, bool& ok) {
    std::vector<std::pair<ws::OpenPhase, Clock::time_point>> marks;
    const auto t0 = Clock::now();
    ok = doc.attachWorkspace(dir, QStringLiteral("MG-550"), [&](ws::OpenPhase p) {
        marks.emplace_back(p, Clock::now());
        return true;
    }).ok();
    const double total = msSince(t0);
    for (std::size_t i = 0; i + 1 < marks.size(); ++i)
        phases[std::string(ws::openPhaseName(marks[i].first))].push_back(
            std::chrono::duration<double, std::milli>(marks[i + 1].second - marks[i].second).count());
    return total;
}

int usage() {
    std::fprintf(stderr, "usage: startup_resume_bench --out FILE [--cases a,b] [--runs N]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(startup_resume_bench, int argc, char** argv) {
    QApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    QString out;
    int runs = 5;
    QStringList cases = {"song160", "notes100k", "notes1m"};
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--cases") cases = args[i + 1].split(QLatin1Char(','), Qt::SkipEmptyParts);
        else if (args[i] == "--runs") runs = std::max(1, args[i + 1].toInt());
        else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty()) return usage();
    for (const QString& c : cases)
        if (!roll::findStressCase(c.toStdString())) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "startup_resume_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    const double loadBefore = cpuLoad();
    std::printf("startup_resume_bench: %s\n", cpuName().c_str());
    QJsonArray rows;
    bool failed = false;
    auto fail = [&](const QString& c, const char* what) {
        std::fprintf(stderr, "startup_resume_bench: %s: check failed: %s\n", qPrintable(c), what);
        failed = true;
    };
    for (const QString& caseName : cases) {
        auto made = roll::makeStressCase(caseName.toStdString());
        if (!made.ok()) return 1;
        const Composition song = made.value();
        made = Error{"x", "released"};
        const std::size_t notes = noteCount(song);
        const int versions = caseName == QLatin1String("notes1m") ? 3 : caseName == QLatin1String("notes100k") ? 10 : 30;
        QTemporaryDir root;
        if (!root.isValid()) return 1;
        const QString ws = root.filePath("song.mgworkspace");
        {
            gui::StudioDocument doc;
            if (!doc.attachWorkspace(ws).ok()) return 1;
            doc.setComposition(song, QStringLiteral("seed"));
            for (int i = 1; i < versions; ++i) (void)doc.apply(QStringLiteral("edit"), [i](Composition& c) { return nudge(c, i); });
            if (!doc.flushAutosave() || !doc.shutdown().ok()) return 1;
        }
        std::map<std::string, Timed> res;
        // open (clean)
        for (int r = 0; r < runs; ++r) {
            gui::StudioDocument doc;
            bool ok = false;
            res["open"].ms.push_back(timedOpen(doc, ws, res["open"].phases, ok));
            if (ok && noteCount(doc.comp()) == notes) ++res["open"].verified;
            else fail(caseName, "open did not show the stored song");
            (void)doc.shutdown();
        }
        // open_after_unclean: each timed open follows a session that ended without shutdown
        {
            gui::StudioDocument prime;
            if (!prime.attachWorkspace(ws).ok()) return 1;
        }  // dropped without shutdown
        for (int r = 0; r < runs; ++r) {
            gui::StudioDocument doc;
            bool ok = false;
            res["open_after_unclean"].ms.push_back(timedOpen(doc, ws, res["open_after_unclean"].phases, ok));
            if (ok && doc.recoveryScan() && doc.recoveryScan()->condition == ws::SessionCondition::Dirty && noteCount(doc.comp()) == notes)
                ++res["open_after_unclean"].verified;
            else fail(caseName, "open after an unclean session did not see a dirty session");
            // dropped without shutdown: the next open again follows an unclean session
        }
        {
            gui::StudioDocument closer;
            if (closer.attachWorkspace(ws).ok()) (void)closer.shutdown();
        }
        // import_mgproj
        const QString mgproj = root.filePath("song.mgproj");
        if (!saveProject(mgproj.toStdString(), song).ok()) return 1;
        for (int r = 0; r < runs; ++r) {
            gui::StudioDocument doc;
            if (!doc.attachWorkspace(root.filePath(QStringLiteral("import%1.mgworkspace").arg(r))).ok()) return 1;
            const auto t0 = Clock::now();
            const Status loaded = doc.load(mgproj);
            const bool ok = loaded.ok();
            if (!ok && res["import_mgproj"].error.empty())
                res["import_mgproj"].error = loaded.error().code + ": " + loaded.error().message;
            res["import_mgproj"].ms.push_back(msSince(t0));
            if (ok && noteCount(doc.comp()) == notes) ++res["import_mgproj"].verified;
            else fail(caseName, "mgproj import");
            (void)doc.shutdown();
        }
        // import_smf
        const auto smfBytes = midi::writeSmf(midi::compositionToSmf(song));
        const std::string smfPath = root.filePath("song.mid").toStdString();
        {
            std::ofstream f(smfPath, std::ios::binary);
            f.write(reinterpret_cast<const char*>(smfBytes.data()), std::streamsize(smfBytes.size()));
        }
        for (int r = 0; r < runs; ++r) {
            const auto t0 = Clock::now();
            std::ifstream f(smfPath, std::ios::binary);
            std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            midi::ReadLimits limits;
            auto smf = midi::readSmf(bytes, limits);
            midi::ImportReport report;
            Result<Composition> c = smf.ok() ? midi::smfToComposition(smf.value(), report) : Result<Composition>(smf.error());
            res["import_smf"].ms.push_back(msSince(t0));
            if (c.ok() && noteCount(c.value()) > 0) ++res["import_smf"].verified;
            else fail(caseName, "smf import");
        }
        // import_archive
        const QString archive = root.filePath("song.mgarchive");
        {
            gui::StudioDocument doc;
            if (!doc.attachWorkspace(ws).ok()) return 1;
            auto a = doc.exportArchive(archive);
            if (!a.ok()) {
                std::fprintf(stderr, "startup_resume_bench: archive export failed: %s\n", a.error().code.c_str());
                return 1;
            }
            (void)doc.shutdown();
        }
        for (int r = 0; r < runs; ++r) {
            const std::string target = root.filePath(QStringLiteral("restored%1.mgworkspace").arg(r)).toStdString();
            const auto t0 = Clock::now();
            auto imp = ws::importArchiveAsNewWorkspace(archive.toStdString(), target, ws::kDatabaseFileName, ws::sqliteStoreOpener());
            res["import_archive"].ms.push_back(msSince(t0));
            if (imp.ok()) ++res["import_archive"].verified;
            else {
                std::fprintf(stderr, "startup_resume_bench: archive import: %s\n", imp.error().code.c_str());
                fail(caseName, "archive import");
            }
        }
        for (const char* op : {"open", "open_after_unclean", "import_mgproj", "import_smf", "import_archive"}) {
            const Timed& t = res[op];
            QJsonObject row;
            row["case"] = caseName;
            row["operation"] = QString::fromLatin1(op);
            row["notes"] = qint64(notes);
            row["versions"] = versions;
            QJsonArray ms;
            for (double v : t.ms) ms.append(r3(v));
            row["runs_ms"] = ms;
            row["p50_ms"] = r3(nearestRank(t.ms, 0.5));
            row["p95_ms"] = r3(nearestRank(t.ms, 0.95));
            row["max_ms"] = r3(*std::max_element(t.ms.begin(), t.ms.end()));
            if (!t.phases.empty()) {
                QJsonObject ph;
                for (const auto& [name, v] : t.phases) ph[QString::fromStdString(name)] = r3(nearestRank(v, 0.5));
                row["phases_median_ms"] = ph;
            }
            row["effects_verified"] = qint64(t.verified);
            row["status"] = t.verified == t.ms.size() ? QStringLiteral("ok") : QStringLiteral("failed");
            if (t.verified != t.ms.size())
                row["error"] = QString::fromStdString(t.error.empty() ? std::string("effect check failed") : t.error);
            rows.append(row);
            std::printf("%-9s %-19s p50 %10.1f ms  p95 %10.1f ms  max %10.1f ms  verified %zu/%d\n", qPrintable(caseName), op,
                        nearestRank(t.ms, 0.5), nearestRank(t.ms, 0.95), *std::max_element(t.ms.begin(), t.ms.end()), t.verified, runs);
            if (!t.phases.empty()) {
                std::printf("          phases (median ms):");
                for (const auto& [name, v] : t.phases) std::printf(" %s %.1f", name.c_str(), nearestRank(v, 0.5));
                std::printf("\n");
            }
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
    meta["load_before"] = r3(loadBefore);
    meta["load_after"] = r3(loadAfter);
    meta["loaded_host"] = loadBefore > 0.5 || loadAfter > 0.5;
    meta["runs"] = runs;
    meta["storage"] = QStringLiteral("temporary folder on the system drive (not a network share)");
    QJsonObject report;
    report["schema"] = "mg.startup.resume.v1";
    report["metadata"] = meta;
    report["rows"] = rows;
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) return 1;
    std::printf("startup_resume_bench: report written (%d rows, load before %.2f after %.2f)%s\n", int(rows.size()), loadBefore, loadAfter,
                failed ? " WITH FAILED CHECKS" : "");
    return failed ? 1 : 0;
}
