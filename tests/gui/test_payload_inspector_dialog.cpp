// MG-487 payload inspector (offscreen). The dialog shows the actual minimized wire payload (masked credentials, digest,
// destination, retention) with keyboard-reachable, named controls; sharing toggles re-render the payload live; the
// provider studio's opt-in "Show the payload before sending" routes its check through the inspector: cancel sends
// nothing, send transmits exactly the shown bytes. Only a 127.0.0.1 mock is contacted; fake keys only.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "mainwindow.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/payload.h"
#include "payload_inspector.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
const char* kToken = "local-token-fake-inspector-0001";

void writeApprovedLlmManifest(const QString& dir) {
    QDir().mkpath(dir);
    QFile f(dir + "/local_llm.json");
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"schema":"midigenesis.model-manifest","version":1,"entries":[{"name":"Local LLM endpoint","kind":"local-llm-endpoint",)"
            R"("approval":{"status":"approved","approver":"test-owner","evidence":"test fixture","reason":"test"}}]})");
}
MainWindow::Options opts(QTemporaryDir& d) {
    writeApprovedLlmManifest(d.filePath("manifests"));
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = d.filePath("manifests");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QByteArray localReply() {
    return R"({"id":"c","object":"chat.completion","model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"OK"},"finish_reason":"stop"}],"usage":{"prompt_tokens":3,"completion_tokens":1,"total_tokens":4}})";
}
// A song whose title is visible only when the musician shares it.
Composition song() {
    Composition c;
    c.title = "Secret Album Track";
    Track t;
    t.id = 1;
    t.name = "Lead Synth";
    t.role = TrackRole::Lead;
    t.notes.push_back(Note{1, 0, 480, 60, 90});
    c.tracks.push_back(t);
    return c;
}
qt::PayloadPreview previewFor(bool title, bool trackNames, const MockHttpServer& srv) {
    qt::LlmEndpointConfig cfg;
    cfg.baseUrl = srv.url();
    cfg.model = "test-model";
    cfg.network.mode = qt::NetworkMode::LocalOnly;
    cfg.apiToken = [] { return std::optional<QString>(QString(kToken)); };
    ai::PrivacyPolicy p;
    p.shareTitle = title;
    p.shareTrackNames = trackNames;
    ai::StructuredRequest req;
    req.turns = {{"user", "Continue this song: " + ai::minimalScoreContext(song(), p), {}, {}}};
    return qt::previewCompatiblePayload(cfg, req, p);
}
}  // namespace

class TestPayloadInspectorDialog : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void dialogShowsPayloadWithNamedControlsAndNoSecrets() {
        MockHttpServer srv;
        PayloadInspectorDialog dlg;
        dlg.setRenderer([&srv](bool t, bool n) { return previewFor(t, n, srv); });
        dlg.setSharing(false, false);
        auto* text = dlg.findChild<QPlainTextEdit*>("payloadInspectorText");
        QVERIFY(text);
        QVERIFY(text->isReadOnly());
        const QString shown = text->toPlainText();
        QVERIFY(shown.contains("this computer"));
        QVERIFY(shown.contains("[REDACTED]"));
        QVERIFY(!shown.contains(kToken));
        QVERIFY(!shown.contains("Secret Album Track"));  // title not shared by default
        QVERIFY(shown.contains(previewFor(false, false, srv).bodySha256));
        for (const char* name : {"payloadInspectorText", "payloadShareTitle", "payloadShareTrackNames", "payloadSend", "payloadCancel"}) {
            auto* w = dlg.findChild<QWidget*>(name);
            QVERIFY2(w, name);
            QVERIFY2(!w->accessibleName().isEmpty(), name);
            QVERIFY2(w->focusPolicy() != Qt::NoFocus, name);  // keyboard reachable
        }
        QCOMPARE(srv.connections, 0);  // previews never contact anything
    }

    void togglesReRenderTheActualPayload() {
        MockHttpServer srv;
        PayloadInspectorDialog dlg;
        int renders = 0;
        dlg.setRenderer([&](bool t, bool n) {
            ++renders;
            return previewFor(t, n, srv);
        });
        dlg.setSharing(false, false);
        const int before = renders;
        dlg.findChild<QCheckBox*>("payloadShareTitle")->setChecked(true);
        QVERIFY(renders > before);
        QVERIFY(dlg.previewText().contains("Secret Album Track"));
        QCOMPARE(dlg.preview().bodySha256, previewFor(true, false, srv).bodySha256);
        QVERIFY(dlg.shareTitle());
        dlg.findChild<QCheckBox*>("payloadShareTitle")->setChecked(false);
        QVERIFY(!dlg.previewText().contains("Secret Album Track"));
        dlg.findChild<QCheckBox*>("payloadShareTrackNames")->setChecked(true);
        QVERIFY(dlg.previewText().contains("Lead Synth"));
    }

    void studioInspectorCancelSendsNothingSendTransmitsShownBytes() {
        QTemporaryDir d;
        MockHttpServer srv;
        srv.body = localReply();
        {
            MainWindow w(opts(d));
            w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
            w.models()->setProvider(qt::ProviderChoice::LocalCompatible);
            QVERIFY(w.models()->setProviderModel("test-model"));
            w.models()->setProviderEndpoint(QString("http://127.0.0.1:%1/v1").arg(srv.port()));
            auto* ps = w.providerStudio();
            ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
            ps->setMode(ProviderStudio::Mode::Local);
            QVERIFY(!ps->prefs().inspectPayload);  // off by default
            ps->setInspectPayload(true);
            QVERIFY(ps->findChild<QCheckBox*>("providerStudioInspectPayload")->isChecked());
            qt::PayloadPreview shown;
            int calls = 0;
            ps->setPayloadInspector([&](const ProviderStudio::PayloadRenderer& render, bool title, bool tracks) {
                ++calls;
                shown = render(title, tracks);
                return ProviderStudio::InspectorDecision{false, title, tracks};  // cancel
            });
            QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::PayloadDeclined);
            QCOMPARE(calls, 1);
            QCOMPARE(srv.connections, 0);
            QVERIFY(!shown.body.isEmpty());
            ps->setPayloadInspector([&](const ProviderStudio::PayloadRenderer& render, bool title, bool tracks) {
                ++calls;
                shown = render(title, tracks);
                return ProviderStudio::InspectorDecision{true, title, tracks};  // send
            });
            QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::Done);
            QCOMPARE(srv.connections, 1);
            QCOMPARE(srv.lastBody(), shown.body);
        }
        MainWindow again(opts(d));  // the opt-in is persisted
        QVERIFY(again.providerStudio()->prefs().inspectPayload);
    }
};

MG_QTEST_MAIN(test_payload_inspector_dialog, TestPayloadInspectorDialog)
#include "test_payload_inspector_dialog.moc"
