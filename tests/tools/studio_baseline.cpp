// MG-542 studio performance baseline (evidence tool; CTest runs a smoke pass). Times six studio journeys on this host,
// each in its own child process so the peak memory belongs to that journey only:
//   paint    - QWidget::render of the layered piano roll (1200x600, ~8 bars x 75 rows) showing the song
//   edit     - one velocity change through StudioDocument::apply, plus the roll repaint that shows it (no durable write)
//   save     - StudioDocument::flushAutosave of one pending edit (the durable workspace commit)
//   open     - a new StudioDocument attaching the existing workspace until its head song is loaded
//   generate - gen::composeSong of a full progressive_trance preset song (preset form, seed 542), offline, native
//   playback - audio::renderRegion of one second (frames 10 s .. 11 s) of the song with the built-in renderer
// Song: roll::stressSong(542, 7000 notes, 160 bars) - the MG-431 gate size, seven tracks. Workspaces live in a
// temporary directory removed afterwards. Offline; no providers, no external synthesizer.
// Statistic: nearest-rank percentiles (roll::summarize). Memory: PROCESS_MEMORY_COUNTERS_EX PeakWorkingSetSize and
// PeakPagefileUsage (peak commit charge = peak private bytes) of the child (S750). Host load: GetSystemTimes over 1 s
// before and after (S751); above 50% the report is labelled loaded_host. Every repetition must give the same output
// hash. Numbers describe only the machine they were measured on.
// MG-2561 (schema v2, specs/2561-mg-2561-extends-mg-542-performance-baseline/contracts/baseline-v2.md): a seventh journey
// edit_growth applies N durable velocity edits in one session and samples the current resident and private bytes at 0,
// S, 2S, ... N edits (growth totals and per-edit growth, no timing); the report's claim is "withheld" on a loaded host.
// Usage:
//   studio_baseline baseline --out FILE --revision TEXT [--warmup W --reps N] [--journeys a,b]
//                            [--growth-edits N --growth-step S]   (defaults 120 and 20; S divides N)
//       exit 0 ok, 1 a journey failed (report written), 2 usage, 3 --out exists (nothing written)
//   studio_baseline run JOURNEY WARMUP|auto REPS|auto      child: prints one "RESULT {json}" line
//   studio_baseline run edit_growth EDITS STEP             child (MG-2561)
#include "mg_test_main.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QStringList>
#include <QSysInfo>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/platform.h"

#include "document.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/content_hash.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)
#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif

using namespace mg;
using Clock = std::chrono::steady_clock;

