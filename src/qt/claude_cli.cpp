// MG-1206: Claude Code CLI invoker (service layer). See include/midigenesis/qt/claude_cli.h. Stops only the child it
// started (QProcess::kill of its own process; with endProcessTree, MG-3668, also the processes that child started);
// reads no credential file; never passes --bare.
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/private_work_folder.h"
#include "stop_key_child.h"

#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QDateTime>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

#include <map>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <sys/types.h>
#include <unistd.h>
#endif
#include <tuple>

namespace mg::qt {

using namespace mg::ai;

// MG-4848: a second Ctrl+C or the closing of the console
static const char* const kEndedNow = "the run was ended while Claude Code was working; the request may have been charged";

std::string cliRunEndName(CliRunEnd e) {
    switch (e) {
        case CliRunEnd::Exited: return "exited";
        case CliRunEnd::Timeout: return "timeout";
        case CliRunEnd::IdleTimeout: return "idle_timeout";
        case CliRunEnd::Cancelled: return "cancelled";
        case CliRunEnd::OutputTooLarge: return "output_too_large";
        case CliRunEnd::StartFailed: return "start_failed";
        case CliRunEnd::Refused: return "refused";
        case CliRunEnd::Continued: return "continued";
    }
    return "unknown";
}

EnvMap processEnvironmentMap() {
    EnvMap m;
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const QString& k : env.keys()) m[k.toStdString()] = env.value(k).toStdString();
    return m;
}

std::string cliBinarySha256(const QString& program) {
    // MG-1209: hashes only the program file (never a settings or credential file); cached by path, size and mtime.
    QString path = program;
    if (!QFileInfo(path).isAbsolute() || !QFileInfo::exists(path)) {
        const QString found = QStandardPaths::findExecutable(program);
        if (!found.isEmpty()) path = found;
    }
    const QFileInfo fi(path);
    if (!fi.isFile()) return {};
    using Key = std::tuple<QString, qint64, qint64>;
    static QMutex mutex;
    static std::map<Key, std::string> cache;
    const Key key{fi.absoluteFilePath(), fi.size(), fi.lastModified().toMSecsSinceEpoch()};
    {
        QMutexLocker lock(&mutex);
        if (auto it = cache.find(key); it != cache.end()) return it->second;
    }
    QFile f(fi.absoluteFilePath());
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!h.addData(&f)) return {};
    std::string hex = h.result().toHex().toStdString();
    QMutexLocker lock(&mutex);
    cache[key] = hex;
    return hex;
}

namespace {
QString resolvedProgramPath(const QString& program) {
    QString path = program;
    if (!QFileInfo(path).isAbsolute() || !QFileInfo::exists(path)) {
        const QString found = QStandardPaths::findExecutable(program);
        if (!found.isEmpty()) path = found;
    }
    return path;
}
}  // namespace

bool cliProgramIsPlantedStandIn(const QString& program) {
    const QFileInfo fi(resolvedProgramPath(program));
    if (!fi.isFile()) return false;
    using Key = std::tuple<QString, qint64, qint64>;
    static QMutex mutex;
    static std::map<Key, bool> cache;
    const Key key{fi.absoluteFilePath(), fi.size(), fi.lastModified().toMSecsSinceEpoch()};
    {
        QMutexLocker lock(&mutex);
        if (auto it = cache.find(key); it != cache.end()) return it->second;
    }
    const bool found = mg::ai::fileCarriesPlantedMarker(fi.absoluteFilePath().toStdString());
    QMutexLocker lock(&mutex);
    cache[key] = found;
    return found;
}

bool cliProgramMissing(const QString& program) { return !QFileInfo::exists(program); }

std::optional<mg::Error> cliLiveCallRefusal(const QString& program) {
    if (!mg::ai::noLiveCalls()) return std::nullopt;  // off: the file is not even read
    return mg::ai::liveCallRefusal(mg::ai::LiveRoute::ClaudeCli, QFileInfo(program).fileName().toStdString(),
                                   cliProgramIsPlantedStandIn(program));
}

namespace {

std::string sha256Hex(const QByteArray& b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex().toStdString(); }

// True when `path` or one of its parents holds a .git entry (a repository or a worktree).
bool insideGitRepository(const QString& path) {
    QDir d(QFileInfo(path).absoluteFilePath());
    for (int i = 0; i < 64; ++i) {
        if (QFileInfo::exists(d.filePath(QStringLiteral(".git")))) return true;
        if (!d.cdUp()) break;
    }
    return false;
}

std::string privateFolderText(const QString& problem) {
    return "no private working folder without your user name in its path could be made for Claude Code: " + problem.toStdString() + "; nothing was started";
}

CliRunResult refused(CliRunResult r, FailureKind kind, std::string code, std::string message) {
    r.end = CliRunEnd::Refused;
    r.failure = makeFailure(kind, std::move(code), std::move(message));
    return r;
}

}  // namespace

