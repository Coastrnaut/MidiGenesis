// MG-1320: the consent register (tests/resources/privacy/consent-entry-points.json) against the real windows (offscreen),
// with real key presses. For every window: the first focus, the Tab order and the shown wording are the recorded ones, and
// neither Space nor Enter on the first focus, nor Enter on any other control, nor Escape gives a consent. A key that can
// use no Opus model offers "Use <model>": that is a consent too, so the window does not put the focus on it.
// Nothing is sent: the models port is a scripted mock, Claude Code is the fake one (the test runner), asked for its --help only.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>

#include "api_verb_transport.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "connect_claude_dialog.h"
#include "consentdialog.h"
#include "factory_ask_view.h"
#include "factory_run_page.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;

namespace {
QJsonObject entry(const QString& id) {
    QFile f(QStringLiteral(MG_SOURCE_ROOT "/tests/resources/privacy/consent-entry-points.json"));
    if (!f.open(QIODevice::ReadOnly)) return {};
    const auto entries = QJsonDocument::fromJson(f.readAll()).object()["entries"].toArray();
    for (const auto& e : entries)
        if (e.toObject()["id"].toString() == id) return e.toObject();
    return {};
}
QStringList names(const QJsonValue& list) {
    QStringList out;
    for (const auto& v : list.toArray()) out << v.toString();
    return out;
}
QStringList controlsOf(const QJsonObject& e, const QString& role) {
    QStringList out;
    for (const auto& c : e["controls"].toArray())
        if (c.toObject()["role"].toString() == role) out << c.toObject()["id"].toString();
    return out;
}
QString focusName(QWidget& w) { return w.focusWidget() ? w.focusWidget()->objectName() : QString(); }

// The controls that Tab reaches from the first focus on, by real key presses, until it is back at the first one.
QStringList tabWalk(QWidget& w) {
    QStringList out;
    QWidget* const first = w.focusWidget();
    for (int i = 0; first && i < 50; ++i) {
        out << focusName(w);
        QTest::keyClick(w.focusWidget(), Qt::Key_Tab);
        if (w.focusWidget() == first) break;
    }
    return out;
}
// The recorded order, beginning at the first focus, with only the controls that can take the focus now.
QStringList recordedWalk(QWidget& w, const QJsonObject& e) {
    QStringList order = names(e["keyboard_order"]);
    const int start = int(order.indexOf(e["initial_focus"].toString()));
    if (start < 0) return {};
    order = order.mid(start) + order.mid(0, start);
    QStringList out;
    for (const QString& n : order) {
        auto* c = w.findChild<QWidget*>(n);
        auto* radio = qobject_cast<QRadioButton*>(c);
        if (c && c->isVisible() && c->isEnabled() && (!radio || radio->isChecked())) out << n;  // Tab stops at the chosen radio button only
    }
    return out;
}
bool shown(QWidget& w) {
    w.show();
    w.activateWindow();
    return QTest::qWaitForWindowActive(&w);
}

qt::ConsentRequest request(qt::ProviderChoice provider, const QString& endpoint = {}) {
    qt::ProviderSettings p;
    p.provider = provider;
    if (provider == qt::ProviderChoice::LocalCompatible) p.localEndpoint = endpoint;
    p.localModel = p.claudeModel = QStringLiteral("the-model");
    return qt::consentRequestFor(p);
}

struct SonnetOnly : ai::ClaudeModelsPort {  // scripted MOCK: a key that can use no Opus model
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {ai::ProviderFailure{},
                R"({"data":[{"id":"claude-sonnet-a","display_name":"Claude Sonnet A","created_at":"2026-05-01T00:00:00Z","line":"sonnet","lifecycle":"active"}],"has_more":false,"last_id":null})"};
    }
    bool isMock() const override { return true; }
};
struct RecordingCommit : ai::ClaudeConnectCommitPort {
    QStringList calls;
    Status storeKey(const std::string&) override { return calls << "key", okStatus(); }
    Status recordConsent(const ai::ListedClaudeModel& m) override { return calls << "consent:" + QString::fromStdString(m.id), okStatus(); }
    Status applyProfile(const ai::ListedClaudeModel&) override { return calls << "profile", okStatus(); }
    mg::Status rollback() override {
        calls << "rollback";
        return mg::okStatus();
    }
};
struct ConnectRig {
    std::shared_ptr<RecordingCommit> commit = std::make_shared<RecordingCommit>();
    ConnectClaudeDialog dialog{std::make_shared<SonnetOnly>(), commit};
    // The key typed, then Connect pressed with the keyboard; true once "Use <model>" is offered.
    bool offered() {
        if (!shown(dialog)) return false;
        QTest::keyClicks(dialog.focusWidget(), "sk-ant-api03-fake-dialog-key-00000000000");
        QTest::keyClick(dialog.focusWidget(), Qt::Key_Tab);
        QTest::keyClick(dialog.focusWidget(), Qt::Key_Space);
        return QTest::qWaitFor([&] { return !dialog.isBusy(); }) && use()->isVisible();
    }
    QPushButton* use() { return dialog.findChild<QPushButton*>("connectClaudeUseOffered"); }
};

