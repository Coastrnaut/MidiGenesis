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
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/factory_cli_route.h"

namespace mg::wscli {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using namespace mg::ai;
using namespace mg::qt;

mg::cli::HostRoutes factoryHostRoutes() {
    return [](const fac::Arm& arm, const fs::path&, const std::map<std::string, std::string>& opt)
               -> Result<std::unique_ptr<fac::Route>> {
        using R = Result<std::unique_ptr<fac::Route>>;
        if (arm.route == "mock") return fac::makeMockRoute(arm);
        if (arm.route != "cli")
            return R::fail("factory.route_unavailable", "the " + arm.route + " route is not available yet (MG-3655 adds the API route)");
        FactoryCliRouteFacts f;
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
            if (!ai::sameCliVersion(prog->cliVersion, arm.cliVersion))
                return R::fail("factory.cli_version", "the arm names Claude Code " + arm.cliVersion + " but the program is " +
                                                          prog->cliVersion + "; a new version is a new factory arm label");
            f.program = *prog;
        }
        return R(makeFactoryCliRoute(std::move(f)));
    };
}

}  // namespace mg::wscli
