// MG-483 provider profile IDs (Qt-free contract in mg_core): canonical origins, opaque deterministic IDs, refusal of
// secrets/e-mails/paths, JSON round trip, references and actionable missing-profile resolution. Fake keys contain FAKE.
#include "mg_test_main.h"
#include <QtTest>
#include <string>

#include "midigenesis/ai/provider_profile.h"

using namespace mg;
using namespace mg::ai;

namespace {
ProfileCapabilities claudeCaps() {
    ProfileCapabilities c;
    c.remote = true;
    c.toolUse = true;
    c.structuredOutput = true;
    c.maxOutputTokens = 1024;
    return c;
}
bool isHex(const std::string& s) {
    for (char ch : s)
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
    return true;
}
QString code(const Error& e) { return QString::fromStdString(e.code); }
}  // namespace

class ProviderProfileTest : public QObject {
    Q_OBJECT
private slots:
    void canonicalOrigins() {
        QCOMPARE(QString::fromStdString(canonicalOrigin("HTTPS://API.Anthropic.com").value()), QString("https://api.anthropic.com"));
        QCOMPARE(QString::fromStdString(canonicalOrigin("https://api.anthropic.com:443/v1/messages").value()), QString("https://api.anthropic.com"));
        QCOMPARE(QString::fromStdString(canonicalOrigin("http://127.0.0.1:1234/v1").value()), QString("http://127.0.0.1:1234"));
        QCOMPARE(QString::fromStdString(canonicalOrigin("http://localhost:80/").value()), QString("http://localhost"));
        QCOMPARE(QString::fromStdString(canonicalOrigin("http://[::1]:1234/v1").value()), QString("http://[::1]:1234"));
        QCOMPARE(code(canonicalOrigin("https://user:pw@example.com").error()), QString("profile.origin_userinfo"));
        QCOMPARE(code(canonicalOrigin("https://example.com/v1?key=x").error()), QString("profile.origin_query"));
        QCOMPARE(code(canonicalOrigin("https://example.com/#frag").error()), QString("profile.origin_query"));
        QCOMPARE(code(canonicalOrigin("ftp://example.com").error()), QString("profile.origin_scheme"));
        QCOMPARE(code(canonicalOrigin("https://").error()), QString("profile.origin_host"));
        QCOMPARE(code(canonicalOrigin("https://example.com:99999").error()), QString("profile.origin_port"));
    }

    void idsAreOpaqueAndDeterministic() {
        const auto a = deriveProfileId(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5");
        QCOMPARE(int(a.size()), 3 + 16);
        QVERIFY(a.rfind("pp_", 0) == 0);
        QVERIFY(isHex(a.substr(3)));
        QCOMPARE(a, deriveProfileId(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5"));
        QVERIFY(a != deriveProfileId(ProviderKind::Claude, "https://api.anthropic.com", "claude-sonnet-5-5"));
        QVERIFY(a != deriveProfileId(ProviderKind::LocalCompatible, "https://api.anthropic.com", "claude-opus-5-5"));
        QVERIFY(a.find("opus") == std::string::npos);
        // Two spellings of the same endpoint give the same profile.
        auto p1 = makeProviderProfile(ProviderKind::Claude, "https://API.anthropic.com:443/v1", "claude-opus-5-5", claudeCaps());
        auto p2 = makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5", claudeCaps());
        QVERIFY(p1.ok() && p2.ok());
        QCOMPARE(p1.value().id, p2.value().id);
        QCOMPARE(p1.value().id, a);
    }

    void localQwenModelIdIsAccepted() {
        auto p = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", ProfileCapabilities{}, "LM Studio");
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        QCOMPARE(QString::fromStdString(p.value().origin), QString("http://127.0.0.1:1234"));
        QCOMPARE(QString::fromStdString(p.value().label), QString("LM Studio"));
    }

    void secretsEmailsAndPathsAreRefused() {
        const std::string key = "sk-ant-api03-FAKEFAKEFAKE-zzzzzzzzzzzzzzzzzzzz-QZ99";
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", key, claudeCaps()).error()), QString("profile.secret"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m1", claudeCaps(), "key " + key).error()),
                 QString("profile.secret"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m1", claudeCaps(), "owner " + std::string("person") + "@" + "example.invalid").error()),
                 QString("profile.secret"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m1", claudeCaps(), "C:\\Users\\someone\\keys.txt").error()),
                 QString("profile.secret"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "/models/q.gguf", ProfileCapabilities{}).error()),
                 QString("profile.secret"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "", claudeCaps()).error()), QString("profile.model"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "bad model", claudeCaps()).error()), QString("profile.model"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m1", claudeCaps(), std::string(81, 'a')).error()),
                 QString("profile.label"));
        QCOMPARE(code(makeProviderProfile(ProviderKind::Mock, "https://example.com", "m1", claudeCaps()).error()), QString("profile.kind"));
    }

