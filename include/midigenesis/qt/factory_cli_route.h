#pragma once
// MG-3656 / MG-3665: the song factory's Claude Code CLI route, shared by `midigenesis_ws factory` and the studio's
// "ask for N" view (one route, one runner). It wraps the MG-1208 provider built through the provider factory's
// experiment_cli entry point, so every rule of that path holds: research's isolation flags, never --bare, the auth
// preflight that refuses when an API-key variable is set, one bounded child per cell, no retry and no resend, and the
// bytes about to be sent must equal the planned request. A fake program makes every response and record a mock.
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/cli_studio_route.h"

namespace mg::qt {

struct FactoryCliRouteFacts {
    CliProgram program;
    std::string model, effort;
    int maxTokens = 8192;
    int timeoutMs = 600000;
    int noOutputMs = static_cast<int>(mg::ai::factory::kNoOutputSeconds) * 1000;  // MG-4200 (a test sets less)
    bool allowContinuation = false;  // MG-3912: the arm's setting; false ends the call when Claude Code continues by itself
    // MG-4227, MG-4279: set by the studio (its stored network mode is Offline or "Local only"); each send is then refused
    // (net.offline, net.local_only) before any program starts. Unset (the command line): no check.
    NetworkCheck offline;
    // MG-4574 test seam: arguments added to the command line of a send through the fake program only (never the product route).
    std::vector<std::string> testExtraArgs;
    // MG-4698 test seam: the job step of the send for this cell number (0 none) fails, in mode testJobFailMode (1 while the
    // program runs, 2 after it ended by itself). The fake program only (never the product route).
    int testJobFailCell = 0;
    int testJobFailMode = 0;
    // MG-4462: the login's stored usage hold (CliStudioRoute::storedUsageHold), asked by the runner before each song and again right
    // before the program starts, after the program check (MG-4116) and the Offline look. Unset: no hold (tests of other rules).
    std::function<std::optional<mg::Error>()> usageHold;
    // MG-4858: CliStudioRoute::recordStart, called last before each start. Every product caller sets it with usageHold.
    std::function<std::optional<mg::Error>()> usageStart;
    // MG-4858 (ruling 332): given what each started call wrote, so a limit that refused it is stored (CliStudioRoute::keepRefusedLimits).
    // Set by the command line, whose typed figures come without a usage reader; the studio's pages always have one.
    std::function<void(const std::string& output)> usageLimits;
};

// MG-4116: may the factory use this program for an arm that names `armVersion` (none: the arm is made from the program as it
// is) and `effort` (empty: none)? The one check for the command line, the studio's Run page and its Ask view, and again
// before every song. It asks the program (CliStudioRoute::confirmProgram, which puts what it learns into `program`) and gives
// a refusal, or nothing:
// factory.cli_version (another version than the arm's), factory.cli_effort_unavailable (MG-3915: the help does not list the
// arm's effort), cli.flags_missing (the help does not confirm a flag every call needs), or confirmProgram's other codes.
std::optional<Error> factoryProgramRefusal(CliProgram& program, const std::optional<std::string>& armVersion, const std::string& effort);

// The route for a run: factoryProgramRefusal first, so before consent and before any song; then makeFactoryCliRoute. The
// product calls only this one.
Result<std::unique_ptr<mg::ai::factory::Route>> makeCheckedFactoryCliRoute(FactoryCliRouteFacts facts, const std::string& armVersion);

// The route itself, without the check at its making (its sends still ask before every song). Tests only.
std::unique_ptr<mg::ai::factory::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts);

// MG-3719: the route's transmit check for one planned request. It expects exactly mg::ai::cliTransmittedText(the planned
// system text, the planned user turn), the bytes the invoker transmits; any difference refuses the send with
// factory.transmit_mismatch before the program starts. The route uses it for every send; tests call it directly.
std::function<mg::ai::ProviderFailure(const std::string&)> makeFactoryTransmitCheck(const mg::ai::StructuredRequest& planned);

}  // namespace mg::qt
