// MG-3656: the factory's Claude Code CLI route in midigenesis_ws (FR-013). It wraps the MG-1208 provider built through the
// provider factory's experiment_cli entry point (owner Q2: batch lanes), so every rule of that path holds: research's
// isolation flags, never --bare, the auth preflight that refuses when an API-key variable is set, one bounded child per
// cell, no retry and no resend. The program is found by the studio route's finder (`claude --version`, the only extra
// start, in the allowlisted src/qt) and its version must equal the arm's. `--fake-claude PROGRAM` runs the test fake
// (`PROGRAM fake_claude_cli`): every response and record is then a mock and never counts as a real model.
#include "factory_host.h"

#include <QString>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <memory>
#include <mutex>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/factory_cli_route.h"

namespace mg::wscli {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using namespace mg::ai;
using namespace mg::qt;

namespace {
// The test fake (`PROGRAM fake_claude_cli`) with its replay settings; every response and record is a mock.
CliProgram fakeProgram(const std::string& path, const std::string& cliVersion, std::initializer_list<const char*> settings) {
    CliProgram p;
    p.program = QString::fromStdString(path);
    p.prefixArgs = {QStringLiteral("fake_claude_cli")};
    p.fake = true;
    p.cliVersion = cliVersion;  // the fake has no version of its own
    for (const char* name : settings)
        if (const auto v = platform::getEnv(name)) p.extraEnv[name] = *v;
    return p;
}
}  // namespace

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
        f.allowContinuation = arm.allowContinuation;
        f.timeoutMs = arm.wallLimitS * 1000;
        auto fake = opt.find("--fake-claude");
        if (fake != opt.end()) {
            f.program = fakeProgram(fake->second, arm.cliVersion,
                                    {"FAKE_CLAUDE_FIXTURE", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_CHILD_PID",
                                     "FAKE_CLAUDE_HELP", "FAKE_CLAUDE_SECOND_REPLY", "FAKE_CLAUDE_FIXTURE_SEQ",
                                     "FAKE_CLAUDE_SEQ_COUNTER", "FAKE_CLAUDE_VERSION_MARK", "FAKE_CLAUDE_WAIT_FOR",
                                     "FAKE_CLAUDE_REQUESTS", "FAKE_CLAUDE_ONE_WRITE"});  // MG-3909: per-call fixtures; MG-4462; MG-4698: starts and requests
            // Test seam (the fake only): a wall limit in milliseconds, so a test can see a hung call ended in seconds.
            if (const auto t = opt.find("--fake-wall-limit-ms"); t != opt.end()) {
                try {
                    f.timeoutMs = std::clamp(std::stoi(t->second), 100, 600000);
                } catch (...) {
                    return R::fail("cli.usage", "--fake-wall-limit-ms is a number of milliseconds");
                }
            }
            // MG-4574 test seam (the fake only): one argument added to the command line after consent, so a test sees the send refused.
            if (const auto t = opt.find("--fake-extra-arg"); t != opt.end()) f.testExtraArgs = {t->second};
            // MG-4698 test seam (the fake only): the job step of song N fails while the program runs, or after it ended by itself.
            for (const auto& [name, mode] : {std::pair<const char*, int>{"--fake-job-fail", 1}, {"--fake-job-fail-after-exit", 2}}) {
                const auto t = opt.find(name);
                if (t == opt.end()) continue;
                int n = 0;
                try { n = std::stoi(t->second); } catch (...) { n = 0; }
                if (n < 1) return R::fail("cli.usage", std::string(name) + " is a song number");
                f.testJobFailCell = n;
                f.testJobFailMode = mode;
            }
            if (const auto t = opt.find("--fake-no-output-ms"); t != opt.end()) {  // MG-4200: the same seam for the silent start
                try {
                    f.noOutputMs = std::clamp(std::stoi(t->second), 100, 600000);
                } catch (...) {
                    return R::fail("cli.usage", "--fake-no-output-ms is a number of milliseconds");
                }
            }
        } else {
            auto given = opt.find("--claude");
            auto prog = CliStudioRoute::lookForProgram(given == opt.end() ? QString() : QString::fromStdString(given->second));
            if (platform::StopKey::endNow()) return R::fail("cli.ended_now", kCliEndedBeforeStart);  // MG-4848
            if (!prog.ok() && prog.error().code == "cli.private_folder") return R::fail(prog.error().code, prog.error().message);  // MG-4816
            if (!prog.ok()) return R::fail("factory.cli_missing", "Claude Code was not found or did not answer --version; nothing was sent");
            f.program = prog.value();
        }
        // MG-4462 FR-004: the login's stored usage hold, read by the studio route's own reader (the usage state and its notes in the
        // login's share folder; no credential is read), asked before each song and again right before the program starts.
        struct HoldReader {
            std::mutex m;
            std::unique_ptr<CliStudioRoute> route;
        };
        auto holder = std::make_shared<HoldReader>();
        // No settings path: of the route's own files nothing is written. MG-4858: its look takes over the usage record that an earlier
        // version kept in the temporary folder.
        holder->route = std::make_unique<CliStudioRoute>(QString(), QString());
        holder->route->setProgram(f.program);
        f.usageHold = [holder]() -> std::optional<Error> {
            std::lock_guard<std::mutex> lock(holder->m);
            return holder->route->storedUsageHold();
        };
        f.usageStart = [holder]() -> std::optional<Error> {
            std::lock_guard<std::mutex> lock(holder->m);
            return holder->route->recordStart();
        };
        f.usageLimits = [holder](const std::string& output) {
            std::lock_guard<std::mutex> lock(holder->m);
            holder->route->keepRefusedLimits(output);
        };
        // MG-3915, MG-4116: the version, the arm's effort and the flags are checked here, before consent and before any send,
        // by the one check the studio's factory pages use too.
        return makeCheckedFactoryCliRoute(std::move(f), arm.cliVersion);
    };
}

