// MG-990 qt.r7_linux_services: the project lock, the optional library loaders, the sandbox and the native MIDI ports
// on the host platform (Windows: unchanged behaviour; Linux: the POSIX branches). Library-name and image checks run on
// every platform with hand-built PE and ELF headers. No library is downloaded; no real device is opened.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <initializer_list>

#include "midigenesis/qt/fluidsynth_loader.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/native_library.h"
#include "midigenesis/qt/projectm_library.h"
#include "midigenesis/qt/sandbox.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg::qt;
namespace nl = mg::qt::native;

namespace {
QByteArray peHeader(int machine = 0x8664) {
    QByteArray b(512, '\0');
    b[0] = 'M';
    b[1] = 'Z';
    b[60] = '\x80';  // e_lfanew = 0x80
    b[0x80] = 'P';
    b[0x81] = 'E';
    b[0x84] = char(machine & 0xff);
    b[0x85] = char((machine >> 8) & 0xff);
    return b;
}
QByteArray elfHeader(int cls = 2, int data = 1, int type = 3, int machine = 62) {
    QByteArray b(512, '\0');
    b[0] = '\x7f';
    b[1] = 'E';
    b[2] = 'L';
    b[3] = 'F';
    b[4] = char(cls);
    b[5] = char(data);
    b[16] = char(type & 0xff);
    b[17] = char((type >> 8) & 0xff);
    b[18] = char(machine & 0xff);
    b[19] = char((machine >> 8) & 0xff);
    return b;
}
// MAC-RUN-004: a Mach-O 64-bit header (little-endian magic, cputype, filetype) and a universal header (big-endian
// slice table with the given cpu types).
QByteArray machOHeader(quint32 cpu = 0x0100000c, quint32 fileType = 6) {
    QByteArray b(512, '\0');
    auto put = [&b](int at, quint32 v) { for (int i = 0; i < 4; ++i) b[at + i] = char((v >> (8 * i)) & 0xff); };
    put(0, 0xfeedfacf);
    put(4, cpu);
    put(12, fileType);
    return b;
}
QByteArray fatHeader(std::initializer_list<quint32> cpus) {
    QByteArray b(512, '\0');
    auto put = [&b](int at, quint32 v) { for (int i = 0; i < 4; ++i) b[at + i] = char((v >> (8 * (3 - i))) & 0xff); };
    put(0, 0xcafebabe);
    put(4, quint32(cpus.size()));
    int at = 8;
    for (quint32 c : cpus) { put(at, c); at += 20; }
    return b;
}
// The other platform's library image and name, written to dir.
QString foreignLibrary(const QDir& dir, const QString& stem) {
#ifdef _WIN32
    const QString path = dir.filePath("lib" + stem + ".so.3");
    const QByteArray bytes = elfHeader();
#else
    const QString path = dir.filePath(stem + ".dll");
    const QByteArray bytes = peHeader();
#endif
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(bytes);
    return path;
}
QString hostNamedTextFile(const QDir& dir, const QString& stem) {
#ifdef _WIN32
    const QString path = dir.filePath(stem + ".dll");
#elif defined(__APPLE__)
    const QString path = dir.filePath("lib" + stem + ".dylib");
#else
    const QString path = dir.filePath("lib" + stem + ".so");
#endif
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(QByteArray("this is not a library\n").repeated(10));
    return path;
}
QByteArray fileBytes(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class TestR7LinuxServices : public QObject {
    Q_OBJECT
private slots:
    // ---------------- library checks (every platform) ----------------
    void libraryNames() {
        QVERIFY(nl::hasLibraryFileName("fluidsynth.dll", nl::LibraryFormat::WindowsX64));
        QVERIFY(nl::hasLibraryFileName("LIBFLUIDSYNTH-3.DLL", nl::LibraryFormat::WindowsX64));
        QVERIFY(!nl::hasLibraryFileName("fluidsynth.so", nl::LibraryFormat::WindowsX64));
        QVERIFY(nl::hasLibraryFileName("libfluidsynth.so", nl::LibraryFormat::LinuxX64));
        QVERIFY(nl::hasLibraryFileName("libfluidsynth.so.3", nl::LibraryFormat::LinuxX64));
        QVERIFY(nl::hasLibraryFileName("libprojectM-4.so.4.1.0", nl::LibraryFormat::LinuxX64));
        QVERIFY(!nl::hasLibraryFileName("libfluidsynth.so.x", nl::LibraryFormat::LinuxX64));
        QVERIFY(!nl::hasLibraryFileName("fluidsynth.dll", nl::LibraryFormat::LinuxX64));
        QVERIFY(!nl::hasLibraryFileName(".so", nl::LibraryFormat::LinuxX64));
    }

    void libraryImages() {
        QCOMPARE(nl::libraryImageProblem(peHeader(), nl::LibraryFormat::WindowsX64), QString());
        QCOMPARE(nl::libraryImageProblem(peHeader(0x14c), nl::LibraryFormat::WindowsX64), QStringLiteral("not an x64 library"));
        QVERIFY(!nl::libraryImageProblem(elfHeader(), nl::LibraryFormat::WindowsX64).isEmpty());
        QCOMPARE(nl::libraryImageProblem(elfHeader(), nl::LibraryFormat::LinuxX64), QString());
        QVERIFY(nl::libraryImageProblem(peHeader(), nl::LibraryFormat::LinuxX64).contains("no ELF header"));
        QVERIFY(nl::libraryImageProblem(elfHeader(1), nl::LibraryFormat::LinuxX64).contains("64-bit"));
        QVERIFY(nl::libraryImageProblem(elfHeader(2, 2), nl::LibraryFormat::LinuxX64).contains("little-endian"));
        QVERIFY(nl::libraryImageProblem(elfHeader(2, 1, 2), nl::LibraryFormat::LinuxX64).contains("shared object"));
        QVERIFY(nl::libraryImageProblem(elfHeader(2, 1, 3, 183), nl::LibraryFormat::LinuxX64).contains("x86-64"));
        QVERIFY(!nl::libraryImageProblem(QByteArray("short"), nl::LibraryFormat::LinuxX64).isEmpty());
        QVERIFY(!nl::libraryImageProblem(QByteArray(), nl::LibraryFormat::WindowsX64).isEmpty());
    }

    void macOSLibraryImages() {
        // MAC-RUN-004: names and Mach-O images; checked on every platform with hand-built headers.
        QVERIFY(nl::hasLibraryFileName("libfluidsynth.3.dylib", nl::LibraryFormat::MacOSArm64));
        QVERIFY(nl::hasLibraryFileName("libprojectM-4.DYLIB", nl::LibraryFormat::MacOSArm64));
        QVERIFY(!nl::hasLibraryFileName(".dylib", nl::LibraryFormat::MacOSArm64));
        QVERIFY(!nl::hasLibraryFileName("libfluidsynth.so.3", nl::LibraryFormat::MacOSArm64));
        QVERIFY(!nl::hasLibraryFileName("libfluidsynth.dylib", nl::LibraryFormat::LinuxX64));
        QVERIFY(!nl::hasLibraryFileName("libfluidsynth.dylib", nl::LibraryFormat::WindowsX64));
        QCOMPARE(nl::libraryImageProblem(machOHeader(), nl::LibraryFormat::MacOSArm64), QString());
        QCOMPARE(nl::libraryImageProblem(machOHeader(0x01000007), nl::LibraryFormat::MacOSArm64), QStringLiteral("not an arm64 library"));
        QVERIFY(nl::libraryImageProblem(machOHeader(0x0100000c, 2), nl::LibraryFormat::MacOSArm64).contains("not a dynamic library"));
        QCOMPARE(nl::libraryImageProblem(fatHeader({0x01000007, 0x0100000c}), nl::LibraryFormat::MacOSArm64), QString());
        QVERIFY(nl::libraryImageProblem(fatHeader({0x01000007}), nl::LibraryFormat::MacOSArm64).contains("without an arm64 slice"));
        QVERIFY(nl::libraryImageProblem(fatHeader({}), nl::LibraryFormat::MacOSArm64).contains("bad universal header"));
        QVERIFY(nl::libraryImageProblem(elfHeader(), nl::LibraryFormat::MacOSArm64).contains("no Mach-O header"));
        QVERIFY(nl::libraryImageProblem(peHeader(), nl::LibraryFormat::MacOSArm64).contains("no Mach-O header"));
        QVERIFY(!nl::libraryImageProblem(QByteArray("short"), nl::LibraryFormat::MacOSArm64).isEmpty());
        QVERIFY(!nl::libraryImageProblem(machOHeader(), nl::LibraryFormat::LinuxX64).isEmpty());
        QVERIFY(!nl::libraryImageProblem(machOHeader(), nl::LibraryFormat::WindowsX64).isEmpty());
    }

    // ---------------- loaders on the host platform ----------------
    void fluidSynthRefusals() {
        QTemporaryDir tmp;
        QDir dir(tmp.path());
        auto code = [](const QString& p) {
            auto r = FluidSynthLibrary::load(p);
            return r.ok() ? QString("ok") : QString::fromStdString(r.error().code);
        };
        QCOMPARE(code(QString()), QStringLiteral("fluidsynth.not_configured"));
        QCOMPARE(code("relative/libfluidsynth.so"), QStringLiteral("fluidsynth.library_missing"));
        QCOMPARE(code(dir.filePath("missing.dll")), QStringLiteral("fluidsynth.library_missing"));
        QCOMPARE(code(dir.filePath("libmissing.so.3")), QStringLiteral("fluidsynth.library_missing"));
        QCOMPARE(code(hostNamedTextFile(dir, "fluidtext")), QStringLiteral("fluidsynth.load_failed"));
        // The other platform's library has the wrong name for this host: reported as missing (expected name) ...
        QCOMPARE(code(foreignLibrary(dir, "fluidforeign")), QStringLiteral("fluidsynth.library_missing"));
        // ... and with this host's name but the other platform's image it is not loadable.
#ifdef _WIN32
        const QString renamed = dir.filePath("elfimage.dll");
        QFile f(renamed);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(elfHeader());
#elif defined(__APPLE__)
        const QString renamed = dir.filePath("libpeimage.dylib");
        QFile f(renamed);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(peHeader());
#else
        const QString renamed = dir.filePath("libpeimage.so");
        QFile f(renamed);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(peHeader());
#endif
        f.close();
        QCOMPARE(code(renamed), QStringLiteral("fluidsynth.load_failed"));
    }

    void projectMRefusals() {
        QTemporaryDir tmp;
        QDir dir(tmp.path());
        auto code = [](const QString& p) {
            auto r = ProjectMLibrary::load(p.toStdString());
            return r.ok() ? QString("ok") : QString::fromStdString(r.error().code);
        };
        QCOMPARE(code("relative/libprojectM-4.so"), QStringLiteral("projectm.path_not_absolute"));
        QCOMPARE(code(dir.filePath("libprojectM-4.so.4")), QStringLiteral("projectm.not_found"));
        QCOMPARE(code(hostNamedTextFile(dir, "projectmtext")), QStringLiteral("projectm.not_a_library"));
        QCOMPARE(code(foreignLibrary(dir, "projectmforeign")), QStringLiteral("projectm.not_a_library"));
    }

    // ---------------- project lock ----------------
    void lockOneWriter() {
        QTemporaryDir tmp;
        const std::string dir = tmp.path().toUtf8().toStdString();
        auto first = mg::ws::ProjectLock::tryAcquire(dir, "r7-test");
        QVERIFY2(first.ok(), first.ok() ? "" : first.error().message.c_str());
        QVERIFY(first->lock && first->lock->held());
        QCOMPARE(int(first->diagnosis.status), int(mg::ws::LockStatus::Acquired));
        QCOMPARE(QString::fromStdString(first->diagnosis.message), QStringLiteral("This session holds the workspace."));

        // A second open of the lock file in the same process is a second writer and is refused.
        auto second = mg::ws::ProjectLock::tryAcquire(dir, "r7-test");
        QVERIFY(second.ok());
        QVERIFY(!second->lock);
        QCOMPARE(int(second->diagnosis.status), int(mg::ws::LockStatus::HeldByOther));
        QVERIFY(second->diagnosis.holder.has_value());
        QVERIFY(QString::fromStdString(second->diagnosis.message).startsWith("The workspace is open in another MidiGenesis session (process "));
        QVERIFY(QString::fromStdString(second->diagnosis.message).endsWith("); it is opened read-only."));

        // The probe sees the holder and leaves the lock file unchanged.
        const QString lockPath = QDir(tmp.path()).filePath(mg::ws::kLockFileName);
        const QByteArray before = fileBytes(lockPath);
        const QDateTime mtime = QFileInfo(lockPath).lastModified();
        QThread::msleep(20);
        auto probe = mg::ws::probeLock(dir);
        QVERIFY(probe.ok());
        QVERIFY(probe->lockFileExists && probe->held);
        QVERIFY(QString::fromStdString(probe->message).startsWith("The workspace is open in another MidiGenesis session ("));
        QCOMPARE(fileBytes(lockPath), before);
        QCOMPARE(QFileInfo(lockPath).lastModified(), mtime);
        QVERIFY(!before.contains(tmp.path().toUtf8()));  // no path in the description

        QVERIFY(first->lock->release().ok());
        auto probe2 = mg::ws::probeLock(dir);
        QVERIFY(probe2.ok() && !probe2->held);
        QCOMPARE(QString::fromStdString(probe2->message), QStringLiteral("No session holds the workspace."));
        auto third = mg::ws::ProjectLock::tryAcquire(dir, "r7-test");
        QVERIFY(third.ok() && third->lock);
        QCOMPARE(QString::fromStdString(third->diagnosis.message), QStringLiteral("The previous session closed the workspace normally."));
    }

    void lockCrashedPreviousSession() {
        QTemporaryDir tmp;
        const std::string dir = tmp.path().toUtf8().toStdString();
        QFile f(QDir(tmp.path()).filePath(mg::ws::kLockFileName));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"app":"MidiGenesis","appVersion":"old","pid":4242,"schema":"mg.workspace.lock/1","session":"00","startedAt":"2026-12-01T00:00:00Z","state":"held"})");
        f.close();
        auto probe = mg::ws::probeLock(dir);
        QVERIFY(probe.ok() && !probe->held);
        QVERIFY(QString::fromStdString(probe->message).contains("ended without closing it"));
        auto a = mg::ws::ProjectLock::tryAcquire(dir, "r7-test");
        QVERIFY(a.ok() && a->lock);
        QVERIFY(a->diagnosis.previousSessionCrashed);
        QVERIFY(QString::fromStdString(a->diagnosis.message).contains("process 4242"));

        QTemporaryDir tmp2;
        QFile g(QDir(tmp2.path()).filePath(mg::ws::kLockFileName));
        QVERIFY(g.open(QIODevice::WriteOnly));
        g.write("not json");
        g.close();
        auto b = mg::ws::ProjectLock::tryAcquire(tmp2.path().toUtf8().toStdString(), "r7-test");
        QVERIFY(b.ok() && b->lock);
        QVERIFY(!b->diagnosis.descriptionReadable);
    }

