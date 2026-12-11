#pragma once
// Shared helpers of the Claude Code CLI backend tests (MG-1205..1209). Every run here starts the fake claude test
// program (tests/tools/fake_claude_cli.cpp), never the real Claude Code; results are mocks and never evidence.
#include <QByteArray>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/claude_cli.h"

namespace mg::test::cli {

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
