// MG-3656: `factory plan|run|rerun|usage|consent|status|pause|resume|stop` (see factory_batch_cli.h). Exit codes: 0 done, 3 a
// cell pending, uncertain or failed, 4 paused, 5 stopped, 2 refused or usage error, 7 route not in this host.
#include "factory_batch_cli.h"

#include "midigenesis/ai/arm_envelope.h"

#include <chrono>
#include <ctime>
#include <map>
#include <set>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/orchestration/factory_accepted_cost.h"
#include "midigenesis/orchestration/factory_ask_plan.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_cells.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_song_cost.h"
#include "midigenesis/orchestration/factory_songs.h"
#include "midigenesis/workspace/consent_store.h"

#include "option_table.h"

namespace mg::cli {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {

fs::path& factoryProgram() {
    static fs::path p;
    return p;
}

int refuse(std::ostream& err, const std::string& code, const std::string& message) {
    err << Json(JsonObject{{"error", Json(JsonObject{{"code", Json(code)}, {"message", Json(message)}})}}).dump() << "\n";
    if (code == "factory.route_unavailable") return 7;
    return 2;
}

const char* kUsage =
    "usage: factory ask --arm ARM.json --run NEW_DIR --sentence \"make 12 funk songs ...\" [--seed S]\n"
    "       factory plan --arm ARM.json --pool POOL.json --run DIR [--pilot N] [--purpose study|pilot|smoke|dev|conformance]\n"
    "            [--protocol-sha256 H --pin-lock-sha256 H (study only)] [--dialect funk|industrial|mixed]\n"
    "            [--cap-usd-eq X --cell-worst-usd-eq W (pinned in the plan; run and rerun keep it)]\n"
    "            [--unsent-from OLD_DIR (only the unsent songs of that run folder, with the same POOL.json; after the approval\n"
    "             OLD_DIR doesn't send them any more)]\n"
    "       factory run --arm ARM.json --pool POOL.json --run DIR [--jobs 1..16] [--cap-cells N] [--dry-run] [--claude PATH]\n"
    "            [--quiet-dir DIR (default MG_BUILD_TOKEN_DIR)] [--consent-max-age-hours 1..168 (default 24)] [--auto-usage]\n"
    "       (--dry-run of run and interleave writes the plan for your approval, like `factory plan`; it sends and starts nothing)\n"
    "       factory rerun --arm ARM.json --pool POOL.json --run DIR --cell N [--claude PATH] [--quiet-dir DIR] [--auto-usage]\n"
    "            [--pay-again]   (also when the answer to this song is already stored, when its last send has no known end and may\n"
    "             already have been paid for, or when a usage limit stopped it after an answer; without it the rerun says so\n"
    "             and stops)\n"
    "       (each song is sent once; a song that you rerun is sent again with the same text and is paid again, and the approval\n"
    "        of the plan covers it; --cap-cells counts the sends of this start only)\n"
    "       factory release --run DIR --author NAME\n"
    "       factory accept-join --run DIR --cell N [--author NAME --joined-sha256 SHA]   (MG-3912: read the seams, then accept)\n"
    "       factory accept-retry --run DIR --cell N --author NAME --reply-sha256 SHA   (MG-4119: an answer of Claude Code's own second try)\n"
    "       factory usage --run DIR --five-hour P --weekly P\n"
    "       factory usage --clear-suspected [--fake-claude PATH]   (midigenesis_ws only, MG-4108: clears the folder stop)\n"
    "       factory consent --run DIR --plan-sha256 SHA\n"
    "       factory status --run DIR [--attention [--stall-minutes 1..240]] [--json]\n"
    "       factory pause|resume|stop --run DIR\n"
    "       factory watch --run DIR [--once] [--stall-minutes 1..240]\n"
    "       factory cells --run DIR | --check FILE [--json]   (MG-3526: each cell's charge, estimate, settings and state;\n"
    "       MG-4164: answers after a safety stop are their own group; --json also lists the group's cells)\n"
    "       factory models [--claude PATH] [--json]   (MG-3909: the model ids in the installed CLI package; no send, no start)\n"
    "       factory song-usage --run DIR [--json]   (MG-1378: reported tokens per song and each value's origin; missing is never 0)\n"
    "       factory accepted-cost --run DIR [--picks] [--json]   (MG-1376: the cost per accepted song, with its retries, the songs thrown\n"
    "       away and the attempts on another route; an unknown cost is never 0; writes nothing in DIR)\n"
    "       factory song-cost --run DIR [--picks] [--json]   (MG-4019: the cost per attempted and per accepted song, how long the\n"
    "       attempts took, the figures per route, and what became of every planned song; writes nothing in DIR)\n"
    "       factory endcheck --run DIR [--out FILE]   (MG-1333: the end check of a finished block; hashes only, writes nothing in DIR)\n"
    "       factory interleave --plan INTERLEAVE.json --out DIR [--dry-run] [--cap-cells N] [--unattended] [--claude PATH]\n"
    "                          [--order ORDER.json] [--purpose P] [--protocol-sha256 H --pin-lock-sha256 H] [--auto-usage]\n"
    "       (run and interleave take --wait-for-reset [--reset-poll-minutes 5..120 (default 10)]\n"
    "        [--reset-max-wait-hours 1..192 (default 168)] with --auto-usage: when weekly usage is at 100% or five-hour usage\n"
    "        is at the pause limit, the run waits paused, reads only the usage report at that interval, and after the reset\n"
    "        checks plan and consent again and sends the cells it has not sent; nothing is sent twice)\n"
    "       (run and rerun take --detach in midigenesis_ws: the runner continues on its own)\n"
    "       (--auto-usage, midigenesis_ws only: read Claude Code's usage report (`claude -p /usage`, no other argument) before\n"
    "        and after every send instead of a typed `factory usage` reading; the 100% weekly stop and the five-hour pause still\n"
    "        apply; a failed reading pauses; a model-like answer is cli.usage.reader_model_reply_suspected, never retried, and\n"
    "        stops every usage read of the login until `factory usage --clear-suspected`; after 8 failed reads in a row no\n"
    "        read starts for 30 minutes (cli.usage.folder_limit); a read whose start record cannot be written is never\n"
    "        started (cli.usage.start_record_unwritable))\n"
    "       (run, rerun and interleave take --gate-ref TEXT: the gate record of this build, recorded as gated in every\n"
    "        attempt's build block; without it the build is recorded as not gated)\n";

// MG-5375: whether the approval covers the command lines of this plan. A plan without them (a mock arm) prints nothing new.
std::string commandLinesLine(const std::filesystem::path& run) {
    auto text = platform::readLimited(run / "run.json", std::size_t{64} << 20);
    const auto pin = text.ok() ? Json::parse(text.value()) : Result<Json>::fail("factory.run", "no plan");
    if (!pin.ok() || pin.value()["cells"].size() == 0 || !pin.value()["cells"].asArray().front().contains("argv_sha256")) return "";
    return pin.value()["plan_version"].asInt(1) >= fac::kPlanVersionArgv
               ? "your approval of this plan covers the command lines too\n"
               : "your approval doesn't cover the command lines; each one is compared with the plan right before its song is sent\n";
}

// MG-3909: the plan line of an alias arm (fixed-id arms print nothing new).
std::string aliasLine(const fac::Arm& a) {
    return "model: alias: " + a.modelAlias + " (the CLI resolves it at send time; each cell records the model that answered)\n";
}

// MG-5323: the planned use per song switches the first song alone off, so the person sees it before the approval ("" when the arm has none).
std::string plannedUseLine(const fac::Arm& a) {
    if (!a.usagePointsPerSong) return "";
    const mg::Json& arm = a.json;  // the number as it is written in the plan
    return "planned use of one song: " + arm["usage_points_per_song"].dump() + "% of the five-hour window; songs go side by side from the start by this number\n" +
           (*a.usagePointsPerSong < 1 ? "note: that is less than 1%. If a song takes more, the songs made at once can pass the limit; they are then cut off, and paid for.\n" : "");
}

std::optional<long long> number(const std::string& s) {
    if (s.empty() || s.size() > 12) return std::nullopt;
    for (char c : s)
        if (c < '0' || c > '9') return std::nullopt;
    return std::stoll(s);
}
std::optional<double> percent(const std::string& s) {
    try {
        std::size_t used = 0;
        double v = std::stod(s, &used);
        if (used != s.size()) return std::nullopt;
        return v;
    } catch (...) {
        return std::nullopt;
    }
}

// MG-3912: shown by ask, plan and consent when the arm allows it.
constexpr const char* kContinuationLine =
    "continuation: allowed (Claude Code may use extra replies past the output limit; each one can cost up to max_tokens again)\n";
// MG-4251: shown by ask, plan and consent when the arm names checks that hold a joined song.
std::string joinChecksLine(const mg::Json& arm) {  // the arm as planned; read only
    std::string all;
    if (const mg::Json& names = arm["join_checks"]; names.isArray())
        for (const auto& n : names.asArray()) all += (all.empty() ? "" : ", ") + n.asString();
    return all.empty() ? all : "join checks that hold a song: " + all + "\n";
}
void warnContinuation(std::ostream& err, const fac::Arm& arm) {  // MG-3912 FR-027: words only
    if (const std::string w = fac::continuationWarning(arm); !w.empty()) err << "warning: " << w << "\n";
}

// MG-3665 "ask for N songs", the runner half: one sentence ("make 12 funk songs with a long intro") becomes an MG-3653
// brief pool of that kind, a cell list carrying the person's other words on every brief, and a planned run with a pilot
// of min(4, N). Nothing is sent: the plan is shown once for one approval (factory consent, owner decision 201), then
// factory run sends the pilot and waits for factory release (FR-017).
int askCommand(std::map<std::string, std::string>& opt, const fs::path& run, std::int64_t now, std::ostream& out, std::ostream& err) {
    if (!opt.count("--arm") || !opt.count("--sentence")) return refuse(err, "cli.usage", "ask needs --arm ARM.json and --sentence TEXT");
    auto req = mg::ai::parseBatchRequest(opt["--sentence"]);
    if (!req.ok()) return refuse(err, req.error().code, req.error().message);
    if (!req.value())
        return refuse(err, "factory.ask.not_batch",
                      "the sentence names no count of songs of a known kind (for example \"make 12 funk songs\"); nothing was planned");
    const auto& b = *req.value();
    auto arm = fac::readArm(pathFromUtf8(opt["--arm"]));
    if (!arm.ok()) return refuse(err, arm.error().code, arm.error().message);
    if (!arm.value().sheetSha256.empty())  // MG-3654 amendment 006: ask plans create-v1 cells only
        return refuse(err, "factory.sheet_ask", "factory ask plans create-v1 requests; give a sheet arm an MG-3653 brief pool with factory plan");
    std::uint64_t seed = static_cast<std::uint64_t>(now);
    if (opt.count("--seed")) {
        auto s = number(opt["--seed"]);
        if (!s) return refuse(err, "cli.usage", "--seed is a whole number");
        seed = static_cast<std::uint64_t>(*s);
    }
    auto plan = mg::factory::planAsk(b, arm.value(), run, seed);
    if (!plan.ok()) return refuse(err, plan.error().code, plan.error().message);
    const int pilot = plan.value().pilot;
    const auto& a = arm.value();
    out << "songs " << b.count << " (" << b.profile << ")" << (b.note.empty() ? "" : ", note: " + b.note) << "\n";
    out << "pilot " << pilot << (pilot < b.count ? "; the other " + std::to_string(b.count - pilot) + " wait for factory release" : "; no release step")
        << "\n";
    out << "arm " << a.route << " " << a.model << " sheet " << a.sheet << " label " << a.label << "\n";
    if (!a.modelAlias.empty()) out << aliasLine(a);  // MG-3909
    out << "jobs " << fac::kDefaultJobs << " (at most " << fac::kMaxJobs << ")\n" << plannedUseLine(a);
    if (a.route == "cli")
        out << "guard: pause at " << a.pauseLimit << "% of the five-hour window, stop at " << mg::ai::kCliWeeklyStopPercent
            << "% of the week; consent before the first send\n";
    out << "worst case: " << b.count << " sends of at most " << a.maxTokens << " output tokens each\n" << fac::kRestartCostText << "\n";
    if (a.allowContinuation) out << kContinuationLine << joinChecksLine(a.json);
    warnContinuation(err, a);
    out << "plan sha256 " << plan.value().planSha256 << "\n";
    out << "nothing was sent. Approve once: factory consent --run " << opt["--run"] << " --plan-sha256 " << plan.value().planSha256
        << "\nthen: factory run --arm " << opt["--arm"] << " --pool " << (run / "cells.json").generic_string() << " --run " << opt["--run"] << "\n";
    return 0;
}

// MG-3910: the options of --wait-for-reset; returns what is wrong with them, "" when they are fine.
std::string readResetWait(const std::string& sub, const std::map<std::string, std::string>& opt, fac::RunOptions& ro) {
    const bool wait = opt.count("--wait-for-reset") > 0;
    for (const char* k : {"--wait-for-reset", "--reset-poll-minutes", "--reset-max-wait-hours", "--fake-reset-poll-seconds",
                          "--fake-reset-max-wait-seconds"}) {
        if (!opt.count(k)) continue;
        if (sub != "run" && sub != "interleave") return std::string(k) + " belongs to factory run and factory interleave only";
        if (!wait) return std::string(k) + " needs --wait-for-reset";
    }
    if (!wait) return "";
    if (!opt.count("--auto-usage")) return "--wait-for-reset needs --auto-usage: without the usage report the reset cannot be seen";
    struct Limit {
        const char* name;
        int low, high, unit;
        std::int64_t& seconds;
        bool fakeOnly;  // test seam: short times, for the fake Claude program only
    };
    for (const Limit& l : {Limit{"--reset-poll-minutes", fac::kResetPollMinutesLow, fac::kResetPollMinutesHigh, 60, ro.resetPollSeconds, false},
                           Limit{"--reset-max-wait-hours", fac::kResetMaxWaitHoursLow, fac::kResetMaxWaitHoursHigh, 3600, ro.resetMaxWaitSeconds, false},
                           Limit{"--fake-reset-poll-seconds", 1, 600, 1, ro.resetPollSeconds, true},
                           Limit{"--fake-reset-max-wait-seconds", 1, 3600, 1, ro.resetMaxWaitSeconds, true}}) {
        const auto given = opt.find(l.name);
        if (given == opt.end()) continue;
        if (l.fakeOnly && !opt.count("--fake-claude")) return std::string(l.name) + " is a test option of --fake-claude";
        const auto n = number(given->second);
        if (!n || *n < l.low || *n > l.high)
            return std::string(l.name) + " is " + std::to_string(l.low) + ".." + std::to_string(l.high);
        l.seconds = *n * l.unit;
    }
    if (ro.resetPollSeconds > ro.resetMaxWaitSeconds) return "the time between two usage readings is longer than the longest wait";
    ro.waitForReset = true;
    return "";
}

// MG-4848: Ctrl+C while songs are sent. The first press is the Stop that a window of the studio gives (MG-4852).
struct RunStopKey {
    std::shared_ptr<fac::RunControl> control = std::make_shared<fac::RunControl>();
    platform::StopKey key{control->stop,
                          "Stopping: no further song starts. Songs under way are finished and stored. Press Ctrl+C again to end at once; "
                          "a song under way may then have been charged and is lost.",
                          "Ending now. If a song is under way and its whole answer has not come, it is recorded as uncertain: it may have been "
                          "charged, and only factory rerun sends it again."};
};

void sayHowToStop(std::ostream& err, const std::string& run) {
    err << "To stop: press Ctrl+C once. Songs under way are finished and stored, and no further song starts. Press it twice to end at "
           "once; a song under way may then have been charged and is lost.\n";
    if (!run.empty()) err << "From another window: factory stop --run " << run << "\n";
    err << std::flush;
}

void sayStopped(std::ostream& err, const std::string& code, bool rerun = false) {
    if (code != "factory.stop_asked") return;
    if (rerun) err << "Stopped by Ctrl+C. factory status shows what became of the song. The same command sends it again, which may be charged again.\n";
    else err << "Stopped by Ctrl+C. The same command goes on with the songs that have no attempt yet. A song that is uncertain or refused is "
                "sent only by factory rerun; factory status names them.\n";
}

// A route that was not ready when the person ended the run: a stop, not an error.
int refuseOrStopped(std::ostream& err, const Error& e, bool rerun = false) {
    if (e.code != "cli.ended_now") return refuse(err, e.code, e.message);
    err << e.message << "\n";
    sayStopped(err, "factory.stop_asked", rerun);
    return 5;
}

// MG-3690: `factory interleave`: the cells of 2..16 runs in one seeded order (specs/3690-mg-3690-factory-interleaved-order).
int interleaveCommand(std::map<std::string, std::string>& opt, std::ostream& out, std::ostream& err, const HostRoutes& routes,
                      const UsageReaderMaker& usageReader) {
    if (!opt.count("--plan") || !opt.count("--out")) return refuse(err, "cli.usage", "interleave needs --plan INTERLEAVE.json and --out DIR");
    for (const char* k : {"--pilot", "--run", "--arm", "--pool", "--cell", "--jobs", "--detach"})
        if (opt.count(k))
            return refuse(err, "factory.interleave", std::string(k) + " is not an interleave option (each run's arm, pool and folder are in the plan; "
                                                                 "interleave plans have no pilot and send one cell at a time)");
    auto plan = fac::readInterleave(pathFromUtf8(opt["--plan"]));
    if (!plan.ok()) return refuse(err, plan.error().code, plan.error().message);
    fac::InterleaveOptions io;
    io.outDir = pathFromUtf8(opt["--out"]);
    io.dryRun = opt.count("--dry-run") > 0;
    if (opt.count("--cap-cells")) {
        auto c = number(opt["--cap-cells"]);
        if (!c || *c < 1) return refuse(err, "factory.interleave", "--cap-cells is at least 1");
        io.capCells = static_cast<int>(*c);
    }
    io.base.attended = !opt.count("--unattended");
    io.base.consentStore = ws::resolveConsentStorePath();  // MG-4365
    // MG-3690 amendment 001: purpose and study hashes, pinned in every run as factory plan pins them.
    if (opt.count("--purpose")) {
        io.base.purpose = opt["--purpose"];
        io.base.purposeGiven = true;
    }
    io.base.protocolSha256 = opt.count("--protocol-sha256") ? opt["--protocol-sha256"] : std::string();
    io.base.pinLockSha256 = opt.count("--pin-lock-sha256") ? opt["--pin-lock-sha256"] : std::string();
    if (opt.count("--order")) {  // MG-3690 amendment 001: research's posted positions instead of the seeded shuffle
        auto text = platform::readLimited(pathFromUtf8(opt["--order"]), std::size_t{4} << 20);
        if (!text.ok()) return refuse(err, "factory.order", "cannot read the order file: " + text.error().message);
        auto j = Json::parseStrict(text.value());
        if (!j.ok()) return refuse(err, "factory.order", "the order file is not JSON: " + j.error().message);
        io.order = j.value();
        io.orderFileSha256 = sha256Hex(text.value());
    }
    io.base.programSha256 = mg::envelope::programSha256(factoryProgram());
    if (opt.count("--gate-ref")) io.base.gateRef = opt["--gate-ref"];  // MG-3771
    io.base.print = [&](const std::string& line) { out << line << "\n" << std::flush; };
    if (opt.count("--auto-usage")) io.base.usage = usageReader(opt, io.outDir, &io.base.usageFromReply, &io.base.usageFull);  // MG-3769: one usage log in --out
    (void)readResetWait("interleave", opt, io.base);  // MG-3910: checked by runFactoryCommand
    std::set<std::string> warned;
    bool toldStop = io.dryRun;  // MG-4848
    const fac::RunLoader loader = [&](const fac::InterleaveRun& r) -> Result<fac::LoadedRun> {
        fac::LoadedRun l;
        auto arm = fac::readArm(r.arm);
        if (!arm.ok()) return Result<fac::LoadedRun>(arm.error());
        l.arm = std::move(arm.value());
        if (!toldStop && l.arm.route != "mock") {
            toldStop = true;
            sayHowToStop(err, std::string());
        }
        auto pool = mg::factory::readArmCells(l.arm, r.arm, r.pool, l.poolSha256, l.poolSchema, l.dialect);
        if (!pool.ok()) return Result<fac::LoadedRun>(pool.error());
        l.planVersion = mg::factory::poolPlanVersion(r.pool);  // MG-4574: a pool from before hashes as before
        l.cells = std::move(pool.value());
        if (io.dryRun && warned.insert(r.arm.generic_string()).second) warnContinuation(err, l.arm);
        return l;
    };
    const fac::RouteResolver resolver = [&](const fac::Arm& a, const fs::path& dir) { return routes(a, dir, opt); };
    std::optional<RunStopKey> stopKey;
    if (!io.dryRun) io.base.control = stopKey.emplace().control;
    auto res = fac::runInterleave(plan.value(), loader, resolver, io);
    stopKey.reset();
    if (!res.ok()) return refuseOrStopped(err, res.error());
    const auto& r = res.value();
    out << "order sha256 " << r.orderSha256 << " (" << r.positions << " positions, seed " << plan.value().orderSeed << ")\n";
    for (const auto& [name, label, sha, cells] : r.plans)
        out << "run " << name << " label " << label << " plan sha256 " << sha << " cells " << cells << "\n";
    if (io.dryRun) {
        out << fac::kRestartCostText << "\n";
        out << "nothing was sent. Approve each run once: factory consent --run <its folder> --plan-sha256 <its sha256>\n";
        return 0;
    }
    out << "interleave " << r.state << (r.code.empty() ? "" : " " + r.code) << (r.message.empty() ? "" : ": " + r.message)
        << ": positions handled " << r.handled << " of " << r.positions << " (sends " << r.sends << ")\n";
    sayStopped(err, r.code);
    return r.exitCode;
}

}  // namespace

HostRoutes mockOnlyRoutes() {
    return [](const fac::Arm& arm, const fs::path&, const std::map<std::string, std::string>&) -> Result<std::unique_ptr<fac::Route>> {
        if (arm.route == "mock") return fac::makeMockRoute(arm);
        return Result<std::unique_ptr<fac::Route>>::fail(
            "factory.route_unavailable", "the " + arm.route + " route runs in midigenesis_ws factory (this program has the mock route only)");
    };
}

int runFactoryCommand(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, const HostRoutes& routes,
                      const Detacher& detach, const UsageReaderMaker& usageReader) {
    if (args.empty() || args[0] == "--help" || args[0] == "-h") {
        (args.empty() ? err : out) << kUsage << fac::kRestartCostText << "\n";
        return args.empty() ? 2 : 0;
    }
    const std::string sub = args[0];
    static const std::set<std::string> valued = {"--arm", "--pool", "--run", "--jobs", "--cap-cells", "--cell", "--five-hour",
                                                 "--weekly", "--plan-sha256", "--joined-sha256", "--reply-sha256", "--claude", "--cap-usd-eq", "--cell-worst-usd-eq", "--unsent-from", "--fake-claude", "--fake-wall-limit-ms", "--fake-no-output-ms", "--fake-extra-arg", "--pilot", "--purpose", "--author",
                                                 "--stall-minutes", "--stall-seconds", "--sentence", "--seed", "--protocol-sha256", "--pin-lock-sha256", "--dialect",
                                                 "--plan", "--out", "--order", "--quiet-dir", "--consent-max-age-hours", "--quiet-poll-ms", "--check", "--gate-ref",
                                                 "--reset-poll-minutes", "--reset-max-wait-hours", "--fake-reset-poll-seconds", "--fake-reset-max-wait-seconds",
                                                 "--fake-job-fail", "--fake-job-fail-after-exit"};
    static const std::set<std::string> flags = {"--dry-run", "--json", "--picks", "--detach", "--once", "--attention", "--unattended",
                                               "--auto-usage", "--wait-for-reset", "--pay-again"};
    if (const std::string twice = firstRepeatedOption(args, 1); !twice.empty())  // MG-1646: no option of the batch runner repeats
        return refuse(err, "cli.usage", repeatedOptionMessage(twice, "factory " + sub));
    std::map<std::string, std::string> opt;
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (flags.count(args[i])) { opt[args[i]] = "1"; continue; }
        if (!valued.count(args[i]) || i + 1 >= args.size()) return refuse(err, "cli.usage", "unknown or incomplete option " + args[i] + "\n" + kUsage);
        opt[args[i]] = args[i + 1];
        ++i;
    }
    auto has = [&](const char* k) { return opt.count(k) > 0; };
    // MG-5008: ignored before, and the command acted. rerun keeps its practice run (MG-4409 FR-010, MG-5423 FR-009): it shows the plan and sends nothing.
    if (has("--dry-run") && sub != "plan" && sub != "run" && sub != "interleave" && sub != "rerun")
        return refuse(err, "cli.usage", "factory " + sub + " has no practice run (--dry-run); nothing was changed");
    if (has("--auto-usage") && !usageReader)  // MG-3769 FR-010: the reader runs Claude Code, which this program never starts
        return refuse(err, "factory.route_unavailable",
                      "--auto-usage runs in midigenesis_ws factory (this program has the mock route only and reads no usage); nothing was sent");
    fac::RunOptions resetWait;  // MG-3910: refused here, before anything is read or written
    if (const std::string wrong = readResetWait(sub, opt, resetWait); !wrong.empty()) return refuse(err, "cli.usage", wrong + "; nothing was sent");
    if (has("--pay-again") && sub != "rerun") return refuse(err, "cli.usage", "--pay-again belongs to factory rerun; nothing was sent");
    if (has("--gate-ref")) {  // MG-3771: the gate record of this build, recorded in every attempt's build block
        const std::string& g = opt["--gate-ref"];
        if (g.empty() || g.size() > 200 || g.find_first_of("\r\n") != std::string::npos)
            return refuse(err, "cli.usage", "--gate-ref is 1..200 characters on one line");
    }
    if (sub == "interleave") return interleaveCommand(opt, out, err, routes, usageReader);
    if (sub == "models") {  // MG-3909: reads only the package file; starts no program and sends nothing
        if (has("--run")) return refuse(err, "cli.usage", "factory models takes no --run");
        fs::path package;
        if (has("--claude")) package = pathFromUtf8(opt["--claude"]);
        else package = fac::findCliPackage(platform::getEnv("PATH").value_or(std::string()));
        const fac::ModelCatalog c = fac::scanCliPackage(package);
        out << (has("--json") ? c.json().dump(1) + "\n" : c.text());
        return 0;
    }
    if (sub == "cells" && has("--check")) {  // MG-3526: checks an exported cells file; never reads a run
        if (has("--run")) return refuse(err, "cli.usage", "give --run DIR or --check FILE, not both");
        auto text = platform::readLimited(pathFromUtf8(opt["--check"]), std::size_t{256} << 20);
        if (!text.ok()) return refuse(err, text.error().code, text.error().message);
        auto c = fac::checkBenchCellsJsonl(text.value(), has("--json"));  // MG-4164 FR-013: --json lists each group's cells
        if (!c.ok()) return refuse(err, c.error().code, c.error().message);
        out << c.value().dump() << "\n";
        return 0;
    }
    if (sub == "song-usage" || sub == "endcheck" || sub == "accepted-cost" || sub == "song-cost") {  // MG-1378, MG-1333, MG-1376, MG-4019: read only; their own options only
        const std::set<std::string> allowed = sub == "song-usage"  ? std::set<std::string>{"--run", "--json"}
                                              : sub == "endcheck" ? std::set<std::string>{"--run", "--out"}
                                                                  : std::set<std::string>{"--run", "--picks", "--json"};
        for (const auto& given : opt)
            if (!allowed.count(given.first)) return refuse(err, "cli.usage", "factory " + sub + " does not take " + given.first + "\n" + kUsage);
    }
    if (!has("--run")) return refuse(err, "cli.usage", std::string("--run DIR is required\n") + kUsage);
    const fs::path run = pathFromUtf8(opt["--run"]);
    const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));

    if (sub == "song-usage") {  // MG-1378: reported tokens per song; reads the run folder only
        auto songs = fac::songTokenUsage(run);
        if (!songs.ok()) {
            (void)refuse(err, songs.error().code, songs.error().message);
            return 3;
        }
        if (has("--json")) {
            out << fac::songTokenUsageJson(songs.value(), pathToUtf8(run.filename().empty() ? run.parent_path().filename() : run.filename())).dump(1) << "\n";
        } else {
            for (const auto& s : songs.value()) out << fac::songTokenUsageLine(s) << "\n";
        }
        return out.good() ? 0 : 3;
    }
    if (sub == "accepted-cost") {  // MG-1376: money per accepted song; reads the run folder only
        auto costs = mg::factory::acceptedCosts(run, has("--picks"), now);
        if (!costs.ok()) return refuse(err, costs.error().code, costs.error().message);
        if (has("--json")) {
            out << mg::factory::acceptedCostJson(costs.value(), pathToUtf8(run.filename().empty() ? run.parent_path().filename() : run.filename())).dump(1) << "\n";
        } else {
            out << mg::factory::acceptedCostText(costs.value());
        }
        return out.good() ? 0 : 3;
    }
    if (sub == "song-cost") {  // MG-4019: money, time and outcome per song; reads the run folder only
        auto costs = mg::factory::songCosts(run, has("--picks"), now);
        if (!costs.ok()) return refuse(err, costs.error().code, costs.error().message);
        if (has("--json")) {
            out << mg::factory::songCostJson(costs.value(), pathToUtf8(run.filename().empty() ? run.parent_path().filename() : run.filename())).dump(1) << "\n";
        } else {
            out << mg::factory::songCostText(costs.value());
        }
        return out.good() ? 0 : 3;
    }
    if (sub == "endcheck") {  // MG-1333: the end check of a finished block; reads the run folder only, takes no lock
        fs::path target;
        if (has("--out")) {
            std::error_code ec;
            const fs::path file = fs::weakly_canonical(fs::absolute(pathFromUtf8(opt["--out"]), ec), ec);
            const fs::path dir = fs::weakly_canonical(fs::absolute(run, ec), ec);
            const auto rel = file.lexically_relative(dir);
            const std::string r = pathToUtf8(rel);
            if (!rel.empty() && r != ".." && r.rfind("../", 0) != 0 && r.rfind("..\\", 0) != 0)
                return refuse(err, "factory.endcheck_out", "--out FILE lies inside the run folder; the end check writes nothing there");
            target = pathFromUtf8(opt["--out"]);
        }
        auto report = fac::blockEndCheck(run, now);
        if (!report.ok()) return refuse(err, report.error().code, report.error().message);
        const std::string line = report.value().dump();
        out << line << "\n";
        if (!target.empty()) {
            auto saved = platform::saveAtomic(target, line + "\n");
            if (!saved.ok()) return refuse(err, saved.error().code, saved.error().message);
        }
        return report.value()["pass"].asBool(false) ? 0 : 5;
    }

    if (sub == "ask") return askCommand(opt, run, now, out, err);
    if (sub == "usage") {
        auto f = percent(opt["--five-hour"]), w = percent(opt["--weekly"]);
        if (!f || !w) return refuse(err, "cli.usage", "--five-hour P and --weekly P are percentages 0..100");
        auto s = fac::writeUsage(run, *f, *w, now);
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        out << "usage reading recorded (valid for 10 minutes and until the next send)\n";
        return 0;
    }
    if (sub == "consent") {
        const Json boundaries = fac::pendingModelBoundaries(run);  // MG-3909: accepted by this consent
        const std::string modelRecord = fac::modelRecordProblem(run);
        auto s = fac::writeConsent(run, opt["--plan-sha256"], now, mg::envelope::programSha256(factoryProgram()), ws::resolveConsentStorePath());
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        for (const auto& b : boundaries.asArray())
            out << "model boundary accepted: " << b["from"].asString() << " -> " << b["to"].asString() << " at cell "
                << b["cell"].asInt() << "\n";
        if (!modelRecord.empty()) out << modelRecord << "; it was made again from the records of the cells\n";
        const Json lost = fac::lostRecordsAccepted(run);  // MG-4833: accepted by this consent
        for (const auto& l : lost.asArray())
            out << "goes on without a record: " << l["why"].asString() << "; a cost that can't be read counts at the planned worst case\n";
        if (auto text = platform::readLimited(run / "run.json", std::size_t{64} << 20); text.ok())
            if (auto planned = Json::parse(text.value()); planned.ok() && planned.value()["arm"]["allow_continuation"].asBool(false))
                out << kContinuationLine << joinChecksLine(planned.value()["arm"]);
        out << "consent recorded: this exact plan is approved (any other bytes are refused)\n" << commandLinesLine(run) << fac::kRestartCostText << "\n";
        if (auto text = platform::readLimited(run / "run.json", std::size_t{64} << 20); text.ok())  // MG-5386
            if (auto planned = Json::parse(text.value()); planned.ok() && planned.value().contains("taken_from")) {
                std::vector<int> songs;
                for (const auto& song : planned.value()["taken_from"]["songs"].asArray()) songs.push_back(static_cast<int>(song.asInt()));
                out << planned.value()["taken_from"]["run"].asString() << " doesn't send " << (songs.size() == 1 ? "song " : "songs ") << fac::songRanges(songs) << " any more. For its other songs it needs a new approval\n";
            }
        if (const std::string dir = fac::consentConfigDir(run); !dir.empty())  // MG-3911: which login, by its path
            out << "Claude Code config folder: " << dir << "\n";
        return 0;
    }
    if (sub == "release") {
        auto s = fac::releaseRun(run, opt["--author"], now);
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        out << "pilot released by " << opt["--author"] << "; the next run sends the rest\n";
        return 0;
    }
    if (sub == "accept-join") {  // MG-3912: a join that the runner may not make by itself
        auto cell = number(opt["--cell"]);
        if (!cell || *cell < 1 || *cell > 9999) return refuse(err, "cli.usage", "accept-join needs --cell N");
        if (has("--author") != has("--joined-sha256")) return refuse(err, "cli.usage", "--author NAME and --joined-sha256 SHA go together");
        auto offer = fac::offerJoin(run, static_cast<int>(*cell));
        if (!offer.ok()) return refuse(err, offer.error().code, offer.error().message);
        if (!has("--author")) {
            if (!offer.value().why.empty()) out << "held: " << offer.value().why << "\n";  // MG-4251
            for (const auto& s : offer.value().seams) out << "seam in line " << s.line << ": " << s.note << "\n";
            out << "Is each line right? Then accept the joined song: factory accept-join --run <this folder> --cell " << *cell
                << " --author NAME --joined-sha256 " << offer.value().sha256 << "\n";
            return 0;
        }
        auto s = fac::acceptJoin(run, static_cast<int>(*cell), opt["--joined-sha256"], opt["--author"], now);
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        out << "the join of cell " << *cell << " is accepted by " << opt["--author"] << "; joined.txt holds the song\n";
        return 0;
    }
    if (sub == "accept-retry") {  // MG-4119: a song that came after Claude's safety check stopped the first answer
        auto cell = number(opt["--cell"]);
        if (!cell || *cell < 1 || *cell > 9999) return refuse(err, "cli.usage", "accept-retry needs --cell N");
        if (!has("--author") || !has("--reply-sha256")) return refuse(err, "cli.usage", "accept-retry needs --author NAME and --reply-sha256 SHA");
        auto s = fac::acceptRetry(run, static_cast<int>(*cell), opt["--reply-sha256"], opt["--author"], now);
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        out << "the answer of cell " << *cell << " is accepted by " << opt["--author"] << "; reply.txt holds the song\n";
        return 0;
    }
    if (sub == "pause" || sub == "resume" || sub == "stop") {
        auto s = sub == "pause" ? fac::setFlag(run, "PAUSE", true)
                 : sub == "stop" ? fac::setFlag(run, "STOP", true)
                                 : fac::setFlag(run, "PAUSE", false);
        if (s.ok() && sub == "resume") s = fac::setFlag(run, "STOP", false);
        if (!s.ok()) return refuse(err, s.error().code, s.error().message);
        out << "factory " << sub << ": done\n";
        return 0;
    }
    std::int64_t stall = fac::kDefaultStallSeconds;  // MG-3669: the stall limit of watch and the attention list
    if (has("--stall-minutes")) {
        auto m = number(opt["--stall-minutes"]);
        if (!m || *m < 1 || *m > 240) return refuse(err, "cli.usage", "--stall-minutes is 1..240");
        stall = *m * 60;
    }
    if (has("--stall-seconds")) {  // test seam
        auto sec = number(opt["--stall-seconds"]);
        if (!sec || *sec < 1) return refuse(err, "cli.usage", "--stall-seconds is at least 1");
        stall = *sec;
    }
    if (sub == "status" && has("--attention")) {  // MG-3669: the needs-a-person list; decides nothing
        auto a = fac::attention(run, now, stall);
        if (!a.ok()) return refuse(err, a.error().code, a.error().message);
        if (has("--json")) {
            out << a.value().dump() << "\n";
        } else if (a.value()["items"].size() == 0) {
            out << "nothing needs a person\n";
        } else {
            for (const auto& i : a.value()["items"].asArray()) out << i["what"].asString() << "  next: " << i["next"].asString() << "\n";
        }
        return 0;
    }
    if (sub == "watch") {  // MG-3669: counts, new events once, the stall alarm; never acts on the run
        std::size_t offset = 0;
        bool stallPrinted = false;
        while (true) {
            auto w = fac::watchOnce(run, static_cast<std::int64_t>(std::time(nullptr)), stall, offset, stallPrinted);
            if (!w.ok()) return refuse(err, w.error().code, w.error().message);
            out << w.value().text << std::flush;
            offset = w.value().offset;
            stallPrinted = stallPrinted || w.value().stalled;
            if (has("--once") || w.value().ended) return w.value().exitCode;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
    if (sub == "cells") {  // MG-3526: one line per planned cell; no request, reply or system text
        auto cells = fac::readRunCells(run);
        if (!cells.ok()) return refuse(err, cells.error().code, cells.error().message);
        for (const auto& c : cells.value()) out << c.dump() << "\n";
        return 0;
    }
    if (sub == "status") {
        auto st = fac::runStatus(run, now);  // MG-3772: liveness at this time
        if (!st.ok()) return refuse(err, st.error().code, st.error().message);
        Json status = st.value();
        // MG-4188: the songs' marks and options that had no effect; added only when a song has one, so the status of a
        // run without them is unchanged. Information only: no state or code changes.
        const auto songs = mg::factory::listSongs(pathToUtf8(run));
        const auto totals = mg::factory::ignoredMarkTotals(songs);
        if (!totals.empty()) {
            Json marks = Json::object();
            Json perSong = Json::array();
            for (const auto& s : songs)
                for (const auto& t : s.ignoredMarks) {
                    Json m = Json::object();
                    m["song"] = s.rel;
                    m["title"] = s.title;
                    m["remark"] = t;
                    perSong.push(m);
                }
            Json total = Json::array();
            for (const auto& t : totals) total.push(Json(t));
            marks["songs"] = perSong;
            marks["totals"] = total;
            status["ignored_marks"] = marks;
        }
        const fac::TakenOver taken = fac::takenOver(run);  // MG-5386; without a note the status is unchanged. Read once
        if (!taken.plans.empty()) {
            Json plans = Json::array();
            for (const auto& p : taken.plans) {
                Json numbers = Json::array();
                for (const int n : p.songs) numbers.push(Json(n));
                plans.push(Json(JsonObject{{"run", Json(p.run)}, {"songs", numbers}}));
            }
            status["taken_over"] = plans;
        }
        if (taken.unreadable) status["taken_over_unreadable"] = Json(true);
        if (has("--json")) {
            out << status.dump() << "\n";
        } else {
            for (const auto& c : status["cells"].asArray())
            {
                const bool live = c["class"].asString() == "live";  // MG-3772: a send the live runner is making now
                out << c["number"].asInt() << " " << (live ? std::string("sending (live)") : c["state"].asString()) << " attempt "
                    << c["attempt"].asInt() << (c["code"].asString().empty() ? "" : " " + c["code"].asString())
                    << (c["class"].asString().empty() || live ? "" : " class " + c["class"].asString()) << "  " << c["title"].asString()
                    << (c["next_action"].asString().empty() ? "" : "  next: " + c["next_action"].asString())
                    << (c["note"].asString().empty() ? "" : "  (" + c["note"].asString() + ")");  // MG-4119
                if (const auto version = c["bar_rule_version"].asInt(); version > 0)  // MG-4250 FR-016
                    out << "  (seam judged by the BAR rule, version " << version << ")";
                out << "\n";
                if (!c["repeats_note"].asString().empty()) out << "  " << c["repeats_note"].asString() << "\n";  // MG-4369
            }
            out << "run " << status["state"].asString("planned") << " " << status["code"].asString();
            // MG-4573 SC-003: a headroom refusal says the same line as the run did (the figure, the estimate, the limit, the cell)
            if (status["code"].asString().rfind("factory.usage_headroom", 0) == 0 && !status["message"].asString().empty())
                out << ": " << status["message"].asString();
            if (status["code"].asString() == "factory.argv_mismatch" && !status["runner_live"].asBool(false)) {  // MG-5375: the way on, as the folder is now
                fac::SongGroups open = fac::songGroupsNow(run, false);
                open.takenText.clear();  // both are said below
                open.noteUnreadable = false;
                const auto text = mg::platform::readLimited(run / "run.json", std::size_t{64} << 20);
                const auto pin = text.ok() ? Json::parse(text.value()) : Result<Json>::fail("io.open", "");
                out << ": " << fac::wayOnText(open, pin.ok() && pin.value()["purpose"].asString() == "study");
            }
            out << "\n";
            if (status.contains("ignored_marks")) {  // MG-4188
                for (const auto& m : status["ignored_marks"]["songs"].asArray())
                    out << "marks with no effect: " << m["song"].asString() << "  " << m["title"].asString() << "  " << m["remark"].asString() << "\n";
                for (const auto& t : status["ignored_marks"]["totals"].asArray()) out << "marks with no effect in this run: " << t.asString() << "\n";
            }
            if (status.contains("waiting")) {  // MG-3910
                const Json& w = status["waiting"];
                if (status["runner_live"].asBool(false))
                    out << "waiting for the usage reset since " << w["since_utc"].asString() << "; next usage reading "
                        << w["next_poll_at_utc"].asString() << ", at the latest until " << w["until_utc"].asString() << "; "
                        << status["message"].asString() << "\n";
                else
                    out << "the runner that waited for the usage reset is gone; run the same command to go on\n";
            }
            if (!taken.plans.empty()) out << fac::takenText(taken) << "; this folder doesn't send them any more" << fac::songGroupsNow(run, false).takenStarted << "\n";
            if (taken.unreadable) out << fac::unreadableNoteText(run, "; nothing is sent from it") << "\n";
        }
        return 0;
    }
    if (sub != "plan" && sub != "run" && sub != "rerun") return refuse(err, "cli.usage", "unknown factory command " + sub + "\n" + kUsage);
    if (!has("--arm") || !has("--pool")) return refuse(err, "cli.usage", "--arm and --pool are required");
    auto arm = fac::readArm(pathFromUtf8(opt["--arm"]));
    if (!arm.ok()) return refuse(err, arm.error().code, arm.error().message);
    std::string poolSha, poolSchema, dialect = "unknown";
    // MG-3654 amendment 006: a sheet arm's cells carry the assembled texts of its pinned sheet
    auto pool = mg::factory::readArmCells(arm.value(), pathFromUtf8(opt["--arm"]), pathFromUtf8(opt["--pool"]), poolSha, poolSchema, dialect);
    if (!pool.ok()) return refuse(err, pool.error().code, pool.error().message);

    fac::RunOptions ro;
    std::vector<int> notTaken;  // MG-5386
    if (has("--unsent-from")) {
        if (sub != "plan") return refuse(err, "cli.usage", "--unsent-from belongs to factory plan");
        auto from = fac::planUnsentFrom(pathFromUtf8(opt["--unsent-from"]), run, poolSha, pool.value(), arm.value().route, now);
        if (!from.ok()) return refuse(err, from.error().code, from.error().message);
        ro.takenFrom = from.value().takenFrom;
        notTaken = from.value().uncertain;
    }
    pool.value() = fac::onlyPlanned(run, pool.value(), ro.takenFrom);
    ro.runDir = run;
    ro.poolSchema = poolSchema;
    ro.planVersion = mg::factory::poolPlanVersion(pathFromUtf8(opt["--pool"]));  // MG-4574: a pool from before hashes as before
    ro.dryRun = sub == "plan" || has("--dry-run");
    if (has("--jobs")) {
        auto j = number(opt["--jobs"]);
        if (!j) return refuse(err, "factory.jobs", "jobs is 1..16");
        ro.jobs = static_cast<int>(*j);
    }
    if (has("--cap-cells")) {
        auto c = number(opt["--cap-cells"]);
        if (!c || *c < 1) return refuse(err, "factory.cap", "--cap-cells is at least 1");
        ro.capCells = static_cast<int>(*c);
    }
    if (has("--pilot")) {
        auto p = number(opt["--pilot"]);
        if (!p || *p < 1) return refuse(err, "factory.pilot", "--pilot is at least 1");
        ro.pilot = static_cast<int>(*p);
    }
    if (has("--purpose")) {
        ro.purpose = opt["--purpose"];  // checked by the plan (factory.purpose)
        ro.purposeGiven = true;         // MG-3690 amendment 001: an interleaved folder refuses another purpose
    }
    {  // MG-3656 amendment 002: the USD-eq cap is pinned by plan; a run or rerun names it only to confirm it
        auto caps = fac::usdCaps(opt["--cap-usd-eq"], opt["--cell-worst-usd-eq"]);
        if (!caps.ok()) return refuse(err, caps.error().code, caps.error().message);
        ro.caps = caps.value();
        ro.replanCaps = sub == "plan";
    }
    ro.protocolSha256 = opt["--protocol-sha256"];  // MG-3679: checked by the plan (study.unpinned, study.purpose)
    ro.pinLockSha256 = opt["--pin-lock-sha256"];
    if (has("--dialect")) {
        if (dialect != "unknown") return refuse(err, "cli.usage", "--dialect is for a cell list; a brief pool names its dialect by its profiles");
        static const std::set<std::string> kDialects{"funk", "industrial", "mixed"};
        if (!kDialects.count(opt["--dialect"])) return refuse(err, "cli.usage", "--dialect is funk, industrial or mixed");
        dialect = ro.planDialect = opt["--dialect"];  // MG-4210: a new plan keeps it; another one than the plan's is refused
    }
    ro.dialect = dialect;
    ro.programSha256 = mg::envelope::programSha256(factoryProgram());  // MG-3675: also compared with consent.json
    ro.consentStore = ws::resolveConsentStorePath();                   // MG-4365: a withdrawal anywhere ends the run before its next song
    if (has("--gate-ref")) ro.gateRef = opt["--gate-ref"];  // MG-3771
    if (has("--consent-max-age-hours")) {
        auto h = number(opt["--consent-max-age-hours"]);
        if (!h || *h < 1 || *h > 168) return refuse(err, "cli.usage", "--consent-max-age-hours is 1..168");
        ro.consentMaxAgeSeconds = *h * 3600;
    }
    if (has("--quiet-dir")) {
        ro.quietDir = pathFromUtf8(opt["--quiet-dir"]);
    } else if (const auto env = platform::getEnv("MG_BUILD_TOKEN_DIR"); env && !env->empty()) {
        ro.quietDir = pathFromUtf8(*env);  // MG-3675 FR-007: the machine's build-token folder (QUIET, gate.lock)
    }
    if (has("--quiet-poll-ms")) {  // test seam
        auto q = number(opt["--quiet-poll-ms"]);
        if (!q || *q < 1 || *q > 600000) return refuse(err, "cli.usage", "--quiet-poll-ms is 1..600000");
        ro.quietPollMs = static_cast<int>(*q);
    }
    if (sub == "rerun") {
        auto c = number(opt["--cell"]);
        if (!c) return refuse(err, "cli.usage", "rerun needs --cell N");
        ro.rerunCell = static_cast<int>(*c);
        ro.payAgain = ro.acceptUncertain = has("--pay-again");  // MG-1373, MG-4409
    }
    const auto refuseSecondPayment = [&](const Error& e) {  // MG-4409, MG-5423: the runner's refusal, with this program's way on
        return refuse(err, e.code, e.message + (e.code == "factory.rerun_paid_part" ? " To send the song again and pay again, add --pay-again."
                                                                                    : " To send the song once more, and maybe pay a second time, add --pay-again."));
    };
    // MG-1373: a rerun that will only say that the answer is stored says it here, not in the log of a detached runner.
    const bool onlySays = ro.rerunCell && !ro.payAgain && !fac::storedReply(run, *ro.rerunCell).empty();
    if (has("--detach") && !ro.dryRun && !onlySays) {  // MG-3669: the runner continues on its own; this command returns at once
        if (!detach)
            return refuse(err, "factory.route_unavailable", "--detach runs in midigenesis_ws factory (this program starts no runner)");
        // Plan (or check the pin) here, so a wrong folder is refused to the person and the folder exists for runner.log.
        if (auto pin = fac::planRun(arm.value(), pool.value(), poolSha, run, ro.pilot, ro.purpose, ro.poolSchema, ro.protocolSha256, ro.pinLockSha256,
                                    Json(), ro.caps, false, false, ro.planDialect, ro.planVersion); !pin.ok())
            return refuse(err, pin.error().code, pin.error().message);
        if (ro.rerunCell && !ro.acceptUncertain)  // MG-4409: said to the person, not into runner.log
            if (auto s = fac::checkSecondPayment(run, *ro.rerunCell); !s.ok()) return refuseSecondPayment(s.error());
        if (auto s = fac::checkConfigDir(run, arm.value()); !s.ok()) return refuse(err, s.error().code, s.error().message);  // MG-3911
        std::vector<std::string> again{"factory"};
        for (const auto& a : args)
            if (a != "--detach") again.push_back(a);
        again.push_back("--unattended");  // owner decision 207: a detached runner is unattended (80% target)
        auto pid = detach(again);
        if (!pid.ok()) return refuse(err, "factory.detach_failed", pid.error().message + "; nothing was sent");
        out << "runner pid " << pid.value() << "\nwatch: midigenesis_ws factory watch --run " << opt["--run"] << "\n";
        return 0;
    }
    ro.attended = !has("--unattended");
    if (has("--auto-usage")) ro.usage = usageReader(opt, run, &ro.usageFromReply, &ro.usageFull);  // MG-3769: before and after every send; the guard is unchanged
    (void)readResetWait(sub, opt, ro);  // MG-3910: checked above
    ro.print = [&](const std::string& line) { out << line << "\n" << std::flush; };
    const fac::RouteResolver resolver = [&](const fac::Arm& a, const fs::path& dir) { return routes(a, dir, opt); };
    std::optional<RunStopKey> stopKey;
    if (!ro.dryRun) {
        ro.control = stopKey.emplace().control;
        if (arm.value().route != "mock") sayHowToStop(err, opt["--run"]);
    }
    auto res = fac::runFactory(arm.value(), pool.value(), poolSha, resolver, ro);
    stopKey.reset();
    if (!res.ok() && res.error().code == "factory.reply_stored")
        return refuse(err, res.error().code, res.error().message + " To send the song again and pay again, add --pay-again.");
    if (!res.ok() && (res.error().code == "factory.rerun_uncertain" || res.error().code == "factory.rerun_paid_part")) return refuseSecondPayment(res.error());
    if (!res.ok()) return refuseOrStopped(err, res.error(), sub == "rerun");
    const auto& r = res.value();
    if (ro.dryRun) {
        auto pin = fac::runStatus(run);
        out << "factory arm label " << arm.value().label << "\nplan sha256 " << r.planSha256 << "\n" << commandLinesLine(run);
        if (!arm.value().modelAlias.empty()) out << aliasLine(arm.value());  // MG-3909
        if (ro.rerunCell && !fac::checkSecondPayment(run, *ro.rerunCell).ok())  // MG-4409
            out << "cell " << *ro.rerunCell << " may already have been paid for: the real start needs --pay-again\n";
        out << plannedUseLine(arm.value());
        out << fac::kRestartCostText << "\n";
        if (arm.value().allowContinuation) out << kContinuationLine << joinChecksLine(arm.value().json);
        warnContinuation(err, arm.value());
        if (auto text = mg::platform::readLimited(run / "run.json", std::size_t{64} << 20); text.ok())  // amendment 002
            if (auto planned = Json::parse(text.value()); planned.ok()) {
                if (planned.value().contains("taken_from")) {  // MG-5386
                    const std::string old = planned.value()["taken_from"]["run"].asString();
                    std::vector<int> songs;
                    for (const auto& s : planned.value()["taken_from"]["songs"].asArray()) songs.push_back(static_cast<int>(s.asInt()));
                    out << "taken from " << old << ": " << (songs.size() == 1 ? "song " : "songs ") << fac::songRanges(songs) << ". Approving this plan stops " << old
                        << " from sending " << (songs.size() == 1 ? "it" : "them") << ".\n";
                    if (!notTaken.empty())
                        out << "not taken, because it isn't known whether they were sent: " << fac::songRanges(notTaken) << ". Look at your account before you make them again.\n";
                    out << fac::kTakeOverLimits << "\n";
                }
                if (planned.value().contains("dialect")) out << "dialect " << planned.value()["dialect"].asString() << "\n";  // MG-4210
                if (planned.value().contains("caps"))
                    out << "cap usd-eq " << planned.value()["caps"]["usd_eq"].dump() << " (worst case "
                        << planned.value()["caps"]["cell_worst_usd_eq"].dump() << " per cell)\n";
            }
        if (sub == "plan" && poolSchema == mg::factory::kPoolSchema)  // MG-4204: a pool from before the TEMPO number
            if (auto text = mg::platform::readLimited(pathFromUtf8(opt["--pool"]), std::size_t{64} << 20); text.ok())
                if (auto doc = Json::parse(text.value()); doc.ok())
                    if (const int n = mg::factory::oldTempoTexts(doc.value()); n > 0)
                        out << "note: " << n << (n == 1 ? " brief" : " briefs") << " in 6/8, 9/8 or 12/8 " << (n == 1 ? "gives" : "give")
                            << " only the felt tempo; make or import the pool again for the text with the TEMPO number to write\n";
        // MG-4574: each cell's planned command line hash beside its request hash, and cell 1's command line itself
        std::map<int, std::string> argvSha;
        JsonArray argv1;
        if (auto text = mg::platform::readLimited(run / "run.json", std::size_t{64} << 20); text.ok())
            if (auto planned = Json::parse(text.value()); planned.ok())
                for (const auto& row : planned.value()["cells"].asArray()) {
                    argvSha[static_cast<int>(row["number"].asInt())] = row["argv_sha256"].asString("-");
                    if (row.contains("argv") && argv1.empty()) argv1 = row["argv"].asArray();
                }
        for (const auto& c : pool.value())
            out << "cell " << c.number << " request_sha256 " << sha256Hex(fac::cellRequestText(c).value()) << " argv_sha256 "
                << (argvSha.count(c.number) ? argvSha[c.number] : std::string("-")) << "  " << c.title << "\n";
        if (!argv1.empty()) {
            out << "cell " << pool.value().front().number << " command line (arguments after the program, between the lines):\n-----\n";
            for (const auto& a : argv1) out << a.asString() << "\n";
            out << "-----\n";
        }
        if (!r.cell1System.empty())  // MG-3719: the system text the program receives before the request
            out << "cell " << pool.value().front().number << " system text (exact bytes, between the lines):\n-----\n" << r.cell1System
                << "\n-----\n";
        out << "cell " << pool.value().front().number << " outbound text (exact bytes, between the lines):\n-----\n"
            << r.cell1Text << "\n-----\nnothing was sent\n";
        return 0;
    }
    out << "run " << r.state << (r.code.empty() ? "" : " " + r.code) << (r.message.empty() ? "" : ": " + r.message) << " (sends "
        << r.sends << ")\n";
    if (auto c = fac::completion(run); c.ok()) out << fac::completionLine(c.value()) << "\n";
    sayStopped(err, r.code, sub == "rerun");
    return r.exitCode;
}

void setFactoryProgram(const fs::path& program) { factoryProgram() = program; }

bool isFactoryBatchCommand(const std::string& sub) {
    static const std::set<std::string> kBatch = {"ask", "plan",   "run",   "rerun", "usage", "consent", "release", "accept-join", "accept-retry",
                                                 "status", "watch", "pause", "resume", "stop", "interleave", "cells", "models",
                                                 "song-usage", "accepted-cost", "song-cost", "endcheck"};
    return kBatch.count(sub) > 0;
}

}  // namespace mg::cli