    void lockMissingDirectory() {
        auto a = mg::ws::ProjectLock::tryAcquire("/definitely/not/here/r7", "r7-test");
        QVERIFY(!a.ok());
        QCOMPARE(QString::fromStdString(a.error().code), QStringLiteral("ws.lock.dir"));
        auto p = mg::ws::probeLock("/definitely/not/here/r7");
        QVERIFY(!p.ok());
        QCOMPARE(QString::fromStdString(p.error().code), QStringLiteral("ws.lock.dir"));
    }

    // ---------------- sandbox and native MIDI ----------------
    void sandboxAndMidiOnThisPlatform() {
        auto in = makeWinMmInputPort();
        auto out = makeWinMmOutputPort();
#ifdef _WIN32
        QCOMPARE(in->apiName(), QStringLiteral("WinMM"));
        QCOMPARE(out->apiName(), QStringLiteral("WinMM"));
        QString why;
        (void)sandboxAvailable(&why);  // answers without running anything
#else
        QCOMPARE(in->apiName(), QStringLiteral("none"));
        QVERIFY(in->deviceNames().isEmpty());
        QCOMPARE(QString::fromStdString(in->open(0, {}, {}).error().code), QStringLiteral("midi.device_missing"));
        QCOMPARE(out->apiName(), QStringLiteral("none"));
        QVERIFY(out->deviceNames().isEmpty());
        QCOMPARE(QString::fromStdString(out->open(0).error().code), QStringLiteral("midi.device_missing"));
        QString why;
        QVERIFY(!sandboxAvailable(&why));
        auto r = runSandboxed("/bin/true", {}, {});
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QStringLiteral("sandbox.unavailable"));
#endif
    }
};

MG_QTEST_GUILESS_MAIN(test_r7_linux_services, TestR7LinuxServices)
#include "test_r7_linux_services.moc"
