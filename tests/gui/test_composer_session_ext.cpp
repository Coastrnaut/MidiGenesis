// MG-2382 (R8-109): MG-221's composer session panel extended. Offscreen, never shown, offline only (no provider).
// - ac01: the same plan run with role tools on and off, the first staged change accepted in each, compared on the events
//   of the bars it touches (identical events = tool activity is not an improvement).
// - ac02: the staged plan asserted through six panel contracts together.
// - ac03: staged changes stay pending after a cancel; no further role runs; a staged change can still be approved.
// Each has a planted variant that MG-221's passed behaviour (or a contract planted wrong) fails.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QtTest>
#include <functional>

#include "composer_session.h"
#include "midigenesis/orchestration/tool_arm_compare.h"
#include "midigenesis/workspace/stale_edit.h"

using namespace mg;
using namespace mg::gui;

#define WAIT_IDLE(p)                                       \
    do {                                                   \
        QTRY_VERIFY_WITH_TIMEOUT(!(p).isRunning(), 60000); \
        QCoreApplication::processEvents();                 \
    } while (0)

namespace {
// The MG-221 fixture plan.
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Session fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

int firstRow(const ComposerSessionPanel& p, orch::ProposalStatus s) {
    const auto& ps = p.coordinator()->proposals();
    for (int i = 0; i < static_cast<int>(ps.size()); ++i)
        if (ps[static_cast<std::size_t>(i)].status == s) return i;
    return -1;
}

struct ArmRun {
    Composition base, accepted;
    QString log;
    QStringList roles;  // staged proposals: role=notes|other
    bool ok = false;
};
// One arm: the plan run offline with the tool switch set, the first staged change approved through the panel.
ArmRun runArm(bool tools) {
    ArmRun a;
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.toolsCheck()->setChecked(tools);
    if (!p.startFromPlan()) return a;
    if (!QTest::qWaitFor([&] { return !p.isRunning(); }, 60000)) return a;
    QCoreApplication::processEvents();
    if (!p.state()->current()) return a;
    a.base = p.state()->current()->project.score;
    // the first staged change (table order) that changes notes; changes of other kinds leave nothing to compare
    int row = -1;
    const auto& ps = p.coordinator()->proposals();
    for (int i = 0; i < static_cast<int>(ps.size()) && row < 0; ++i) {
        const auto& pr = ps[static_cast<std::size_t>(i)];
        if (pr.status != orch::ProposalStatus::Staged) continue;
        const auto prepared = p.state()->pendingResult(pr.pendingId);
        if (prepared && ws::changedRange(a.base, prepared->project.score)) row = i;
        a.roles << QString::fromStdString(pr.role) + "=" + (prepared && ws::changedRange(a.base, prepared->project.score) ? "notes" : "other");
    }
    if (row < 0) return a;
    if (!p.approveRow(row)) return a;
    if (!QTest::qWaitFor([&] { return !p.isRunning(); }, 60000)) return a;
    QCoreApplication::processEvents();
    a.accepted = p.state()->current()->project.score;
    a.log = p.logView()->toPlainText();
    a.ok = true;
    return a;
}

// The ac01 oracle: an experiment report must name the range, the counts and the identity verdict.
QString verdictFindings(const QString& report, bool expectIdentical) {
    QStringList f;
    if (!report.contains("Tool arms compared on ")) f << "no compared range";
    if (!report.contains("tools on +") || !report.contains("tools off +")) f << "no per-arm event counts";
    if (expectIdentical) {
        if (!report.contains("identical: yes")) f << "no identical verdict";
        if (!report.contains("tool activity is not counted as an improvement")) f << "tool activity not discounted";
    } else if (!report.contains("identical: no")) {
        f << "difference not reported";
    }
    return f.join("; ");
}

// The six ac02 contracts, as observed from the panel after the plan session.
struct StagedPlanView {
    QString status, planLabel, log;
    int tableRows = 0, proposals = 0, rowsWithRoleAndStatus = 0;
    QStringList roles;
    bool documentEmpty = false, canUndo = true;
};
StagedPlanView observe(const ComposerSessionPanel& p, const StudioDocument& doc) {
    StagedPlanView v;
    v.status = p.statusText();
    v.planLabel = p.planLabel()->text();
    v.log = p.logView()->toPlainText();
    v.tableRows = p.proposalsTable()->rowCount();
    v.proposals = static_cast<int>(p.coordinator()->proposals().size());
    for (int i = 0; i < v.tableRows; ++i) {
        auto* role = p.proposalsTable()->item(i, 1);
        auto* status = p.proposalsTable()->item(i, 4);
        if (role && status && !role->text().isEmpty() && !status->text().isEmpty()) ++v.rowsWithRoleAndStatus;
    }
    for (const auto& pr : p.coordinator()->proposals()) {
        const auto r = QString::fromStdString(pr.role);
        if (!v.roles.contains(r)) v.roles << r;
    }
    v.documentEmpty = doc.comp().tracks.empty();
    v.canUndo = doc.canUndo();
    return v;
}
QString contractFindings(const StagedPlanView& v) {
    QStringList f;
    if (!v.status.contains("await your approval")) f << "status: " + v.status;
    if (v.tableRows != v.proposals || v.rowsWithRoleAndStatus != v.tableRows) f << "proposals table";
    if (!v.planLabel.contains("reviewer")) f << "plan label";
    for (const auto& r : v.roles)
        if (!v.log.contains(r)) f << "run log misses " + r;
    if (!v.documentEmpty) f << "document changed";
    if (v.canUndo) f << "undo step without approval";
    return f.join("; ");
}

// The ac03 oracle: what a cancel must leave.
struct CancelView {
    std::vector<orch::ProposalStatus> before, after;
    QString logBefore, logAfter, status;
    bool documentEmpty = false;
};
QString pendingFindings(const CancelView& v) {
    QStringList f;
    if (v.before != v.after) f << "staged change statuses changed by the cancel";
    if (!v.status.contains("Staged changes stay pending")) f << "status: " + v.status;
    if (!v.documentEmpty) f << "document changed by the cancel";
    if (!v.logAfter.startsWith(v.logBefore)) f << "run log rewritten";
    for (const auto& r : orch::coordinatorRoles()) {
        const auto role = QString::fromStdString(r);
        if (!v.logBefore.contains(role) && v.logAfter.contains(role)) f << "a role ran after the cancel: " + role;
    }
    return f.join("; ");
}
std::vector<orch::ProposalStatus> statuses(const ComposerSessionPanel& p) {
    std::vector<orch::ProposalStatus> s;
    for (const auto& pr : p.coordinator()->proposals()) s.push_back(pr.status);
    return s;
}
}  // namespace

