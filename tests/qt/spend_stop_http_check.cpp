// MG-1335 (CAP-0049 AC-2): the song factory over real HTTP to a stand-in server on this computer (127.0.0.1, a test key that is no
// key). A spend refusal (HTTP 400, no tokens) stops the run: no row that had not started is started, the refused row stays attempt 1,
// nothing is sent again. A 429 and another 400 are not spend refusals. Every record is a mock; no provider is called.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/claude.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;
using mgtest::MockHttpServer;

const char* const kTestKey = "test-key-not-real-1335";
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

MockHttpServer::Reply song() {
    const QJsonObject o{{"type", "message"}, {"role", "assistant"}, {"model", "claude-test-model"},
                        {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "SONG \"x\"\nEND OF SONG\n"}}}}, {"stop_reason", "end_turn"},
                        {"usage", QJsonObject{{"input_tokens", 10}, {"output_tokens", 5}}}};
    return {200, "OK", QJsonDocument(o).toJson(QJsonDocument::Compact), {}};
}
MockHttpServer::Reply refusal(int status, const char* type, const char* message, const QByteArray& headers = {}) {
    const QJsonObject o{{"type", "error"}, {"error", QJsonObject{{"type", type}, {"message", message}}}, {"request_id", "req_x"}};
    return {status, "Refused", QJsonDocument(o).toJson(QJsonDocument::Compact), headers};
}
const char* const kUsageLimit = "You have reached your specified API usage limits. You will regain access later.";
const char* const kCredit = "Your credit balance is too low to access the Anthropic API.";

// The route of the test: each row is one request of the real Claude client to the row's stand-in server.
struct Wiring {
    std::map<std::string, int> numberByText;
    std::map<int, int> portOf;         // row -> port; row 0: every other row
    std::map<int, std::string> after;  // row -> its reply is handed on only when events.log holds this text (at most 60 s)
    fs::path run;
    std::atomic<int> sends{0};
};
class HttpSender : public RouteSender {
public:
    explicit HttpSender(Wiring& w) : w_(w) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        ++w_.sends;
        const int row = w_.numberByText.at(req.turns.front().text);
        qt::ClaudeConfig c;
        c.baseUrl = QStringLiteral("http://127.0.0.1:%1").arg(w_.portOf.count(row) ? w_.portOf.at(row) : w_.portOf.at(0));
        c.model = QStringLiteral("claude-test-model");
        c.timeoutMs = 20000;
        c.maxTokens = req.maxTokens;
        c.network.mode = qt::NetworkMode::LocalOnly;
        c.credential = [] { return std::optional<QString>(QString::fromLatin1(kTestKey)); };
        c.consent = [] { return true; };
        SendOutcome out;
        out.response = qt::ClaudeMessagesProvider(c).send(req);
        out.response.isMock = true;
        if (const auto wait = w_.after.find(row); wait != w_.after.end()) {
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
            while (readFile(w_.run / "events.log").find(wait->second) == std::string::npos && std::chrono::steady_clock::now() < until)
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return out;
    }

private:
    Wiring& w_;
};
class HttpMockRoute : public Route {
public:
    explicit HttpMockRoute(Wiring& w) : w_(w) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("http-mock")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<HttpSender>(w_); }

private:
    Wiring& w_;
};

struct Case {
    std::string name;
    Wiring w;
    std::vector<std::string> printed;
    std::mutex m;
    Result<RunResult> result = Result<RunResult>::fail("test.not_run", "not run");

