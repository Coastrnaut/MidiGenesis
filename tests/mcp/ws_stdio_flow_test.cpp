// MG-3839 (MG-2199 part 2, user flow W7-106): the song workspace tool server over stdio end to end. The real
// midigenesis_ws_mcp is started with --grant-propose on a fresh workspace (one track, four unlocked notes) and driven
// interactively, one request at a time with its input kept open: initialize, tools/list, song.read, song.propose; then
// the input is closed and the program must exit 0 with only the four replies on stdout, and the reopened workspace must
// still have main unchanged and the candidate on a draft branch by the assistant. The same checker runs against the
// MG-968 stand-in (mg_core_tests mcp_buffering_standin): the faithful relay passes, and each planted mode (wrong read
// reply, error on propose, buffering until input closes, hang after input closes, a stray stdout line) must fail at its
// named step. MG-3953: the same program also carries a refined song by its candidate id (list, open, evolve.refine_keep,
// song.propose with no score text), and refuses the id once the song has moved on. Offline: a local stdio program only, no provider, no network. Stops only the processes it started.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <set>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
constexpr int kReplyBoundMs = 20000;  // per reply, input kept open (FR-002)
constexpr int kExitBoundMs = 15000;   // after input closes; below the stand-in's 25 s planted hang (FR-004)

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

// FR-001: one track "Lead" with four unlocked notes, committed on main; the opened workspace (and its lock) is released
// when this function returns, before any server starts.
bool buildWorkspace(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "test-ws-stdio-flow");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = WorkspaceService::create(*opened->store, "W7-106 flow song");
    if (!svc.ok()) return false;
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 960;
        n.duration = 960;
        n.pitch = 60 + 2 * i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    auto head = svc->snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "W7-106 fixture";
    return svc->commit(r, Actor::user()).ok();
}

// MG-3953: a song of eight bars with a plan, so the assistant has something to refine.
bool buildPlannedWorkspace(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "test-ws-stdio-flow");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = WorkspaceService::create(*opened->store, "refined song");
    if (!svc.ok()) return false;
    auto bridge = DocumentBridge::attach(svc.value());
    if (!bridge.ok()) return false;
    CompileRequest plan;
    plan.source = R"(MGL 1
COMPOSITION "Paper lanterns"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";
    plan.baseToken = bridge->token();
    return compilePlan(bridge.value(), plan).ok();
}

struct FlowResult {
    bool ok = false;
    std::string step;
    std::string reason;
};

struct ServerCommand {
    QString program;
    QStringList args;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
};

// The interactive checker (contracts/flow-checker.md).
class FlowChecker {
public:
    FlowChecker(ServerCommand cmd, std::string dir) : cmd_(std::move(cmd)), dir_(std::move(dir)) {}
    ~FlowChecker() { stop(); }