// What a message box did: its text, the button with the first focus and the default button, then one key press.
struct BoxSeen {
    QString text, focus, standard;
    bool found = false;
};
BoxSeen pressInBox(Qt::Key key, const std::function<void()>& open) {
    BoxSeen seen;
    QTimer poll;
    poll.setInterval(10);
    int tries = 0;
    QObject::connect(&poll, &QTimer::timeout, &poll, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) {
            if (++tries > 1000) poll.stop();
            return;
        }
        if (!box->isActiveWindow() && ++tries < 200) return;
        poll.stop();
        seen.found = true;
        seen.text = box->text();
        const auto label = [](QAbstractButton* b) { return b ? b->text().remove('&') : QString(); };
        seen.focus = label(qobject_cast<QAbstractButton*>(box->focusWidget()));
        seen.standard = label(box->defaultButton());
        QTest::keyClick(box->focusWidget() ? box->focusWidget() : box, key);
        if (box->isVisible()) box->reject();  // never left open; a key that did nothing gave no consent
    });
    poll.start();
    open();
    return seen;
}
}  // namespace

class TestMg1320ConsentWindows : public QObject {
    Q_OBJECT
private slots:
    // The network consent dialog: the same class at all five places.
    void networkDialogMatchesTheRegister() {
        const auto claude = request(qt::ProviderChoice::Claude);
        for (const char* place : {"main_window", "provider_studio", "composer_session", "ai_connection", "studio_shell"}) {
            const QJsonObject e = entry(QStringLiteral("gui.consent_dialog.") + place);
            QVERIFY2(!e.isEmpty(), place);
            ConsentDialog d(claude);
            QVERIFY(shown(d));
            QCOMPARE(focusName(d), e["initial_focus"].toString());
            QCOMPARE(focusName(d), controlsOf(e, "decline").value(0));
            QCOMPARE(tabWalk(d), recordedWalk(d, e));
            QCOMPARE(d.findChild<QLabel*>()->text(), e["wording"].toString());
            QCOMPARE(e["text_version"].toInt(), claude.textVersion);
            QHash<QString, int> other;
            for (const auto& t : e["other_texts"].toArray()) other[t.toObject()["text_constant"].toString()] = t.toObject()["text_version"].toInt();
            QCOMPARE(other.value("local_consent_text"), request(qt::ProviderChoice::LocalCompatible, "http://127.0.0.1:1234/v1").textVersion);
            QCOMPARE(other.value("lan_consent_text"), request(qt::ProviderChoice::LocalCompatible, "http://192.168.77.5:1234/v1").textVersion);
        }
    }

