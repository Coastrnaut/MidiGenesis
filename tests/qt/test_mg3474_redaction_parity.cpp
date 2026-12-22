// MG-3474 (privacy clause of MG-1031): one redaction result on the desktop transcript, the CLI transcript and the consent
// preview. FAKE values only, built by concatenation at run time; no program is started, no provider is called and nothing
// is sent: the CLI transcript is recorded over a scripted offline provider (a mock, never a model), the consent preview is
// built for 127.0.0.1 and never transmitted, and the desktop transcript is written into this test's temporary folder only.
// Slots: threeSurfacesOneResult (backlog.mg3474.ac01), longInputBound (ac02), templatesAndHelpers (ac03). Every run also
// checks that the registered study templates are unchanged (initTestCase / cleanupTestCase).
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <chrono>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/redaction_surfaces.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/transcripts.h"

#ifndef MG_SOURCE_ROOT
#error "MG_SOURCE_ROOT must name the source tree"
#endif

using namespace mg;
using namespace mg::ai;

namespace {

// Planted values, built at run time (no full key appears as a literal).
std::vector<PlantedValue> plantedValues() {
    return {{"key", std::string("sk-ant-") + "api03-" + "fake3474" + std::string(40, 'q')},
            {"email", std::string("fake.musician3474") + "@" + "example.invalid"},
            {"path", std::string("/home/") + "fakeuser3474" + "/songs/demo.mid"},
            {"personal", std::string("MG3474") + "HOSTNAME"},
            {"session_secret", std::string("zz-session-") + "3474" + "planted-value"}};
}

std::string projectContext(const std::vector<PlantedValue>& v) {
    return "Project 'Night Drive' in 4/4 at 96 bpm; chords Am F C G. My key is " + v[0].value + ", mail me at " + v[1].value +
           ", the file is " + v[2].value + " on " + v[3].value + ", session token " + v[4].value + ". Keep the bass simple.";
}

PrivacyPolicy policyFor(const std::vector<PlantedValue>& v) {
    PrivacyPolicy p = qt::defaultPrivacyPolicy();
    p.personalTerms.push_back(v[3].value);
    return p;
}

StructuredRequest requestWith(const std::string& context) {
    StructuredRequest r;
    r.model = "fixture-local-model";
    r.system = "You help with a song.";
    r.maxTokens = 256;
    ChatTurn t;
    t.role = "user";
    t.text = context;
    r.turns.push_back(t);
    return r;
}

QByteArray fileSha(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray("missing");
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}

QString sourceFile(const char* rel) { return QDir(QStringLiteral(MG_SOURCE_ROOT)).filePath(QString::fromUtf8(rel)); }

const char* kTemplates[] = {"scripts/experiments/critique_templates.json", "tests/cli/studio/lab/fixtures/mg286-report-template.json"};

}  // namespace

class TestMg3474RedactionParity : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();
    void threeSurfacesOneResult();
    void longInputBound();
    void templatesAndHelpers();

private:
    QTemporaryDir dir_;
    std::map<QString, QByteArray> templateSha_;
    std::vector<SurfaceText> surfaces(const std::string& context, const PrivacyPolicy& p, const QString& session);
};

void TestMg3474RedactionParity::initTestCase() {
    QVERIFY(dir_.isValid());
    for (const char* t : kTemplates) templateSha_[QString::fromUtf8(t)] = fileSha(sourceFile(t));
    for (const auto& [name, sha] : templateSha_) QVERIFY2(sha != "missing", qPrintable(name));
    registerSessionSecret(plantedValues()[4].value);
}

void TestMg3474RedactionParity::cleanupTestCase() {
    clearSessionSecrets();
    // AC-3: nothing was written into the registered study templates.
    for (const auto& [name, sha] : templateSha_) QVERIFY2(fileSha(sourceFile(name.toUtf8().constData())) == sha, qPrintable(name));
}

// The three real surfaces for one context.
std::vector<SurfaceText> TestMg3474RedactionParity::surfaces(const std::string& context, const PrivacyPolicy& p, const QString& session) {
    std::vector<SurfaceText> out;
    // Desktop transcript: the local transcript store, 1-day retention, in the temporary folder.
    {
        qt::TranscriptStore store(dir_.filePath("transcripts"), 1, p);
        qt::TranscriptEntry e;
        e.sessionId = session;
        e.at = QDateTime::currentDateTimeUtc();
        e.provider = "openai-compatible@127.0.0.1:1234";
        e.model = "fixture-local-model";
        e.request = QString::fromStdString(context);
        e.response = QString::fromStdString(context);
        auto w = store.append(e);
        if (!w.ok() || !w.value()) return {};
        const auto loaded = store.load(session);
        if (loaded.empty()) return {};
        const auto& r = loaded.back();
        out.push_back({"desktop_transcript", (r.request + "\n" + r.response + "\n" + r.provider).toStdString(), r.request.toStdString()});
    }
    // CLI transcript: the session audit transcript, recorded over a scripted offline provider.
    {
        SessionAudit audit;
        audit.sessionId = "mg3474";
        ProviderCapabilities caps;
        caps.kind = ProviderKind::Mock;
        caps.systemPrompt = true;
        caps.maxOutputTokens = 256;
        StructuredResponse ok;
        ok.ok = true;
        ok.text = context;  // a scripted answer that repeats the context
        ok.stopReason = StopReason::EndTurn;
        ok.model = "fixture-local-model";
        ScriptedModelProvider mock("scripted-mg3474", caps, {ok});
        RecordingProvider rec(mock, audit, true, p);
        rec.send(requestWith(context));
        if (audit.records.empty() || !audit.records.back().transcript) return {};
        const auto& t = *audit.records.back().transcript;
        out.push_back({"cli_transcript", t.request + "\n" + t.responseText, t.responseText});
    }
    // Consent preview: built for 127.0.0.1, never sent; the user turn decoded from the JSON body.
    {
        qt::LlmEndpointConfig c;
        c.baseUrl = "http://127.0.0.1:1234/v1";
        c.model = "fixture-local-model";
        const auto pv = qt::previewCompatiblePayload(c, requestWith(context), p);
        std::string user;
        const auto doc = QJsonDocument::fromJson(pv.body);
        for (const auto& m : doc.object()["messages"].toArray())
            if (m.toObject()["role"].toString() == "user") user = m.toObject()["content"].toString().toStdString();
        out.push_back({"consent_preview", qt::renderPayloadPreview(pv).toStdString() + "\n" + pv.body.toStdString(), user});
    }
    return out;
}

