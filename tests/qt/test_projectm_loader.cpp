// MG-296 runtime loader tests over test-only stub libraries (written before the implementation). They exercise the
// real loading path (absolute path, symbol resolution, hashing, version) without projectM; they are not a projectM
// integration result.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <vector>

// Windows-only subject (tests/windows_only.cmake, chore C47a): the stub libraries are built only on Windows
// (tests/qt/CMakeLists.txt), so off Windows the file compiles and initTestCase skips every case. The Linux ELF/dlopen
// path of the loader has its own MG-990 tests.
#if defined(_WIN32)
#include <windows.h>
#endif
#ifndef MG_PROJECTM_STUB
#define MG_PROJECTM_STUB ""
#endif
#ifndef MG_PROJECTM_STUB_INCOMPLETE
#define MG_PROJECTM_STUB_INCOMPLETE ""
#endif

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/export/visual_feed.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/projectm_library.h"

using namespace mg;

class TestProjectMLoader : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
#if !defined(_WIN32)
        QSKIP("Windows PE loader checks of the projectM loader; MG-990 tests cover the Linux path");
#endif
    }
    void refusesRelativePath() {
        auto r = qt::ProjectMLibrary::load("projectM-4.dll");
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("projectm.path_not_absolute"));
    }
    void refusesMissingFileAndDirectory() {
        const std::string dir = std::filesystem::path(MG_PROJECTM_STUB).parent_path().string();
        auto r = qt::ProjectMLibrary::load(dir + "/no-such-projectM.dll");
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("projectm.not_found"));
        auto d = qt::ProjectMLibrary::load(dir);
        QVERIFY(!d.ok());
        QCOMPARE(QString::fromStdString(d.error().code), QString("projectm.not_found"));
    }
    // Non-libraries are rejected by validation before the Windows loader sees them (no "Bad Image" dialog).
    void refusesNonLibrary() {
        auto r = qt::ProjectMLibrary::load(std::string(MG_FIXTURE_DIR) + "/visual_events_v1.json");
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("projectm.not_a_library"));
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const std::string fake = tmp.path().toStdString() + "/fake.dll";  // .dll name, text content
        QVERIFY(midi::writeFileAtomic(fake, std::vector<std::uint8_t>{'n', 'o', 't', ' ', 'a', ' ', 'd', 'l', 'l'}).ok());
        auto f = qt::ProjectMLibrary::load(fake);
        QVERIFY(!f.ok());
        QCOMPARE(QString::fromStdString(f.error().code), QString("projectm.not_a_library"));
        // A real PE image under a non-.dll name is refused too.
        auto stub = midi::readFileBytes(MG_PROJECTM_STUB).value();
        const std::string renamed = tmp.path().toStdString() + "/projectm_stub.bin";
        QVERIFY(midi::writeFileAtomic(renamed, stub).ok());
        auto b = qt::ProjectMLibrary::load(renamed);
        QVERIFY(!b.ok());
        QCOMPARE(QString::fromStdString(b.error().code), QString("projectm.not_a_library"));
    }
    // A damaged PE image reaches the loader with system error dialogs suppressed: typed error, never a dialog.
    void damagedImageFailsWithoutDialog() {
        auto stub = midi::readFileBytes(MG_PROJECTM_STUB).value();
        QVERIFY(stub.size() > 1024);
        std::vector<std::uint8_t> damaged(stub.begin(), stub.begin() + 1024);
        QTemporaryDir tmp;
        const std::string path = tmp.path().toStdString() + "/damaged.dll";
        QVERIFY(midi::writeFileAtomic(path, damaged).ok());
        auto r = qt::ProjectMLibrary::load(path);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("projectm.load_failed"));
    }
    void incompleteLibraryNamesMissingEntryPoint() {
        auto r = qt::ProjectMLibrary::load(MG_PROJECTM_STUB_INCOMPLETE);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("projectm.missing_entry_point"));
        QVERIFY(r.error().message.find("projectm_opengl_render_frame") != std::string::npos);
    }
    void stubDrivesAFeed() {
        // CMake passes forward-slash paths (as a user configuration may): the loader must accept them.
        QVERIFY(std::string(MG_PROJECTM_STUB).find('/') != std::string::npos);
        auto r = qt::ProjectMLibrary::load(MG_PROJECTM_STUB);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        auto& lib = *r.value();
        QCOMPARE(QString::fromStdString(lib.version()), QString("0.0.296"));
        auto bytes = midi::readFileBytes(MG_PROJECTM_STUB);
        QVERIFY(bytes.ok());
        QCOMPARE(QString::fromStdString(lib.sha256()), QString::fromStdString(sha256Hex(bytes.value())));
        QVERIFY(exporter::missingProjectMEntryPoints(lib.api()).empty());
        // No GLEW module in this process: reported, not an error.
        auto glew = lib.initGlew();
        QVERIFY(glew.ok());
        QCOMPARE(QString::fromStdString(glew.value()), QString("not_loaded"));

        Json ev = Json::object();
        ev["schema"] = exporter::kVisualSchema;
        ev["version"] = exporter::kVisualSchemaVersion;
        ev["ppq"] = 480;
        ev["durationSeconds"] = 1.0;
        for (const char* k : {"tempoMap", "meters", "beats", "tracks"}) ev[k] = Json::array();
        Json secs = Json::array();
        Json s = Json::object();
        s["label"] = "a"; s["type"] = "verse"; s["startTick"] = 0; s["startSeconds"] = 0.0; s["endSeconds"] = 1.0;
        secs.push(s);
        ev["sections"] = secs;
        exporter::FeedAudio fa;
        fa.sha256 = "x";
        fa.sampleRate = 48000;
        fa.samples = 48000;
        auto feed = exporter::visualFeed(ev, fa, "y", 25);
        QVERIFY(feed.ok());
        std::vector<float> pcm(48000 * 2, 0.0f);
        exporter::DriveOptions o;
        o.presets = {"p.milk"};
        o.width = 320;
        o.height = 200;
        auto rep = exporter::driveProjectM(lib.api(), feed.value(), pcm, o);
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QCOMPARE(rep.value().framesRendered, std::size_t(25));

#if defined(_WIN32)
        using StatsFn = void (*)(unsigned long long*);
        HMODULE h = GetModuleHandleW(L"projectm_stub.dll");
        QVERIFY(h != nullptr);
        auto stats = reinterpret_cast<StatsFn>(reinterpret_cast<void*>(GetProcAddress(h, "mgstub_stats")));
        QVERIFY(stats != nullptr);
        unsigned long long st[8] = {};
        stats(st);
        QCOMPARE(st[0], 1ull);     // created
        QCOMPARE(st[1], 1ull);     // destroyed
        QCOMPARE(st[2], 25ull);    // renders
        QCOMPARE(st[3], 1ull);     // one preset load (single section at frame 0)
        QCOMPARE(st[5], 48000ull); // every sample submitted once
        QCOMPARE(st[6], 320ull);
        QCOMPARE(st[7], 200ull);
#endif
    }
};

MG_QTEST_GUILESS_MAIN(test_projectm_loader, TestProjectMLoader)
#include "test_projectm_loader.moc"
