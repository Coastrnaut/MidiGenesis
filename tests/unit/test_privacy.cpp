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
    void toolTrafficWithholdsTrackNames();
    void trackAliasRules();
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
    p.maxTurnChars = 20;  // "make it like [email] said" has 25 bytes: too long, reported and never cut (MG-4314)
    RedactionReport r;
    const auto s = sanitizeRequest(req, p, &r);
    QVERIFY(s.system.find("Users") == std::string::npos);
    QVERIFY(s.turns[0].text.find("example.com") == std::string::npos);
    QVERIFY(s.turns[1].text.find("Alexandra") == std::string::npos);
    QVERIFY(s.tools[0].description.find("/home") == std::string::npos);
    QCOMPARE(s.tools[0].name, std::string("set_tempo"));
    QCOMPARE(s.turns[0].text, std::string("make it like [email] said"));
    QVERIFY(r.tooLong() && !r.truncated);
    QCOMPARE(r.textLimit, std::size_t(20));
    QCOMPARE(r.longestText, std::size_t(25));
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

// MG-611/MG-179 privacy fix: tool results and tool inputs get the policy too. Withheld names become "<role> <n>" in
// everything sent (JSON structure kept), the reply's aliases become the real names again, shared names pass.
void TestPrivacy::toolTrafficWithholdsTrackNames() {
    Composition c;
    Track lead;
    lead.name = "Alexandra Hook";
    lead.role = TrackRole::Lead;
    Track bass;
    bass.name = "Bass";  // a role name: nothing private, left as is
    bass.role = TrackRole::Bass;
    c.tracks = {lead, bass};
    const auto tracks = songTrackAliases(c);
    QCOMPARE(tracks.size(), std::size_t(2));
    QCOMPARE(tracks[0].alias, std::string("lead 1"));
    QCOMPARE(tracks[1].alias, std::string("bass 1"));

    StructuredRequest req;
    req.model = "m";
    req.songTracks = tracks;
    req.system = "Tracks: Alexandra Hook and Bass.";
    ChatTurn assistant{"assistant", "reading alexandra hook", {{"t1", "song_notes", Json::parse(R"({"track":"Alexandra Hook","from_bar":1,"to_bar":2})").value()},
                                                          {"t2", "song_summary", Json::object()},
                                                          {"t3", "song_plan", Json::object()}}, {}};
    ChatTurn results{"user", "", {}, {{"t1", R"({"notes":[{"bar":1,"pitch":62}],"track":"Alexandra Hook"})", false},
                                        {"t2", R"({"tracks":[{"name":"Alexandra Hook","role":"lead"},{"name":"Bass","role":"bass"}]})", false},
                                        {"t3", "plan: TRACK Alexandra Hook { ROLE lead } from C:/" "Users/x/p.mgl", false}}};
    req.turns = {{"user", "go"}, assistant, results};
    req.maxTokens = 16;

    StructuredResponse reply{true, R"({"track":"lead 1","note":"Lead 1 is busy; bass 1 is not a track"})"};
    reply.toolCalls = {{"t4", "song_notes", Json::parse(R"({"track":"lead 1","from_bar":1,"to_bar":1})").value()}};
    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {reply, reply});
    PrivacyFilteredProvider f(inner, PrivacyPolicy{});
    const auto got = f.send(req);
    QVERIFY2(got.ok, got.failure.message.c_str());
    QCOMPARE(got.toolCalls.size(), std::size_t(1));
    const auto& sent = inner.lastRequest();
    std::string wire = sent.system;
    for (const auto& t : sent.turns) {
        wire += t.text;
        for (const auto& x : t.toolCalls) wire += x.input.dump();
        for (const auto& x : t.toolResults) wire += x.content;
    }
    QVERIFY2(wire.find("lexandra") == std::string::npos, wire.c_str());
    QVERIFY(sent.songTracks.empty());
    QCOMPARE(sent.turns[1].toolCalls[0].input["track"].asString(), std::string("lead 1"));
    const auto r1 = Json::parse(sent.turns[2].toolResults[0].content);
    QVERIFY(r1.ok());  // structure kept
    QCOMPARE(r1.value()["track"].asString(), std::string("lead 1"));
    QCOMPARE(r1.value()["notes"].asArray()[0]["pitch"].asInt(), std::int64_t(62));
    const auto r2 = Json::parse(sent.turns[2].toolResults[1].content).value();
    QCOMPARE(r2["tracks"].asArray()[0]["name"].asString(), std::string("lead 1"));
    QCOMPARE(r2["tracks"].asArray()[1]["name"].asString(), std::string("Bass"));
    QCOMPARE(r2["tracks"].asArray()[1]["role"].asString(), std::string("bass"));
    QVERIFY(sent.turns[2].toolResults[2].content.find("Users") == std::string::npos);  // tool results are redacted too
    QVERIFY(sent.turns[2].toolResults[2].content.find("TRACK lead 1 {") != std::string::npos);
    QVERIFY(f.lastReport().trackNames >= 6);  // system, turn text, tool input, three tool results
    QVERIFY(f.lastReport().paths >= 1);
    // The reply's aliases are the real names again for the tools and the caller; a non-track "bass 1" stays.
    QCOMPARE(got.toolCalls[0].input["track"].asString(), std::string("Alexandra Hook"));
    const auto answer = Json::parse(got.text).value();
    QCOMPARE(answer["track"].asString(), std::string("Alexandra Hook"));
    QCOMPARE(answer["note"].asString(), std::string("Alexandra Hook is busy; bass 1 is not a track"));

    // Shared names: sent after redaction only, reply untouched.
    PrivacyPolicy share;
    share.shareTrackNames = true;
    PrivacyFilteredProvider g(inner, share);
    const auto got2 = g.send(req);
    QVERIFY(got2.ok && got2.toolCalls.size() == 1);
    QVERIFY(inner.lastRequest().turns[2].toolResults[0].content.find("Alexandra Hook") != std::string::npos);
    QCOMPARE(got2.toolCalls[0].input["track"].asString(), std::string("lead 1"));
}