    FlowResult run() {
        p_.setProcessEnvironment(cmd_.env);
        p_.start(cmd_.program, cmd_.args);
        if (!p_.waitForStarted(kReplyBoundMs)) return fail("start", "cannot start: " + u8(p_.errorString()));

        // initialize, then the initialized notification (no reply expected).
        auto init = call(1, R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"w7-106","version":"1"}}})");
        if (!init) return result_;
        const mg::Json& ir = *init;
        if (!ir["result"]["serverInfo"]["name"].isString() || !ir["result"]["protocolVersion"].isString())
            return fail("initialize", "wrong reply: no serverInfo.name or protocolVersion");
        send(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");

        step_ = "tools/list";
        auto list = call(2, R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})");
        if (!list) return result_;
        const mg::Json& lr = *list;
        std::set<std::string> names;
        for (const auto& tool : lr["result"]["tools"].asArray()) names.insert(tool["name"].asString());
        if (!names.count("song.read") || !names.count("song.propose")) return fail("tools/list", "wrong reply: song.read or song.propose not listed");

        step_ = "song.read";
        auto read = call(3, R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"song.read","arguments":{"include_score":true}}})");
        if (!read) return result_;
        const mg::Json& rr = *read;
        if (isError(rr)) return fail("song.read", "wrong reply: error " + rr.dump());
        const mg::Json& rs = rr["result"]["structuredContent"];
        token_ = rs["revision_token"].asString();
        if (token_.empty()) return fail("song.read", "wrong reply: no revision_token");
        if (rs["branch"].asString() != "main") return fail("song.read", "wrong reply: branch is not main");
        if (rs["summary"]["notes"].asInt() != 4) return fail("song.read", "wrong reply: note count is not 4");
        const std::string scoreText = rs["score"].asString();
        if (scoreText.empty()) return fail("song.read", "wrong reply: no score");

        step_ = "song.propose";
        auto parsed = mg::Json::parse(scoreText);
        if (!parsed.ok()) return fail("song.propose", "wrong reply: the read score is not JSON");
        auto score = mg::compositionFromJson(parsed.value());
        if (!score.ok() || score->tracks.empty() || score->tracks.front().notes.empty()) return fail("song.propose", "wrong reply: the read score has no note");
        mg::Composition changed = score.value();
        changed.tracks.front().notes[0].pitch += 2;
        mg::Json args = mg::Json::object();
        args["base_revision"] = mg::Json(token_);
        args["score"] = mg::Json(mg::toJson(changed).dump());
        args["reason"] = mg::Json(std::string("W7-106 flow"));
        mg::Json params = mg::Json::object();
        params["name"] = mg::Json(std::string("song.propose"));
        params["arguments"] = args;
        mg::Json req = mg::Json::object();
        req["jsonrpc"] = mg::Json(std::string("2.0"));
        req["id"] = mg::Json(std::int64_t{4});
        req["method"] = mg::Json(std::string("tools/call"));
        req["params"] = params;
        auto prop = call(4, req.dump());
        if (!prop) return result_;
        const mg::Json& pr = *prop;
        if (isError(pr)) return fail("song.propose", "wrong reply: error " + pr.dump());
        const mg::Json& ps = pr["result"]["structuredContent"];
        candidate_ = ps["candidate_revision"].asString();
        const std::string hash = ps["candidate_hash"].asString();
        if (candidate_.rfind("rev_", 0) != 0) return fail("song.propose", "wrong reply: candidate_revision");
        if (hash.size() != 64 || hash.find_first_not_of("0123456789abcdef") != std::string::npos) return fail("song.propose", "wrong reply: candidate_hash");
        const std::string cbranch = ps["candidate_branch"].asString();
        if (cbranch.empty() || cbranch == "main") return fail("song.propose", "wrong reply: candidate_branch");
        if (ps["base_revision"].asString() != token_) return fail("song.propose", "wrong reply: base_revision differs from the token read");

        // Clean exit: code 0 within the bound, and nothing on stdout beyond the four replies.
        step_ = "exit";
        p_.closeWriteChannel();
        if (!p_.waitForFinished(kExitBoundMs)) {
            stop();
            return fail("exit", "exit timeout");
        }
        drain();
        if (p_.exitStatus() != QProcess::NormalExit || p_.exitCode() != 0) return fail("exit", "exit code " + std::to_string(p_.exitCode()));
        if (lines_ != 4) return fail("exit", "extra stdout line (" + std::to_string(lines_) + " lines)");

        // Reopen: main unchanged, the candidate a draft version by the assistant.
        step_ = "reopen";
        SqliteOptions ro;
        ro.readOnly = true;
        auto store = SqliteWorkspaceStore::open(dir_ + "/" + std::string(kDatabaseFileName), ro);
        if (!store.ok()) return fail("reopen", "cannot reopen the workspace");
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return fail("reopen", "cannot reopen the workspace");
        auto main = svc->snapshot("main");
        if (!main.ok() || main->token.str() != token_) return fail("reopen", "main changed");
        auto cand = svc->snapshotAt(candidate_);
        if (!cand.ok()) return fail("reopen", "candidate missing");
        if (cand->branch.kind != BranchKind::Draft || cand->revision.author != "agent:assistant")
            return fail("reopen", "candidate not a draft version by the assistant");
        result_.ok = true;
        result_.step = "done";
        return result_;
    }

    // MG-3953: the refined song goes from the session to a proposal by its id; no score text crosses the pipe. With
    // `startRevision` set, that revision is given as the base instead of the current one (a planted stale call).
    FlowResult runById(const std::string& startRevision = {}) {
        p_.setProcessEnvironment(cmd_.env);
        p_.start(cmd_.program, cmd_.args);
        if (!p_.waitForStarted(kReplyBoundMs)) return fail("start", "cannot start: " + u8(p_.errorString()));
        step_ = "initialize";
        if (!call(1, R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"w7-106","version":"1"}}})")) return result_;
        send(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");

        auto read = tool(2, "song.read", mg::Json::object());
        if (!read) return result_;
        token_ = (*read)["revision_token"].asString();
        auto session = tool(3, "workspace.open_session", mg::Json::object());
        if (!session) return result_;
        mg::Json in = mg::Json::object();
        in["session_id"] = (*session)["session_id"];
        auto listed = tool(4, "workspace.list_projects", in);
        if (!listed) return result_;
        const mg::Json projects = (*listed)["projects"];
        for (const auto& p : projects.asArray())
            if (p["root_id"].asString() == "song") in["project_id"] = p["project_id"];
        if (!in.contains("project_id")) return fail("workspace.list_projects", "the song is not listed");
        if (!tool(5, "workspace.open_project", in)) return result_;

        mg::Json refine = in;
        refine["method"] = mg::Json("hill_climb");
        refine["iterations"] = mg::Json(20);
        refine["seed"] = mg::Json(5);
        refine["track"] = mg::Json(1);
        refine["operators_version"] = mg::Json(mg::evo::kMutationCatalogVersion);
        refine["objectives"] = mg::Json::parse(R"([{"metric":"pitch.range_semitones","sense":"more"},{"metric":"texture.polyphony_mean","sense":"target","low":0.2,"high":0.7}])").value();
        auto kept = tool(6, "evolve.refine_keep", refine);
        if (!kept) return result_;
        mg::Json propose = mg::Json::object();
        propose["base_revision"] = mg::Json(startRevision.empty() ? token_ : startRevision);
        propose["session_id"] = in["session_id"];
        propose["candidate_id"] = (*kept)["candidate_id"];
        propose["reason"] = mg::Json("a wider lead");
        auto stored = tool(7, "song.propose", propose);
        if (!stored) return result_;
        candidate_ = (*stored)["candidate_revision"].asString();
        const std::int64_t changed = (*kept)["changed_notes"].asInt() + (*kept)["added_notes"].asInt() + (*kept)["removed_notes"].asInt();

        step_ = "exit";
        p_.closeWriteChannel();
        if (!p_.waitForFinished(kExitBoundMs)) {
            stop();
            return fail("exit", "exit timeout");
        }
        drain();
        if (p_.exitStatus() != QProcess::NormalExit || p_.exitCode() != 0) return fail("exit", "exit code " + std::to_string(p_.exitCode()));
        if (lines_ != 7) return fail("exit", "extra stdout line (" + std::to_string(lines_) + " lines)");

        SqliteOptions ro;
        ro.readOnly = true;
        auto store = SqliteWorkspaceStore::open(dir_ + "/" + std::string(kDatabaseFileName), ro);
        if (!store.ok()) return fail("reopen", "cannot reopen the workspace");
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return fail("reopen", "cannot reopen the workspace");
        auto main = svc->snapshot("main");
        if (!main.ok() || main->token.str() != token_) return fail("reopen", "main changed");
        auto cand = svc->snapshotAt(candidate_);
        if (!cand.ok()) return fail("reopen", "candidate missing");
        if (cand->branch.kind != BranchKind::Draft || cand->revision.author != "agent:assistant")
            return fail("reopen", "candidate not a draft version by the assistant");
        if (changed <= 0 || mg::toJson(cand->envelope.score)["tracks"].dump() == mg::toJson(main->envelope.score)["tracks"].dump())
            return fail("reopen", "the candidate has the notes of the old song");
        result_.ok = true;
        result_.step = "done";
        return result_;
    }

