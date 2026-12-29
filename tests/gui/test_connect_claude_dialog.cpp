// MG-587: the "Connect Claude" dialog (offscreen). The models port is a scripted MOCK (no network, never a real
// connection); the commit port records calls. Every key-shaped text contains "fake".
#include "mg_test_main.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QThread>
#include <QtTest>
#include <deque>
#include <functional>

#include "connect_claude_dialog.h"

using namespace mg;
using namespace mg::ai;
using mg::gui::ConnectClaudeDialog;

namespace {
const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-dialog-key-00000000000");

QByteArray page(const QList<QByteArray>& models) {
    QByteArray s = "{\"data\":[";
    for (int i = 0; i < models.size(); ++i) s += (i ? "," : "") + models[i];
    return s + "],\"has_more\":false,\"last_id\":null}";
}
QByteArray model(const char* id, const char* name, const char* created, const char* line) {
    return QByteArray("{\"id\":\"") + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created + "\",\"line\":\"" + line +
           "\",\"lifecycle\":\"active\"}";
}

struct MockModels : ClaudeModelsPort {  // scripted MOCK
    std::deque<ModelsPageResponse> script;
    std::atomic<int> calls{0};
    std::function<void()> onFetch;  // on the worker
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        if (onFetch) onFetch();
        if (script.empty()) return {makeFailure(FailureKind::Network, "mock.empty", "no scripted reply"), {}};
        auto r = script.front();
        script.pop_front();
        return r;
    }
    bool isMock() const override { return true; }
};
struct RecordingCommit : ClaudeConnectCommitPort {
    QStringList calls;
    std::string storedKey;
    std::atomic<int> yeses{0};  // MG-5303
    bool inWindowThread = true;
    Status look = okStatus();
    void noteYes() override {
        ++yeses;
        inWindowThread = inWindowThread && QThread::currentThread() == qApp->thread();
    }
    Status yesStands(const ListedClaudeModel&) override { return look; }
    Status storeKey(const std::string& k) override {
        storedKey = k;
        calls << "key";
        return okStatus();
    }
    Status recordConsent(const ListedClaudeModel& m) override {
        calls << "consent:" + QString::fromStdString(m.id);
        return okStatus();
    }
    Status applyProfile(const ListedClaudeModel& m) override {
        calls << "profile:" + QString::fromStdString(m.id);
        return okStatus();
    }
    Status rollback() override {
        calls << "rollback";
        return okStatus();
    }
};
ModelsPageResponse ok(QByteArray b) { return {ProviderFailure{}, b.toStdString()}; }

// Scripted MOCK that blocks until cancelled (or a 10 s safety bound), then answers like the real port does.
struct BlockingModels : ClaudeModelsPort {
    std::atomic<bool> started{false};
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>& cancel) override {
        started = true;
        for (int i = 0; i < 1000 && !cancel.load(); ++i) QThread::msleep(10);
        return {makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled (mock)"), {}};
    }
    bool isMock() const override { return true; }
};

QStringList allTexts(QWidget* w) {
    QStringList t;
    for (auto* l : w->findChildren<QLabel*>()) t << l->text() << l->accessibleName() << l->accessibleDescription();
    for (auto* b : w->findChildren<QPushButton*>()) t << b->text() << b->accessibleName();
    t << w->windowTitle();
    return t;
}
}  // namespace

class TestConnectClaudeDialog : public QObject {
    Q_OBJECT
private slots:
    void layoutAndAccessibility();
    void onePasteOneConfirmConnects();
    void typedErrorShownKeyNeverEchoed();
    void malformedKeySendsNothing();
    void noOpusOfferNeedsSecondConfirm();
    void stopDuringCheckStoresNothing();
    void successShowsModelIdInDetails();
    void eachPressIsAYesOfItsOwn();
    void aWithdrawalSinceTheYesIsShown();
};

void TestConnectClaudeDialog::stopDuringCheckStoresNothing() {
    auto models = std::make_shared<BlockingModels>();
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    d.startConnect();
    QVERIFY(d.isBusy());
    QTRY_VERIFY(models->started.load());
    d.reject();  // Stop (Cancel/Escape while checking)
    QTRY_VERIFY(!d.isBusy());
    QCOMPARE(int(d.lastResult().error.kind), int(ConnectErrorKind::Cancelled));
    QVERIFY(commit->calls.isEmpty());
    QVERIFY(d.statusText().contains("cancelled"));
}

