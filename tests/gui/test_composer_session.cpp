// MG-221 composer session panel: offscreen Qt journeys (never shown) over the MG-218 coordinator: offline session from
// the MGL plan and from a brief (plan approval, then proposals), approve/reject through the MG-202 state with one undo
// step per approval, cancellation, run log and budgets, accessible names on every control, and a mock remote workflow
// where consent is denied (offline, nothing sent) or granted (bounded requests to the mock provider, labelled mock).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAccessible>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "composer_session.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/workspace/session_record.h"

using namespace mg;
using namespace mg::gui;

// Waits (offscreen) until the panel's background run finished and its views were refreshed.
#define WAIT_IDLE(p)                                       \
    do {                                                   \
        QTRY_VERIFY_WITH_TIMEOUT(!(p).isRunning(), 60000); \
        QCoreApplication::processEvents();                 \
    } while (0)

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Session fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

// Mock remote provider (protocol test, not a real model, no network): declares remote + consent like a cloud provider.
class MockRemote : public ai::ModelProvider {
public:
    std::shared_ptr<std::atomic<int>> requests = std::make_shared<std::atomic<int>>(0);
    std::string name() const override { return "mock-remote"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = true;
        c.requiresConsent = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++*requests;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = R"({"commentary":"Symbolic findings summarized."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.outputTokens = 8;
        return r;
    }
};
qt::ConsentRequest consentRequest() {
    qt::ConsentRequest r;
    r.providerName = "mock-remote";
    r.destination = "https://mock.invalid:443";
    r.dataCategories = qt::defaultDataCategories();
    r.model = "mock-model";
    r.maxOutputTokensPerRequest = 1024;
    return r;
}
int firstRow(const ComposerSessionPanel& p, orch::ProposalStatus s) {
    const auto& ps = p.coordinator()->proposals();
    for (int i = 0; i < static_cast<int>(ps.size()); ++i)
        if (ps[static_cast<std::size_t>(i)].status == s) return i;
    return -1;
}
}  // namespace

class TestComposerSession : public QObject {
    Q_OBJECT
private slots:
    void accessibleNames();
    void offlineJourneyFromPlan();
    void briefJourney();
    void rejectAndCancel();
    void mockRemoteConsentDenied();
    void mockRemoteConsentGranted();
    void dockInStudio();
    void staleApprovalAndUndo();
    void roleCells();
    void rolesLine();
    void cutOffRole();
};

// MG-3013 (AC-1, backlog.cap_3013.ac01_role_cells): every staged change of a restored session names its role; a change
// whose role was not recorded says "role not recorded" (in the cell and in what a screen reader reads) and stays
// approvable (planted: one proposal with an empty role).
void TestComposerSession::roleCells() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ws::SessionRecord rec;
    rec.origin = "plan";
    rec.status = "completed";
    rec.providerMode = "offline";
    rec.baseToken = doc.revisionToken().toStdString();
    int n = 0;
    for (const char* role : {"bass_specialist", "drum_specialist", ""}) {
        ws::SessionProposalRecord pr;
        pr.id = "s" + std::to_string(++n);
        pr.role = role;
        pr.summary = "a change";
        pr.status = "staged";
        pr.baseToken = rec.baseToken;
        pr.candidateRevision = ws::processIdGenerator().next<ws::IdKind::Revision>().value();
        pr.candidateHash = std::string(64, 'b');
        pr.candidateBranch = "session/" + pr.id;
        rec.proposals.push_back(pr);
    }
    QVERIFY(doc.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump()), true).ok());
    ComposerSessionPanel p(&doc);
    QVERIFY(p.service()->restoreFromWorkspace());
    QCoreApplication::processEvents();
    auto* table = p.proposalsTable();
    QCOMPARE(table->rowCount(), 3);
    QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(table);
    QVERIFY(ai && ai->tableInterface());
    const QStringList expected = {"bass_specialist", "drum_specialist", "role not recorded"};
    for (int r = 0; r < 3; ++r) {
        QCOMPARE(table->item(r, 1)->text(), expected[r]);
        QAccessibleInterface* cell = ai->tableInterface()->cellAt(r, 1);
        QVERIFY(cell);
        QCOMPARE(cell->text(QAccessible::Name), expected[r]);
    }
    QVERIFY(p.service()->proposalRows()[2].approvable);  // the missing role does not block the decision
}

