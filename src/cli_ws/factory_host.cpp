// MG-3656: the factory's Claude Code CLI route in midigenesis_ws (FR-013). It wraps the MG-1208 provider built through the
// provider factory's experiment_cli entry point (owner Q2: batch lanes), so every rule of that path holds: research's
// isolation flags, never --bare, the auth preflight that refuses when an API-key variable is set, one bounded child per
// cell, no retry and no resend. The program is found by the studio route's finder (`claude --version`, the only extra
// start, in the allowlisted src/qt) and its version must equal the arm's. `--fake-claude PROGRAM` runs the test fake
// (`PROGRAM fake_claude_cli`): every response and record is then a mock and never counts as a real model.
#include "factory_host.h"

#include <QString>

#include <algorithm>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::wscli {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using namespace mg::ai;
using namespace mg::qt;

namespace {

struct CliRouteFacts {
    CliProgram program;
    std::string model, effort;
    int maxTokens = 8192;
    int timeoutMs = 600000;
};

class CliSender : public fac::RouteSender {
public:
    explicit CliSender(const CliRouteFacts& f) : f_(f) {}
    fac::SendOutcome send(const StructuredRequest& req, const fs::path& attemptDir) override {
        fac::SendOutcome o;
        ClaudeCodeCliConfig cfg;
        cfg.run.program = f_.program.program;
        cfg.run.programPrefixArgs = f_.program.prefixArgs;
        cfg.run.cliVersion = f_.program.cliVersion;
        cfg.run.timeoutMs = f_.timeoutMs;
        cfg.run.idleTimeoutMs = f_.timeoutMs;  // MG-3668: the arm's wall limit is the only limit of a factory call
        cfg.run.endProcessTree = true;        // MG-3668: the call and everything it started end at the limit
        cfg.run.extraEnv = f_.program.extraEnv;
        cfg.run.transcriptDir = QString::fromStdString(pathToUtf8(attemptDir));
        cfg.run.transcriptName = QStringLiteral("stream.jsonl");
        const std::string expected = req.turns.empty() ? std::string() : req.turns.front().text;
        cfg.run.checkTransmitted = [expected](const std::string& transmitted) -> ProviderFailure {
            if (transmitted == expected) return ProviderFailure{};
            return makeFailure(FailureKind::PolicyRefused, "factory.transmit_mismatch",
                               "the bytes about to be sent differ from the planned request; nothing was started");
        };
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
        o.response = chain.value()->send(req);
        Json cell;
        if (auto* cli = dynamic_cast<ClaudeCodeCliProvider*>(&chain.value()->adapter())) cell = cli->lastCellRecord();
        auto stream = platform::readLimited(attemptDir / "stream.jsonl", std::size_t{64} << 20);
        if (stream.ok()) o.turns = fac::assistantTurnTexts(stream.value());
        o.identity = Json(JsonObject{{"route", Json("cli")},
                                     {"mock", Json(f_.program.fake)},
                                     {"cli_version", Json(f_.program.cliVersion)},
                                     {"cell", cell}});
        return o;
    }

private:
    CliRouteFacts f_;
};

class CliRoute : public fac::Route {
public:
    explicit CliRoute(CliRouteFacts f) : f_(std::move(f)) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return f_.program.fake; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override {
        return Json(JsonObject{{"route", Json("cli")}, {"mock", Json(f_.program.fake)}, {"cli_version", Json(f_.program.cliVersion)},
                               {"program_sha256", Json(cliBinarySha256(f_.program.program))}, {"model", Json(f_.model)}});
    }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<CliSender>(f_); }

private:
    CliRouteFacts f_;
};

}  // namespace

mg::cli::HostRoutes factoryHostRoutes() {
    return [](const fac::Arm& arm, const fs::path&, const std::map<std::string, std::string>& opt)
               -> Result<std::unique_ptr<fac::Route>> {
        using R = Result<std::unique_ptr<fac::Route>>;
        if (arm.route == "mock") return fac::makeMockRoute(arm);
        if (arm.route != "cli")
            return R::fail("factory.route_unavailable", "the " + arm.route + " route is not available yet (MG-3655 adds the API route)");
        CliRouteFacts f;
        f.model = arm.model;
        f.effort = arm.effort;
        f.maxTokens = arm.maxTokens;
        f.timeoutMs = arm.wallLimitS * 1000;
        auto fake = opt.find("--fake-claude");
        if (fake != opt.end()) {
            f.program.program = QString::fromStdString(fake->second);
            f.program.prefixArgs = {QStringLiteral("fake_claude_cli")};
            f.program.fake = true;
            f.program.cliVersion = arm.cliVersion;  // the fake has no version of its own
            for (const char* name : {"FAKE_CLAUDE_FIXTURE", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_CHILD_PID"})
                if (const auto v = platform::getEnv(name)) f.program.extraEnv[name] = *v;
            // Test seam (the fake only): a wall limit in milliseconds, so a test can see a hung call ended in seconds.
            if (const auto t = opt.find("--fake-wall-limit-ms"); t != opt.end()) {
                try {
                    f.timeoutMs = std::clamp(std::stoi(t->second), 100, 600000);
                } catch (...) {
                    return R::fail("cli.usage", "--fake-wall-limit-ms is a number of milliseconds");
                }
            }
        } else {
            auto given = opt.find("--claude");
            auto prog = CliStudioRoute::findProgram(given == opt.end() ? QString() : QString::fromStdString(given->second));
            if (!prog) return R::fail("factory.cli_missing", "Claude Code was not found or did not answer --version; nothing was sent");
            if (prog->cliVersion != arm.cliVersion)
                return R::fail("factory.cli_version", "the arm names Claude Code " + arm.cliVersion + " but the program is " +
                                                          prog->cliVersion + "; a new version is a new factory arm label");
            f.program = *prog;
        }
        return R(std::unique_ptr<fac::Route>(new CliRoute(std::move(f))));
    };
}

}  // namespace mg::wscli
