// MG-561 crash during approval. A helper process (tests/fault/fault_approval_child.cpp) approves a stored MG-363
// candidate through the MG-454 approval inbox (the person's decision in a guided session, on a real SQLite song folder)
// and is killed (TerminateProcess) before and after EVERY statement of every write transaction of that approval, and
// once after the approval returned (acknowledged). After each kill the song is reopened (raw, then through the studio's
// startup) and must show one of exactly two whole states:
//   old: the previous head, the previous number of versions and decisions, the task statuses as before and the
//        candidate still waiting in the inbox (the person can approve it again: exactly one new version);
//   new: the candidate's content as head, exactly one more version, the decision recorded, the task statuses as after a
//        completed approval, and the item gone from the inbox;
// never a mixture (half-applied), never a lost acknowledged approval (the ack kill and every kill after the first
// "new" outcome must be new), locks and locked material unchanged. Sensitivity: a half-applied state (head moved without
// the decision), a lost approval and a duplicated version are reported. Process-kill simulation only; no power cut
// (MG-351 owner step). No provider is involved.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "fault_harness.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "fault_session_setup.h"

using namespace mg;
using namespace mg::fault;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::unique_ptr<ws::SqliteWorkspaceStore> openSong(const std::string& folder) {
    auto s = ws::SqliteWorkspaceStore::open(dbPath(folder));
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    return std::move(s).take();
}

// Task statuses without ids (ids differ between helper runs), sorted.
std::string statuses(const Json& fp) {
    std::vector<std::string> v;
    for (const auto& t : fp["persistence"]["tasks"].asArray()) v.push_back(t["status"].asString());
    std::sort(v.begin(), v.end());
    std::string out;
    for (const auto& s : v) out += s + ",";
    return out;
}

struct Observed {
    Json fp;
    std::size_t inboxPatches = 0;
    std::string inboxCandidate;
};

Observed observe(const std::string& folder) {
    Observed o;
    auto store = openSong(folder);
    o.fp = crashFingerprint(*store).value();
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::open(*store, ids).take();
    orch::SessionService sessions(*store, ids, mgtest::StepClock{});
    auto inbox = orch::buildApprovalInbox(song, sessions);
    if (inbox.ok())
        for (const auto& i : inbox.value().items)
            if (i.kind == orch::InboxItemKind::Patch) {
                ++o.inboxPatches;
                o.inboxCandidate = i.candidate;
            }
    return o;
}

// `ack` = before the approval (with candidate and newEnvelopeHash); `done` = after a completed approval (another run).
// Returns violations; `isNew` tells which whole state was observed.
std::vector<std::string> approvalViolations(const Json& ack, const Json& done, const Observed& o, bool& isNew) {
    std::vector<std::string> v;
    const std::string head = o.fp["envelopeHash"].asString();
    const bool old = head == ack["envelopeHash"].asString();
    isNew = head == ack["newEnvelopeHash"].asString();
    if (!old && !isNew) {
        v.push_back("the head is neither the previous version nor the approved candidate");
        return v;
    }
    const Json& ref = isNew ? done : ack;
    const char* name = isNew ? "new" : "old";
    if (o.fp["versions"].asInt() != ref["versions"].asInt()) v.push_back(std::string(name) + " head with a different number of versions");
    if (o.fp["persistence"]["decisions"].asInt() != ref["persistence"]["decisions"].asInt())
        v.push_back(std::string(name) + " head with a different number of decisions (half-applied)");
    if (statuses(o.fp) != statuses(ref)) v.push_back(std::string(name) + " head with different task statuses (half-applied)");
    if (isNew && o.inboxPatches != 0) v.push_back("approved candidate still waiting in the inbox");
    if (!isNew && (o.inboxPatches != 1 || o.inboxCandidate != ack["candidate"].asString()))
        v.push_back("the unapproved candidate is not waiting in the inbox");
    if (o.fp["locks"].dump() != ack["locks"].dump()) v.push_back("lock summary changed");
    if (o.fp["lockedMaterial"].dump() != ack["lockedMaterial"].dump()) v.push_back("locked material changed");
    return v;
}

// Finding F4 (MG-561, fixed): before the fix the approval committed the new version, the task move and the decision
// record in separate write transactions, so a kill between them left the new head without its task move and/or
// decision. Such a state has the candidate's content as head, exactly one more version and unchanged locks, but
// decisions, task statuses or the inbox still read "old". The sweep now requires zero of them.
bool halfApplied(const Json& ack, const Json& done, const Observed& o) {
    if (o.fp["envelopeHash"].asString() != ack["newEnvelopeHash"].asString()) return false;
    if (o.fp["versions"].asInt() != done["versions"].asInt()) return false;
    if (o.fp["locks"].dump() != ack["locks"].dump() || o.fp["lockedMaterial"].dump() != ack["lockedMaterial"].dump()) return false;
    return o.fp["persistence"]["decisions"].asInt() != done["persistence"]["decisions"].asInt() || statuses(o.fp) != statuses(done) ||
           o.inboxPatches != 0;
}

