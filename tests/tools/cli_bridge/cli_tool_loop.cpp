// MG-1212: CLI tool-loop runner. See cli_tool_loop.h.
#include "cli_tool_loop.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <set>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "bridge_host.h"
#include "cli_tool_census.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/project.h"

namespace mg::clibridge {

namespace {
const char* const kAllowedEnv[] = {"PATH", "SystemRoot", "SYSTEMROOT", "WINDIR", "TEMP", "TMP", "TMPDIR", "HOME", "USERPROFILE",
                                   "APPDATA", "LOCALAPPDATA", "LANG", "LC_ALL", "TZ", "QT_QPA_PLATFORM", "QT_PLUGIN_PATH"};
bool isKeyVariable(const std::string& k) {
    return k.rfind("ANTHROPIC_", 0) == 0 || k.rfind("CLAUDE_CODE_USE_", 0) == 0 || k == "AWS_BEARER_TOKEN_BEDROCK";
}
std::string toolPrefix() { return std::string("mcp__") + kBridgeServerName + "__"; }

std::string userPrompt(const ai::StructuredRequest& req, bool& flattened) {
    std::string out;
    int users = 0;
    for (const auto& t : req.turns)
        if (t.role == "user" && !t.text.empty()) {
            if (!out.empty()) out += "\n\n";
            out += t.text;
            ++users;
        }
    flattened = users > 1 || req.turns.size() > 1;
    return out;
}

// Minimal stream-json reader (interim until MG-1207).
struct Stream {
    std::string sessionId, initModel, cliVersion;
    std::optional<std::vector<std::string>> initTools;
    std::vector<std::string> messageIds;
    std::vector<ai::ChatTurn> transcript;
    std::string swappedModel;
    bool resultSeen = false, isError = false;
    std::string subtype, resultText;
    std::optional<std::int64_t> numTurns;
    ai::TokenUsage usage;
    double cost = 0.0;
    std::vector<ai::CliRepeatLine> repeats;  // MG-4369: Claude Code's own repeats (`system/api_retry` lines)
};
std::string textOf(const Json& content) {
    if (content.isString()) return content.asString();
    std::string s;
    if (content.isArray())
        for (const auto& b : content.asArray())
            if (b.contains("text")) s += b["text"].asString();
    return s;
}
Stream readCliStream(const std::vector<std::string>& lines, const std::string& pinnedModel) {
    Stream s;
    for (const auto& line : lines) {
        auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) continue;
        const Json& e = parsed.value();
        const std::string type = e["type"].asString();
        if (type == "system" && e["subtype"].asString() == "api_retry") {  // MG-4369
            ai::CliRepeatLine r;
            r.attempt = e["attempt"].asInt();
            r.error = e["error"].asString();
            if (e["error_status"].isNumber()) r.status = e["error_status"].asInt();
            s.repeats.push_back(std::move(r));
            continue;
        }
        if (type == "system" && e["subtype"].asString() == "init") {
            s.sessionId = e["session_id"].asString();
            s.initModel = e["model"].asString();
            s.cliVersion = e["claude_code_version"].asString();
            if (e.contains("tools") && e["tools"].isArray()) {
                std::vector<std::string> t;
                for (const auto& n : e["tools"].asArray()) t.push_back(n.asString());
                s.initTools = t;
            }
            if (!s.initModel.empty() && s.initModel != pinnedModel && s.swappedModel.empty()) s.swappedModel = s.initModel;
        } else if (type == "assistant") {
            const Json& m = e["message"];
            const std::string id = m["id"].asString();
            const std::string model = m["model"].asString();
            if (!model.empty() && model != pinnedModel && s.swappedModel.empty()) s.swappedModel = model;
            const bool same = !s.messageIds.empty() && s.messageIds.back() == id && !s.transcript.empty() && s.transcript.back().role == "assistant";
            if (!same) {
                s.messageIds.push_back(id);
                s.transcript.push_back({"assistant", "", {}, {}});
            }
            auto& turn = s.transcript.back();
            for (const auto& b : m["content"].asArray()) {
                const std::string bt = b["type"].asString();
                if (bt == "text") turn.text += b["text"].asString();
                if (bt == "tool_use") {
                    std::string name = b["name"].asString();
                    if (name.rfind(toolPrefix(), 0) == 0) name = name.substr(toolPrefix().size());
                    turn.toolCalls.push_back({b["id"].asString(), name, b.contains("input") ? b["input"] : Json::object()});
                }
            }
        } else if (type == "user") {
            ai::ChatTurn turn{"user", "", {}, {}};
            for (const auto& b : e["message"]["content"].asArray())
                if (b["type"].asString() == "tool_result")
                    turn.toolResults.push_back({b["tool_use_id"].asString(), textOf(b["content"]), b["is_error"].asBool(false)});
            s.transcript.push_back(std::move(turn));
        } else if (type == "result") {
            s.resultSeen = true;
            s.subtype = e["subtype"].asString();
            s.isError = e["is_error"].asBool(false);
            s.resultText = e["result"].asString();
            if (e.contains("num_turns")) s.numTurns = e["num_turns"].asInt();
            if (e.contains("total_cost_usd") && e["total_cost_usd"].isNumber()) s.cost = e["total_cost_usd"].asDouble();
            if (e.contains("usage") && e["usage"].isObject()) {
                const Json& u = e["usage"];
                s.usage.inputTokens = u["input_tokens"].asInt();
                s.usage.outputTokens = u["output_tokens"].asInt();
                s.usage.cacheCreationInputTokens = u["cache_creation_input_tokens"].asInt();
                s.usage.cacheReadInputTokens = u["cache_read_input_tokens"].asInt();
                s.usage.reported = true;
            }
        }
    }
    return s;
}

// MG-4116: the turn limit for a program that has no --max-turns: true at the line that ends the budget's last turn, when
// every tool call of that turn has its result, or at the first line of a turn beyond it. MG-4433: claim(name) lets a
// bridge call through only against a tool use read within the budget that is the bridge's (mcp__mgcell__), has the same
// name, has no result read yet and was not claimed before; a tool use that never reaches the bridge (Claude Code's own
// tool, or one it refuses itself) gets its result without a call and so lets no other call through (reader SS fault 2).
class TurnLimit {
public:
    explicit TurnLimit(int budget) : budget_(budget) {}
    bool reachedAt(const std::string& line) {
        const auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) return false;
        const Json& e = parsed.value();
        const std::string type = e["type"].asString();
        if (type != "assistant" && type != "user") return false;
        if (type == "assistant" && (turns_ == 0 || e["message"]["id"].asString() != message_)) {
            if (turns_ == budget_) return true;
            message_ = e["message"]["id"].asString();
            ++turns_;
            open_.clear();
        }
        for (const auto& b : e["message"]["content"].asArray()) {
            if (b["type"].asString() == "tool_use") {
                open_.insert(b["id"].asString());
                const std::string name = b["name"].asString();
                if (seen_.insert(b["id"].asString()).second && name.rfind(kPrefix, 0) == 0)
                    unclaimed_[b["id"].asString()] = clip(name.substr(kPrefix.size()));
            }
            if (b["type"].asString() == "tool_result") {
                open_.erase(b["tool_use_id"].asString());
                unclaimed_.erase(b["tool_use_id"].asString());
            }
        }
        return type == "user" && turns_ == budget_ && open_.empty();
    }