class TestComposerSessionExt : public QObject {
    Q_OBJECT
private slots:
    void toolArmsCompared();
    void toolArmsComparedPlanted();
    void stagedPlanContracts();
    void stagedPlanContractsPlanted();
    void pendingAfterCancel();
    void pendingAfterCancelPlanted();
};

void TestComposerSessionExt::toolArmsCompared() {
    const auto on = runArm(true), off = runArm(false);
    qInfo().noquote() << "staged, tools on:" << on.roles.join(", ") << "| tools off:" << off.roles.join(", ");
    QVERIFY2(on.ok && off.ok, "an arm staged no note change");
    const auto baseBytes = mg::toJson(on.base).dump();
    const auto c = orch::compareToolArms(on.base, on.accepted, off.accepted);
    qInfo("%s", c.report.c_str());
    QCOMPARE(mg::toJson(on.base).dump(), baseBytes);  // read only
    QVERIFY(c.stagedNothing.empty());
    QVERIFY(c.end > c.begin);
    QVERIFY2(c.identical, c.report.c_str());  // offline, the arms differ only in the tool switch
    const auto report = QString::fromStdString(c.report);
    QVERIFY2(verdictFindings(report, true).isEmpty(), qPrintable(verdictFindings(report, true)));
    QVERIFY(report.contains(QString::fromStdString(c.barText)));

    // a planted one-note edit in the tools-on result inside the range: identical no, the event listed
    auto edited = on.accepted;
    bool done = false;
    for (auto& t : edited.tracks)
        for (auto& n : t.notes)
            if (!done && n.start >= c.begin && n.start < c.end) {
                n.pitch = n.pitch < 127 ? n.pitch + 1 : n.pitch - 1;
                done = true;
            }
    QVERIFY(done);
    const auto d = orch::compareToolArms(on.base, edited, off.accepted);
    QVERIFY(!d.identical);
    const auto dr = QString::fromStdString(d.report);
    QVERIFY2(verdictFindings(dr, false).isEmpty(), qPrintable(dr));
    QVERIFY(!d.differences.empty() && d.differences.size() <= orch::kToolArmDifferenceLines + 1);
    QVERIFY(dr.contains("tools on only") && dr.contains("tools off only"));

    // an arm that changed nothing: named, no verdict
    const auto none = orch::compareToolArms(on.base, on.base, off.accepted);
    QCOMPARE(none.stagedNothing, std::string("tools on"));
    QVERIFY(!none.identical);
    QVERIFY(QString::fromStdString(none.report).contains("no verdict"));
    QCOMPARE(orch::compareToolArms(on.base, on.base, on.base).stagedNothing, std::string("both"));
}