// Monotonic rule across the ordered kill points: once an earlier point showed the approval committed, a later point
// showing the old state means an acknowledged commit was lost.
std::vector<std::string> sequenceViolations(bool seenNewEarlier, bool isNew) {
    if (seenNewEarlier && !isNew) return {"an approval seen committed at an earlier kill point is lost at a later one"};
    return {};
}

}  // namespace

class TestCrashDuringApproval : public QObject {
    Q_OBJECT

    Json done_;  // fingerprint after a completed approval (count run)
    struct Point {
        int tx, stmt;
        std::string verb;
    };
    std::vector<Point> points_;

    ChildRun runChild(const QTemporaryDir& dir, const QStringList& args, std::string& folder) {
        folder = u8(dir.filePath(QStringLiteral("song")));
        QDir().mkpath(QString::fromStdString(folder));
        return runToReady(QStringLiteral(MG_FAULT_APPROVAL_CHILD), QStringList{QStringLiteral(MG_FAULT_APPROVAL_CHILD_PROGRAM), QString::fromStdString(folder)} + args);
    }

    // Approves the inbox's patch item again as the person; false when there is no item or the decision is refused.
    static bool approveAgain(const std::string& folder) {
        auto store = openSong(folder);
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::open(*store, ids).take();
        orch::SessionService sessions(*store, ids, mgtest::StepClock{});
        orch::ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
        auto inbox = orch::buildApprovalInbox(song, sessions).value();
        auto it = std::find_if(inbox.items.begin(), inbox.items.end(), [](const orch::InboxItem& i) { return i.kind == orch::InboxItemKind::Patch; });
        return it != inbox.items.end() && actions.decide(*it, orch::DecisionChoice::Approve, orch::TaskActor::user(), "again").ok();
    }

    int halfRepaired_ = 0, halfUnrepairable_ = 0;
    QStringList halfPoints_;

    // Kill, check raw and after the studio reopen; returns 1 new, 0 old, 2 half-applied (finding F4), -1 on failure.
    int killAndCheck(const QStringList& args, const QString& label) {
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = runChild(dir, args, folder);
        if (!r.ok || r.acks.empty()) {
            qWarning() << label << r.why;
            return -1;
        }
        const Json& ack = r.acks.front();
        bool isNew = false;
        const Observed raw = observe(folder);
        if (halfApplied(ack, done_, raw)) {
            // F4: record what the person is left with, and whether the inbox's repeat completes it without a second
            // version (the repeat path of decideCandidate).
            halfPoints_ << label + QStringLiteral(" (decisions %1/%2, inbox items %3)")
                                       .arg(raw.fp["persistence"]["decisions"].asInt())
                                       .arg(done_["persistence"]["decisions"].asInt())
                                       .arg(raw.inboxPatches);
            if (!reopenInStudio(QString::fromStdString(folder)).ok) return -1;
            bool nowNew = false;
            if (approveAgain(folder) && approvalViolations(ack, done_, observe(folder), nowNew).empty() && nowNew) ++halfRepaired_;
            else ++halfUnrepairable_;
            return 2;
        }
        auto v = approvalViolations(ack, done_, raw, isNew);
        if (!v.empty()) {
            qWarning() << label << "raw:" << joined(v);
            return -1;
        }
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        if (!re.ok || re.transportAttemptsDelta != 0) {
            qWarning() << label << "studio reopen failed" << re.error;
            return -1;
        }
        bool isNew2 = false;
        v = approvalViolations(ack, done_, observe(folder), isNew2);
        if (!v.empty() || isNew2 != isNew) {
            qWarning() << label << "after studio reopen:" << joined(v);
            return -1;
        }
        if (!isNew) {
            // The person approves again after the reopen: exactly one new version, decision recorded.
            if (!approveAgain(folder)) {
                qWarning() << label << "the person could not approve again after the reopen";
                return -1;
            }
            bool nowNew = false;
            v = approvalViolations(ack, done_, observe(folder), nowNew);
            if (!v.empty() || !nowNew) {
                qWarning() << label << "approving again did not give exactly the new state:" << joined(v);
                return -1;
            }
        }
        return isNew ? 1 : 0;
    }

private slots:
    // MG-1938: book this check's injected faults (recovered when the check passed).
    void cleanup() { mg::fault::faultTallyCheckEnd(QTest::currentTestFailed()); }
    // MG-1938: the fault recovery record for backlog.cap_0392.ac01_fault_recovery_tally.
    void cleanupTestCase() { mg::fault::faultTallyWrite("test_crash_during_approval"); }
    void initTestCase() {
        QTemporaryDir dir;
        std::string folder = u8(dir.filePath(QStringLiteral("count")));
        QDir().mkpath(QString::fromStdString(folder));
        const ChildRun counted = runToExit(QStringLiteral(MG_FAULT_APPROVAL_CHILD), {QStringLiteral(MG_FAULT_APPROVAL_CHILD_PROGRAM), QString::fromStdString(folder), QStringLiteral("count")});
        QVERIFY2(counted.ok, qPrintable(counted.why));
        for (const QByteArray& raw : counted.output.split('\n')) {
            const QByteArray line = raw.trimmed();
            const QList<QByteArray> parts = line.split(' ');
            if (parts.size() == 4 && parts[0] == "STMT") points_.push_back({parts[1].toInt(), parts[2].toInt(), parts[3].toStdString()});
            if (line.startsWith("DONE ")) done_ = Json::parse(line.mid(5).toStdString()).value();
        }
        QVERIFY(!points_.empty());
        QVERIFY(done_.isObject());
        QVERIFY(std::any_of(points_.begin(), points_.end(), [](const Point& p) { return p.verb == "COMMIT"; }));
        qInfo("MG-561 approval: %lld write transaction(s), %zu statements", static_cast<long long>(done_["transactions"].asInt()), points_.size());
    }

