// MG-3656 / MG-3665: the factory's Claude Code CLI route (see factory_cli_route.h).
#include "midigenesis/qt/factory_cli_route.h"

#include <algorithm>
#include <cstdlib>

#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/offline_watch.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::qt {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using namespace mg::ai;

namespace {

class CliSender : public fac::RouteSender {
public:
    explicit CliSender(const FactoryCliRouteFacts& f) : f_(f), version_(f.program.cliVersion) {}
    fac::SendOutcome send(const StructuredRequest& req, const fs::path& attemptDir) override {
        fac::SendOutcome o;
        if (auto off = offlineRefusal(f_.offline)) {  // MG-4227: Offline chosen in the studio while the run goes; nothing starts
            o.reachedModel = false;
            o.response.failure = makeFailure(FailureKind::PolicyRefused, off->code, off->message);
            return o;
        }
        // MG-4116: a run lasts hours and Claude Code updates itself: the check belongs to the program file, so it is asked
        // again when the file changed since the last song. A refusal starts nothing; the runner stops the run on it.
        if (auto x = factoryProgramRefusal(f_.program, version_, f_.effort)) {
            o.reachedModel = false;
            o.response.failure = makeFailure(FailureKind::PolicyRefused, x->code, x->message);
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
        cfg.run.noOutputMs = f_.noOutputMs;       // MG-4200
        cfg.run.onNoOutput = onNoOutput;
        cfg.run.checkTransmitted = makeFactoryTransmitCheck(req);  // MG-3719: system text, blank line, request
        if (f_.program.fake) cfg.run.testExtraArgs = f_.testExtraArgs;  // MG-4574 test seam: the fake program only
        // MG-4698 test seam, the fake program only: the attempt folder is cells/NNN/attempt-K, NNN the cell number
        if (f_.program.fake && f_.testJobFailCell > 0 &&
            std::atoi(pathToUtf8(attemptDir.parent_path().filename()).c_str()) == f_.testJobFailCell)
            cfg.run.testJobFail = f_.testJobFailMode;
        cfg.run.beforeStart = [offline = f_.offline, hold = f_.usageHold, record = f_.usageStart, planned = plannedArgvSha256, look = lastLook](const std::vector<std::string>& args, const std::string&) {
            // MG-4227: Offline chosen after the check above; the last look before the program starts
            if (auto off = offlineRefusal(offline)) return makeFailure(FailureKind::PolicyRefused, off->code, off->message);
            // MG-4462: the login's stored usage hold, asked again after the program check, so a hold set meanwhile is seen
            if (hold) {
                std::optional<Error> h;
                try { h = hold(); } catch (...) { h = Error{kUsageStateUnreadableCode, "the usage hold could not be checked; nothing was started"}; }
                if (h) return makeFailure(FailureKind::PolicyRefused, h->code, h->message);
            }
            // MG-4574: the command line must be the one the person approved in the plan
            if (const std::string now = cliArgvSha256(args); !planned.empty() && now != planned)
                return makeFailure(FailureKind::PolicyRefused, "factory.argv_mismatch",
                                   "the command line differs from the approved plan (planned " + planned + ", now " + now +
                                       "); nothing was sent now");  // MG-5375: the run adds what helps, with the songs
            // MG-4562, MG-4852: another song could not be stored, STOP, PAUSE, the window's Stop, a withdrawn consent ... since the
            // runner booked this one. Last, because the checks above take a moment, so that no other check follows it.
            if (look)
                if (const auto told = look()) return makeFailure(FailureKind::PolicyRefused, told->code, told->message);
            // MG-4858: after every check, the hold once more and the record of this start, under one lock
            if (record) {
                std::optional<Error> no;
                try { no = record(); } catch (...) { no = Error{kUsageStateUnreadableCode, "the start could not be recorded; nothing was started"}; }
                if (no) return makeFailure(FailureKind::PolicyRefused, no->code, no->message);
            }
            // Writing that record can wait for its lock, so Offline and the run are asked once more; a stop now leaves only the note that the
            // login was used.
            if (record)
                if (auto off = offlineRefusal(offline)) return makeFailure(FailureKind::PolicyRefused, off->code, off->message);
            if (look && record)
                if (const auto told = look()) return makeFailure(FailureKind::PolicyRefused, told->code, told->message);
            return ProviderFailure{};
        };
        cfg.model = QString::fromStdString(f_.model);
        cfg.allowModelAlias = true;  // MG-3909: a factory arm may name opus, sonnet or haiku (checked by the arm parser)
        cfg.maxTokens = f_.maxTokens;
        cfg.effort = QString::fromStdString(f_.effort);
        cfg.support = f_.program.support;
        cfg.consent = [] { return true; };  // the run checked consent.json before any send (FR-014)
        cfg.fake = f_.program.fake;
        cfg.cliVersion = f_.program.cliVersion;
        // MG-4036 send-rights: no-opened-song: a factory cell sends its recorded brief and prompt, never an opened song.
        ProviderChainOptions po;
        po.entry = ProviderEntryPoint::ExperimentCli;
        po.retryOwner = RetryOwner::DurablePolicy;  // one call per send: never retried or resent
        po.claudeCli = cfg;
        PrivacyPolicy privacy = defaultPrivacyPolicy();
        privacy.maxTurnChars = std::max<std::size_t>(privacy.maxTurnChars, std::size_t{1} << 20);  // never cut a planned request
        po.privacy = privacy;
        ProviderFactory factory;
        // MG-1228 T016: each paid cell is recorded before its program starts, in the run folder's provider-calls.jsonl
        // (<run>/cells/<cell>/attempt-<k> is the attempt folder); a record that cannot be written starts nothing.
        factory.setCallIdentityLog(std::make_shared<CallIdentityLog>(attemptDir.parent_path().parent_path().parent_path() / "provider-calls.jsonl", kFactoryRunLogPlace));
        auto chain = factory.build(std::move(po));
        if (!chain) {
            o.reachedModel = false;  // MG-5006: nothing was started, so no message may speak of paying again
            o.response.failure = makeFailure(FailureKind::PolicyRefused, chain.error().code, chain.error().message);
            return o;
        }
        // MG-4227 layer 2: while the program runs, the studio's Offline check is read about every 250 ms; Offline ends the
        // program (own PID only; what arrived stays, nothing is resent). An answer that arrived whole, or that ended by
        // itself at the same moment, is paid for and stays the result; only a call that Offline really stopped reports it.
        auto* running = dynamic_cast<ClaudeCodeCliProvider*>(&chain.value()->adapter());
        OfflineWatch watch(f_.offline, running ? std::function<void(NetworkHold)>([running](NetworkHold) { running->stopForOffline(); }) : nullptr);
        o.response = chain.value()->send(req);
        const NetworkHold stoppedBy = watch.end();
        if (stoppedBy && !o.response.ok && o.response.failure.code == "cli.cancelled")
            o.response.failure = offlineStopped(running->lastStarted(), stoppedBy);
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
                if (f_.usageLimits) try { f_.usageLimits(cli->lastOutput()); } catch (...) {}  // a paid reply is never lost to this
            }
        }
        const fac::CliCellFacts told = fac::cliCellFacts(cell);
        o.costUsdEq = told.costUsdEq;
        if (told.limit.isObject()) o.limit = told.limit;  // MG-4047
        o.errorKey = told.errorKey;
        o.identity = Json(JsonObject{{"route", Json("cli")},
                                     {"mock", Json(f_.program.fake)},
                                     {"cli_version", Json(f_.program.cliVersion)},
                                     {"cell", cell}});
        return o;
    }

private:
    FactoryCliRouteFacts f_;
    std::string version_;  // MG-4116: the version the run was started with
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
    std::optional<Error> sendHold() const override { return offlineRefusal(f_.offline); }  // MG-4227
    std::optional<Error> usageHold() const override { return f_.usageHold ? f_.usageHold() : std::nullopt; }  // MG-4462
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

std::optional<Error> factoryProgramRefusal(CliProgram& program, const std::optional<std::string>& armVersion, const std::string& effort) {
    // Factory calls give Claude Code no tools.
    const auto unconfirmed = CliStudioRoute::confirmProgram(program, false);
    if (unconfirmed && unconfirmed->code != "cli.flags_missing") return unconfirmed;
    if (armVersion && !sameCliVersion(program.cliVersion, *armVersion))
        return Error{"factory.cli_version", "the arm names Claude Code " + *armVersion + " but the program is " + program.cliVersion +
                                                "; a new version is a new factory arm label. Nothing was sent"};
    // MG-3915: an arm that names an effort runs only when the CLI's help lists --effort and that level (never a silent run
    // without the effort). Its codes come before cli.flags_missing.
    if (!effort.empty()) {
        const auto& s = program.support;
        const std::string arm = "the arm names effort " + effort + " but Claude Code's --help ";
        if (!s.helpRead) return Error{"factory.cli_effort_unavailable", arm + "could not be read; nothing was sent"};
        if (!s.effort) return Error{"factory.cli_effort_unavailable", arm + "does not list --effort; nothing was sent"};
        if (std::find(s.effortLevels.begin(), s.effortLevels.end(), effort) == s.effortLevels.end())
            return Error{"factory.cli_effort_unavailable", arm + "does not list that level; nothing was sent"};
    }
    return unconfirmed;
}

Result<std::unique_ptr<fac::Route>> makeCheckedFactoryCliRoute(FactoryCliRouteFacts facts, const std::string& armVersion) {
    if (auto x = factoryProgramRefusal(facts.program, armVersion, facts.effort)) return *x;
    return makeFactoryCliRoute(std::move(facts));
}

std::unique_ptr<fac::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts) {
    return std::unique_ptr<fac::Route>(new CliRoute(std::move(facts)));
}

}  // namespace mg::qt