void TestConnectClaudeDialog::successShowsModelIdInDetails() {
    auto models = std::make_shared<MockModels>();
    models->script = {ok(page({model("claude-opus-new", "Claude Opus New", "2026-09-21T00:00:00Z", "opus")}))};
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    d.startConnect();
    QTRY_VERIFY(d.isConnected());
    auto* status = d.findChild<QLabel*>("connectClaudeStatus");
    QVERIFY(status->toolTip().contains("claude-opus-new") && status->accessibleDescription().contains("claude-opus-new"));
}

void TestConnectClaudeDialog::layoutAndAccessibility() {
    auto models = std::make_shared<MockModels>();
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    QCOMPARE(d.findChildren<QLineEdit*>().size(), 1);  // exactly one input: the key
    auto* key = d.findChild<QLineEdit*>("connectClaudeKey");
    QVERIFY(key);
    QCOMPARE(key->echoMode(), QLineEdit::Password);
    QCOMPARE(key->contextMenuPolicy(), Qt::NoContextMenu);
    auto* connect = d.findChild<QPushButton*>("connectClaudeConnect");
    QVERIFY(connect && !connect->isDefault() && !connect->autoDefault());  // Enter never grants consent
    auto* consent = d.findChild<QLabel*>("connectClaudeConsent");
    QVERIFY(consent && consent->text().contains("api.anthropic.com") && consent->text().contains("Windows Credential Manager") &&
            consent->text().contains("bills"));
    for (const char* name : {"connectClaudeKey", "connectClaudeConnect", "connectClaudeStatus", "connectClaudeConsent", "connectClaudeClose"}) {
        auto* w = d.findChild<QWidget*>(name);
        // MG-529 policy: a text label speaks its live text and keeps its caption as the accessible description.
        QVERIFY2(w && (!w->accessibleName().isEmpty() || !w->accessibleDescription().isEmpty()), name);
    }
    // Keyboard: the key field is first and Tab reaches Connect next.
    QCOMPARE(key->nextInFocusChain(), static_cast<QWidget*>(connect));
}

void TestConnectClaudeDialog::onePasteOneConfirmConnects() {
    auto models = std::make_shared<MockModels>();
    models->script = {ok(page({model("claude-opus-old", "Claude Opus Old", "2026-03-01T00:00:00Z", "opus"),
                               model("claude-opus-new", "Claude Opus New", "2026-09-21T00:00:00Z", "opus")}))};
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.setAttribute(Qt::WA_DontShowOnScreen);
    d.show();
    QSignalSpy spy(&d, &ConnectClaudeDialog::connected);
    auto* key = d.findChild<QLineEdit*>("connectClaudeKey");
    key->setText(kFakeKey);                                                   // one paste
    QTest::mouseClick(d.findChild<QPushButton*>("connectClaudeConnect"), Qt::LeftButton);  // one confirm
    QTRY_VERIFY(!d.isBusy());
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), QString("claude-opus-new"));
    // MG-657: an unpinned connect announces its model (first connect notice) before any call.
    QCOMPARE(d.statusText(), QString("Connected: Claude Opus New\nmodel not pinned; using claude-opus-new"));
    QCOMPARE(QString::fromStdString(d.lastResult().announcement), QString("model not pinned; using claude-opus-new"));
    QVERIFY(d.lastResult().mockTransport);
    QCOMPARE(commit->calls, (QStringList{"key", "consent:claude-opus-new", "profile:claude-opus-new"}));
    QCOMPARE(QString::fromStdString(commit->storedKey), kFakeKey);
    QVERIFY(key->text().isEmpty());  // the window keeps nothing of the key
    for (const auto& t : allTexts(&d)) QVERIFY(!t.contains(kFakeKey));
}

