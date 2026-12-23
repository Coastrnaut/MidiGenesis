// MG-221 composer session panel: offscreen Qt journeys (never shown) over the MG-218 coordinator: offline session from
// the MGL plan and from a brief (plan approval, then proposals), approve/reject through the MG-202 state with one undo
// step per approval, cancellation, run log and budgets, accessible names on every control, and a mock remote workflow
// where consent is denied (offline, nothing sent) or granted (bounded requests to the mock provider, labelled mock).
#include "mg_test_main.h"
#include <QAbstractButton>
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
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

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
    void approveStopsWhenAnEditIsRefused_data();
    void approveStopsWhenAnEditIsRefused();
};

// MG-4132 FR-007: the person's edit waits, another writer stores a version, and the edit's save is refused. Approve writes
// nothing, the edit stays in the window and the words name it, whether an action was stopped before ("kept", then only
// the save attempt inside Approve stops it) or Approve is the first to try.
void TestComposerSession::approveStopsWhenAnEditIsRefused_data() {
    QTest::addColumn<bool>("kept");
    QTest::newRow("edit kept before") << true;
    QTest::newRow("first refused at Approve") << false;
}

void TestComposerSession::approveStopsWhenAnEditIsRefused() {
    QFETCH(bool, kept);
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("song.mgworkspace")).ok());
    QVERIFY(doc.setAutosaveOptions({2000, 10000}).ok());
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);

    QVERIFY(doc.apply("name the song", [](Composition& c) {
        c.title = "Mine";
        return okStatus();
    }));
    QVERIFY(doc.hasPendingEdits());
    auto other = ws::DocumentBridge::attach(*doc.workspaceService());
    QVERIFY(other.ok());
    Composition theirs = other.value().score();
    theirs.title = "Theirs";
    QVERIFY(other.value().edit(theirs, "other writer").ok());
    const auto stored = [&] { return toJson(doc.workspaceService()->snapshot("main").value().envelope.score).dump(); };
    const std::string before = stored();
    if (kept) QVERIFY(!doc.storePendingEdits().isEmpty());

    QVERIFY(!p.approveRow(row));
    const QString said = p.statusText();
    WAIT_IDLE(p);
    QCOMPARE(stored(), before);
    QVERIFY(doc.hasPendingEdits());
    QCOMPARE(QString::fromStdString(doc.comp().title), QString("Mine"));
    QVERIFY2(said.contains("(name the song)") && said.contains("still in the window"), qPrintable(said));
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
