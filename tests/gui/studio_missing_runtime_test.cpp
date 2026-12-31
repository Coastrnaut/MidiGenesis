// MG-3840 (W7-118, failure path S-19): the studio does not start when a DLL or the Qt platform plugin is missing, and
// says why. Windows only (the loader path the troubleshooting guide describes). CTest gui.studio_missing_runtime.
//   missingQtDll: midigenesis_studio --smoke-test with the Qt folder removed from PATH ends non-zero within 30 s.
//   missingPlatformPlugin: a copy of the program whose qt.conf points at an empty plugin folder does not start: its error
//     output names the platform plugin (QT_FORCE_STDERR_LOGGING, so Qt writes to stderr) and it ends non-zero or stops at
//     its fatal-error message box within 30 s (then this test ends it).
//   guideNamesBothMessages: the guide section names both messages and their remedies.
//   completeProgramStarts (the planted fault of the "does not start" check): the complete program, nothing missing,
//     must be reported as started, so the check tells a failed start from a good one.
// The runner's error mode (mg_headless.h) is inherited by the child, so a loader error or an abort ends the child
// without a dialog; the 30 s bound and a kill of this test's own child stay as a backstop.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QtTest>

namespace {
constexpr int kBoundMs = 30000;

struct Start {
    bool finished = false;  // ended within the bound
    int exitCode = -1;
    bool crashed = false;
    QString err;
    bool started() const { return finished && !crashed && exitCode == 0; }
};

// The profile is a folder of this test (MG-5234): a start that succeeds never reaches the person's settings or keys.
Start runStudio(const QString& program, const QProcessEnvironment& env, const QString& profile) {
    QProcess p;
    p.setProcessEnvironment(env);
    p.start(program, {"--smoke-test", "--profile", profile});
    Start s;
    if (!p.waitForStarted(kBoundMs)) {
        s.finished = true;  // CreateProcess itself refused: the program did not start
        s.err = p.errorString();
        return s;
    }
    s.finished = p.waitForFinished(kBoundMs);
    if (!s.finished) {
        p.kill();  // only the child this test started
        p.waitForFinished(5000);
    }
    s.crashed = p.exitStatus() != QProcess::NormalExit;
    s.exitCode = p.exitCode();
    s.err = QString::fromLocal8Bit(p.readAllStandardError());
    return s;
}

// The "does not start" check of W7-118: empty when the start failed as the guide describes, else what was wrong.
QString doesNotStart(const Start& s) {
    if (!s.finished) return "hung: no exit within 30 s";
    if (s.started()) return "studio started";
    return {};
}

QProcessEnvironment baseEnv() {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("QT_QPA_PLATFORM", "offscreen");
    env.insert("QT_FORCE_STDERR_LOGGING", "1");
    env.insert("MG_NO_LIVE_CALLS", "1");
    return env;
}

QString withoutQt(const QString& path) {
    const QString qt = QDir::toNativeSeparators(QStringLiteral(MG_QT_BIN_DIR)).toLower();
    QStringList kept;
    for (const QString& part : path.split(';', Qt::SkipEmptyParts))
        if (QDir::toNativeSeparators(QDir::cleanPath(part)).toLower() != QDir::toNativeSeparators(QDir::cleanPath(qt)).toLower()) kept << part;
    return kept.join(';');
}
}  // namespace

class TestStudioMissingRuntime : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        QVERIFY2(QFile::exists(QStringLiteral(MG_STUDIO_EXE)), MG_STUDIO_EXE);
    }

    void missingQtDll() {
        // A copy outside the build folder, so no Qt DLL deployed beside the build output is found either.
        const QString dir = tmp_.filePath("no-dll");
        QVERIFY(QDir().mkpath(dir));
        const QString exe = dir + "/midigenesis_studio.exe";
        QVERIFY(QFile::copy(QStringLiteral(MG_STUDIO_EXE), exe));
        QProcessEnvironment env = baseEnv();
        env.insert("PATH", withoutQt(env.value("PATH")));
        env.remove("QT_PLUGIN_PATH");
        const Start s = runStudio(exe, env, tmp_.filePath("profile"));
        const QString why = doesNotStart(s);
        qInfo("W7-118 missing Qt DLL: exit 0x%x, %s", static_cast<unsigned>(s.exitCode), qPrintable(why.isEmpty() ? QStringLiteral("did not start, as expected") : why));
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }

    void missingPlatformPlugin() {
        const QString dir = tmp_.filePath("no-plugin");
        QVERIFY(QDir().mkpath(dir + "/plugins"));
        const QString exe = dir + "/midigenesis_studio.exe";
        QVERIFY(QFile::copy(QStringLiteral(MG_STUDIO_EXE), exe));
        QFile conf(dir + "/qt.conf");
        QVERIFY(conf.open(QIODevice::WriteOnly));
        conf.write("[Paths]\nPrefix=.\nPlugins=plugins\n");
        conf.close();
        QProcessEnvironment env = baseEnv();
        env.remove("QT_PLUGIN_PATH");
        env.remove("QT_QPA_PLATFORM_PLUGIN_PATH");
        const Start s = runStudio(exe, env, tmp_.filePath("profile"));
        // A Windows GUI program stops at its fatal-error message box after Qt names the missing plugin (the abort
        // message of a GUI-subsystem program): that is "does not start and says why" too, so a run still waiting there
        // when the bound ends counts as not started once its error output names the plugin; this test then ends it.
        const bool named = s.err.contains("Could not find the Qt platform plugin");
        const QString why = (!s.finished && named) ? QString() : doesNotStart(s);
        qInfo("W7-118 missing platform plugin: %s, %s", s.finished ? qPrintable(QStringLiteral("exit 0x%1").arg(static_cast<unsigned>(s.exitCode), 0, 16))
                                                                  : "stopped at its error message",
              qPrintable(why.isEmpty() ? QStringLiteral("did not start, as expected") : why));
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QVERIFY2(named, qPrintable(s.err.left(400)));
    }

    void guideNamesBothMessages() {
        QFile f(QStringLiteral(MG_TROUBLESHOOTING_GUIDE));
        QVERIFY2(f.open(QIODevice::ReadOnly), MG_TROUBLESHOOTING_GUIDE);
        const QString text = QString::fromUtf8(f.readAll());
        const int at = text.indexOf("## Studio does not start: missing DLLs or platform plugin");
        QVERIFY2(at >= 0, "guide section missing");
        const int end = text.indexOf("\n## ", at + 3);
        const QString section = text.mid(at, end < 0 ? -1 : end - at);
        QVERIFY(section.contains("Qt6Core.dll was not found"));
        QVERIFY(section.contains("Could not find the Qt platform plugin"));
        QVERIFY(section.contains("PATH"));
        QVERIFY(section.contains("QT_PLUGIN_PATH"));
    }

    // Planted fault: nothing is missing. The does-not-start check must report the start, else it proves nothing.
    void completeProgramStarts() {
        QProcessEnvironment env = baseEnv();
        const Start s = runStudio(QStringLiteral(MG_STUDIO_EXE), env, tmp_.filePath("profile"));
        const QString why = doesNotStart(s);
        qInfo("W7-118 planted complete program: %s", qPrintable(why));
        QCOMPARE(why, QStringLiteral("studio started"));
    }
};

MG_QTEST_GUILESS_MAIN(studio_missing_runtime, TestStudioMissingRuntime)
#include "studio_missing_runtime_test.moc"
