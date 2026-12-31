// MG-2623 (R8-350, extends MG-660) backlog.r8_350.ac01: with track names withheld (the default), the next request after
// the real song.summary and song.notes tool answers is serialized with each route's own body builder (Claude Messages,
// local chat completions) and the bytes are searched: no withheld name, the role aliases present, the tool answers
// present, both bodies valid JSON. Names shared is the negative control. The Claude Code program route refuses tool
// turns before starting anything. A scripted model only: no provider is contacted and nothing is sent.
#include "mg_test_main.h"
#include <QJsonDocument>
#include <QtTest>
#include <algorithm>
#include <cctype>
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"
using namespace mg;
using namespace mg::ai;

namespace {
Composition privateSong() {
    Composition c;
    c.title = "Untitled";
    auto add = [&c](const std::string& name, TrackRole role, int pitch) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = role == TrackRole::Drums ? kPercussionChannel : static_cast<int>(c.tracks.size());
        for (int b = 0; b < 4; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * 1920;
            n.duration = 480;
            n.pitch = pitch;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    };
    add("Alexandra Hook", TrackRole::Lead, 71);
    add("Marta's Groove", TrackRole::Drums, 36);
    add("Bass", TrackRole::Bass, 40);
    return c;
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}

struct Run {
    StructuredRequest next;  // the request the model received after the tool answers
    int modelCalls = 0;
    bool loopOk = false;
    std::string loopFailure;
};

Run runWith(const PrivacyPolicy& policy) {
    mgl::Project project;
    project.score = privateSong();
    auto state = orch::CompositionState::create(project);
    Run out;
    if (!state.ok()) {
        out.loopFailure = "state";
        return out;
    }
    const orch::SongToolTarget target{state.state->current(), "melody_specialist", std::nullopt, nullptr};
    std::vector<ClientTool> tools;
    for (const char* n : {"song.summary", "song.notes"}) tools.push_back(orch::songClientTool(*orch::findSongTool(n), target));

    // The model asks by alias when names are withheld (what it saw), by name when they are shared.
    StructuredResponse first{true, ""};
    first.stopReason = StopReason::ToolUse;
    Json notesIn = Json::object();
    notesIn["track"] = Json(policy.shareTrackNames ? std::string("Alexandra Hook") : std::string("lead 1"));
    notesIn["from_bar"] = Json(1);
    notesIn["to_bar"] = Json(2);
    first.toolCalls = {{"t1", "song_summary", Json::object()}, {"t2", "song_notes", notesIn}};
    StructuredResponse done{true, "done"};
    done.stopReason = StopReason::EndTurn;
    ScriptedModelProvider model("scripted", localCompatibleCapabilities(false), {first, done});
    PrivacyFilteredProvider privacy(model, policy);
    SongScopedProvider scoped(privacy, project.score, [] { return mg::PrivateMarks{}; });
    StructuredRequest req;
    req.model = "m";
    req.system = "You are the melody specialist.";
    req.turns = {{"user", "Read the song and the lead's first two bars."}};
    req.maxTokens = 256;
    const auto r = runToolLoop(scoped, req, tools);
    out.loopOk = r.ok;
    out.loopFailure = r.failure.message;
    out.modelCalls = model.calls();
    out.next = model.lastRequest();
    return out;
}

std::string toolAnswers(const StructuredRequest& r) {
    std::string all;
    for (const auto& t : r.turns)
        for (const auto& x : t.toolResults) all += x.content + "\n";
    return all;
}
}  // namespace

class TestToolResultAliasRoutes : public QObject {
    Q_OBJECT
private slots:
    void withheldNamesNeverOnTheWire();
    void sharedNamesAreVisible();
    void chainTellsTheSettingOfItsFilter();
    void cliRouteRefusesToolTurns();
};