    Case(const fs::path& root, std::string n) : name(std::move(n)) { w.run = root / name; }
    // The servers live in this thread, so the run goes in its own.
    void go(int rows, int jobs) {
        std::vector<Cell> cells;
        for (int i = 1; i <= rows; ++i) cells.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
        for (const Cell& c : cells) w.numberByText[cellRequestText(c).value()] = c.number;
        const fs::path armDir = w.run.parent_path();
        const Arm arm = parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("claude-test-model")}, {"mock", Json("mock.json")}}), armDir).value();
        RunOptions o;
        o.runDir = w.run;
        o.jobs = jobs;
        o.programSha256 = std::string(64, 'e');
        o.clock = [] { return std::int64_t{1800000000}; };
        o.print = [this](const std::string& line) {
            const std::lock_guard<std::mutex> lock(m);
            printed.push_back(line);
        };
        std::atomic<bool> done{false};
        std::thread run([&] {
            result = runFactory(arm, cells, "pool-sha", [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
                return std::unique_ptr<Route>(new HttpMockRoute(w));
            }, o);
            done = true;
        });
        while (!done) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        run.join();
    }
    bool said(bool ok, const std::string& what) const {
        check(ok, name + ": " + what);
        return ok;
    }
    fs::path attempt(int row, int n) const { return w.run / "cells" / ("00" + std::to_string(row)) / ("attempt-" + std::to_string(n)); }
    std::string field(int row, const char* key) const {
        const auto j = Json::parse(readFile(attempt(row, 1) / "record.json"));
        return j.ok() ? j.value()[key].asString() : std::string();
    }
    std::string stateOf(int row) const { return field(row, "state"); }
    std::string classOf(int row) const { return field(row, "class"); }
    std::string code() const { return result.ok() ? result.value().code : result.error().code; }
    void noAttempt(int row) const { said(!fs::exists(attempt(row, 1)), "row " + std::to_string(row) + " has no attempt"); }
    // In every case: no second attempt, no key in any file, as many sends as the servers saw.
    void always(int rows, qsizetype requests) const {
        for (int i = 1; i <= rows; ++i) {
            said(!fs::exists(attempt(i, 2)), "no second attempt of row " + std::to_string(i));
            const auto rec = Json::parse(readFile(attempt(i, 1) / "record.json"));
            said(!rec.ok() || rec.value()["mock"].asBool(false), "the record of row " + std::to_string(i) + " says mock");
        }
        said(w.sends == static_cast<int>(requests), "one request per send; the run said: " + (result.ok() ? result.value().message : result.error().message));
        for (const auto& e : fs::recursive_directory_iterator(w.run))
            if (e.is_regular_file()) said(readFile(e.path()).find(kTestKey) == std::string::npos, "the test key is in " + e.path().filename().string());
    }
};

// Reply 2 of 4 is `second`; the others are songs.
void fourRows(Case& c, const MockHttpServer::Reply& second, qsizetype requests) {
    MockHttpServer srv;
    srv.script = {song(), second, song(), song()};
    c.w.portOf = {{0, srv.server.serverPort()}};
    c.go(4, 1);
    c.said(srv.requests.size() == requests, "the server saw " + std::to_string(srv.requests.size()) + " requests, not " + std::to_string(requests));
    c.always(4, srv.requests.size());
}

void spendRefusal(const fs::path& root, const char* name, const char* message) {
    Case c(root, name);
    fourRows(c, refusal(400, "invalid_request_error", message), 2);
    c.said(c.code() == "factory.spend_refusal" && c.result.ok() && c.result.value().state == "stopped" && c.result.value().exitCode == 5,
           "stops with factory.spend_refusal and exit 5, got " + c.code());
    c.said(c.result.ok() && c.result.value().message.find("cell 2") != std::string::npos, "the stop is announced with its row");
    c.said(c.stateOf(1) == "replied" && c.stateOf(2) == "refused", "row 1 replied, row 2 refused");
    c.said(c.classOf(2) == "spend", "row 2 is a spend refusal, got " + c.classOf(2));
    const auto rec = Json::parse(readFile(c.attempt(2, 1) / "record.json"));
    c.said(rec.ok() && !rec.value()["usage"]["reported"].asBool(true) && rec.value()["usage"]["input_tokens"].asInt() == 0 &&
               rec.value()["usage"]["output_tokens"].asInt() == 0,
           "row 2 has no reported tokens");
    c.noAttempt(3);
    c.noAttempt(4);
}