void TestComposerSessionExt::toolArmsComparedPlanted() {
    // MG-221's passed behaviour: the session only shows tool activity in its run log; no event comparison exists.
    const auto on = runArm(true), off = runArm(false);
    QVERIFY(on.ok && off.ok);
    const QString passedReport = on.log + "\n" + off.log;
    QVERIFY2(!verdictFindings(passedReport, true).isEmpty(), "MG-221's run log passed the comparison oracle");
}

void TestComposerSessionExt::stagedPlanContracts() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
    const auto v = observe(p, doc);
    QVERIFY(v.proposals > 0);
    QVERIFY2(contractFindings(v).isEmpty(), qPrintable(contractFindings(v)));
}

void TestComposerSessionExt::stagedPlanContractsPlanted() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const auto good = observe(p, doc);
    QVERIFY(contractFindings(good).isEmpty());
    // each contract planted wrong in a copy is named, the others still hold
    struct Plant {
        const char* name;
        std::function<void(StagedPlanView&)> f;
    };
    const std::vector<Plant> plants = {
        {"status", [](StagedPlanView& v) { v.status = "Session completed."; }},
        {"proposals table", [](StagedPlanView& v) { v.tableRows = 1; }},
        {"plan label", [](StagedPlanView& v) { v.planLabel.clear(); }},
        {"run log misses", [](StagedPlanView& v) { v.log.clear(); }},
        {"document changed", [](StagedPlanView& v) { v.documentEmpty = false; }},
        {"undo step", [](StagedPlanView& v) { v.canUndo = true; }},
    };
    for (const auto& pl : plants) {
        auto v = good;
        pl.f(v);
        const auto f = contractFindings(v);
        QVERIFY2(f.contains(pl.name), qPrintable(QString("%1 not named: %2").arg(pl.name, f)));
    }
}

void TestComposerSessionExt::pendingAfterCancel() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(firstRow(p, orch::ProposalStatus::Staged) >= 0);
    CancelView v;
    v.before = statuses(p);
    v.logBefore = p.logView()->toPlainText();
    p.cancel();
    WAIT_IDLE(p);
    v.after = statuses(p);
    v.logAfter = p.logView()->toPlainText();
    v.status = p.statusText();
    v.documentEmpty = doc.comp().tracks.empty();
    QVERIFY2(pendingFindings(v).isEmpty(), qPrintable(pendingFindings(v)));
    // still decidable: one approval = one undo step
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    QVERIFY(!doc.canUndo());
    QVERIFY2(p.approveRow(row), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Applied);
    QVERIFY(!doc.comp().tracks.empty());
    doc.undo();
    QVERIFY(doc.comp().tracks.empty());
    // the lead plan staged by a brief session: still pending after the cancel, no next role
    StudioDocument doc2;
    ComposerSessionPanel p2(&doc2);
    p2.durationBox()->setValue(20);
    QVERIFY(p2.startFromBrief());
    WAIT_IDLE(p2);
    QCOMPARE(p2.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    CancelView w;
    w.before = statuses(p2);
    w.logBefore = p2.logView()->toPlainText();
    p2.cancel();
    WAIT_IDLE(p2);
    w.after = statuses(p2);
    w.logAfter = p2.logView()->toPlainText();
    w.status = p2.statusText();
    w.documentEmpty = doc2.comp().tracks.empty();
    QVERIFY2(pendingFindings(w).isEmpty(), qPrintable(pendingFindings(w)));
}

void TestComposerSessionExt::pendingAfterCancelPlanted() {
    // a cancel that drops the staged changes (every staged row rejected) fails the pending oracle
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    CancelView v;
    v.before = statuses(p);
    v.logBefore = p.logView()->toPlainText();
    p.cancel();
    WAIT_IDLE(p);
    for (int row; (row = firstRow(p, orch::ProposalStatus::Staged)) >= 0 ||
                  (row = firstRow(p, orch::ProposalStatus::Restaged)) >= 0;) {
        QVERIFY(p.rejectRow(row));
        WAIT_IDLE(p);
    }
    v.after = statuses(p);
    v.logAfter = p.logView()->toPlainText();
    v.status = p.statusText();
    v.documentEmpty = doc.comp().tracks.empty();
    QVERIFY2(pendingFindings(v).contains("statuses changed"), qPrintable(pendingFindings(v)));
}

MG_QTEST_MAIN(test_composer_session_ext, TestComposerSessionExt)
#include "test_composer_session_ext.moc"