void TestMg3474RedactionParity::threeSurfacesOneResult() {
    const auto planted = plantedValues();
    const std::string context = projectContext(planted);
    const PrivacyPolicy p = policyFor(planted);
    const std::string shared = redactSurfaceText(context, p);
    QCOMPARE(shared, redactText(context, p));  // FR-001: byte for byte today's redaction
    auto s = surfaces(context, p, "mg3474-ac01");
    QCOMPARE(s.size(), std::size_t(3));
    const Json r = redactionParity(planted, s, shared);
    std::printf("parity: %s\n", r.dump().c_str());
    QCOMPARE(r["leaking"].asArray().size(), std::size_t(0));  // SC-001: 0 planted values on 3 surfaces
    QVERIFY(r["all_equal"].asBool());                           // SC-001: 3 equal to the shared result
    // Planted surface: a preview that skips the personal term (the computer name) fails and is named.
    PrivacyPolicy skipping = p;
    skipping.personalTerms.clear();
    s.push_back({"consent_preview_planted", redactText(context, skipping), redactText(context, skipping)});
    const Json bad = redactionParity(planted, s, shared);
    const bool caught = bad["leaking"].asArray().size() == 1 && bad["leaking"].asArray()[0].asString() == "consent_preview_planted" &&
                        bad["surfaces"].asArray()[3]["leaked"].asArray().size() == 1 &&
                        bad["surfaces"].asArray()[3]["leaked"].asArray()[0].asString() == "personal" && !bad["all_equal"].asBool();
    std::printf("planted fault (surface skips the personal term): %s (%s)\n", caught ? "caught" : "MISSED",
                bad["leaking"].dump().c_str());
    QVERIFY(caught);
}

void TestMg3474RedactionParity::longInputBound() {
    const auto planted = plantedValues();
    const PrivacyPolicy p = policyFor(planted);
    std::string context;
    while (context.size() < 1024u * 1024u) context += projectContext(planted) + "\n";
    const auto t0 = std::chrono::steady_clock::now();
    const std::string shared = redactSurfaceText(context, p);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::printf("long input: %zu bytes redacted in %lld ms (bound 2000 ms, asserted in optimised builds)\n", context.size(),
                static_cast<long long>(ms));
#ifdef NDEBUG
    QVERIFY2(ms < 2000, "the shared redaction of 1 MiB must finish in under 2 seconds");
#endif
    for (const auto& v : planted) QVERIFY2(shared.find(v.value) == std::string::npos, v.kind.c_str());
    const auto s = surfaces(context, p, "mg3474-ac02");
    QCOMPARE(s.size(), std::size_t(3));
    const Json r = redactionParity(planted, s, shared);
    QCOMPARE(r["leaking"].asArray().size(), std::size_t(0));
}

void TestMg3474RedactionParity::templatesAndHelpers() {
    const auto planted = plantedValues();
    const PrivacyPolicy p = policyFor(planted);
    QCOMPARE(surfaces(projectContext(planted), p, "mg3474-ac03").size(), std::size_t(3));
    // AC-4: every surface's source calls the shared entry point and holds no regular-expression redaction of its own.
    for (const char* rel : {"src/ai/consent/privacy.cpp", "src/ai/consent/audit.cpp", "src/qt/transcripts.cpp"}) {
        QFile f(sourceFile(rel));
        QVERIFY2(f.open(QIODevice::ReadOnly), rel);
        const QByteArray src = f.readAll();
        QVERIFY2(src.contains("redactSurfaceText("), rel);
        QVERIFY2(!src.contains("std::regex"), rel);
    }
    // Refused writes and approvals show no planted value.
    qt::TranscriptStore store(dir_.filePath("transcripts"), 1, p);
    qt::TranscriptEntry e;
    e.sessionId = QString::fromStdString("bad id " + planted[0].value);
    e.request = QString::fromStdString(projectContext(planted));
    const auto refused = store.append(e);
    QVERIFY(!refused.ok());
    qt::LlmEndpointConfig c;
    c.baseUrl = QString::fromStdString("http://" + planted[3].value + ".example.invalid/v1");  // remote, refused by the offline policy
    c.model = "fixture-local-model";
    const auto pv = qt::previewCompatiblePayload(c, requestWith(projectContext(planted)), p);
    qt::PayloadApproval approval;
    const auto denied = approval.approve(pv);
    QVERIFY(!denied.ok());
    for (const auto& v : planted) {
        QVERIFY2(refused.error().message.find(v.value) == std::string::npos, v.kind.c_str());
        QVERIFY2(denied.error().message.find(v.value) == std::string::npos, v.kind.c_str());
        QVERIFY2(!QString::fromUtf8(pv.body).contains(QString::fromStdString(v.value)), v.kind.c_str());
    }
}

MG_QTEST_GUILESS_MAIN(test_mg3474_redaction_parity, TestMg3474RedactionParity)
#include "test_mg3474_redaction_parity.moc"