    bool claim(const std::string& name) {
        const std::string want = clip(name);
        for (auto it = unclaimed_.begin(); it != unclaimed_.end(); ++it)
            if (it->second == want) {
                unclaimed_.erase(it);
                return true;
            }
        return false;
    }

private:
    static std::string clip(const std::string& s) { return s.size() <= 64 ? s : s.substr(0, 64); }  // as the bridge's refused name
    inline static const std::string kPrefix = cliToolName("");
    int budget_, turns_ = 0;
    std::string message_;
    std::set<std::string> open_;  // tool calls of this turn without a result
    std::set<std::string> seen_;  // every tool use id read within the budget (MG-4433)
    std::map<std::string, std::string> unclaimed_;  // bridge tool use id -> bare name, no result and no call yet (MG-4433)
};

}  // namespace

int loopTurnBudget(const ai::ToolLoopOptions& opts) { return std::clamp(opts.maxIterations, 1, 32); }

std::map<std::string, std::string> allowListedEnvironment(const std::map<std::string, std::string>& extra) {
    std::map<std::string, std::string> env;
    const auto sys = QProcessEnvironment::systemEnvironment();
    for (const char* k : kAllowedEnv)
        if (sys.contains(QString::fromLatin1(k))) env[k] = sys.value(QString::fromLatin1(k)).toStdString();
    env["CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC"] = "1";
    for (const auto& [k, v] : extra)
        if (!isKeyVariable(k)) env[k] = v;
    // MG-4369: no repeat by Claude Code itself, from the same function as every other start; set last, so `extra` cannot
    // change it (names compared without case)
    const auto upper = [](std::string t) {
        for (auto& c : t) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return t;
    };
    for (const auto& [name, value] : ai::cliRepeatVariables()) {
        for (auto it = env.begin(); it != env.end();) it = upper(it->first) == name ? env.erase(it) : std::next(it);
        env[name] = value;
    }
    return env;
}