private:
    // One tool call; the step is the tool's name. Its result object, or nothing when the reply is an error or missing.
    std::optional<mg::Json> tool(int id, const std::string& name, const mg::Json& arguments) {
        step_ = name;
        mg::Json params = mg::Json::object();
        params["name"] = mg::Json(name);
        params["arguments"] = arguments;
        mg::Json req = mg::Json::object();
        req["jsonrpc"] = mg::Json("2.0");
        req["id"] = mg::Json(id);
        req["method"] = mg::Json("tools/call");
        req["params"] = params;
        auto reply = call(id, req.dump());
        if (!reply) return std::nullopt;
        const mg::Json& rr = *reply;
        if (isError(rr)) {
            fail(name, "wrong reply: " + rr["result"]["content"].dump());
            return std::nullopt;
        }
        return rr["result"]["structuredContent"];
    }

    static bool isError(const mg::Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }

    FlowResult fail(const std::string& step, const std::string& reason) {
        result_.ok = false;
        result_.step = step;
        result_.reason = reason;
        return result_;
    }

    void send(const std::string& line) {
        p_.write(QByteArray::fromStdString(line + "\n"));
        p_.waitForBytesWritten(kReplyBoundMs);
    }

    // Writes one request and waits for the reply line with the same id (input stays open).
    std::optional<mg::Json> call(std::int64_t id, const std::string& line) {
        if (step_.empty()) step_ = "initialize";
        send(line);
        QElapsedTimer t;
        t.start();
        while (!p_.canReadLine()) {
            const qint64 left = kReplyBoundMs - t.elapsed();
            if (left <= 0 || p_.state() == QProcess::NotRunning) {
                fail(step_, p_.state() == QProcess::NotRunning ? "server ended before the reply" : "reply timeout");
                return std::nullopt;
            }
            p_.waitForReadyRead(static_cast<int>(left));
        }
        const QByteArray raw = p_.readLine().trimmed();
        ++lines_;
        auto j = mg::Json::parse(raw.toStdString());
        if (!j.ok() || !j.value().contains("id") || j.value()["id"].asInt() != id) {
            fail(step_, "bad reply: " + raw.left(200).toStdString());
            return std::nullopt;
        }
        return j.value();
    }

    void drain() {
        for (const QByteArray& l : p_.readAllStandardOutput().split('\n'))
            if (!l.trimmed().isEmpty()) ++lines_;
    }

    void stop() {
        if (p_.state() == QProcess::NotRunning) return;
        p_.closeWriteChannel();
        if (!p_.waitForFinished(2000)) {
            p_.kill();  // only the process this checker started
            p_.waitForFinished(5000);
        }
    }

    ServerCommand cmd_;
    std::string dir_;
    QProcess p_;
    FlowResult result_;
    std::string step_;
    std::string token_, candidate_;
    int lines_ = 0;
};
}  // namespace

