// Local server prompt log notice in the user-facing Qt texts (research finding arXiv 2609.18526: LM Studio may keep
// its own plaintext prompt log). The consent text for the local server (LM Studio) states that LM Studio may keep its
// own prompt log and that MidiGenesis's deletion and transcript settings do not cover it, with the probed
// logSensitiveData state; Claude's consent text has no such note; detection results carry the notice; the privacy
// summary input carries the probed state. The server settings file comes from synthetic fixtures through the
// MIDIGENESIS_LMSTUDIO_SERVER_CONFIG override; under CTest nothing below the real profile folder is read. No network.
#include "mg_test_main.h"
#include <QFileInfo>
#include <QtTest>

#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/lmstudio_log.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::qt;

namespace {
const QString kNotice = QStringLiteral("LM Studio may keep its own log of your prompts and replies");
const QString kNotCovered = QStringLiteral("MidiGenesis's transcript, redaction and deletion settings do not cover that log");

QString fixture(const char* name) { return QStringLiteral(MG_FIXTURE_DIR "/lmstudio/") + QLatin1String(name); }

ProviderSettings localSettings() {
    ProviderSettings p;
    p.provider = ProviderChoice::LocalCompatible;
    p.localEndpoint = QStringLiteral("http://127.0.0.1:1234/v1");
    p.localModel = QStringLiteral("qwen/qwen3.8-27b");
    return p;
}

struct EnvGuard {
    QByteArray old;
    bool had;
    EnvGuard() : old(qgetenv(kLmStudioServerConfigEnv)), had(qEnvironmentVariableIsSet(kLmStudioServerConfigEnv)) {}
    ~EnvGuard() {
        if (had) qputenv(kLmStudioServerConfigEnv, old);
        else qunsetenv(kLmStudioServerConfigEnv);
    }
};
}  // namespace

class TestLmStudioLogNotice : public QObject {
    Q_OBJECT
private slots:
    void consentTextCarriesNotice();
    void probedStateFollowsFixture();
    void missingOrBrokenIsUnknown();
    void testRunReadsNoRealProfile();
    void detectionAndSummaryCarryNotice();
};

void TestLmStudioLogNotice::consentTextCarriesNotice() {
    EnvGuard g;
    qputenv(kLmStudioServerConfigEnv, fixture("http-server-config-on.json").toUtf8());
    const auto cr = consentRequestFor(localSettings());
    const QString text = describeConsentRequest(cr);
    QVERIFY2(text.contains(QStringLiteral("Local server log: ") + kNotice), qPrintable(text));
    QVERIFY2(text.contains(kNotCovered), qPrintable(text));
    // The note is not part of the consent identity: grants stay per destination and model.
    QVERIFY(!consentKey(cr).contains(QStringLiteral("logSensitiveData")));
    // Claude: no local server log note.
    ProviderSettings claude;
    claude.provider = ProviderChoice::Claude;
    claude.claudeModel = QStringLiteral("user-model");
    const auto cc = consentRequestFor(claude);
    QVERIFY(cc.localServerLogNote.isEmpty());
    QVERIFY(!describeConsentRequest(cc).contains(QStringLiteral("logSensitiveData")));
}

void TestLmStudioLogNotice::probedStateFollowsFixture() {
    EnvGuard g;
    const QString on = fixture("http-server-config-on.json");
    const QFileInfo before(on);
    const auto mtime = before.lastModified();
    const auto size = before.size();
    qputenv(kLmStudioServerConfigEnv, on.toUtf8());
    QCOMPARE(int(probeLmStudioPromptLogSetting().setting), int(mg::ai::PromptLogSetting::On));
    QVERIFY(consentRequestFor(localSettings()).localServerLogNote.contains(QStringLiteral("logSensitiveData on")));
    QFileInfo after(on);
    QCOMPARE(after.lastModified(), mtime);
    QCOMPARE(after.size(), size);
    qputenv(kLmStudioServerConfigEnv, fixture("http-server-config-off.json").toUtf8());
    QCOMPARE(int(probeLmStudioPromptLogSetting().setting), int(mg::ai::PromptLogSetting::Off));
    QVERIFY(localServerLogNoticeText().contains(QStringLiteral("logSensitiveData off")));
}

void TestLmStudioLogNotice::missingOrBrokenIsUnknown() {
    EnvGuard g;
    for (const char* name : {"no-such-file.json", "http-server-config-broken.json", "http-server-config-nofield.json"}) {
        qputenv(kLmStudioServerConfigEnv, fixture(name).toUtf8());
        QCOMPARE(int(probeLmStudioPromptLogSetting().setting), int(mg::ai::PromptLogSetting::Unknown));
        const QString note = consentRequestFor(localSettings()).localServerLogNote;
        QVERIFY2(note.contains(kNotice) && note.contains(QStringLiteral("unknown")), qPrintable(note));
    }
    QVERIFY(!QFileInfo::exists(fixture("no-such-file.json")));
    // Set but empty: probe nothing.
    qputenv(kLmStudioServerConfigEnv, QByteArray());
    QVERIFY(lmStudioServerConfigPaths().empty());
    QCOMPARE(int(probeLmStudioPromptLogSetting().setting), int(mg::ai::PromptLogSetting::Unknown));
}

void TestLmStudioLogNotice::testRunReadsNoRealProfile() {
    EnvGuard g;
    qunsetenv(kLmStudioServerConfigEnv);
    const QByteArray prefs = qgetenv("MIDIGENESIS_TEST_SYSTEM_PREFS");
    const bool hadPrefs = qEnvironmentVariableIsSet("MIDIGENESIS_TEST_SYSTEM_PREFS");
    qputenv("MIDIGENESIS_TEST_SYSTEM_PREFS", "neutral");
    QVERIFY(lmStudioServerConfigPaths().empty());
    if (hadPrefs) qputenv("MIDIGENESIS_TEST_SYSTEM_PREFS", prefs);
    else qunsetenv("MIDIGENESIS_TEST_SYSTEM_PREFS");
}

void TestLmStudioLogNotice::detectionAndSummaryCarryNotice() {
    EnvGuard g;
    QVERIFY(detectStateText(DetectState::Found).contains(kNotice));
    QVERIFY(detectStateText(DetectState::SeveralModels).contains(kNotice));
    QVERIFY(!detectStateText(DetectState::NoServer).contains(kNotice));
    qputenv(kLmStudioServerConfigEnv, fixture("http-server-config-on.json").toUtf8());
    const auto in = privacyInputFor(localSettings(), mg::ai::PrivacyPolicy{});
    QCOMPARE(int(in.localServerLog), int(mg::ai::PromptLogSetting::On));
}

MG_QTEST_GUILESS_MAIN(test_lmstudio_log_notice, TestLmStudioLogNotice)
#include "test_lmstudio_log_notice.moc"