namespace {

constexpr const char* kSchema = "mg.studio.baseline.v2";  // MG-2561 (v1: MG-542)
const char* const kJourneys[] = {"paint", "edit", "save", "open", "generate", "playback", "edit_growth"};
constexpr int kGrowthEdits = 120, kGrowthStep = 20;  // MG-2561 defaults
constexpr std::uint64_t kSeed = 542;
constexpr std::size_t kNotes = 7000;
constexpr int kBars = 160;
constexpr int kViewW = 1200, kViewH = 600;

std::string describe(const std::string& j) {
    if (j == "paint") return "render the layered piano roll widget (1200x600, ~8 bars x 75 rows) showing a 7-track, 160-bar, 7,000-note song";
    if (j == "edit") return "one note velocity change through the studio document plus the roll repaint that shows it (no durable write)";
    if (j == "save") return "durable workspace commit of one pending note edit (StudioDocument flush)";
    if (j == "open") return "attach an existing workspace (7,000-note song, a few versions) until its head song is loaded";
    if (j == "generate") return "native offline generation of a full song from the progressive_trance preset (preset form, seed 542)";
    if (j == "edit_growth")
        return "many durable note velocity edits in one studio session on the 7,000-note song, with the process memory sampled "
               "every fixed number of edits (memory growth, not timed)";
    if (j == "playback") return "render one second (10 s to 11 s) of preview audio of the 7,000-note song with the built-in offline renderer";
    return {};
}

std::string hashBytes(const void* data, std::size_t n) {
    return ws::contentHash(ws::BlobKind::Diagnostic, std::string_view(static_cast<const char*>(data), n));
}
std::string hashSong(const Composition& c) { return ws::contentHash(ws::BlobKind::Score, toJson(c).dump()); }

double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

// ---- metadata --------------------------------------------------------------------------------------------------------

// Processor brand and host load through the platform seam (chore C47a; Windows: CPUID and GetSystemTimes as before).
std::string cpuName() { return mg::platform::cpuBrand().value_or("unknown CPU"); }

// Busy fraction of all processors over `millis` (S751; 0 when unknown).
double cpuLoad(int millis = 1000) { return mg::platform::hostCpuLoad(std::chrono::milliseconds(millis)).value_or(0.0); }

QJsonObject metadata(const QString& revision, double loadBefore, double loadAfter) {
    const std::int64_t physicalMemory = mg::platform::physicalMemoryBytes().value_or(0);  // chore C47a seam
    QJsonObject m;
    m["cpu"] = QString::fromStdString(cpuName());
    m["logical_processors"] = qint64(std::thread::hardware_concurrency());
    m["physical_memory_bytes"] = qint64(physicalMemory);
    m["os"] = QSysInfo::prettyProductName() + QStringLiteral(" kernel ") + QSysInfo::kernelVersion();
    m["compiler"] = QString::fromStdString(mg::platform::compilerDescription());
    m["qt"] = QString::fromLatin1(qVersion());
    m["build_config"] = QStringLiteral(MG_STR(MG_BUILD_CONFIG));
    m["platform"] = QGuiApplication::platformName();
    m["revision"] = revision;
    m["timestamp_utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    // The label follows the rounded samples the report holds (chore C8, 2026-12-06): perf.studio_baseline_smoke failed
    // with "loaded_host disagrees" on a loaded host when a sample just above 0.5 (e.g. 0.5004) was labelled loaded but
    // stored as 0.5, which the checker (mg_repo_check perf-baseline, threshold > 0.5) reads as not loaded.
    const double before = std::round(loadBefore * 1000.0) / 1000.0;
    const double after = std::round(loadAfter * 1000.0) / 1000.0;
    m["load_before"] = before;
    m["load_after"] = after;
    m["loaded_host"] = before > 0.5 || after > 0.5;
    return m;
}

// MG-2561: the explicit claim; a loaded host withholds every performance or optimisation claim.
QJsonObject claimOf(const QJsonObject& meta) {
    QJsonObject c;
    if (meta["loaded_host"].toBool()) {
        c["status"] = "withheld";
        c["reason"] = QStringLiteral("loaded host: load_before %1, load_after %2 (threshold 0.5); no performance or optimisation "
                                     "claim may be drawn from this report")
                          .arg(meta["load_before"].toDouble())
                          .arg(meta["load_after"].toDouble());
    } else {
        c["status"] = "measured";
        c["reason"] = QStringLiteral("host load at or below 0.5 before and after the run");
    }
    return c;
}

// ---- journeys (child) ------------------------------------------------------------------------------------------------

struct Journey {
    std::function<std::string()> setup;  // returns an error text or empty
    std::function<std::string()> rep;    // one timed repetition; returns the output hash or "" on failure
    std::function<void()> after;         // untimed restoration after each repetition
    std::string error;
};

struct Fixture {
    QTemporaryDir dir;
    Composition song = roll::stressSong(kSeed, kNotes, kBars);
    std::unique_ptr<gui::StudioDocument> doc;
    std::unique_ptr<gui::LayeredRollWidget> view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    QImage image{kViewW, kViewH, QImage::Format_ARGB32_Premultiplied};
    int editVelocity = 99;

    std::string openDoc(bool attach) {
        doc = std::make_unique<gui::StudioDocument>();
        if (attach) {
            if (!dir.isValid()) return "baseline.tempdir: no temporary directory";
            const Status st = doc->attachWorkspace(dir.path(), QStringLiteral("MG-542 baseline"));
            if (!st.ok()) return "baseline.attach: " + st.error().code;
        }
        doc->setComposition(song, QStringLiteral("seed"));
        if (attach) {
            QString err;
            if (!doc->flushAutosave(&err)) return "baseline.flush: " + err.toStdString();
        }
        const Note& n = song.tracks[2].notes[10];
        editVelocity = n.velocity == 99 ? 98 : 99;
        return {};
    }
    void openView() {
        view = std::make_unique<gui::LayeredRollWidget>();
        view->resize(kViewW, kViewH);
        view->show();
        editor = std::make_unique<gui::LayeredRollEditor>(doc.get(), view.get());
        roll::Viewport vp = view->viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 13};
        vp.scrollY = std::int64_t(127 - 96) * vp.rowHeight;
        view->setViewport(vp);
    }
    bool edit() {
        const int v = editVelocity;
        return doc->apply(QStringLiteral("velocity"), [v](Composition& c) {
            c.tracks[2].notes[10].velocity = v;
            return okStatus();
        });
    }
    bool undoAndFlush() {
        QString err;
        doc->undo();
        return doc->flushAutosave(&err);
    }
};

Journey makeJourney(const std::string& name, Fixture& fx) {
    Journey j;
    if (name == "paint") {
        j.setup = [&fx] {
            if (auto e = fx.openDoc(false); !e.empty()) return e;
            fx.openView();
            return std::string{};
        };
        j.rep = [&fx] {
            fx.view->render(&fx.image);
            return hashBytes(fx.image.constBits(), std::size_t(fx.image.sizeInBytes()));
        };
    } else if (name == "edit") {
        j.setup = [&fx] {
            if (auto e = fx.openDoc(true); !e.empty()) return e;
            fx.openView();
            return std::string{};
        };
        j.rep = [&fx] {
            if (!fx.edit()) return std::string{};
            fx.view->render(&fx.image);
            return hashSong(fx.doc->comp());
        };
        j.after = [&fx] {
            QString err;
            fx.doc->flushAutosave(&err);
            fx.undoAndFlush();
        };
    } else if (name == "save") {
        j.setup = [&fx] { return fx.openDoc(true); };
        // The edit is applied untimed in `before` (inside rep, before the clock starts) - see run().
        j.rep = [&fx] {
            QString err;
            if (!fx.doc->flushAutosave(&err)) return std::string{};
            return hashSong(fx.doc->comp());
        };
        j.after = [&fx] { fx.undoAndFlush(); };
    } else if (name == "open") {
        j.setup = [&fx] {
            if (auto e = fx.openDoc(true); !e.empty()) return e;
            if (!fx.edit() || !fx.undoAndFlush()) return std::string("baseline.prepare: edit/undo failed");
            fx.doc.reset();  // releases the project lock
            return std::string{};
        };
        j.rep = [&fx] {
            auto d = std::make_unique<gui::StudioDocument>();
            const Status st = d->attachWorkspace(fx.dir.path(), QStringLiteral("MG-542 baseline"));
            if (!st.ok() || !d->attached()) return std::string{};
            const std::string h = hashSong(d->comp());
            fx.doc = std::move(d);  // destroyed untimed in `after`
            return h;
        };
        j.after = [&fx] { fx.doc.reset(); };
    } else if (name == "generate") {
        j.setup = [] { return std::string{}; };
        j.rep = [] {
            gen::ComposeRequest req;
            req.title = "MG-542 baseline";
            req.preset = "progressive_trance";
            req.seed = kSeed;
            auto song = gen::composeSong(req);
            if (!song.ok()) return std::string{};
            return hashSong(song.value());
        };
    } else if (name == "playback") {
        j.setup = [] { return std::string{}; };
        j.rep = [&fx] {
            audio::RenderOptions opt;
            const std::size_t rate = std::size_t(opt.sampleRate);
            auto buf = audio::renderRegion(fx.song, opt, 10 * rate, rate);
            if (!buf.ok()) return std::string{};
            const auto& s = buf.value().samples;
            return hashBytes(s.data(), s.size() * sizeof(float));
        };
    }
    return j;
}

// MG-2561: edit i (1-based) sets the velocity of note (i - 1) mod 64 of track index 2 (the third track) to 20 + (i mod 100),
// applied and saved durably before the next; memory sampled at 0, step, ... edits. Output hash = the final song, checked
// against the same edits applied to a copy of the session's starting song.
int runGrowth(int edits, int step) {
    QJsonObject out;
    out["name"] = QStringLiteral("edit_growth");
    out["description"] = QString::fromStdString(describe("edit_growth"));
    auto fail = [&](const std::string& err) {
        out["status"] = "failed";
        out["error"] = QString::fromStdString(err);
        std::printf("RESULT %s\n", QJsonDocument(out).toJson(QJsonDocument::Compact).constData());
        return 1;
    };
    if (edits < 1 || step < 1 || edits % step != 0) return fail("baseline.usage: growth edits and step must be >= 1 and step must divide edits");
    Fixture fx;
    if (const std::string e = fx.openDoc(true); !e.empty()) return fail(e);
    if (fx.doc->comp().tracks.size() < 3 || fx.doc->comp().tracks[2].notes.size() < 64) return fail("baseline.growth: the song has too few notes");
    Composition expected = fx.doc->comp();
    QJsonArray samples;
    auto sample = [&](int n) {
        const mg::platform::ProcessMemory pm = mg::platform::processMemory();
        QJsonObject s;
        s["edits"] = n;
        s["working_set_bytes"] = qint64(pm.workingSet);
        s["private_bytes"] = qint64(pm.privateBytes);
        samples.append(s);
    };
    sample(0);
    for (int i = 1; i <= edits; ++i) {
        const int v = 20 + (i % 100);
        const std::size_t idx = std::size_t((i - 1) % 64);
        expected.tracks[2].notes[idx].velocity = v;
        QString err;
        if (!fx.doc->apply(QStringLiteral("velocity"), [v, idx](Composition& c) {
                c.tracks[2].notes[idx].velocity = v;
                return okStatus();
            }, &err))
            return fail("baseline.growth: edit " + std::to_string(i) + " failed: " + err.toStdString());
        if (!fx.doc->flushAutosave(&err)) return fail("baseline.growth: save after edit " + std::to_string(i) + " failed: " + err.toStdString());
        if (i % step == 0) sample(i);
    }
    const std::string got = hashSong(fx.doc->comp());
    if (got != hashSong(expected)) return fail("baseline.growth: the final song differs from the expected edits");
    const QJsonObject first = samples.first().toObject(), last = samples.last().toObject();
    const qint64 growthWs = last["working_set_bytes"].toInteger() - first["working_set_bytes"].toInteger();
    const qint64 growthPriv = last["private_bytes"].toInteger() - first["private_bytes"].toInteger();
    out["status"] = "ok";
    out["edits"] = edits;
    out["step"] = step;
    out["samples"] = samples;
    out["growth_working_set_bytes"] = growthWs;
    out["growth_private_bytes"] = growthPriv;
    out["growth_private_bytes_per_edit"] = std::round(double(growthPriv) / edits * 100.0) / 100.0;
    out["output_hash"] = QString::fromStdString(got);
    std::printf("RESULT %s\n", QJsonDocument(out).toJson(QJsonDocument::Compact).constData());
    return 0;
}

int runChild(const std::string& name, const std::string& warmArg, const std::string& repsArg) {
    if (name == "edit_growth") return runGrowth(std::atoi(warmArg.c_str()), std::atoi(repsArg.c_str()));
    QJsonObject out;
    out["name"] = QString::fromStdString(name);
    out["description"] = QString::fromStdString(describe(name));
    auto fail = [&](const std::string& err) {
        out["status"] = "failed";
        out["error"] = QString::fromStdString(err);
        std::printf("RESULT %s\n", QJsonDocument(out).toJson(QJsonDocument::Compact).constData());
        return 1;
    };
    if (describe(name).empty()) return fail("baseline.journey: unknown journey");
    Fixture fx;
    Journey j = makeJourney(name, fx);
    if (const std::string e = j.setup(); !e.empty()) return fail(e);

    auto once = [&](double* elapsed) -> std::string {
        if (name == "save" && !fx.edit()) return {};
        const auto t0 = Clock::now();
        std::string h = j.rep();
        const auto t1 = Clock::now();
        if (elapsed) *elapsed = ms(t1 - t0);
        if (j.after) j.after();
        return h;
    };

    int warm = warmArg == "auto" ? -1 : std::atoi(warmArg.c_str());
    int reps = repsArg == "auto" ? -1 : std::atoi(repsArg.c_str());
    std::string expected;
    if (warm < 0 || reps < 0) {  // adaptive: one probe repetition decides 3/30 or 2/10 (MG-289 convention)
        double probe = 0;
        expected = once(&probe);
        if (expected.empty()) return fail("baseline.rep: the probe repetition failed");
        const bool slow = probe > 1000.0;
        if (warm < 0) warm = slow ? 1 : 2;  // the probe counts as one warm-up
        if (reps < 0) reps = slow ? 10 : 30;
        warm += 1;
        out["warmup"] = warm;
        for (int i = 1; i < warm; ++i)
            if (once(nullptr) != expected) return fail("baseline.hash: a warm-up produced a different result");
    } else {
        if (reps < 1) return fail("baseline.usage: reps must be >= 1");
        out["warmup"] = warm;
        for (int i = 0; i < warm; ++i) {
            const std::string h = once(nullptr);
            if (h.empty()) return fail("baseline.rep: a warm-up repetition failed");
            if (expected.empty()) expected = h;
            else if (h != expected) return fail("baseline.hash: a warm-up produced a different result");
        }
    }
    std::vector<double> samples;
    for (int i = 0; i < reps; ++i) {
        double t = 0;
        const std::string h = once(&t);
        if (h.empty()) return fail("baseline.rep: repetition " + std::to_string(i + 1) + " failed");
        if (expected.empty()) expected = h;
        if (h != expected) return fail("baseline.hash: repetition " + std::to_string(i + 1) + " produced a different result");
        samples.push_back(t);
    }
    const roll::FrameStats s = roll::summarize(samples);
    const mg::platform::ProcessMemory pmc = mg::platform::processMemory();  // chore C47a seam
    auto r4 = [](double v) { return std::round(v * 10000.0) / 10000.0; };
    out["status"] = "ok";
    out["reps"] = reps;
    out["p50_ms"] = r4(s.median);
    out["p95_ms"] = r4(s.p95);
    out["max_ms"] = r4(s.max);
    out["mean_ms"] = std::min(r4(s.mean), r4(s.max));
    out["peak_working_set_bytes"] = qint64(pmc.peakWorkingSet);
    out["peak_private_bytes"] = qint64(pmc.peakPrivateBytes);
    out["output_hash"] = QString::fromStdString(expected);
    std::printf("RESULT %s\n", QJsonDocument(out).toJson(QJsonDocument::Compact).constData());
    return 0;
}

// ---- parent ----------------------------------------------------------------------------------------------------------

int usage() {
    std::fprintf(stderr, "usage: studio_baseline baseline --out FILE --revision TEXT [--warmup W --reps N] [--journeys a,b] "
                         "[--growth-edits N --growth-step S]\n"
                         "       studio_baseline run JOURNEY WARMUP|auto REPS|auto\n");
    return 2;
}

int runParent(const QStringList& args) {
    QString outPath, revision, warm = QStringLiteral("auto"), reps = QStringLiteral("auto");
    int growthEdits = kGrowthEdits, growthStep = kGrowthStep;
    QStringList journeys;
    for (const char* j : kJourneys) journeys << QString::fromLatin1(j);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        const QString& k = args[i];
        const QString& v = args[i + 1];
        if (k == "--out") outPath = v;
        else if (k == "--revision") revision = v;
        else if (k == "--warmup") warm = v;
        else if (k == "--reps") reps = v;
        else if (k == "--journeys") journeys = v.split(QLatin1Char(','), Qt::SkipEmptyParts);
        else if (k == "--growth-edits") growthEdits = v.toInt();
        else if (k == "--growth-step") growthStep = v.toInt();
        else return usage();
    }
    if (args.size() % 2 != 0 || outPath.isEmpty() || revision.isEmpty() || revision.contains(QLatin1Char(' '))) return usage();
    if (growthEdits < 1 || growthStep < 1 || growthEdits % growthStep != 0) return usage();  // MG-2561
    if (QFile::exists(outPath)) {
        std::fprintf(stderr, "studio_baseline: %s exists; refusing to overwrite\n", qPrintable(outPath));
        return 3;
    }
    const double loadBefore = cpuLoad();
    QJsonArray results;
    bool anyFailed = false;
    for (const QString& j : journeys) {
        QProcess child;
        child.setProcessChannelMode(QProcess::SeparateChannels);
        const bool growth = j == QLatin1String("edit_growth");  // MG-2561: EDITS STEP instead of WARMUP REPS
        child.start(QCoreApplication::applicationFilePath(),
                    {QStringLiteral("studio_baseline"), QStringLiteral("run"), j, growth ? QString::number(growthEdits) : warm,
                     growth ? QString::number(growthStep) : reps});
        QJsonObject result;
        const bool finished = child.waitForStarted(30000) && child.waitForFinished(600000);
        const QList<QByteArray> lines = child.readAllStandardOutput().split('\n');
        for (const QByteArray& line : lines)
            if (line.startsWith("RESULT ")) result = QJsonDocument::fromJson(line.mid(7).trimmed()).object();
        if (result.isEmpty()) {
            result["name"] = j;
            result["description"] = QString::fromStdString(describe(j.toStdString()));
            result["status"] = "failed";
            result["error"] = finished ? QStringLiteral("baseline.child: no result (exit %1)").arg(child.exitCode())
                                       : QStringLiteral("baseline.child: did not finish");
            if (!finished) child.kill();
        }
        if (result["status"].toString() != QLatin1String("ok")) anyFailed = true;
        std::printf("%-9s %s\n", qPrintable(j), QJsonDocument(result).toJson(QJsonDocument::Compact).constData());
        results.append(result);
    }
    const double loadAfter = cpuLoad();
    QJsonObject report;
    report["schema"] = kSchema;
    report["metadata"] = metadata(revision, loadBefore, loadAfter);
    report["claim"] = claimOf(report["metadata"].toObject());  // MG-2561
    report["journeys"] = results;
    QSaveFile f(outPath);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) {
        std::fprintf(stderr, "studio_baseline: cannot write the report\n");
        return 1;
    }
    std::printf("studio_baseline: report written (%d journeys, %s, load before %.2f after %.2f)\n", int(results.size()),
                anyFailed ? "with failures" : "all ok", loadBefore, loadAfter);
    return anyFailed ? 1 : 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_baseline, int argc, char** argv) {
    QApplication app(argc, argv);
    const QStringList args = QCoreApplication::arguments().mid(1);
    if (args.size() == 4 && args[0] == QLatin1String("run"))
        return runChild(args[1].toStdString(), args[2].toStdString(), args[3].toStdString());
    if (!args.isEmpty() && args[0] == QLatin1String("baseline")) return runParent(args.mid(1));
    return usage();
}