// The one file that `program` names: a file at that path, or else the program the system finds in PATH. Empty when neither
// is there; a folder is never a program.
static QString programFile(const QString& program) {
    if (const QFileInfo given(program); given.isFile()) return given.absoluteFilePath();
    const QString found = QStandardPaths::findExecutable(program);
    return QFileInfo(found).isFile() ? QFileInfo(found).absoluteFilePath() : QString();
}

CliRun ProcessCliInvoker::run(const CliInvocation& inv, const std::function<void()>& pump) {
    CliRun out;
    QString program = QString::fromStdString(inv.program);
    // MG-3774, MG-4742: only a planted stand-in (a program file with the planted marker) may start, whether or not
    // MG_NO_LIVE_CALLS is set, unless the caller allowed a real program and the variable is not 1.
    // The name is resolved once: the file that was read is the file that starts. A name that gives no file starts nothing
    // and keeps its cli.start_failed.
    if (ai::noLiveCalls() || allowed_ != CliPrograms::RealAllowed) {
        program = programFile(program);
        if (program.isEmpty()) return out;
        if (!ai::fileCarriesPlantedMarker(program.toStdString())) {
            (void)ai::liveCallRefusal(ai::LiveRoute::ClaudeCli, QFileInfo(program).fileName().toStdString(), false);  // its stderr line
            out.refusal = ai::kLiveRefusedCode;
            return out;
        }
    }
    QProcess p;
    QProcessEnvironment env;
    for (const auto& [k, v] : inv.env) env.insert(QString::fromStdString(k), QString::fromStdString(v));
    p.setProcessEnvironment(env);
    p.setWorkingDirectory(QString::fromStdString(inv.workingDir));
    QStringList args;
    for (const auto& a : inv.args) args << QString::fromStdString(a);
    p.start(program, args);
    if (!p.waitForStarted(10000)) return out;
    out.started = true;
    p.write(inv.stdinText.data(), static_cast<qint64>(inv.stdinText.size()));
    p.closeWriteChannel();
    QByteArray buf;
    QElapsedTimer t;
    t.start();
    auto drain = [&] {
        buf += p.readAllStandardOutput();
        int nl;
        while (!out.endedByCaller && (nl = buf.indexOf('\n')) >= 0) {
            out.lines.push_back(buf.left(nl).trimmed().toStdString());
            buf.remove(0, nl + 1);
            if (inv.endAfterLine && inv.endAfterLine(out.lines.back())) out.endedByCaller = true;
        }
    };
    while (p.state() != QProcess::NotRunning) {
        p.waitForReadyRead(20);
        drain();
        if (out.endedByCaller) {
            p.kill();  // our own child only
            p.waitForFinished(5000);
            break;
        }
        // MG-4116: with the runner's own turn limit, every line that has arrived is read before the bridge is served. That
        // alone orders nothing (the output pipe and the bridge's socket are separate); MG-4433's hold in runCliToolLoop keeps
        // a call unanswered until the stream has shown it, so a call after the budget's last turn is never executed.
        if (inv.endAfterLine) {
            p.waitForReadyRead(0);
            drain();
            if (out.endedByCaller) {
                p.kill();  // our own child only
                p.waitForFinished(5000);
                break;
            }
            p.waitForFinished(0);  // reading the last lines doesn't notice that the program has ended; this asks once
        }
        // MG-4433 (reader SS, fault 1): with the runner's own turn limit, the bridge is served only while the program runs;
        // a call held when it ends is never run, even when the last lines read show its tool use.
        if (pump && (!inv.endAfterLine || p.state() == QProcess::Running)) pump();
        if (t.elapsed() > inv.wallClockMs) {
            out.timedOut = true;
            p.kill();  // our own child only
            p.waitForFinished(5000);
            break;
        }
    }
    drain();
    if (!out.endedByCaller && !buf.trimmed().isEmpty()) out.lines.push_back(buf.trimmed().toStdString());
    // A process ended by the caller gets no more answers: a call it sent after the limit stays unexecuted (MG-4116). Nor
    // does one ended at its wall-clock limit: the last drain may show more tool uses, and a held call must never be
    // served once the runner has ended the program (MG-4433). With the runner's own turn limit there are no answers after
    // the end at all: a program that ended by itself gets none either (MG-4433, reader SS fault 1).
    for (int i = 0; i < 5 && pump && !inv.endAfterLine && !out.endedByCaller && !out.timedOut; ++i) pump();
    out.exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    return out;
}

