#pragma once
// Test side of the fault-injection harness (MG-558..MG-562): starts a helper process, collects its ACK lines, kills it
// when it reports READY (QProcess::kill = TerminateProcess) or waits for its self-termination (exit code 9), and reopens
// the killed song the way the studio does (StudioDocument::attachWorkspace: read-only scan, then the default Recover,
// checkpoints, journal maintenance, backups). Process-kill simulation only: no power cut is performed or claimed.
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QString>
#include <QStringList>

#include <memory>
#include <string>
#include <vector>

#include "document.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/startup_recovery.h"

namespace mg::fault {

struct ChildRun {
    bool ok = false;           // READY seen (killed) or self-terminated with code 9, as requested
    std::vector<Json> acks;    // every ACK line, in order
    Json ready;                // the READY payload (killed runs)
    QString point;             // the READY point
    QByteArray output;         // all standard output (privacy scans)
    QByteArray errors;         // standard error
    int exitCode = -1;
    QString why;               // failure reason
};

inline void parseLines(ChildRun& r) {
    for (const QByteArray& raw : r.output.split('\n')) {
        const QByteArray line = raw.trimmed();
        if (line.startsWith("ACK ")) {
            auto j = Json::parse(line.mid(4).toStdString());
            if (j.ok()) r.acks.push_back(j.value());
        } else if (line.startsWith("READY ")) {
            const QByteArray rest = line.mid(6);
            const int sp = rest.indexOf(' ');
            r.point = QString::fromUtf8(sp < 0 ? rest : rest.left(sp));
            if (sp >= 0) {
                auto j = Json::parse(rest.mid(sp + 1).toStdString());
                if (j.ok()) r.ready = j.value();
            }
        }
    }
}

// MG-1938 fault recovery tally (secondary by-construction measure, not a quality or user-outcome claim): every helper
// run that reached its fault point (READY seen and killed, or self-terminated with code 9) is one injected fault. A test
// books the faults of each check in its cleanup() slot: recovered when the check passed (the fixture's own oracle),
// not recovered when it failed. cleanupTestCase() writes "<fixture> injected=I recovered=R" to MG_FAULT_TALLY_DIR (the
// build's fault-tally folder), read by backlog.cap_0392.ac01_fault_recovery_tally.
struct FaultTally {
    int injected = 0, recovered = 0, inCheck = 0;
};
inline FaultTally& faultTally() {
    static FaultTally t;
    return t;
}
inline void faultTallyCheckEnd(bool failed) {
    FaultTally& t = faultTally();
    t.injected += t.inCheck;
    if (!failed) t.recovered += t.inCheck;
    t.inCheck = 0;
}
inline void faultTallyWrite(const char* fixture) {
#ifdef MG_FAULT_TALLY_DIR
    const FaultTally& t = faultTally();
    QDir().mkpath(QStringLiteral(MG_FAULT_TALLY_DIR));
    QFile f(QStringLiteral(MG_FAULT_TALLY_DIR) + QLatin1Char('/') + QString::fromLatin1(fixture) + QStringLiteral(".txt"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QStringLiteral("%1 injected=%2 recovered=%3\n").arg(QString::fromLatin1(fixture)).arg(t.injected).arg(t.recovered).toUtf8());
#else
    (void)fixture;
#endif
}

// Runs until READY, then kills. A child that exits on its own instead is a failure (its stderr is kept).
inline ChildRun runToReady(const QString& program, const QStringList& args, int timeoutMs = 120000) {
    ChildRun r;
    QProcess child;
    child.setProgram(program);
    child.setArguments(args);
    child.start();
    if (!child.waitForStarted(30000)) {
        r.why = QStringLiteral("helper did not start");
        return r;
    }
    while (!r.output.contains("\nREADY ") && !r.output.startsWith("READY ")) {
        if (!child.waitForReadyRead(timeoutMs)) break;
        r.output += child.readAllStandardOutput();
    }
    const bool sawReady = r.output.contains("READY ");
    if (sawReady) {
        // read the rest of the READY line
        while (!r.output.endsWith('\n') && child.waitForReadyRead(5000)) r.output += child.readAllStandardOutput();
    }
    child.kill();  // TerminateProcess
    child.waitForFinished(30000);
    r.output += child.readAllStandardOutput();
    r.errors = child.readAllStandardError();
    r.exitCode = child.exitCode();
    parseLines(r);
    r.ok = sawReady && !r.point.isEmpty();
    if (r.ok) ++faultTally().inCheck;
    if (!r.ok) r.why = QStringLiteral("no READY line; stderr: ") + QString::fromUtf8(r.errors);
    return r;
}

// Runs until the helper terminates itself (exit code 9).
inline ChildRun runToSelfKill(const QString& program, const QStringList& args, int timeoutMs = 120000) {
    ChildRun r;
    QProcess child;
    child.setProgram(program);
    child.setArguments(args);
    child.start();
    if (!child.waitForStarted(30000)) {
        r.why = QStringLiteral("helper did not start");
        return r;
    }
    if (!child.waitForFinished(timeoutMs)) {
        child.kill();
        child.waitForFinished(30000);
        r.why = QStringLiteral("helper did not terminate itself in time");
    }
    r.output = child.readAllStandardOutput();
    r.errors = child.readAllStandardError();
    r.exitCode = child.exitCode();
    parseLines(r);
    r.ok = r.why.isEmpty() && r.exitCode == 9;
    if (r.ok) ++faultTally().inCheck;
    if (!r.ok && r.why.isEmpty()) r.why = QStringLiteral("exit code %1; stderr: %2").arg(r.exitCode).arg(QString::fromUtf8(r.errors));
    return r;
}

// Runs to a normal exit (code 0), e.g. a statement-counting dry run.
inline ChildRun runToExit(const QString& program, const QStringList& args, int timeoutMs = 120000) {
    ChildRun r = runToSelfKill(program, args, timeoutMs);
    r.ok = r.exitCode == 0 && (r.why.isEmpty() || r.why.startsWith(QStringLiteral("exit code 0")));
    if (r.ok) r.why.clear();
    return r;
}

struct StudioReopen {
    bool ok = false;
    QString error;
    QString summary;            // StudioDocument::recoverySummary()
    std::string condition;      // clean | interrupted | dirty
    std::size_t pendingDecisions = 0;
    std::size_t pendingProposals = 0;
    std::string scoreHash;      // SHA-256 of the canonical JSON of what the reopened studio shows (comp())
    std::uint64_t transportAttemptsDelta = 0;  // process-wide guarded-transport attempts during the reopen
    std::uint64_t hostLookupsDelta = 0;
    std::uint64_t networkObjectsDelta = 0;
};

// Reopens the song folder exactly like the studio (no decider: the default Recover) and closes it again.
inline StudioReopen reopenInStudio(const QString& folder) {
    StudioReopen r;
    const auto before = qt::transportCounters();
    {
        auto doc = std::make_unique<gui::StudioDocument>();
        auto st = doc->attachWorkspace(folder);
        if (!st.ok()) {
            r.error = QString::fromStdString(st.error().code + ": " + st.error().message);
            return r;
        }
        r.summary = doc->recoverySummary();
        r.scoreHash = sha256Hex(toJson(doc->comp()).dump());
        if (const auto* scan = doc->recoveryScan()) {
            r.condition = std::string(ws::sessionConditionName(scan->condition));
            r.pendingDecisions = scan->pendingDecisions.size();
            r.pendingProposals = scan->pendingProposals.size();
        }
    }
    const auto after = qt::transportCounters();
    r.transportAttemptsDelta = after.attempts - before.attempts;
    r.hostLookupsDelta = after.hostLookups - before.hostLookups;
    r.networkObjectsDelta = after.networkObjects - before.networkObjects;
    r.ok = true;
    return r;
}

inline QString joined(const std::vector<std::string>& v) {
    QStringList l;
    for (const auto& s : v) l << QString::fromStdString(s);
    return l.join(QStringLiteral("; "));
}

}  // namespace mg::fault
