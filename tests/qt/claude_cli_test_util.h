#pragma once
// Shared helpers of the Claude Code CLI backend tests (MG-1205..1209). Every run here starts the fake claude test
// program (tests/tools/fake_claude_cli.cpp), never the real Claude Code; results are mocks and never evidence.
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/private_work_folder.h"

namespace mg::test::cli {

// MG-4672: the yes of a test that reads the usage itself, as the send window and the batch ask it. The test's route starts only the
// stand-in and has its recorded consent. It belongs to the thread: a thread that reads needs its own.
struct ConsentGiven {
    const mg::ai::UsageConsent question{[] { return std::optional<mg::Error>(); }};
};

inline QString fakeProgram() { return QStringLiteral(MG_FAKE_CLAUDE); }
inline QString fakeName() { return QStringLiteral(MG_FAKE_CLAUDE_PROGRAM); }
inline QString fixture(const char* name) { return QStringLiteral(MG_CLAUDE_CLI_FIXTURES) + "/" + QString::fromUtf8(name); }

inline QByteArray readAll(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

inline mg::Json readJson(const QString& path) {
    const QByteArray b = readAll(path);
    auto r = mg::Json::parse(std::string_view(b.constData(), static_cast<std::size_t>(b.size())));
    return r.ok() ? r.value() : mg::Json();
}

// The test process environment without API-key variables (MG-1209), so the fake runs pass the auth preflight on any
// developer machine; tests that plant such variables set their own environment source.
inline mg::ai::EnvMap cleanEnvironment() {
    mg::ai::EnvMap m = mg::qt::processEnvironmentMap();
    for (auto it = m.begin(); it != m.end();) it = mg::ai::isApiKeyVariable(it->first) ? m.erase(it) : std::next(it);
    return m;
}

// MG-4816: what is wrong with the working folder a fake start recorded ("" = nothing): its path may hold neither the user
// name nor the home or temporary folder, and the folder is gone after the start.
inline QString folderProblem(const QString& folder) {
    if (folder.isEmpty()) return QStringLiteral("no folder was recorded");
    const QString f = QDir::fromNativeSeparators(folder), temp = QDir::fromNativeSeparators(QDir::tempPath());
    QString user = qEnvironmentVariable("USERNAME");
    if (user.isEmpty()) user = qEnvironmentVariable("USER");
    if (mg::qt::pathNamesUser(f, user, QDir::homePath())) return QStringLiteral("the path names the user: ") + f;
#ifdef _WIN32  // elsewhere the right place is the temporary folder itself (/tmp, or the user's own in /var/folders), without a user name
    if (f.startsWith(temp + QLatin1Char('/'), Qt::CaseInsensitive)) return QStringLiteral("the path lies in the temporary folder: ") + f;
#endif
    if (!QFileInfo(f).fileName().startsWith(QLatin1String("mg-claude-cli-"))) return QStringLiteral("not a private folder: ") + f;
    if (QFileInfo::exists(f)) return QStringLiteral("the folder is still there: ") + f;
    return {};
}

struct FakeRun {
    QByteArray out;
    QByteArray err;
    int exitCode = -1;
    bool finished = false;
};

// Starts the fake directly (no invoker) with extra environment entries and a prompt on stdin.
inline FakeRun runFake(const QStringList& args, const QProcessEnvironment& env, const QByteArray& stdinBytes, int waitMs = 20000) {
    QProcess p;
    p.setProgram(fakeProgram());
    p.setArguments(QStringList{fakeName()} + args);
    p.setProcessEnvironment(env);
    p.start();
    FakeRun r;
    if (!p.waitForStarted(10000)) return r;
    p.write(stdinBytes);
    p.closeWriteChannel();
    r.finished = p.waitForFinished(waitMs);
    if (!r.finished) {
        p.kill();
        p.waitForFinished(5000);
    }
    r.out = p.readAllStandardOutput();
    r.err = p.readAllStandardError();
    r.exitCode = p.exitCode();
    return r;
}

}  // namespace mg::test::cli