// MG-3013 (AC-1, backlog.cap_3013.ac01_roles_line): a session whose step budget ran out lists the skipped role as not
// finished after the song line, saves it as skipped with its reason, and shows the same after reopening; a record
// saved without reasons shows its statuses as before; a full run says every role finished (planted: a budget skip).
void TestComposerSession::rolesLine() {
    QTemporaryDir dir;
    QString skipped;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.findChild<QSpinBox*>("sessionMaxSteps")->setValue(3);  // as the person sets the budget
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        if (p.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
            QVERIFY(p.approveRow(0));
            WAIT_IDLE(p);
        }
        const auto& sk = p.coordinator()->usage().skippedRoles;
        QVERIFY2(!sk.empty(), qPrintable(p.statusText()));
        skipped = QString::fromStdString(sk.front());
        const QString status = p.statusText();
        const QString line = QStringLiteral("Not finished: %1 (skipped: the step budget ran out").arg(skipped);
        const int at = status.indexOf(line);
        QVERIFY2(at > 0 && status.left(at).contains("Session "), qPrintable(status));  // after the song line, apart from it
        QVERIFY2(!status.contains("All roles finished."), qPrintable(status));
        const auto draft = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(draft.has_value());
        auto rec = ws::parseSessionRecord(draft->toStdString());
        QVERIFY(rec.ok());
        bool found = false;
        for (const auto& t : rec->tasks) {
            const bool isSkipped = std::find(sk.begin(), sk.end(), t.role) != sk.end();
            if (isSkipped) QVERIFY2(t.status == "skipped" && t.reason == "step_budget", t.role.c_str());  // never stored as done
            found = found || QString::fromStdString(t.role) == skipped;
        }
        QVERIFY(found);
    }
    {  // reopening shows the stored reason
        StudioDocument doc2;
        QVERIFY(doc2.attachWorkspace(dir.path()).ok());
        ComposerSessionPanel p2(&doc2);
        QVERIFY(p2.service()->restoreFromWorkspace());
        QCoreApplication::processEvents();
        QVERIFY2(p2.planLabel()->text().contains(skipped + " (skipped: the step budget ran out)"), qPrintable(p2.planLabel()->text()));
    }
    {  // a record saved before reasons existed shows its stored statuses, with no reason text (FR-006)
        QTemporaryDir old;
        StudioDocument doc3;
        QVERIFY(doc3.attachWorkspace(old.path()).ok());
        QVERIFY(doc3.saveDraft(QString::fromUtf8(ws::kSessionDraftKey),
                               QStringLiteral(R"({"schema":"mg.composer.session/1","origin":"plan","status":"completed",)"
                                              R"("tasks":[{"role":"bass_specialist","status":"skipped"},{"role":"drum_specialist","status":"done"}]})"),
                               true).ok());
        ComposerSessionPanel p3(&doc3);
        QVERIFY(p3.service()->restoreFromWorkspace());
        QCoreApplication::processEvents();
        const QString text = p3.planLabel()->text();
        QVERIFY2(text.contains("bass_specialist (skipped) > drum_specialist (done)") && !text.contains("budget ran out"), qPrintable(text));
    }
    {  // a full run: every role finished
        StudioDocument doc4;
        ComposerSessionPanel p4(&doc4);
        p4.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(p4.startFromPlan());
        WAIT_IDLE(p4);
        QVERIFY2(p4.coordinator()->usage().skippedRoles.empty(), qPrintable(p4.statusText()));
        QVERIFY2(p4.statusText().contains("All roles finished."), qPrintable(p4.statusText()));
    }
}

