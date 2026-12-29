#pragma once
// MG-3656: the `factory` commands, shared by `midigenesis` (mock route) and `midigenesis_ws` (mock and Claude Code CLI
// routes). Contract: specs/3656-mg-3656-factory-batch/contracts/factory.md.
#include <functional>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"

namespace mg::cli {

// The routes a host offers; `options` are the command's options (for example --claude PATH).
using HostRoutes = std::function<Result<std::unique_ptr<ai::factory::Route>>(
    const ai::factory::Arm&, const std::filesystem::path& runDir, const std::map<std::string, std::string>& options)>;

// MG-3669: starts this program once more with `args` (everything after the program name, without --detach), detached
// from the terminal; returns the new process number. Only midigenesis_ws offers one.
using Detacher = std::function<Result<long long>(const std::vector<std::string>& args)>;

// MG-3769: `--auto-usage` asks the host for a usage reader: a function that runs Claude Code's own usage report and
// returns the reading (source "reader"), or nothing when the reading failed (the runner then pauses and sends nothing).
// `logDir` gets one usage-log line per attempt. Only midigenesis_ws offers one; it reads no file but the report output.
using UsageSource = std::function<std::optional<ai::UsageReading>()>;
// MG-3929: `fromReply`, when not null, receives the reader's after-send source from a reply's rate-limit event.
using ReplyUsageSource = std::function<std::optional<ai::UsageReading>(const std::string& rawStream)>;
// MG-4573 (ruling 356): `full`, when not null, receives the full reading (no shared reading without a five-hour figure or
// read before its argument, in seconds).
using FullUsageSource = std::function<std::optional<ai::UsageReading>(std::int64_t notBefore)>;
using UsageReaderMaker = std::function<UsageSource(const std::map<std::string, std::string>& options, const std::filesystem::path& logDir,
                                                   ReplyUsageSource* fromReply, FullUsageSource* full)>;

// MG-3679: the running program's file, hashed into the run envelope's builds (unset or unreadable: "unknown").
void setFactoryProgram(const std::filesystem::path& program);

// args: everything after `factory`. Returns the exit code.
int runFactoryCommand(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, const HostRoutes& routes,
                      const Detacher& detach = {}, const UsageReaderMaker& usageReader = {});

// The Qt-free host's routes: the mock route only; cli and api name the host that has them (exit 7).
HostRoutes mockOnlyRoutes();
// True for the batch runner's own subcommands (plan, run, rerun, usage, consent, release, status, watch, pause, resume,
// stop); `midigenesis factory` sends every other subcommand to MG-3653's brief/pool/record commands.
bool isFactoryBatchCommand(const std::string& sub);

}  // namespace mg::cli
