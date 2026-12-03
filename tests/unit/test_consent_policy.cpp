// MG-486 consent policy: the single Qt-free rule that decides whether a provider needs the user's consent. Claude
// always does, an OpenAI-compatible endpoint on another computer always does, a loopback endpoint does only under the
// explicit "require" loopback policy (MG-171's exemption is the default), and no action (status check, model list) is
// ever exempt.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"

using namespace mg::ai;

class ConsentPolicyTest : public QObject {
    Q_OBJECT
private slots:
    void defaultIsExempt() {
        ConsentPolicy p;
        QCOMPARE(int(p.loopback), int(LoopbackConsent::Exempt));
    }

    void ruleTable() {
        const ConsentPolicy exempt{LoopbackConsent::Exempt};
        const ConsentPolicy require{LoopbackConsent::Require};
        for (auto a : {ProviderAction::Generate, ProviderAction::StatusCheck, ProviderAction::ModelList}) {
            for (const auto& p : {exempt, require}) {
                QVERIFY(consentRequired(ProviderKind::Claude, true, p, a));
                QVERIFY(consentRequired(ProviderKind::Claude, false, p, a));  // Claude always, whatever the host
                QVERIFY(consentRequired(ProviderKind::LocalCompatible, true, p, a));
                QVERIFY(!consentRequired(ProviderKind::Offline, true, p, a));
                QVERIFY(!consentRequired(ProviderKind::Mock, true, p, a));
            }
            QVERIFY(!consentRequired(ProviderKind::LocalCompatible, false, exempt, a));
            QVERIFY(consentRequired(ProviderKind::LocalCompatible, false, require, a));
        }
    }

    void actionNeverExempts() {
        for (auto kind : {ProviderKind::Offline, ProviderKind::LocalCompatible, ProviderKind::Claude, ProviderKind::Mock})
            for (bool remote : {false, true})
                for (auto lb : {LoopbackConsent::Exempt, LoopbackConsent::Require}) {
                    const ConsentPolicy p{lb};
                    const bool g = consentRequired(kind, remote, p, ProviderAction::Generate);
                    QCOMPARE(consentRequired(kind, remote, p, ProviderAction::StatusCheck), g);
                    QCOMPARE(consentRequired(kind, remote, p, ProviderAction::ModelList), g);
                }
    }

    void applyOnlyStrengthens() {
        const ConsentPolicy require{LoopbackConsent::Require};
        QVERIFY(applyConsentPolicy(localCompatibleCapabilities(false), require).requiresConsent);
        QVERIFY(!applyConsentPolicy(localCompatibleCapabilities(false), ConsentPolicy{}).requiresConsent);
        // A provider that already requires consent keeps requiring it under the most permissive policy.
        ProviderCapabilities strict = offlineCapabilities();
        strict.requiresConsent = true;
        QVERIFY(applyConsentPolicy(strict, ConsentPolicy{}).requiresConsent);
        QVERIFY(applyConsentPolicy(claudeCapabilities(), ConsentPolicy{}).requiresConsent);
    }

    void namesAndFailClosedParsing() {
        QCOMPARE(QString::fromStdString(loopbackConsentName(LoopbackConsent::Exempt)), QString("exempt"));
        QCOMPARE(QString::fromStdString(loopbackConsentName(LoopbackConsent::Require)), QString("require"));
        QCOMPARE(int(parseLoopbackConsent("exempt")), int(LoopbackConsent::Exempt));
        QCOMPARE(int(parseLoopbackConsent("require")), int(LoopbackConsent::Require));
        for (const char* bad : {"", "Exempt", "EXEMPT", "no", "1", "exempt ", "off"})
            QCOMPARE(int(parseLoopbackConsent(bad)), int(LoopbackConsent::Require));
        QCOMPARE(QString::fromStdString(providerActionName(ProviderAction::Generate)), QString("generate"));
        QCOMPARE(QString::fromStdString(providerActionName(ProviderAction::StatusCheck)), QString("status_check"));
        QCOMPARE(QString::fromStdString(providerActionName(ProviderAction::ModelList)), QString("model_list"));
    }
};

MG_QTEST_GUILESS_MAIN(test_consent_policy, ConsentPolicyTest)
#include "test_consent_policy.moc"