void TestComposerSession::staleApprovalAndUndo() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    // a change approved outside the panel (here: a user lock update through the same state) makes the row stale
    auto* st = const_cast<orch::CompositionState*>(p.state());
    auto lock = orch::requestOn(*st->current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Section;
    e.name = st->current()->project.score.sections.back().label;
    lock.lockEdits = {e};
    auto staged = st->stage(lock);
    QVERIFY(staged.ok());
    QVERIFY(st->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    const auto seq = st->current()->sequence;
    QVERIFY(!p.approveRow(row));
    QVERIFY2(p.statusText().contains("orch.state.stale") || p.statusText().contains("Not applied"), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(st->current()->sequence, seq);  // nothing applied
    const auto status = p.coordinator()->proposals()[static_cast<std::size_t>(row)].status;
    QVERIFY(status == orch::ProposalStatus::Restaged || status == orch::ProposalStatus::Withdrawn);
    // a panel approval adds exactly one undo step
    const int again = firstRow(p, orch::ProposalStatus::Restaged);
    QVERIFY2(again >= 0, "fixture staged no change");
    const auto before = mg::toJson(doc.comp()).dump();
    QVERIFY(p.approveRow(again));
    WAIT_IDLE(p);
    QVERIFY(mg::toJson(doc.comp()).dump() != before);
    doc.undo();
    QCOMPARE(mg::toJson(doc.comp()).dump(), before);
}

void TestComposerSession::accessibleNames() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    QVERIFY(!p.isVisible());
    QVERIFY(!p.accessibleName().isEmpty());
    for (auto* b : p.findChildren<QAbstractButton*>()) QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
    for (auto* w : p.findChildren<QComboBox*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QSpinBox*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QTableWidget*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QPlainTextEdit*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (QWidget* w : std::initializer_list<QWidget*>{p.budgetLabel(), p.planLabel()}) QVERIFY(!w->accessibleName().isEmpty());
    QVERIFY(!p.providerCheck()->isChecked());  // offline by default
    QCOMPARE(p.providerModeText(), QString("offline"));
}

void TestComposerSession::offlineJourneyFromPlan() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QSignalSpy updated(&p, &ComposerSessionPanel::sessionUpdated);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(updated.count() >= 1);
    const auto* c = p.coordinator();
    QCOMPARE(c->status(), orch::SessionStatus::Completed);
    QCOMPARE(p.providerModeText(), QString("offline"));
    QCOMPARE(p.proposalsTable()->rowCount(), static_cast<int>(c->proposals().size()));
    QCOMPARE(p.findingsTable()->rowCount(), static_cast<int>(c->findings().size()));
    QVERIFY(p.findingsTable()->rowCount() > 0);
    QVERIFY(!p.findingsTable()->item(0, 4)->text().isEmpty());  // bars column
    QVERIFY(p.logView()->toPlainText().contains("harmonic_analyst"));
    QVERIFY(p.budgetLabel()->text().contains("Steps"));
    QVERIFY(p.planLabel()->text().contains("reviewer"));
    // nothing applied yet; approve the first staged change through the state
    QVERIFY(doc.comp().tracks.empty());
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    const auto revBefore = p.state()->current()->sequence;
    QVERIFY(p.approveRow(row));
    WAIT_IDLE(p);
    QCOMPARE(p.state()->current()->sequence, revBefore + 1);
    QCOMPARE(mg::toJson(doc.comp()).dump(), mg::toJson(p.state()->current()->project.score).dump());
    QVERIFY(doc.canUndo());
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Applied);
    // other staged changes were re-staged (or withdrawn); a re-staged one can be approved too
    QVERIFY(firstRow(p, orch::ProposalStatus::Staged) < 0);
    const int again = firstRow(p, orch::ProposalStatus::Restaged);
    if (again >= 0) QVERIFY(p.approveRow(again));
    // approving a row that is not awaiting approval is refused
    QVERIFY(!p.approveRow(row));
    QVERIFY(!p.approveRow(-1));
}

void TestComposerSession::briefJourney() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
    p.durationBox()->setValue(30);
    QVERIFY(p.startFromBrief());
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    QCOMPARE(p.proposalsTable()->rowCount(), 1);
    QVERIFY(p.proposalsTable()->item(0, 1)->text() == "lead_composer");
    QVERIFY(p.statusText().contains("approve or reject"));
    QVERIFY(p.approveRow(0));  // the plan: the session continues on the new score
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
    QVERIFY(!doc.comp().sections.empty());
    QCOMPARE(mg::toJson(doc.comp()).dump(), mg::toJson(p.state()->current()->project.score).dump());
    QVERIFY(p.logView()->toPlainText().contains("rhythmic_analyst"));
}