class TestWsStdioFlow : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    int n_ = 0;

    std::string freshWorkspace() {
        const std::string dir = u8(tmp_.path() + "/ws" + QString::number(++n_));
        QDir().mkpath(QString::fromStdString(dir));
        return buildWorkspace(dir) ? dir : std::string();
    }
    static ServerCommand real(const std::string& dir) {
        ServerCommand c;
        c.program = QStringLiteral(MG_WS_MCP_EXE);
        c.args = {"--workspace", QString::fromStdString(dir), "--grant-propose"};
        return c;
    }
    static ServerCommand standin(const std::string& dir, const QString& mode) {
        ServerCommand c;
        c.program = QStringLiteral(MG_CORE_TESTS_EXE);
        c.args = {"mcp_buffering_standin", "--workspace", QString::fromStdString(dir), "--grant-propose"};
        c.env.insert("MG_MCP_STANDIN_MODE", mode);
        c.env.insert("MG_MCP_STANDIN_REAL", QStringLiteral(MG_WS_MCP_EXE));
        return c;
    }

private slots:
    void initTestCase() { QVERIFY(tmp_.isValid()); }

    // US1: the real program passes every step.
    void realServerFlow() {
        const std::string dir = freshWorkspace();
        QVERIFY(!dir.empty());
        QElapsedTimer t;
        t.start();
        FlowChecker c(real(dir), dir);
        const FlowResult r = c.run();
        QVERIFY2(r.ok, (r.step + ": " + r.reason).c_str());
        qInfo("W7-106 real flow: all 7 steps passed in %lld ms", static_cast<long long>(t.elapsed()));
        QVERIFY(t.elapsed() < 60000);  // SC-001
    }

    // MG-3953: refined over the session tools and proposed by its id, over the pipe an assistant uses.
    void refinedSongById() {
        const std::string dir = u8(tmp_.path() + "/ws" + QString::number(++n_));
        QDir().mkpath(QString::fromStdString(dir));
        QVERIFY(buildPlannedWorkspace(dir));
        FlowChecker c(real(dir), dir);
        const FlowResult r = c.runById();
        QVERIFY2(r.ok, (r.step + ": " + r.reason).c_str());
        // Planted: a base revision the song never had, and a server that answers the proposal with an error.
        FlowResult s;
        {
            FlowChecker stale(real(dir), dir);
            s = stale.runById("w1-1-" + std::string(64, '0'));
        }  // the refused server ends here: only one writer can hold the song, and the next one needs it
        QVERIFY(!s.ok);
        QCOMPARE(QString::fromStdString(s.step), QString("song.propose"));
        QVERIFY2(s.reason.find("ws.service.stale") != std::string::npos, s.reason.c_str());
        FlowChecker broken(standin(dir, "relay-error=song.propose"), dir);
        const FlowResult b = broken.runById();
        QVERIFY(!b.ok);
        QVERIFY2(b.step == "song.propose", (b.step + ": " + b.reason).c_str());
    }

    // US2 control: the faithful relay passes, so a planted failure comes from the planted mode only.
    void faithfulRelay() {
        const std::string dir = freshWorkspace();
        QVERIFY(!dir.empty());
        FlowChecker c(standin(dir, "relay"), dir);
        const FlowResult r = c.run();
        QVERIFY2(r.ok, (r.step + ": " + r.reason).c_str());
    }

    // US2: each planted mode is caught at its step.
    void plantedFaults_data() {
        QTest::addColumn<QString>("mode");
        QTest::addColumn<QString>("step");
        QTest::addColumn<QString>("reason");
        QTest::newRow("wrong read reply") << "relay-empty=song.read" << "song.read" << "wrong reply";
        QTest::newRow("error on propose") << "relay-error=song.propose" << "song.propose" << "wrong reply";
        QTest::newRow("replies only after input closes") << "eof" << "initialize" << "reply timeout";
        QTest::newRow("hang after input closes") << "relay-hang" << "exit" << "exit timeout";
        QTest::newRow("stray stdout line") << "relay-noise" << "exit" << "extra stdout line";
    }
    void plantedFaults() {
        QFETCH(QString, mode);
        QFETCH(QString, step);
        QFETCH(QString, reason);
        const std::string dir = freshWorkspace();
        QVERIFY(!dir.empty());
        FlowChecker c(standin(dir, mode), dir);
        const FlowResult r = c.run();
        QVERIFY2(!r.ok, "the planted mode was not caught");
        qInfo("W7-106 planted %s: caught at %s (%s)", qPrintable(mode), r.step.c_str(), r.reason.c_str());
        QCOMPARE(QString::fromStdString(r.step), step);
        QVERIFY2(r.reason.rfind(u8(reason), 0) == 0, r.reason.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(ws_stdio_flow, TestWsStdioFlow)
#include "ws_stdio_flow_test.moc"
