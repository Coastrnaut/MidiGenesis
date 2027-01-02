// MG-562 crash during manual edit. A helper process (tests/fault/fault_edit_child.cpp) drives the studio document
// (attachWorkspace, autosave debounce 500 ms / maximum delay 2000 ms as in the studio window) on a real song folder: the
// seed and edit A are acknowledged (flushAutosave returned, badge "Saved"), then it is killed (TerminateProcess):
//   drag              while a drag preview B is shown            -> reopen shows A; B was transient (never stored)
//   debounce          while edit C is pending inside the window  -> reopen shows A; C is the bounded transient loss, and
//                                                                   the badge said "Unsaved changes" when it was lost
//   debounce-elapsed  after the maximum delay passed              -> reopen shows C (the bound: older edits are stored)
//   commit k before/after, for every statement k of C's write transaction -> A or C, never anything else; C exactly
//                                                                   when the COMMIT statement had run
//   acked             after C was stored (badge "Saved")          -> reopen shows C: acknowledged edits are recovered
// Every reopen goes through the studio's own startup (StudioDocument::attachWorkspace) and checks the head content,
// version count (nothing duplicated), locks and locked material. Sensitivity: a lost acknowledged edit, a duplicated
// version and a changed lock are reported. Process-kill simulation only; no power cut (MG-351 owner step). No provider.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "fault_harness.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::fault;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

Json fingerprintOf(const std::string& folder) {
    auto s = ws::SqliteWorkspaceStore::open(dbPath(folder));
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    auto fp = crashFingerprint(*s.value());
    if (!fp.ok()) qFatal("fingerprint failed: %s", fp.error().code.c_str());
    return fp.value();
}

// The edit oracle: the head shows exactly `expectedScore`, the number of versions is `expectedVersions`, and locks and
// locked material are those acknowledged.
std::vector<std::string> editViolations(const Json& ack, const Json& reopened, const std::string& expectedScore, std::uint64_t expectedVersions) {
    std::vector<std::string> v;
    if (reopened["scoreHash"].asString() != expectedScore) v.push_back("the reopened head is not the expected music (lost or unexpected edit)");
    if (static_cast<std::uint64_t>(reopened["versions"].asInt()) != expectedVersions)
        v.push_back("version count " + std::to_string(reopened["versions"].asInt()) + " instead of " + std::to_string(expectedVersions));
    if (ack["locks"].dump() != reopened["locks"].dump()) v.push_back("lock summary changed");
    if (ack["lockedMaterial"].dump() != reopened["lockedMaterial"].dump()) v.push_back("locked material changed");
    return v;
}

}  // namespace

class TestCrashDuringManualEdit : public QObject {
    Q_OBJECT

    ChildRun run(const QTemporaryDir& dir, const QStringList& args, std::string& folder) {
        folder = u8(dir.filePath(QStringLiteral("song")));
        QDir().mkpath(QString::fromStdString(folder));
        return runToReady(QStringLiteral(MG_FAULT_EDIT_CHILD), QStringList{QStringLiteral(MG_FAULT_EDIT_CHILD_PROGRAM), QString::fromStdString(folder)} + args);
    }

    // Kill at `args`, reopen raw and in the studio; the head must be `which` ("A" or "C").
    Json crashAndExpect(const QStringList& args, const char* which, Json* readyOut = nullptr) {
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = run(dir, args, folder);
        [&] { QVERIFY2(r.ok && r.acks.size() == 1, qPrintable(r.why)); }();
        if (!r.ok || r.acks.empty()) return {};
        const Json& ack = r.acks.front();
        [&] { QCOMPARE(ack["badge"].asString(), std::string("saved")); }();  // A was acknowledged
        const bool isC = std::string(which) == "C";
        const std::string expected = isC ? ack["scoreC"].asString() : ack["scoreA"].asString();
        const std::uint64_t versions = static_cast<std::uint64_t>(ack["versions"].asInt()) + (isC ? 1 : 0);
        const Json raw = fingerprintOf(folder);
        const auto v = editViolations(ack, raw, expected, versions);
        [&] { QVERIFY2(v.empty(), qPrintable(QString::fromStdString(args.join(' ').toStdString() + ": ") + joined(v))); }();
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        [&] { QVERIFY2(re.ok, qPrintable(re.error)); }();
        [&] { QCOMPARE(re.scoreHash, expected); }();  // what the studio shows after reopening
        const Json after = fingerprintOf(folder);
        const auto v2 = editViolations(ack, after, expected, versions);
        [&] { QVERIFY2(v2.empty(), qPrintable(joined(v2))); }();
        qInfo("MG-562 point=%s head=%s versions=%llu badge_at_kill=%s", qPrintable(args.join(' ')), which,
              static_cast<unsigned long long>(versions), r.ready["badge"].asString().c_str());
        if (readyOut) *readyOut = r.ready;
        return ack;
    }

private slots:
    // MG-1938: book this check's injected faults (recovered when the check passed).
    void cleanup() { mg::fault::faultTallyCheckEnd(QTest::currentTestFailed()); }
    // MG-1938: the fault recovery record for backlog.cap_0392.ac01_fault_recovery_tally.
    void cleanupTestCase() { mg::fault::faultTallyWrite("test_crash_during_manual_edit"); }
    void duringDrag() {
        Json ready;
        crashAndExpect({QStringLiteral("drag")}, "A", &ready);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(ready["shown"].asString(), ready["scoreB"].asString());  // the preview was on screen
        QCOMPARE(ready["pending"].asBool(), false);                         // and never pending for storage
        QCOMPARE(ready["badge"].asString(), std::string("saved"));         // the badge named the stored version A
    }