// FR-005 with two jobs: row 2 is refused while row 1 is on its way. Row 1 ends after the refusal is in the log and is kept; the
// log has no start after the line of the refusal.
void twoJobs(const fs::path& root) {
    Case c(root, "two_jobs");
    MockHttpServer good, dead;
    good.script = {song(), song(), song(), song(), song()};
    dead.script = {refusal(400, "invalid_request_error", kUsageLimit)};
    c.w.portOf = {{0, good.server.serverPort()}, {2, dead.server.serverPort()}};
    c.w.after = {{1, "\tend\t2\t"}};
    c.go(6, 2);
    c.said(c.code() == "factory.spend_refusal", "stops with factory.spend_refusal, got " + c.code());
    c.said(good.requests.size() == 1 && dead.requests.size() == 1, "one request for row 1 and one for row 2");
    c.said(c.stateOf(1) == "replied" && c.stateOf(2) == "refused", "the row on its way is kept, row 2 is refused");
    for (int row = 3; row <= 6; ++row) c.noAttempt(row);
    const std::string log = readFile(c.w.run / "events.log");
    const auto refused = log.find("\tend\t2\t1\trefused");
    c.said(refused != std::string::npos && log.find("\tstart\t", refused) == std::string::npos, "no start after the refusal in events.log");
    c.said(refused != std::string::npos && log.find("\tend\t1\t1\treplied", refused) != std::string::npos, "row 1 ended after the refusal");
    c.always(6, good.requests.size() + dead.requests.size());
}
}  // namespace

MG_TEST_MAIN_ARGS(spend_stop_http_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const fs::path root = fs::temp_directory_path() / ("mg_spend_stop_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    std::ofstream(root / "mock.json", std::ios::binary) << R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})";
    {
        // The only case that shows that the run does not always stop after two requests.
        Case c(root, "all_good");
        fourRows(c, song(), 4);
        c.said(c.result.ok() && c.result.value().state == "done" && c.result.value().exitCode == 0, "the run is done, got " + c.code());
        for (int row = 1; row <= 4; ++row) c.said(c.stateOf(row) == "replied", "row " + std::to_string(row) + " replied");
    }
    spendRefusal(root, "spend_400", kUsageLimit);
    spendRefusal(root, "credit_400", kCredit);
    {
        Case c(root, "rate_429");
        fourRows(c, refusal(429, "rate_limit_error", "Too many requests.", "retry-after: 1\r\n"), 2);
        c.said(c.code() == "factory.rate_limited" && c.result.ok() && c.result.value().state == "paused", "pauses, got " + c.code());
        c.said(c.stateOf(1) == "replied" && c.stateOf(2) == "refused" && c.classOf(2) == "rate_limit", "row 2 is rate limited, got " + c.classOf(2) + "/" + c.stateOf(2));
        c.noAttempt(3);
        c.noAttempt(4);
    }
    {
        // MG-5006 FR-003: any other failure stops the batch too. The number of requests is that of spend_400, so the class, the
        // state and the words of the stop tell the two apart.
        Case c(root, "plain_400");
        fourRows(c, refusal(400, "invalid_request_error", "messages: field required"), 2);
        c.said(c.code() == "factory.unknown_failure" && c.result.ok() && c.result.value().state == "stopped" && c.result.value().exitCode == 5,
               "stops as an unknown failure with exit 5, got " + c.code());
        c.said(c.result.ok() && c.result.value().message.find("spend") == std::string::npos, "the stop names no spend refusal");
        c.said(c.stateOf(1) == "replied" && c.stateOf(2) == "failed", "row 1 replied, row 2 failed");
        c.said(c.classOf(2) == "other", "row 2 is no spend refusal, got " + c.classOf(2));
        c.noAttempt(3);
        c.noAttempt(4);
    }
    twoJobs(root);
    std::error_code ec;
    if (failures == 0) fs::remove_all(root, ec);
    else std::printf("files kept in %s\n", root.string().c_str());
    if (failures) return 1;
    std::printf("spend_stop_http_check: OK\n");
    return 0;
}