void TestToolResultAliasRoutes::withheldNamesNeverOnTheWire() {
    const Run run = runWith(PrivacyPolicy{});
    QVERIFY2(run.loopOk, run.loopFailure.c_str());
    QCOMPARE(run.modelCalls, 2);
    const std::string answers = toolAnswers(run.next);
    QVERIFY2(answers.find("71") != std::string::npos, answers.c_str());       // the notes answer arrived (pitch 71)
    QVERIFY2(answers.find("lead 1") != std::string::npos, answers.c_str());   // the summary lists the lead by alias
    const QByteArray claude = mg::qt::buildMessagesBody(run.next, "claude-test-model");
    const QByteArray local = mg::qt::buildChatCompletionsBody(run.next, "local-model", 0.7, 0.9);
    for (const QByteArray& body : {claude, local}) {
        QJsonParseError pe;
        QJsonDocument::fromJson(body, &pe);
        QCOMPARE(pe.error, QJsonParseError::NoError);
        const std::string bytes = lower(body.toStdString());
        QVERIFY2(bytes.find("alexandra") == std::string::npos, body.constData());
        QVERIFY2(bytes.find("marta") == std::string::npos, body.constData());
        QVERIFY2(bytes.find("lead 1") != std::string::npos, body.constData());
        QVERIFY2(bytes.find("drums 1") != std::string::npos, body.constData());
        QVERIFY2(bytes.find("bass") != std::string::npos, body.constData());  // a role-word name stays
    }
}

void TestToolResultAliasRoutes::sharedNamesAreVisible() {
    PrivacyPolicy share;
    share.shareTrackNames = true;
    const Run run = runWith(share);
    QVERIFY2(run.loopOk, run.loopFailure.c_str());
    for (const QByteArray& body : {mg::qt::buildMessagesBody(run.next, "claude-test-model"),
                                   mg::qt::buildChatCompletionsBody(run.next, "local-model", 0.7, 0.9)}) {
        const std::string bytes = lower(body.toStdString());
        QVERIFY2(bytes.find("alexandra") != std::string::npos, body.constData());
        QVERIFY2(bytes.find("marta") != std::string::npos, body.constData());
    }
}

// MG-4315: the song tools ask the finished chain whether names are shared, and hear the setting of its privacy layer. Without a
// setting the names are withheld.
void TestToolResultAliasRoutes::chainTellsTheSettingOfItsFilter() {
    for (const auto& [shareTrackNames, set] : {std::pair{false, false}, std::pair{false, true}, std::pair{true, true}}) {
        mg::qt::ProviderFactory f;
        f.setAdapterBuilder([](const mg::qt::AdapterSpec&) -> std::unique_ptr<ModelProvider> {
            return std::make_unique<ScriptedModelProvider>("mock", localCompatibleCapabilities(false), std::vector<StructuredResponse>{});
        });
        mg::qt::ProviderChainOptions o;
        o.local = mg::qt::LlmEndpointConfig{};
        o.local->baseUrl = "http://127.0.0.1:9/v1";
        o.local->model = "m";
        if (set) {
            o.privacy = PrivacyPolicy{};
            o.privacy->shareTrackNames = shareTrackNames;
        }
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        SongScopedProvider scoped(*chain.value(), privateSong(), [] { return mg::PrivateMarks{}; });
        QCOMPARE(chain.value()->sharesTrackNames(), shareTrackNames);
        QCOMPARE(scoped.sharesTrackNames(), shareTrackNames);
    }
}

void TestToolResultAliasRoutes::cliRouteRefusesToolTurns() {
    mg::qt::ClaudeCodeCliConfig cfg;
    cfg.model = "claude-test-model";
    cfg.consent = [] { return true; };
    mg::qt::ClaudeCodeCliProvider cli(cfg);
    StructuredRequest req;
    req.model = "claude-test-model";
    req.turns = {{"user", "go"},
                 {"assistant", "", {{"t1", "song_summary", Json::object()}}, {}},
                 {"user", "", {}, {{"t1", R"({"tracks":[{"name":"lead 1"}]})", false}}}};
    const auto r = cli.send(req);
    QVERIFY(!r.ok);
    QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.unsupported_request"));
}

MG_QTEST_GUILESS_MAIN(test_tool_result_alias_routes, TestToolResultAliasRoutes)
#include "test_tool_result_alias_routes.moc"