    void duringDebounce() {
        Json ready;
        crashAndExpect({QStringLiteral("debounce")}, "A", &ready);
        if (QTest::currentTestFailed()) return;
        // The lost edit was clearly marked as not yet saved when it was lost, and the loss is bounded by the window.
        QCOMPARE(ready["pending"].asBool(), true);
        QCOMPARE(ready["badge"].asString(), std::string("pending"));
        QCOMPARE(ready["badgeText"].asString(), std::string("Unsaved changes"));
        QCOMPARE(ready["shown"].asString(), ready["scoreC"].asString());
        QVERIFY(ready["maxDelayMs"].asInt() <= 2000);
    }

    void afterMaximumDelay() {
        Json ready;
        crashAndExpect({QStringLiteral("debounce-elapsed")}, "C", &ready);
        if (QTest::currentTestFailed()) return;
        // The save has begun within the maximum delay; on a slow machine it may end later (windows-ci 53139892528).
        QVERIFY2(ready["badgeAtLimit"].asString() == "saving" || ready["badgeAtLimit"].asString() == "saved", ready["badgeAtLimit"].asString().c_str());
        QCOMPARE(ready["pending"].asBool(), false);
        QCOMPARE(ready["badge"].asString(), std::string("saved"));
    }

    void acknowledgedEdit() {
        Json ready;
        crashAndExpect({QStringLiteral("acked")}, "C", &ready);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(ready["badge"].asString(), std::string("saved"));
    }

    // Every statement of the edit's write transaction, killed before and after it ran.
    void everyCommitStatement() {
        QTemporaryDir dir;
        std::string folder = u8(dir.filePath(QStringLiteral("count")));
        QDir().mkpath(QString::fromStdString(folder));
        const ChildRun counted = runToExit(QStringLiteral(MG_FAULT_EDIT_CHILD), {QStringLiteral(MG_FAULT_EDIT_CHILD_PROGRAM), QString::fromStdString(folder), QStringLiteral("count")});
        QVERIFY2(counted.ok, qPrintable(counted.why));
        std::vector<std::string> verbs;
        for (const QByteArray& raw : counted.output.split('\n')) {
            const QList<QByteArray> parts = raw.trimmed().split(' ');
            if (parts.size() == 3 && parts[0] == "STMT") verbs.push_back(parts[2].toStdString());
        }
        QVERIFY(verbs.size() >= 3);
        QCOMPARE(verbs.back(), std::string("COMMIT"));
        int a = 0, c = 0;
        for (std::size_t k = 1; k <= verbs.size(); ++k)
            for (const char* phase : {"before", "after"}) {
                const bool committed = k == verbs.size() && std::string(phase) == "after";
                crashAndExpect({QStringLiteral("commit"), QString::number(k), QString::fromLatin1(phase)}, committed ? "C" : "A");
                if (QTest::currentTestFailed()) return;
                (committed ? c : a)++;
            }
        qInfo("MG-562 commit sweep: %zu statements x 2 phases = %d kills: %d showed A (not committed), %d showed C (committed)",
              verbs.size(), a + c, a, c);
    }

    void sensitivity() {
        // 1. A lost acknowledged edit: the outcome of a kill in the debounce window does not satisfy the "acked" oracle.
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = run(dir, {QStringLiteral("debounce")}, folder);
        QVERIFY(r.ok && !r.acks.empty());
        const Json& ack = r.acks.front();
        const Json lost = fingerprintOf(folder);
        QVERIFY(!editViolations(ack, lost, ack["scoreC"].asString(), static_cast<std::uint64_t>(ack["versions"].asInt()) + 1).empty());
        // 2. A duplicated version and 3. a changed lock.
        auto s = ws::SqliteWorkspaceStore::open(dbPath(folder));
        QVERIFY(s.ok());
        auto svc = ws::WorkspaceService::open(*s.value()).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        Composition again = person.score();
        again.tracks[0].notes[3].pitch += 1;
        QVERIFY(person.edit(again, "duplicate").ok());
        auto dup = crashFingerprint(*s.value()).value();
        QVERIFY(!editViolations(ack, dup, dup["scoreHash"].asString(), static_cast<std::uint64_t>(ack["versions"].asInt())).empty());
        Composition unlocked = person.score();
        unlocked.tracks[1].locked = false;
        QVERIFY(person.edit(unlocked, "unlock").ok());
        auto un = crashFingerprint(*s.value()).value();
        QVERIFY(!editViolations(ack, un, un["scoreHash"].asString(), static_cast<std::uint64_t>(un["versions"].asInt())).empty());
    }
};

MG_QTEST_MAIN(test_crash_during_manual_edit, TestCrashDuringManualEdit)
#include "test_crash_during_manual_edit.moc"
