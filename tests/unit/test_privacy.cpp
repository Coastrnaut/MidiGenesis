// MG-179 privacy (core, Qt-free library code; QtTest only as the harness): redaction, minimal score context,
// request sanitising, the redaction wrapper and retention disclosures. All private strings are synthetic fixtures.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/privacy.h"

using namespace mg;
using namespace mg::ai;

namespace {
PrivacyPolicy policy() {
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra", "STUDIO-PC-7", "al"};  // "al" is too short and must be ignored
    p.secrets = {"listed-secret-value-123"};
    return p;
}

Composition privateScore() {
    Composition c;
    c.title = "Alexandra private demo";
    c.metadata["source"] = R"(C:\)" R"(Users\alexandra\Music\demo.mid)";
    c.metadata["author"] = "alexandra@example.com";
    c.key.tonic = 2;
    c.key.scale = "minor";
    Section s;
    s.label = "intro";
    s.type = "intro";
    s.startBar = 0;
    s.bars = 4;
    s.energy = 0.3;
    c.sections.push_back(s);
    Track t;
    t.name = "Alexandra lead from D:/projects/song.mid";
    t.role = TrackRole::Lead;
    t.notes = {Note{0, 480, 62, 90}, Note{480, 480, 69, 90}};
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestPrivacy : public QObject {
    Q_OBJECT
private slots:
    void redactsPathsInManyForms();
    void redactsEmailsSecretsAndPersonalTerms();
    void musicalSlashesAreNotPaths();
    void redactionIsIdempotent();
    void minimalContextWithholdsTitleNamesAndMetadata();
    void titleCanBeSharedButStaysScrubbed();
    void contextIsCapped();
    void sanitizeRequestCoversAllText();
    void filteredProviderSendsOnlyRedactedText();
    void retentionDisclosures();
    void criticSummaryWithholdsTitleAndTrackNames();
};

void TestPrivacy::criticSummaryWithholdsTitleAndTrackNames() {
    const auto s = summarizeForCritic(privateScore());
    QVERIFY2(s.find("Alexandra") == std::string::npos && s.find("projects") == std::string::npos, s.c_str());
    QVERIFY(s.find("(title withheld)") != std::string::npos);
    QVERIFY(s.find("lead 1 [lead]") != std::string::npos);
    QVERIFY(s.find("density/section") != std::string::npos);  // the critic's musical detail is kept
}

void TestPrivacy::redactsPathsInManyForms() {
    RedactionReport r;
    const std::string in =
        R"(open C:\)" R"(Users\x\Music\a.mid and C:/)" R"(Users/x/b.mid and \\server\share\c.mid and /)" R"(home/x/d.mid and /Users/x/e.mid and ~/f.mid and file:///C:/g.mid)";
    const auto out = redactText(in, policy(), &r);
    for (const char* bad : {"Users", "server", "home", ".mid", "file:"}) QVERIFY2(out.find(bad) == std::string::npos, out.c_str());
    QCOMPARE(r.paths, 7);
}

void TestPrivacy::redactsEmailsSecretsAndPersonalTerms() {
    RedactionReport r;
    const auto out = redactText("mail alexandra@example.com key sk-ant-api03-abcdefghijklmnop Bearer abcdefghijklmnop123 "
                                "x-api-key: zzzzzzzzzzzz9999 listed-secret-value-123 by ALEXANDRA on studio-pc-7 with al",
                                policy(), &r);
    QVERIFY2(out.find("example.com") == std::string::npos, out.c_str());
    QVERIFY(out.find("sk-ant") == std::string::npos);
    QVERIFY(out.find("abcdefghijklmnop123") == std::string::npos);
    QVERIFY(out.find("zzzzzzzzzzzz9999") == std::string::npos);
    QVERIFY(out.find("listed-secret") == std::string::npos);
    QVERIFY(QString::fromStdString(out).indexOf("alexandra", 0, Qt::CaseInsensitive) < 0);
    QVERIFY(QString::fromStdString(out).indexOf("studio-pc-7", 0, Qt::CaseInsensitive) < 0);
    QVERIFY(out.find(" al") != std::string::npos);  // short term ignored
    QCOMPARE(r.emails, 1);
    QCOMPARE(r.secrets, 4);
    QCOMPARE(r.personal, 2);
    QVERIFY(out.find("[email]") != std::string::npos && out.find("[secret]") != std::string::npos && out.find("[personal]") != std::string::npos);
}

void TestPrivacy::musicalSlashesAreNotPaths() {
    const std::string music = "chords: i VI III VII, C/G then V/V in 4/4 and 6/8, D/F# bass";
    RedactionReport r;
    QCOMPARE(redactText(music, policy(), &r), music);
    QCOMPARE(r.total(), 0);
}

void TestPrivacy::redactionIsIdempotent() {
    const std::string in = R"(C:\)" R"(Users\x\a.mid alexandra@example.com sk-ant-api03-abcdefghijklmnop Alexandra)";
    const auto once = redactText(in, policy());
    RedactionReport r;
    QCOMPARE(redactText(once, policy(), &r), once);
    QCOMPARE(r.total(), 0);
}

void TestPrivacy::minimalContextWithholdsTitleNamesAndMetadata() {
    RedactionReport r;
    const auto ctx = minimalScoreContext(privateScore(), policy(), &r);
    for (const char* bad : {"Alexandra", "alexandra", "demo", "Users", "example.com", "projects", "song.mid"})
        QVERIFY2(ctx.find(bad) == std::string::npos, (std::string(bad) + " in " + ctx).c_str());
    QVERIFY2(ctx.find("tempo: 120") != std::string::npos, ctx.c_str());
    QVERIFY(ctx.find("key: D minor") != std::string::npos);
    QVERIFY(ctx.find("intro") != std::string::npos);
    QVERIFY(ctx.find("lead 1 [lead]") != std::string::npos);
    QVERIFY(ctx.find("(title withheld)") != std::string::npos);
    QVERIFY(!r.truncated);
}

void TestPrivacy::titleCanBeSharedButStaysScrubbed() {
    auto p = policy();
    p.shareTitle = true;
    p.shareTrackNames = true;
    auto c = privateScore();
    c.title = "Night drive from C:/" "Users/x/a.mid";
    const auto ctx = minimalScoreContext(c, p);
    QVERIFY(ctx.find("Night drive") != std::string::npos);
    QVERIFY(ctx.find("Users") == std::string::npos);
    QVERIFY(ctx.find("[personal] lead") != std::string::npos);  // shared track name, personal term scrubbed
}

void TestPrivacy::contextIsCapped() {
    auto p = policy();
    p.maxContextChars = 500;
    auto c = privateScore();
    for (int i = 0; i < 200; ++i) {
        Section s;
        s.label = "part";
        s.type = "verse";
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    RedactionReport r;
    const auto ctx = minimalScoreContext(c, p, &r);
    QVERIFY(ctx.size() <= 500);
    QVERIFY(r.truncated);
    QVERIFY(ctx.find("[truncated]") != std::string::npos);
}

void TestPrivacy::sanitizeRequestCoversAllText() {
    StructuredRequest req;
    req.system = "system from C:/" "Users/x/sys.txt";
    req.turns = {{"user", "make it like alexandra@example.com said"}, {"assistant", "ok Alexandra"}};
    req.tools = {{"set_tempo", "tempo tool, docs at /" "home/x/doc.txt", Json::parse(R"({"type":"object"})").value(), true}};
    req.maxTokens = 32;
    auto p = policy();
    p.maxTurnChars = 20;  // "make it like [email] said" (25 chars) must be cut
    RedactionReport r;
    const auto s = sanitizeRequest(req, p, &r);
    QVERIFY(s.system.find("Users") == std::string::npos);
    QVERIFY(s.turns[0].text.find("example.com") == std::string::npos);
    QVERIFY(s.turns[1].text.find("Alexandra") == std::string::npos);
    QVERIFY(s.tools[0].description.find("/home") == std::string::npos);
    QCOMPARE(s.tools[0].name, std::string("set_tempo"));
    QVERIFY(s.turns[0].text.size() <= 20);
    QVERIFY(r.truncated);
    QCOMPARE(s.maxTokens, 32);
}

void TestPrivacy::filteredProviderSendsOnlyRedactedText() {
    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {StructuredResponse{true, "ok"}});
    PrivacyFilteredProvider f(inner, policy());
    StructuredRequest req;
    req.model = "m";
    req.turns = {{"user", R"(ALEXANDRA wants C:\)" R"(Users\alexandra\x.mid with sk-ant-api03-abcdefghijklmnop)"}};
    req.maxTokens = 16;
    QVERIFY(f.send(req).ok);
    const auto& sent = inner.lastRequest().turns[0].text;
    QVERIFY2(sent.find("lexandra") == std::string::npos && sent.find("Users") == std::string::npos && sent.find("sk-ant") == std::string::npos,
             sent.c_str());
    QCOMPARE(f.lastReport().total(), 3);
    QVERIFY(f.isMock());
}

void TestPrivacy::retentionDisclosures() {
    const auto claude = retentionDisclosure(ProviderKind::Claude, true);
    QVERIFY(claude.leavesComputer);
    QCOMPARE(claude.sourceUrl, std::string("https://platform.claude.com/docs/en/manage-claude/api-and-data-retention"));
    QCOMPARE(claude.checkedOn, std::string("2026-11-30"));
    std::string all;
    for (const auto& f : claude.facts) all += f + "\n";
    QVERIFY(all.find("not used for model training") != std::string::npos);
    QVERIFY(all.find("30-day") != std::string::npos);
    QVERIFY(all.find("2 years") != std::string::npos);
    const auto local = retentionDisclosure(ProviderKind::LocalCompatible, false);
    QVERIFY(!local.leavesComputer);
    QVERIFY(local.summary.find("this computer") != std::string::npos);
    const auto remote = retentionDisclosure(ProviderKind::LocalCompatible, true);
    QVERIFY(remote.leavesComputer);
    QVERIFY(remote.summary.find("cannot know") != std::string::npos);
    QVERIFY(!retentionDisclosure(ProviderKind::Offline, false).leavesComputer);
}

MG_QTEST_GUILESS_MAIN(test_privacy, TestPrivacy)
#include "test_privacy.moc"