void TestComposerSession::rejectAndCancel() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    QVERIFY(p.rejectRow(row));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Rejected);
    QVERIFY(doc.comp().tracks.empty());  // rejection changes nothing
    QCOMPARE(p.state()->history().size(), std::size_t(1));

    // cancel while the lead plan awaits approval: no further role runs
    StudioDocument doc2;
    ComposerSessionPanel p2(&doc2);
    p2.durationBox()->setValue(20);
    QVERIFY(p2.startFromBrief());
    WAIT_IDLE(p2);
    QCOMPARE(p2.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    p2.cancel();
    WAIT_IDLE(p2);
    QCOMPARE(p2.coordinator()->status(), orch::SessionStatus::Cancelled);
    QVERIFY(p2.statusText().contains("Cancelled"));
    // MG-3013 (US2/AC4, planted: a build that calls a cancelled session finished): never "All roles finished.", and
    // every role the roles line names is "not started".
    QVERIFY2(!p2.statusText().contains("All roles finished."), qPrintable(p2.statusText()));
    for (const auto& c : orch::roleCompletions(p2.coordinator()->roleOrder(), p2.coordinator()->usage(),
                                               p2.coordinator()->roleOutcomes(), p2.coordinator()->status()))
        if (!c.finished) {
            QCOMPARE(QString::fromStdString(c.reason), QString("not_started"));
            QVERIFY2(p2.statusText().contains(QString::fromStdString(c.role + " (not started)")), qPrintable(p2.statusText()));
        }
    QVERIFY(!p2.logView()->toPlainText().contains("harmonic_analyst"));
    // missing plan: refused with a reason
    ComposerSessionPanel p3(&doc2);
    QVERIFY(!p3.startFromPlan());
    QVERIFY(p3.statusText().contains("no MGL plan"));
}

void TestComposerSession::mockRemoteConsentDenied() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    int asked = 0;
    p.setConsent(&store, [&](const qt::ConsentRequest&) {
        ++asked;
        return qt::ConsentScope::None;
    });
    p.providerCheck()->setChecked(true);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QCOMPARE(asked, 1);
    QCOMPARE(counter->load(), 0);  // nothing sent without consent
    QCOMPARE(p.providerModeText(), QString("offline"));
    QCOMPARE(store.grantFor(consentRequest()), qt::ConsentScope::None);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
}

void TestComposerSession::mockRemoteConsentGranted() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(2);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(counter->load() >= 1);
    QVERIFY(counter->load() <= 2);  // the session call budget
    QCOMPARE(p.coordinator()->usage().providerCalls, counter->load());
    QVERIFY(p.providerModeText().contains("mock"));
    QVERIFY(p.budgetLabel()->text().contains(QString("provider calls %1/2").arg(counter->load())));
    QCOMPARE(store.grantFor(consentRequest()), qt::ConsentScope::Session);
    QVERIFY(p.logView()->toPlainText().contains("protocol test, not a real model"));
    // provider unavailable: offline with the reason
    ComposerSessionPanel p2(&doc);
    p2.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p2.setProviderSupplier([] { return ComposerSessionPanel::ProviderAccess{nullptr, {}, "no provider selected"}; });
    p2.providerCheck()->setChecked(true);
    QVERIFY(p2.startFromPlan());
    WAIT_IDLE(p2);
    QCOMPARE(p2.providerModeText(), QString("offline"));
}

// MG-3013 (US2/AC3, FR-008, backlog.cap_3013.ac01_cut_off): a role whose answer stopped at the output limit is not
// finished. Planted: the mock answers every request with StopReason::MaxTokens (protocol test, no real model, no
// spend); a build that counts the cut-off role as finished, or calls the session done, fails here.
void TestComposerSession::cutOffRole() {
    class CutOffMock : public MockRemote {
    public:
        ai::StructuredResponse send(const ai::StructuredRequest& q) override {
            ai::StructuredResponse r = MockRemote::send(q);
            r.stopReason = ai::StopReason::MaxTokens;
            return r;
        }
    };
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<CutOffMock>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(2);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(counter->load() >= 1);
    std::string cut;
    for (const auto& o : p.coordinator()->roleOutcomes())
        if (o.truncatedResponses > 0) cut = o.role;
    QVERIFY2(!cut.empty(), "the mock's cut-off answer was not recorded on any role");
    QVERIFY2(p.statusText().contains(QString::fromStdString(cut + " (answer cut off)")), qPrintable(p.statusText()));
    QVERIFY2(!p.statusText().contains("All roles finished."), qPrintable(p.statusText()));
}

void TestComposerSession::dockInStudio() {
    QTemporaryDir d;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    MainWindow w(o);
    QVERIFY(!w.isVisible());
    auto* dock = w.findChild<QDockWidget*>("dockComposerSession");
    QVERIFY(dock);
    QVERIFY(!dock->accessibleName().isEmpty());
    QVERIFY(w.composerSession());
    QVERIFY(!w.composerSession()->providerCheck()->isChecked());
}

MG_QTEST_MAIN(test_composer_session, TestComposerSession)
#include "test_composer_session.moc"
