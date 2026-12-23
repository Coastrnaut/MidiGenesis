// MG-3656 / MG-3665: the factory's Claude Code CLI route (see factory_cli_route.h).
#include "midigenesis/qt/factory_cli_route.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::qt {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using namespace mg::ai;

namespace {

class CliSender : public fac::RouteSender {
public:
    explicit CliSender(const FactoryCliRouteFacts& f) : f_(f) {}
    fac::SendOutcome send(const StructuredRequest& req, const fs::path& attemptDir) override {
        fac::SendOutcome o;
        if (auto off = offlineRefusal(f_.offline)) {  // MG-4227: Offline chosen in the studio while the run goes; nothing starts
            o.response.failure = makeFailure(FailureKind::PolicyRefused, off->code, off->message);
            return o;
        }
        ClaudeCodeCliConfig cfg;
        cfg.run.program = f_.program.program;
        cfg.run.programPrefixArgs = f_.program.prefixArgs;
        cfg.run.cliVersion = f_.program.cliVersion;
        cfg.run.timeoutMs = f_.timeoutMs;
        cfg.run.idleTimeoutMs = f_.timeoutMs;  // MG-3668: the arm's wall limit is the only limit of a factory call
        cfg.run.endProcessTree = true;        // MG-3668: the call and everything it started end at the limit
        cfg.run.endAtContinuation = !f_.allowContinuation;  // MG-3912
        cfg.run.extraEnv = f_.program.extraEnv;
        cfg.run.environmentSource = f_.program.environmentSource;  // as the studio route (test seam; default: this process)
        cfg.run.transcriptDir = QString::fromStdString(pathToUtf8(attemptDir));
        cfg.run.transcriptName = QStringLiteral("stream.jsonl");
        cfg.run.onContinuation = onContinuation;  // MG-3930
        cfg.run.checkTransmitted = makeFactoryTransmitCheck(req);  // MG-3719: system text, blank line, request
        cfg.model = QString::fromStdString(f_.model);
        cfg.maxTokens = f_.maxTokens;
        cfg.effort = QString::fromStdString(f_.effort);
        cfg.support = f_.program.support;
        cfg.consent = [] { return true; };  // the run checked consent.json before any send (FR-014)
        cfg.fake = f_.program.fake;
        cfg.cliVersion = f_.program.cliVersion;
        ProviderChainOptions po;
        po.entry = ProviderEntryPoint::ExperimentCli;
        po.retryOwner = RetryOwner::DurablePolicy;  // one call per send: never retried or resent
        po.claudeCli = cfg;
        PrivacyPolicy privacy = defaultPrivacyPolicy();
        privacy.maxTurnChars = std::max<std::size_t>(privacy.maxTurnChars, std::size_t{1} << 20);  // never cut a planned request
        po.privacy = privacy;
        ProviderFactory factory;
        auto chain = factory.build(std::move(po));
        if (!chain) {
            o.response.failure = makeFailure(FailureKind::PolicyRefused, chain.error().code, chain.error().message);
            return o;
        }
        // MG-4227 layer 2: while the program runs, the studio's Offline check is read about every 250 ms; Offline ends the
        // program as a cancel does (own PID only; what arrived stays, nothing is resent) and the send reports net.offline.
        auto* running = dynamic_cast<ClaudeCodeCliProvider*>(&chain.value()->adapter());
        std::atomic<bool> stoppedOffline{false};
        std::mutex m;
        std::condition_variable cv;
        bool done = false;
        std::thread watch;
        if (f_.offline && running)
            watch = std::thread([&] {
                std::unique_lock lock(m);
                while (!cv.wait_for(lock, std::chrono::milliseconds(250), [&] { return done; })) {
                    if (!f_.offline()) continue;
                    stoppedOffline = true;
                    running->cancel();
                    return;
                }
            });
        o.response = chain.value()->send(req);
        if (watch.joinable()) {
            {
                std::lock_guard lock(m);
                done = true;
            }
            cv.notify_all();
            watch.join();
        }
        if (stoppedOffline) {
            o.response.ok = false;
            o.response.failure = makeFailure(FailureKind::Offline, "net.offline",
                                             "networking was turned off while Claude Code ran; the program was stopped and nothing is resent");
        }
        Json cell;
        if (auto* cli = running) {
            cell = cli->lastCellRecord();
            // MG-3719: the model was reached only when the program started; the served model is the one the stream
            // reported, never the pinned model the provider fills in on a failure.
            o.reachedModel = cli->lastStarted();
            o.response.model = cli->lastStarted() ? cli->lastStreamModel() : std::string();
            // MG-3930: from memory, so a file that could not be stored hides nothing
            if (cli->lastStarted()) {
                o.streamUnsaved = cli->lastTranscriptUnsaved();
                o.turns = fac::assistantTurnTexts(cli->lastOutput());
                o.facts = fac::streamFacts(cli->lastOutput());
            }
        }
        // MG-3656 amendment 002: the stream's total_cost_usd (an estimate on a subscription, never booked) is the send's cost
        if (cell.isObject() && cell["cost_estimate_usd"].isNumber()) o.costUsdEq = cell["cost_estimate_usd"].asDouble();
        else if (cell.isObject() && cell["stream"].isObject() && cell["stream"]["cost_estimate_usd"].isNumber())
            o.costUsdEq = cell["stream"]["cost_estimate_usd"].asDouble();
        if (cell.isObject() && cell["stream"]["limit"].isObject()) o.limit = cell["stream"]["limit"];  // MG-4047
        if (cell.isObject()) o.errorKey = cell["stream"]["error_key"].asString();
        o.identity = Json(JsonObject{{"route", Json("cli")},
                                     {"mock", Json(f_.program.fake)},
                                     {"cli_version", Json(f_.program.cliVersion)},
                                     {"cell", cell}});
        return o;
    }

private:
    FactoryCliRouteFacts f_;
};

class CliRoute : public fac::Route {
public:
    explicit CliRoute(FactoryCliRouteFacts f) : f_(std::move(f)) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return f_.program.fake; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override {
        return Json(JsonObject{{"route", Json("cli")}, {"mock", Json(f_.program.fake)}, {"cli_version", Json(f_.program.cliVersion)},
                               {"program_sha256", Json(cliBinarySha256(f_.program.program))}, {"model", Json(f_.model)}});
    }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<CliSender>(f_); }

private:
    FactoryCliRouteFacts f_;
};

}  // namespace

std::function<ProviderFailure(const std::string&)> makeFactoryTransmitCheck(const StructuredRequest& planned) {
    const std::string expected = cliTransmittedText(planned.system, planned.turns.empty() ? std::string() : planned.turns.front().text);
    return [expected](const std::string& transmitted) -> ProviderFailure {
        if (transmitted == expected) return ProviderFailure{};
        return makeFailure(FailureKind::PolicyRefused, "factory.transmit_mismatch",
                           "the bytes about to be sent differ from the planned request; nothing was started");
    };
}

std::unique_ptr<fac::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts) {
    return std::unique_ptr<fac::Route>(new CliRoute(std::move(facts)));
}

}  // namespace mg::qt