void TestConnectClaudeDialog::typedErrorShownKeyNeverEchoed() {
    auto models = std::make_shared<MockModels>();
    models->script = {{makeFailure(FailureKind::Authentication, "http.401", "invalid key " + kFakeKey.toStdString(), 401), {}}};
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    d.startConnect();
    QTRY_VERIFY(!d.isBusy());
    QVERIFY(!d.isConnected());
    QCOMPARE(int(d.lastResult().error.kind), int(ConnectErrorKind::InvalidKey));
    QVERIFY(d.statusText().contains("rejected"));
    QVERIFY(commit->calls.isEmpty());
    QVERIFY(d.findChild<QPushButton*>("connectClaudeConnect")->isEnabled());
    for (const auto& t : allTexts(&d)) QVERIFY(!t.contains(kFakeKey));
}

void TestConnectClaudeDialog::malformedKeySendsNothing() {
    auto models = std::make_shared<MockModels>();
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText("fake key");
    d.startConnect();
    QVERIFY(!d.isBusy());
    QCOMPARE(int(d.lastResult().error.kind), int(ConnectErrorKind::KeyFormat));
    QCOMPARE(models->calls.load(), 0);
    QVERIFY(commit->calls.isEmpty());
}

void TestConnectClaudeDialog::noOpusOfferNeedsSecondConfirm() {
    auto models = std::make_shared<MockModels>();
    models->script = {ok(page({model("claude-sonnet-a", "Claude Sonnet A", "2026-05-01T00:00:00Z", "sonnet")}))};
    auto commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    d.startConnect();
    QTRY_VERIFY(!d.isBusy());
    auto* use = d.findChild<QPushButton*>("connectClaudeUseOffered");
    QVERIFY(!use->isHidden() && use->text().contains("Claude Sonnet A"));
    QVERIFY(d.statusText().contains("No Opus"));
    QVERIFY(commit->calls.isEmpty());  // nothing stored before the second confirm
    use->click();
    QVERIFY(d.isConnected());
    QVERIFY(d.statusText().contains("not an Opus"));
    QCOMPARE(models->calls.load(), 1);
    QCOMPARE(commit->calls.size(), 3);
}

// MG-5303: Connect notes the yes in the window's thread before the first page is asked; "Use <model>" is the next yes.
void TestConnectClaudeDialog::eachPressIsAYesOfItsOwn() {
    auto models = std::make_shared<MockModels>();
    models->script = {ok(page({model("claude-sonnet-a", "Claude Sonnet A", "2026-05-01T00:00:00Z", "sonnet")}))};
    auto commit = std::make_shared<RecordingCommit>();
    std::atomic<int> atFirstPage{-1};
    models->onFetch = [&] { atFirstPage = commit->yeses.load(); };
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    QCOMPARE(commit->yeses.load(), 0);
    d.startConnect();
    QTRY_VERIFY(!d.isBusy());
    QCOMPARE(atFirstPage.load(), 1);
    QCOMPARE(commit->yeses.load(), 1);
    d.findChild<QPushButton*>("connectClaudeUseOffered")->click();
    QVERIFY(d.isConnected());
    QCOMPARE(commit->yeses.load(), 2);
    QVERIFY(commit->inWindowThread);
}

void TestConnectClaudeDialog::aWithdrawalSinceTheYesIsShown() {
    auto models = std::make_shared<MockModels>();
    models->script = {ok(page({model("claude-opus-new", "Claude Opus New", "2026-09-21T00:00:00Z", "opus")}))};
    auto commit = std::make_shared<RecordingCommit>();
    commit->look = Status::fail("connect.consent_withdrawn", "the consent was withdrawn");
    ConnectClaudeDialog d(models, commit);
    d.findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    d.startConnect();
    QTRY_VERIFY(!d.isBusy());
    QVERIFY(!d.isConnected());
    QCOMPARE(d.statusText(), QString("Connecting was cancelled. Nothing was stored. (the consent was withdrawn)"));
    QVERIFY(commit->calls.isEmpty());
    QVERIFY(d.findChild<QPushButton*>("connectClaudeConnect")->isEnabled());  // the next press is a new yes
}

MG_QTEST_MAIN(test_connect_claude_dialog, TestConnectClaudeDialog)
#include "test_connect_claude_dialog.moc"