    void jsonRoundTripAndNoSecrets() {
        auto p = makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5", claudeCaps(), "Claude main").value();
        const Json j = profileToJson(p);
        const std::string text = j.dump();
        QVERIFY(text.find("sk-") == std::string::npos);
        QVERIFY(text.find('@') == std::string::npos);
        auto back = profileFromJson(j);
        QVERIFY(back.ok());
        QCOMPARE(back.value().id, p.id);
        QCOMPARE(back.value().model, p.model);
        QCOMPARE(back.value().caps.maxOutputTokens, 1024);
        QVERIFY(back.value().caps.toolUse);
        // A secret-like field name is refused even when its value looks harmless.
        Json bad = j;
        bad.mutObject()["apiKey"] = Json("nothing");
        QCOMPARE(code(profileFromJson(bad).error()), QString("profile.secret_field"));
        // A tampered id is refused.
        Json tampered = j;
        tampered.mutObject()["model"] = Json("claude-haiku-5-5");
        QCOMPARE(code(profileFromJson(tampered).error()), QString("profile.id"));
        // Unknown harmless fields are ignored.
        Json extra = j;
        extra.mutObject()["note"] = Json("x");
        QVERIFY(profileFromJson(extra).ok());
    }

    void referencesRoundTripAndValidate() {
        auto p = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", ProfileCapabilities{}).value();
        const auto r = referenceTo(p);
        auto back = referencesFromJson(referencesToJson({r, referenceTo(offlineProviderProfile())}));
        QVERIFY(back.ok());
        QCOMPARE(back.value().size(), std::size_t(2));
        QCOMPARE(back.value()[0].id, p.id);
        Json bad = referenceToJson(r);
        bad.mutObject()["id"] = Json("pp_zzzz");
        QCOMPARE(code(referenceFromJson(bad).error()), QString("profile.id"));
    }

    void registryLimitsAndOffline() {
        ProviderProfileRegistry reg;
        QVERIFY(reg.find(offlineProviderProfile().id) != nullptr);
        QVERIFY(!reg.remove(offlineProviderProfile().id));
        for (int i = 0; i < int(kMaxProviderProfiles) - 1; ++i)
            QVERIFY(reg.add(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m" + std::to_string(i), claudeCaps()).value()).ok());
        auto over = reg.add(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "one-more", claudeCaps()).value());
        QVERIFY(!over.ok());
        QCOMPARE(code(over.error()), QString("profile.too_many"));
        // Replacing an existing id does not count against the limit.
        QVERIFY(reg.add(makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "m0", claudeCaps(), "renamed").value()).ok());
        auto round = ProviderProfileRegistry::fromJson(reg.toJson());
        QVERIFY(round.ok());
        QCOMPARE(round.value().all().size(), reg.all().size());
    }

    void missingProfilesAreActionable() {
        ProviderProfileRegistry reg;
        auto a = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "qwen/qwen3.8-27b", ProfileCapabilities{}).value();
        auto b = makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5", claudeCaps()).value();
        QVERIFY(reg.add(a).ok());
        const auto res = resolveReferences({referenceTo(a), referenceTo(b), referenceTo(offlineProviderProfile())}, reg);
        QVERIFY(!res.ok());
        QCOMPARE(res.resolved.size(), std::size_t(2));
        QCOMPARE(res.missing.size(), std::size_t(1));
        const QString msg = QString::fromStdString(res.missing[0].message);
        QVERIFY2(msg.contains(QString::fromStdString(b.id)), qPrintable(msg));
        QVERIFY(msg.contains("claude"));
        QVERIFY(msg.contains("https://api.anthropic.com"));
        QVERIFY(msg.contains("claude-opus-5-5"));
        QVERIFY(msg.contains("Provider studio"));
        QVERIFY(msg.contains("offline"));
        for (const auto& r : res.resolved) QVERIFY(r.id != b.id);  // never substituted
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_profile, ProviderProfileTest)
#include "test_provider_profile.moc"