    void everyStatementOfTheApproval() {
        int oldCount = 0, newCount = 0, halfCount = 0;
        bool seenCommitted = false;  // the new version was observed (whole or half-applied)
        for (const auto& p : points_)
            for (const char* phase : {"before", "after"}) {
                const QString label = QStringLiteral("tx %1 stmt %2 (%3) %4").arg(p.tx).arg(p.stmt).arg(QString::fromStdString(p.verb), phase);
                const int r = killAndCheck({QStringLiteral("kill"), QString::number(p.tx), QString::number(p.stmt), QString::fromLatin1(phase)}, label);
                QVERIFY2(r >= 0, qPrintable(label));
                // No acknowledged loss: once the new version was durable, no later point may show the old head.
                const auto sv = sequenceViolations(seenCommitted, r != 0);
                QVERIFY2(sv.empty(), qPrintable(label + QStringLiteral(": ") + joined(sv)));
                if (r != 0) seenCommitted = true;
                (r == 1 ? newCount : r == 2 ? halfCount : oldCount)++;
            }
        QVERIFY(oldCount > 0);  // kills before the first commit leave the old state
        QVERIFY(newCount > 0);  // kills after the last commit keep the whole approval
        qInfo("MG-561 sweep: %d kills (%zu statements x 2 phases): %d old whole state, %d new whole state, %d half-applied "
              "(F4: %d completed by the person's repeat without a second version, %d left without a repair path), 0 lost",
              oldCount + newCount + halfCount, points_.size(), oldCount, newCount, halfCount, halfRepaired_, halfUnrepairable_);
        for (const auto& h : halfPoints_) qInfo("MG-561 F4 half-applied at %s", qPrintable(h));
        // Every half-applied outcome must at least be completed by the person's repeat without a second version: no
        // approval may lose its decision record with no way back (finding F4b, fixed: task move and decision record are
        // one transaction).
        QCOMPARE(halfUnrepairable_, 0);
        // Acceptance "never half-applied" (finding F4, fixed): the version, the task move and the decision record are stored
        // in ONE transaction, so no kill point may show a mixture.
        QCOMPARE(halfCount, 0);
    }

    void acknowledgedApprovalIsKept() {
        const int r = killAndCheck({QStringLiteral("ack")}, QStringLiteral("ack"));
        QCOMPARE(r, 1);
    }

    void sensitivity() {
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = runChild(dir, {QStringLiteral("kill"), QStringLiteral("1"), QStringLiteral("1"), QStringLiteral("before")}, folder);
        QVERIFY2(r.ok && !r.acks.empty(), qPrintable(r.why));
        const Json& ack = r.acks.front();
        Observed o = observe(folder);
        bool isNew = false;
        QVERIFY(approvalViolations(ack, done_, o, isNew).empty() && !isNew);
        // 1. Half-applied: the head moved to the candidate without the decision and task move.
        Observed half = o;
        half.fp["envelopeHash"] = Json(ack["newEnvelopeHash"].asString());
        half.fp["versions"] = Json(done_["versions"].asInt());
        QVERIFY(!approvalViolations(ack, done_, half, isNew).empty());
        // 2. A lost acknowledged approval: an old state where the ack run had reported the new one.
        QVERIFY(approvalViolations(ack, done_, o, isNew).empty() && !isNew);  // old is a whole state by itself ...
        QVERIFY(!sequenceViolations(true, isNew).empty());                    // ... but not after a committed outcome
        // 3. A duplicated version: one more version than the approval produces.
        Observed dup = o;
        dup.fp["envelopeHash"] = Json(ack["newEnvelopeHash"].asString());
        dup.fp["versions"] = Json(done_["versions"].asInt() + 1);
        dup.fp["persistence"]["decisions"] = Json(done_["persistence"]["decisions"].asInt());
        dup.inboxPatches = 0;
        QVERIFY(!approvalViolations(ack, done_, dup, isNew).empty());
        // 4. A changed lock.
        Observed unlocked = o;
        unlocked.fp["locks"] = Json::object();
        QVERIFY(!approvalViolations(ack, done_, unlocked, isNew).empty());
    }
};

MG_QTEST_MAIN(test_crash_during_approval, TestCrashDuringApproval)
#include "test_crash_during_approval.moc"