    // Space and Enter as the first key, and Escape: no consent. Enter gives none on any control, Allow included.
    void noKeyGivesAConsentByItself() {
        for (Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape}) {
            ConsentDialog d(request(qt::ProviderChoice::Claude));
            QVERIFY(shown(d));
            QTest::keyClick(d.focusWidget(), key);
            QVERIFY2(!d.isVisible(), "the first key press declines and closes the window");
            QCOMPARE(d.chosenScope(), qt::ConsentScope::None);
        }
        for (int tabs = 0; tabs < 4; ++tabs) {
            ConsentDialog d(request(qt::ProviderChoice::Claude));
            QVERIFY(shown(d));
            for (int i = 0; i < tabs; ++i) QTest::keyClick(d.focusWidget(), Qt::Key_Tab);
            QTest::keyClick(d.focusWidget(), Qt::Key_Return);
            QCOMPARE(d.chosenScope(), qt::ConsentScope::None);
        }
        ConsentDialog d(request(qt::ProviderChoice::Claude));  // the person goes to Allow and presses it: a consent
        QVERIFY(shown(d));
        QTest::keyClick(d.focusWidget(), Qt::Key_Tab);
        QCOMPARE(focusName(d), QString("consentAllow"));
        QTest::keyClick(d.focusWidget(), Qt::Key_Space);
        QCOMPARE(d.chosenScope(), qt::ConsentScope::Session);
    }

    void connectClaudeMatchesTheRegister() {
        const QJsonObject e = entry("gui.connect_claude");
        QVERIFY(!e.isEmpty());
        QCOMPARE(controlsOf(e, "allow"), QStringList({"connectClaudeConnect", "connectClaudeUseOffered", "connectClaudeSessionOnly"}));
        QCOMPARE(e["wording"].toString(), ConnectClaudeDialog::consentStatement());
        {
            ConnectRig rig;
            QVERIFY(shown(rig.dialog));
            QCOMPARE(focusName(rig.dialog), e["initial_focus"].toString());
            QCOMPARE(tabWalk(rig.dialog), recordedWalk(rig.dialog, e));
            QTest::keyClicks(rig.dialog.focusWidget(), "sk-ant-api03-fake-dialog-key-00000000000");
            QTest::keyClick(rig.dialog.focusWidget(), Qt::Key_Return);
            QVERIFY(!rig.dialog.isBusy());  // Enter in the key field starts no key check
        }
        ConnectRig rig;
        QVERIFY(rig.offered());
        QCOMPARE(focusName(rig.dialog), e["later_focus"].toArray().at(0).toObject()["control"].toString());
        rig.dialog.showLocalDetection("a local server was found but is not ready");  // the two optional buttons are shown too
        QStringList recorded = recordedWalk(rig.dialog, e), walked = tabWalk(rig.dialog);
        QCOMPARE(recorded.size(), 6);
        QCOMPARE(walked, recorded.mid(recorded.indexOf(walked.value(0))) + recorded.mid(0, recorded.indexOf(walked.value(0))));
    }

    // After "no Opus model": no key that is pressed without moving first connects the other model.
    void offeredModelNeedsItsOwnPress() {
        for (Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape}) {
            ConnectRig rig;
            QVERIFY(rig.offered());
            QVERIFY2(rig.dialog.focusWidget() != rig.use(), "the window put the focus on Use <model>");
            QTest::keyClick(rig.dialog.focusWidget(), key);
            QVERIFY2(rig.commit->calls.isEmpty(), qPrintable(rig.commit->calls.join(", ")));
            QVERIFY(!rig.dialog.isConnected());
        }
        ConnectRig rig;  // moving to it and pressing it still works
        QVERIFY(rig.offered());
        for (int i = 0; i < 10 && rig.dialog.focusWidget() != rig.use(); ++i) QTest::keyClick(rig.dialog.focusWidget(), Qt::Key_Tab);
        QCOMPARE(rig.dialog.focusWidget(), static_cast<QWidget*>(rig.use()));
        QTest::keyClick(rig.dialog.focusWidget(), Qt::Key_Space);
        QVERIFY(rig.dialog.isConnected());
        QVERIFY(rig.commit->calls.contains("consent:claude-sonnet-a"));
    }

    void apiBoxMatchesTheRegister() {
        const QJsonObject e = entry("gui.api_route_consent");
        ai::apiroute::Preview p;
        p.model = "<model>";
        p.keyLabel = "<key label>";
        for (Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Escape}) {
            bool allowed = true;
            const BoxSeen seen = pressInBox(key, [&] { allowed = askApiConsentBox(p, "<song>"); });
            QVERIFY(seen.found);
            QVERIFY(!allowed);
            QCOMPARE(seen.text.simplified(), e["wording"].toString());
            QCOMPARE(seen.focus.toLower(), e["initial_focus"].toString());
            QCOMPARE(seen.standard.toLower(), e["initial_focus"].toString());
        }
    }

    void claudeCodeBoxMatchesTheRegister() {
        const QJsonObject e = entry("gui.claude_code_consent");
        QCOMPARE(e["initial_focus"].toString(), QString("deny"));
        QTemporaryDir tmp;
        qt::CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        auto s = route.state().settings;
        s.model = "<model>";
        const bool modelSet = route.setSettings(s).ok();  // a real id is needed where the placeholder is refused
        if (!modelSet) {
            s.model = "claude-opus-5-5";
            QVERIFY(route.setSettings(s).ok());
        }
        qt::CliProgram program;
        program.program = test::cli::fakeProgram();  // a marked stand-in, so MG_NO_LIVE_CALLS stays on; no send is started
        program.prefixArgs = {test::cli::fakeName()};
        program.cliVersion = "<version>";
        program.fake = true;
        program.environmentSource = test::cli::cleanEnvironment;
        program.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("rec.json").toStdString()},
                            {"FAKE_CLAUDE_FIXTURE", test::cli::fixture("success.jsonl").toStdString()},
                            {"FAKE_CLAUDE_USAGE_FIXTURE", test::cli::fixture("usage_ok.txt").toStdString()}};
        route.setProgram(program);
        auto prepared = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", ai::SongContent::noSong());
        QVERIFY2(prepared.ok(), prepared.ok() ? "" : prepared.error().message.c_str());
        for (Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Escape}) {
            CliSendPreviewDialog d(route, prepared.value());
            d.setSynchronous(true);
            QString answer;
            const BoxSeen seen = pressInBox(key, [&] { answer = d.pressSend(); });
            QVERIFY(seen.found);
            QCOMPARE(answer, QString("consent.required"));
            QCOMPARE(QString(seen.text).replace(modelSet ? "<model>" : "claude-opus-5-5", "<model>"), e["wording"].toString());
            QCOMPARE(seen.focus, QString("Do not allow"));
            QCOMPARE(seen.standard, QString("Do not allow"));
        }
        QVERIFY(!route.hasConsent("proj-1"));
        QCOMPARE(route.programStarts(), 0);
    }

    // The two factory approvals: not the default button, not focused by the window, not pressed by Enter.
    void factoryApprovalsAreNeverPressedByDefault() {
        const QJsonObject e = entry("gui.factory_approval");
        QCOMPARE(controlsOf(e, "allow"), QStringList({"factoryAskApprove", "factoryApprove"}));
        FactoryAskView ask(FactoryAskView::Env{});
        FactoryRunPage page({}, nullptr);
        const std::pair<QWidget*, const char*> windows[] = {{&ask, "factoryAskApprove"}, {&page, "factoryApprove"}};
        for (const auto& [w, name] : windows) {
            auto* approve = w->findChild<QPushButton*>(name);
            QVERIFY2(approve, name);
            approve->setEnabled(true);  // as after a plan
            QSignalSpy pressed(approve, &QPushButton::clicked);
            QVERIFY(shown(*w));
            QVERIFY(!approve->isDefault() && !approve->autoDefault() && !approve->hasFocus());
            if (w == &ask) QCOMPARE(focusName(ask), e["initial_focus"].toString());
            for (Qt::Key key : {Qt::Key_Return, Qt::Key_Enter})
                if (w->focusWidget()) QTest::keyClick(w->focusWidget(), key);
            if (w == &ask) QTest::keyClick(w->focusWidget(), Qt::Key_Space);  // the page begins with a file button
            QCOMPARE(pressed.count(), 0);
        }
    }
};

MG_QTEST_MAIN(test_mg1320_consent_windows, TestMg1320ConsentWindows)
#include "test_mg1320_consent_windows.moc"