namespace {
// MG-3773: the wait before retry `i` (ai::kUsageRetryWaitsMs). Test hook: MG_FACTORY_USAGE_RETRY_MS (0..10000) replaces
// every wait, so planted tests never sleep for real.
int usageRetryWaitMs(std::size_t i) {
    const int planned = ai::kUsageRetryWaitsMs[i];
    const auto v = platform::getEnv("MG_FACTORY_USAGE_RETRY_MS");
    if (!v || v->empty() || v->size() > 5 || v->find_first_not_of("0123456789") != std::string::npos) return planned;
    const int ms = std::stoi(*v);
    return ms <= 10000 ? ms : planned;
}
}  // namespace

mg::cli::UsageReaderMaker factoryUsageReader() {
    return [](const std::map<std::string, std::string>& opt, const fs::path& logDir, mg::cli::ReplyUsageSource* fromReply,
              mg::cli::FullUsageSource* full) -> mg::cli::UsageSource {
        // One route object per command: it holds only the program and the usage-log folder (it is never chosen, loaded
        // or saved, and holds no consent; its settings path is empty, so nothing else is ever written). FR-009: readings are taken one at a time.
        struct Reader {
            std::mutex m;
            std::unique_ptr<CliStudioRoute> route;
            bool resolved = false;
        };
        auto r = std::make_shared<Reader>();
        r->route = std::make_unique<CliStudioRoute>(QString(), QString::fromStdString(mg::pathToUtf8(logDir)));
        r->route->setKeepRawUsageReport(true);  // MG-3773
        r->route->setUsageWaitNote([](const std::string& line) { std::cerr << "note: " + line + "\n" << std::flush; });  // MG-5236
        std::optional<std::string> fake, given;
        if (auto f = opt.find("--fake-claude"); f != opt.end()) fake = f->second;
        if (auto g = opt.find("--claude"); g != opt.end()) given = g->second;
        if (fake) {
            // The fake prints a planted usage report (MG-3662 test seam); the real program never gets these. Set now (nothing is
            // started), so a planted reply never goes into the person's usage record (MG-4858).
            r->route->setProgram(fakeProgram(*fake, std::string(),
                                             {"FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_FIXTURE", "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_USAGE_ONCE",
                                              "FAKE_CLAUDE_USAGE_BUSY", "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_CHILD_PID", "FAKE_CLAUDE_COUNT",
                                              "FAKE_CLAUDE_USAGE_WAIT_FILE"}));
        }
        // MG-3929: a finished reply's rate-limit event is the after-send reading and goes to the shared file; the
        // route needs no program for it (nothing is started).
        if (fromReply)
            *fromReply = [r](const std::string& rawStream) -> std::optional<UsageReading> {
                std::lock_guard<std::mutex> lock(r->m);
                auto u = r->route->shareReplyReading(rawStream);
                if (u) u->source = u->shared ? "shared-" + u->source : u->source;
                return u;
            };
        auto readOnce = [r, fake, given](std::optional<std::int64_t> notBefore) -> std::optional<UsageReading> {
            std::lock_guard<std::mutex> lock(r->m);
            if (!r->resolved) {  // at the first reading: plan and --dry-run start nothing
                r->resolved = true;
                if (!fake) {
                    // A missing program stays unset: readUsage then logs cli.usage.reader_failed and the run pauses.
                    auto found = CliStudioRoute::lookForProgram(given ? QString::fromStdString(*given) : QString());
                    if (found.ok()) r->route->setProgram(found.value());
                    else r->route->setProgram(std::nullopt, found.error().message);
                }
            }
            // FR-005/FR-006 (MG-3908: exactly `-p /usage`, no other argument) with the route's child environment; only its
            // standard output is read. A failure (api key set, no answer, unparsable, log unwritable) gives no reading:
            // the runner pauses and sends nothing; nothing is estimated.
            const auto readNow = [&] { return notBefore ? r->route->readUsageFull(*notBefore) : r->route->readUsage(); };
            auto reading = readNow();
            // MG-3773: a reader failure (not an API-key refusal or an unwritable log) is tried again after 3 s, 30 s and
            // 60 s; each try is its own usage-log line with its reason, and the last unreadable report's masked text is
            // kept (usage-raw-<at>.txt) and named in the pause.
            std::string kept = r->route->lastUsageRawFile();
            for (std::size_t i = 0; i < ai::kUsageRetryWaitsMs.size() && !reading.ok() && reading.error().code == "cli.usage.reader_failed"; ++i) {
                for (int left = usageRetryWaitMs(i); left > 0 && !platform::StopKey::asked(); left -= 100)
                    std::this_thread::sleep_for(std::chrono::milliseconds(std::min(left, 100)));
                if (platform::StopKey::asked()) break;  // MG-4848: Ctrl+C ends the wait; no further reading
                reading = readNow();
                if (!r->route->lastUsageRawFile().empty()) kept = r->route->lastUsageRawFile();
            }
            // MG-3908: a suspected model reply (cli.usage.reader_model_reply_suspected) is never retried: the loop above
            // retries only cli.usage.reader_failed, so it was started once; the run pauses and nothing else is sent.
            if (!reading.ok()) {
                UsageReading failed;  // time 0: never a valid reading; the runner pauses with factory.usage_unknown
                if (reading.error().code == "cli.usage.reader_model_reply_suspected")
                    failed.failureNote = "Claude Code answered the usage command with text that looks like a model reply, so the command "
                                         "may have been sent to the model as a prompt (counted as a possible send in usage-log.jsonl); "
                                         "it was not tried again and nothing else was sent (" + reading.error().code + ": " +
                                         reading.error().message + ")";
                else
                    failed.failureNote = "the usage report could not be read (" + reading.error().code + ": " + reading.error().message + ")";
                // MG-3910: these two are refusals, not missing figures; a wait for the reset ends on them
                failed.neverAskAgain = reading.error().code == "cli.usage.reader_model_reply_suspected" || reading.error().code == "cli.usage.api_key_set";
                failed.askAgainAt = r->route->nextUsageReadDue();
                if (!kept.empty()) failed.failureNote += "; its text is kept in " + kept;
                return failed;
            }
            UsageReading u = reading.value();
            u.source = u.shared ? "shared-" + u.source : "reader";  // FR-007: the record's usage_source (MG-3929: shared named)
            return u;
        };
        if (full) *full = [readOnce](std::int64_t notBefore) { return readOnce(notBefore); };  // MG-4573 (ruling 356)
        return [readOnce]() { return readOnce(std::nullopt); };
    };
}

int factoryClearSuspectedStop(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    std::optional<std::string> fake;
    for (std::size_t i = 2; i < args.size(); ++i) {
        if (args[i] == "--clear-suspected") continue;
        if (args[i] == "--fake-claude" && i + 1 < args.size()) {
            fake = args[++i];
        } else {
            err << "{\"error\":{\"code\":\"cli.usage\",\"message\":\"usage: factory usage --clear-suspected [--fake-claude PATH]\"}}\n";
            return 2;
        }
    }
    // No program is started: the route only needs the login's settings folder and the share folder (a planted stand-in
    // uses the test share folder, MG_TEST_USAGE_SHARE_DIR).
    CliStudioRoute route{QString(), QString()};
    if (fake) route.setProgram(fakeProgram(*fake, std::string(), {}));
    const auto cleared = route.clearSuspectedStop();
    if (!cleared.ok()) {
        err << "{\"error\":{\"code\":\"" << cleared.error().code << "\",\"message\":" << Json(cleared.error().message).dump() << "}}\n";
        return 2;
    }
    out << (cleared.value() ? "folder stop cleared: the failed-read count stays as it was, and the next run may start one usage read\n"
                            : "no folder stop was set\n");
    return 0;
}

}  // namespace mg::wscli