CliLoopOutcome runCliToolLoop(const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts,
                              const CliRunnerOptions& ro, CliInvoker& invoker) {
    CliLoopOutcome o;
    auto& r = o.result;
    const int budget = loopTurnBudget(opts);
    BridgeHost host(tools, opts);
    r.correlationId = host.correlationId();
    auto fail = [&](ai::FailureKind k, const std::string& code, const std::string& msg) { r.ok = false; r.failure = ai::makeFailure(k, code, msg); };

    Json rec = Json::object();
    rec["backend"] = "cli";
    rec["mock"] = ro.mock;
    rec["loop_turn_budget"] = budget;
    rec["turns_counted_by"] = "cli";
    rec["model"] = ro.model;
    Json div = Json::object();
    div["strict"] = "not_enforced_by_cli; host validates every input";
    div["per_turn_call_limit"] = "whole-loop cap (MG-1211)";
    div["turn_counting"] = ro.listsMaxTurns ? "cli" : "parent: the program's --help does not confirm --max-turns, so the runner ends it after the last turn";
    rec["max_turns_control"] = ro.listsMaxTurns ? "passed" : "enforced_by_parent";  // MG-4116
    div["final_turn"] = "resume_without_tools";
    div["transcript"] = "per loop, not turn-replayable";
    div["invoker"] = "interim (MG-1206/1207 pending)";

    QTemporaryDir dir(QDir::tempPath() + QStringLiteral("/mgcell-XXXXXX"));
    BridgeHostServer server(host);
    std::string stop = "start_failed";
    std::vector<std::string> args;
    bool flattened = false;
    const std::string prompt = userPrompt(req, flattened);
    div["turns"] = flattened ? "flattened" : "single";
    CliRun run;
    Stream s;
    if (dir.isValid() && server.listen()) {
        // MCP configuration: the bridge as a stdio server named mgcell.
        Json bridgeArgs = Json::array();
        for (const auto& a : ro.bridgeArgs) bridgeArgs.push(a);
        bridgeArgs.push("--pipe");
        bridgeArgs.push(server.name());
        Json srv = Json::object();
        srv["type"] = "stdio";
        srv["command"] = ro.bridgeProgram;
        srv["args"] = bridgeArgs;
        Json servers = Json::object();
        servers[kBridgeServerName] = srv;
        Json cfg = Json::object();
        cfg["mcpServers"] = servers;
        const QString cfgPath = dir.filePath(QStringLiteral("mcp.json"));
        QFile f(cfgPath);
        if (f.open(QIODevice::WriteOnly)) {
            const std::string text = cfg.dump();
            f.write(text.data(), static_cast<qint64>(text.size()));
            f.close();
        }
        args = ro.programArgs;
        const std::size_t lead = args.size();
        for (const char* a : {"-p", "--output-format", "stream-json", "--verbose", "--model"}) args.emplace_back(a);
        args.push_back(ro.model);
        if (ro.listsMaxTurns) {
            args.emplace_back("--max-turns");
            args.push_back(std::to_string(budget));
        }
        if (!req.system.empty()) {
            args.emplace_back("--system-prompt");
            args.push_back(req.system);
        }
        args.emplace_back("--mcp-config");
        args.push_back(cfgPath.toStdString());
        args.emplace_back("--strict-mcp-config");
        std::string allowed;
        for (const auto& t : tools) allowed += (allowed.empty() ? "" : ",") + cliToolName(t.definition.name);
        if (!allowed.empty()) {
            args.emplace_back("--allowedTools");
            args.push_back(allowed);
        }
        for (const auto& a : ro.extraArgs)
            if (a != "--bare") args.push_back(a);
        // Record: argv without the leading test arguments, prompts as hashes.
        Json argv = Json::array();
        for (std::size_t i = lead; i < args.size(); ++i) {
            const bool isSystem = i > lead && args[i - 1] == "--system-prompt";
            argv.push(isSystem ? Json("<sha256:" + sha256Hex(args[i]) + ">") : Json(args[i]));
        }
        rec["argv"] = argv;
        CliInvocation inv{ro.program, args, dir.path().toStdString(), allowListedEnvironment(ro.extraEnv), prompt, ro.wallClockMs, {}};
        TurnLimit limit(budget);
        if (!ro.listsMaxTurns) {
            inv.endAfterLine = [&limit](const std::string& line) { return limit.reachedAt(line); };
            // MG-4433: the order rule (specs/4433-mg-4433-turn-limit-order/contracts/order-rule.md, amendments/001.md). A call
            // or refused tool is answered only once the stream has shown its own tool use within the budget (TurnLimit::claim);
            // until then it is held, so a call that arrives before its line, or after the budget's last turn, never runs.
            // "list" is never held.
            server.setHold([&limit](const Json& m) {
                const std::string op = m["op"].asString();
                if (op != "call" && op != "refused") return false;
                return !limit.claim(m["name"].asString());  // let through: answered at once by the server
            });
        }
        // With the runner's own turn limit the bridge is served in short looks, so the output is read before the next call.
        run = invoker.run(inv, [&, ms = ro.listsMaxTurns ? 5 : 0] { server.poll(ms); });
        s = readCliStream(run.lines, ro.model);
    }
    rec["prompt_sha256"] = sha256Hex(prompt);

    r.transcript = req.turns;
    for (const auto& t : s.transcript) r.transcript.push_back(t);
    r.iterations = static_cast<int>(s.messageIds.size());
    r.log = host.log();
    r.toolCallsExecuted = host.toolCallsExecuted();
    r.replayedToolResults = host.replayedToolResults();
    r.usage = s.usage;
    r.providerCalls = run.started ? 1 : 0;

    if (!run.refusal.empty()) {
        fail(ai::FailureKind::PolicyRefused, run.refusal,
             ai::noLiveCalls() ? "MG_NO_LIVE_CALLS=1 is set: no live model call outside a consented run; nothing was started"
                               : "only a planted stand-in may start here: this caller asked for no real program; nothing was started");
    } else if (!run.started) {
        fail(ai::FailureKind::Unsupported, "cli.start_failed", "the CLI process did not start; nothing was retried");
    } else if (run.timedOut) {
        stop = "timeout";
        fail(ai::FailureKind::Timeout, "cli.timeout", "the CLI process passed its wall-clock limit and was stopped");
    } else if (!s.swappedModel.empty()) {
        stop = "model_swap";
        fail(ai::FailureKind::PolicyRefused, "cli.model_swap", "the CLI reported model '" + s.swappedModel + "', not the pinned model");
    } else if (host.stopped()) {
        stop = "host_stop";
        r.ok = false;
        r.failure = *host.failure();
    } else if (!s.resultSeen && !run.endedByCaller) {
        stop = "uncertain";
        fail(ai::FailureKind::MalformedResponse, "cli.uncertain", "the CLI process ended without a result; it is not restarted automatically");
    } else if (run.endedByCaller || s.subtype == "error_max_turns") {
        stop = "limit_reached";
        r.limitReached = true;
        if (!opts.finalTurnWithoutTools) {
            r.finalTurn = ai::FinalTurn::NotSent;
            fail(ai::FailureKind::LimitExceeded, "tool.loop_limit", "the CLI loop reached " + std::to_string(budget) + " turns");
        } else if (!ro.listsResume) {  // MG-4116: refused by name, never tried another way
            r.finalTurn = ai::FinalTurn::NotSent;
            fail(ai::FailureKind::PolicyRefused, "cli.flags_missing",
                 "the CLI loop reached " + std::to_string(budget) + " turns, and the program's --help does not confirm --resume, which the final "
                 "turn without tools needs; it was not started");
        } else {
            // MG-1101 on the CLI: resume the same session once, with no tools offered.
            std::vector<std::string> fargs = ro.programArgs;
            for (const char* a : {"-p", "--output-format", "stream-json", "--verbose", "--model"}) fargs.emplace_back(a);
            fargs.push_back(ro.model);
            if (ro.listsMaxTurns) {
                fargs.emplace_back("--max-turns");
                fargs.emplace_back("1");
            }
            fargs.emplace_back("--resume");
            fargs.push_back(s.sessionId);
            for (const auto& a : ro.extraArgs)  // MG-4116: the isolation flags of the loop hold for its final turn too
                if (a != "--bare") fargs.push_back(a);
            CliInvocation finv{ro.program, fargs, dir.path().toStdString(), allowListedEnvironment(ro.extraEnv),
                               "Give your final answer now, without tools.", ro.wallClockMs, {}};
            const CliRun fr = invoker.run(finv, {});
            const Stream fs = readCliStream(fr.lines, ro.model);
            s.repeats.insert(s.repeats.end(), fs.repeats.begin(), fs.repeats.end());  // MG-4369: the final turn's repeats too
            r.iterations += static_cast<int>(fs.messageIds.size());
            for (const auto& t : fs.transcript) r.transcript.push_back(t);
            rec["final_turn"] = "resumed_without_tools";
            if (fr.started && fs.resultSeen && fs.subtype == "success" && !fs.isError && fs.swappedModel.empty()) {
                r.finalTurn = ai::FinalTurn::Answered;
                r.text = fs.resultText;
                r.ok = true;
                r.stopReason = ai::StopReason::EndTurn;
                r.stopReasonRaw = "end_turn";
            } else {
                r.finalTurn = ai::FinalTurn::Invalid;
                r.finalTurnReason = !fs.swappedModel.empty() ? "cli.model_swap" : fs.resultSeen ? "malformed" : "cli.uncertain";
                fail(ai::FailureKind::MalformedResponse, "tool.final_turn_invalid", "the resumed final turn was not a usable answer");
            }
        }
    } else if (s.subtype == "success" && !s.isError) {
        stop = "end_turn";
        r.ok = true;
        r.text = s.resultText;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
    } else {
        stop = "error";
        fail(ai::FailureKind::ServerError, "cli.error", "the CLI reported an error result ('" + s.subtype + "')");
    }

    if (!r.ok && run.started) r.failure.requestLeft = true;  // MG-3020
    rec["stop"] = stop;
    rec["calls_held"] = server.callsHeld();  // MG-4433: calls that arrived before the stream had shown them
    if (!rec.contains("final_turn")) rec["final_turn"] = r.limitReached ? "not_sent" : "none";
    rec["session_id"] = s.sessionId;
    rec["cli_version"] = s.cliVersion.empty() ? std::string("not_reported") : s.cliVersion;
    rec["turns_used"] = r.iterations;
    if (s.numTurns) rec["num_turns_reported"] = *s.numTurns;
    rec["cost_estimate_usd"] = s.cost;
    rec["cost_basis"] = "estimate_subscription";
    {  // MG-4369: Claude Code's repeats, and the names (never the values) of the person's own settings not passed on
        ai::EnvMap parent;
        const auto sys = QProcessEnvironment::systemEnvironment();
        for (const QString& k : sys.keys()) parent[k.toStdString()] = std::string();
        rec["repeats"] = ai::cliRepeatsJson(s.repeats, ai::cliRepeatVariablesNotPassed(parent, ro.extraEnv));
    }
    rec["failure"] = r.ok ? std::string() : r.failure.code;
    // Census: the API definitions against the tools the host serves to the bridge, and the CLI's session-start list.
    CensusInput cin;
    for (const auto& t : tools) cin.apiTools.push_back(t.definition);
    Json listMsg = Json::object();
    listMsg["op"] = "list";
    const Json listed = host.handle(listMsg);
    for (const auto& t : listed["tools"].asArray()) cin.bridgeTools.push_back(t);
    cin.cliOffered = s.initTools;
    cin.used = host.toolsCalled();
    cin.mock = ro.mock;
    rec["census"] = cliToolCensus(cin);
    rec["divergences"] = div;
    o.record = rec;
    return o;
}

Json apiLoopRecord(const ai::ToolLoopOptions& opts) {
    Json r = Json::object();
    r["backend"] = "api";
    r["loop_turn_budget"] = loopTurnBudget(opts);
    r["turns_counted_by"] = "api";
    return r;
}

Json loopBudgetPair(const Json& a, const Json& c) {
    Json r = Json::object();
    const auto ab = a["loop_turn_budget"].asInt(-1), cb = c["loop_turn_budget"].asInt(-1);
    r["api"] = ab;
    r["cli"] = cb;
    r["comparable"] = ab > 0 && ab == cb;
    if (ab != cb) r["flag"] = "loop_turn_budget_mismatch";
    return r;
}

orch::ToolLoopRunner makeCliToolLoopRunner(CliRunnerOptions ro, std::shared_ptr<CliInvoker> invoker, std::function<void(const Json&)> onRecord) {
    return [ro = std::move(ro), invoker = std::move(invoker), onRecord = std::move(onRecord)](
               std::string_view, ai::ModelProvider&, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
               const ai::ToolLoopOptions& opts) {
        auto out = runCliToolLoop(req, tools, opts, ro, *invoker);
        if (onRecord) onRecord(out.record);
        return out.result;
    };
}

}  // namespace mg::clibridge