static std::atomic<int> runsNow{0};
int claudeCliRunsNow() { return runsNow.load(); }

CliRunResult runClaudeCli(const ClaudeCliConfig& cfg, const CliInvocation& inv, const std::string& stdinText,
                          const std::atomic<bool>* cancel) {
    CliRunResult r;
    const CliArgsResult built = buildCliArgs(inv);
    if (!built.args) {
        r.failure = built.failure;
        return r;
    }
    r.args = built.args->args;
    r.args.insert(r.args.end(), cfg.testExtraArgs.begin(), cfg.testExtraArgs.end());  // MG-4574 test seam (fake only)
    r.maxTurnsControl = built.args->maxTurnsControl;
    r.effortControl = built.args->effortControl;
    // MG-3588 FR-008: a built command line never carries --bare (it forces API-key authentication).
    for (const auto& a : r.args)
        if (a == "--bare" || a.rfind("--bare=", 0) == 0)
            return refused(std::move(r), FailureKind::PolicyRefused, "cli.flag_forbidden",
                           "the command line contains --bare, which is never used; nothing was started");

    // MG-1209: auth preflight after the argument checks, before the cell folder and the start (contracts/preflight.md).
    const EnvMap parent = cfg.environmentSource ? cfg.environmentSource() : processEnvironmentMap();
    // MG-5149: no file at the path is reported before any other program check (same reason as an unreadable file).
    if (cliProgramMissing(cfg.program))
        return refused(std::move(r), FailureKind::Unsupported, "cli.binary_unreadable", kCliProgramMissingText);
    r.binarySha256 = cliBinarySha256(cfg.program);
    if (r.binarySha256.empty())
        return refused(std::move(r), FailureKind::Unsupported, "cli.binary_unreadable",
                       "the Claude Code program file could not be read; nothing was started");
    // MG-4116: a help report counts only for the program file it came from; this is the last look before the start.
    if (inv.support.helpRead && inv.support.programSha256 != r.binarySha256) {
        ProviderFailure f = cliProgramChangedRefusal(!inv.allowedTools.empty());
        return refused(std::move(r), f.kind, f.code, f.message);
    }
    // MG-3774: no live model call outside a consented run (MG_NO_LIVE_CALLS=1 refuses unless a planted stand-in).
    if (const auto live = cliLiveCallRefusal(cfg.program))
        return refused(std::move(r), FailureKind::PolicyRefused, live->code, live->message);
    const CliPreflight pre = cliAuthPreflight(parent, cfg.extraEnv, cfg.cliVersion, r.binarySha256);
    r.preflightLog = pre.logLine;
    if (!pre.ok) {
        r.end = CliRunEnd::Refused;
        r.failure = pre.failure;
        return r;
    }
    r.authMode = pre.authMode;

    const QString root = cfg.workRoot.isEmpty() ? PrivateWorkFolder::defaultParent() : cfg.workRoot;
    if (insideGitRepository(root))
        return refused(std::move(r), FailureKind::PolicyRefused, "cli.cwd_in_repo",
                       "the CLI cell folder would lie inside a git repository; nothing was started");
    // MG-4816: Claude Code's own instructions can name this folder, so its path holds no user name; never the temporary folder instead.
    PrivateWorkFolder cell(cfg.workRoot);
    if (!cell.valid())
        return refused(std::move(r), FailureKind::Unsupported, "cli.private_folder", privateFolderText(cell.problem()));
    r.cellFolder = cell.path();
    if (insideGitRepository(cell.path()))
        return refused(std::move(r), FailureKind::PolicyRefused, "cli.cwd_in_repo",
                       "the CLI cell folder lies inside a git repository; nothing was started");

    const EnvMap childEnv = buildCliEnvironment(parent, cfg.extraEnv, cfg.maxOutputTokens);
    r.repeatNotPassed = cliRepeatVariablesNotPassed(parent, cfg.extraEnv);  // MG-4369: named, never passed
    QProcessEnvironment env;
    for (const auto& [k, v] : childEnv) {
        env.insert(QString::fromStdString(k), QString::fromStdString(v));
        r.envNames.push_back(k);
    }

    QStringList args = cfg.programPrefixArgs;
    for (const auto& a : r.args) args << QString::fromStdString(a);

    if (cfg.checkTransmitted) {  // MG-3592 SC-003: the bytes the program receives, as written below
        std::string system;
        for (std::size_t i = 0; i + 1 < r.args.size(); ++i)
            if (r.args[i] == "--system-prompt") system = r.args[i + 1];
        ProviderFailure f = cfg.checkTransmitted(cliTransmittedText(system, stdinText));  // MG-3719: the shared rule
        if (f.kind != FailureKind::None) {
            r.end = CliRunEnd::Refused;
            r.failure = std::move(f);
            return r;
        }
    }
    // MG-3588: the studio route's last check (send guard again, proof budget row) immediately before the start.
    if (cfg.beforeStart) {
        ProviderFailure f = cfg.beforeStart(r.args, r.authMode);
        if (f.kind != FailureKind::None) {
            r.end = CliRunEnd::Refused;
            r.failure = std::move(f);
            return r;
        }
    }

    QProcess p;
    p.setProgram(cfg.program);
    p.setArguments(args);
    p.setWorkingDirectory(cell.path());
    p.setProcessEnvironment(env);
    p.setProcessChannelMode(QProcess::SeparateChannels);
    ChildTree tree(p, cfg.endProcessTree);  // MG-3668, MG-4848
    if (platform::StopKey::endNow())
        return refused(std::move(r), FailureKind::Cancelled, "cli.ended_now", kCliEndedBeforeStart);
    QElapsedTimer total;
    total.start();
    p.start();
    bool up = false;  // kept: QProcess says "not started" of a program that has started and already ended
    if (cfg.testJobFail == 2) {  // MG-4698 test seam: it ends by itself first
        up = p.waitForStarted(30000);
        if (up) (void)p.waitForFinished(5000);
    }
    const bool joined = tree.started(cfg.testJobFail != 0);
    if (!up && !p.waitForStarted(30000)) {
        r.end = CliRunEnd::StartFailed;
        r.failure = makeFailure(FailureKind::Unsupported, "cli.start_failed", "the CLI program could not be started");
        r.elapsedMs = total.elapsed();
        return r;
    }
    r.started = true;
    struct Running {  // MG-4279: counted until this run returns
        Running() { ++runsNow; }
        ~Running() { --runsNow; }
    } running;
    if (cancel && cancel->load()) {  // MG-4936: stopped while the program was starting; it isn't given the text
        tree.end();
        p.kill();  // own child only
        p.waitForFinished(5000);
        r.end = CliRunEnd::Cancelled;
        r.failure = makeFailure(FailureKind::Cancelled, "cli.cancelled", "the CLI run was cancelled before the text was handed over");
        r.elapsedMs = total.elapsed();
        r.stdoutSha256 = sha256Hex(QByteArray());
        return r;
    }
    if (!joined && p.state() != QProcess::NotRunning && !p.waitForFinished(0)) {
        // MG-4698: nothing could end the program and what it starts later, so it must not get the request. A program that has
        // already ended by itself is no job fault: its own result is read below (a look without waiting).
        p.kill();  // own child only
        const bool gone = p.waitForFinished(5000);
        r.started = false;  // nothing was written to it: the model was not reached
        r.elapsedMs = total.elapsed();
        return refused(std::move(r), FailureKind::Unsupported, "cli.job_object",
                       std::string("this computer could not start Claude Code in a way that lets the program end it safely. It was ended "
                                   "before the song was sent, so nothing was sent") +
                           (gone ? "" : " (the program could not be ended)"));
    }
    p.write(stdinText.data(), static_cast<qint64>(stdinText.size()));
    p.closeWriteChannel();

    QByteArray out;
    // MG-3930: the output goes into the transcript file while it arrives; a failed write is tried once more at the end.
    const QString transcript = cfg.transcriptDir.isEmpty()
                                   ? QString()
                                   : QDir(cfg.transcriptDir).filePath(cfg.transcriptName.isEmpty() ? QStringLiteral("cli-stream.jsonl") : cfg.transcriptName);
    QFile live(transcript);
    qsizetype written = 0;
    bool liveOk = !transcript.isEmpty() && QDir().mkpath(cfg.transcriptDir) &&
                  live.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Unbuffered);
    const auto writeNew = [&] {
        const qsizetype more = out.size() - written;
        if (!liveOk || more <= 0) return;
        liveOk = live.write(out.constData() + written, more) == more;
        written = out.size();
    };
    QElapsedTimer idle;
    idle.start();
    auto stop = [&](CliRunEnd end, FailureKind kind, const char* code, const char* message) {
        r.end = end;
        r.failure = makeFailure(kind, code, message);
        tree.end();  // MG-3668: the child's whole tree when asked
        p.kill();   // own child only
        p.waitForFinished(5000);
        out += p.readAllStandardOutput();
    };
    bool stopped = false;
    qsizetype scanned = 0;  // MG-3912: the complete lines before this were looked at
    int continuations = 0;
    const auto continued = [&] {  // reads the new complete lines
        const int before = continuations;
        for (qsizetype nl = out.indexOf('\n', scanned); nl >= 0; nl = out.indexOf('\n', scanned)) {
            const std::string_view line(out.constData() + scanned, static_cast<std::size_t>(nl - scanned));
            scanned = nl + 1;
            if (cliSyntheticUserLine(line)) {
                ++continuations;
                if (cfg.onContinuation) cfg.onContinuation(continuations);
            }
        }
        return continuations > before;
    };
    bool silent = false, spoke = false;  // MG-4200: what was told
    const auto tellSilence = [&](bool running) {
        if (!cfg.onNoOutput || cfg.noOutputMs <= 0 || spoke) return;
        if (cfg.everySilence) {  // MG-4999
            if (const bool now = idle.elapsed() >= cfg.noOutputMs; running && now != silent) {
                silent = now;
                cfg.onNoOutput(!now);
            }
            return;
        }
        if (!out.isEmpty()) {
            spoke = true;  // output that came in time ends the watching, too
            if (silent) cfg.onNoOutput(true);
        } else if (running && !silent && total.elapsed() >= cfg.noOutputMs) {
            silent = true;
            cfg.onNoOutput(false);
        }
    };
    while (true) {
        const bool finished = p.state() == QProcess::NotRunning || p.waitForFinished(0);
        p.waitForReadyRead(finished ? 0 : 50);
        const QByteArray chunk = p.readAllStandardOutput();
        if (!chunk.isEmpty()) {
            out += chunk;
            writeNew();
            idle.restart();
        }
        tellSilence(!finished);
        p.readAllStandardError();  // drained, never logged (may hold prompt echoes)
        if (finished || p.state() == QProcess::NotRunning) {
            out += p.readAllStandardOutput();
            break;
        }
        if (continued() && cfg.endAtContinuation) {
            stop(CliRunEnd::Continued, FailureKind::LimitExceeded, "cli.continued",
                 "Claude Code continued the reply past the output limit; the run was ended");
            stopped = true;
            break;
        }
        if (out.size() > kCliMaxOutputBytes) {
            stop(CliRunEnd::OutputTooLarge, FailureKind::LimitExceeded, "cli.output_too_large", "the CLI output passed 64 MiB; the run was stopped");
            stopped = true;
            break;
        }
        if (cancel && cancel->load()) {
            stop(CliRunEnd::Cancelled, FailureKind::Cancelled, "cli.cancelled", "the CLI run was cancelled");
            stopped = true;
            break;
        }
        if (platform::StopKey::endNow()) {
            stop(CliRunEnd::Cancelled, FailureKind::Cancelled, "cli.ended_now", kEndedNow);
            stopped = true;
            break;
        }
        if (cfg.timeoutMs > 0 && total.elapsed() > cfg.timeoutMs) {
            stop(CliRunEnd::Timeout, FailureKind::Timeout, "cli.timeout", "the CLI run passed its wall-clock limit and was stopped");
            stopped = true;
            break;
        }
        if (cfg.idleTimeoutMs > 0 && idle.elapsed() > cfg.idleTimeoutMs) {
            stop(CliRunEnd::IdleTimeout, FailureKind::Timeout, "cli.idle_timeout", "the CLI run wrote nothing within its idle limit and was stopped");
            stopped = true;
            break;
        }
    }
    if (!stopped) {
        p.waitForFinished(5000);
        out += p.readAllStandardOutput();
        r.end = CliRunEnd::Exited;
        r.exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
        // MG-4848: Claude Code may have ended before the look above. Without its result line the song isn't finished, whatever the
        // exit code says. A whole answer with a clean end stays the result.
        if (platform::StopKey::endNow() && (r.exitCode != 0 || !parseCliStream(out.toStdString(), CliExpectations{}, false).sawResult)) {
            r.end = CliRunEnd::Cancelled;
            r.failure = makeFailure(FailureKind::Cancelled, "cli.ended_now", kEndedNow);
            tree.end();
        }
    }
    tellSilence(false);  // MG-4200: output in the last piece
    r.elapsedMs = total.elapsed();
    r.out = out.toStdString();
    r.stdoutSha256 = sha256Hex(out);
    if (!stopped) (void)continued();  // a continuation in the last piece
    if (!transcript.isEmpty()) {
        writeNew();
        live.close();
        if (!liveOk) {
            QDir().mkpath(cfg.transcriptDir);
            QFile again(transcript);
            liveOk = again.open(QIODevice::WriteOnly | QIODevice::Truncate) && again.write(out) == out.size() && again.flush();
        }
        if (liveOk) {
            r.transcriptPath = transcript;
            r.transcriptSha256 = r.stdoutSha256;
        }
    }
    return r;
}

}  // namespace mg::qt