void TestPrivacy::trackAliasRules() {
    // Role names, a name equal to its alias, empty names and later duplicates are left out.
    const std::vector<TrackAlias> in = {{"Drums", "drums 1"}, {"lead 1", "lead 1"}, {"", "pad 1"}, {"Vox", "lead 2"}, {"vox", "lead 3"}, {"V", "lead 4"}};
    const auto eff = effectiveTrackAliases(in);
    QCOMPARE(eff.size(), std::size_t(2));
    QCOMPARE(eff[0].name, std::string("Vox"));
    QCOMPARE(eff[1].name, std::string("V"));
    // Whole words only, case-insensitive, one pass (a name equal to another track's alias does not chain).
    const std::vector<TrackAlias> chain = {{"Hook", "lead 1"}, {"lead 1", "lead 2"}};
    int n = 0;
    QCOMPARE(replaceTrackNames("hook, Hooks, lead 1, lead 10", chain, false, &n), std::string("lead 1, Hooks, lead 2, lead 10"));
    QCOMPARE(n, 2);
    QCOMPARE(replaceTrackNames("lead 1, lead 2", chain, true), std::string("Hook, lead 1"));
    // A short name is replaced where it is a whole JSON value, never inside text (chord V stays a chord).
    const auto j = replaceTrackNamesInJson(Json::parse(R"({"track":"V","roman":"V7","text":"V of V"})").value(), eff, false);
    QCOMPARE(j["track"].asString(), std::string("lead 4"));
    QCOMPARE(j["roman"].asString(), std::string("V7"));
    QCOMPARE(j["text"].asString(), std::string("V of V"));
    // A name with JSON-escaped characters is also found inside JSON text.
    const std::vector<TrackAlias> quoted = {{"Mia \"Hook\"", "lead 1"}};
    const std::string text = std::string("ctx ") + Json::parse(R"({"name":"Mia \"Hook\""})").value().dump();
    QVERIFY(replaceTrackNames(text, quoted, false).find("Mia") == std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_privacy, TestPrivacy)
#include "test_privacy.moc"
