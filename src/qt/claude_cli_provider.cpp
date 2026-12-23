// MG-1208: the Claude Code CLI model provider. Single-turn requests only; one bounded run per send (MG-1206), parsed by
// MG-1207; a cell record per run. Never retries, resends or switches anything by itself (owner Q4); built only through
// the provider factory for the experiment_cli entry point (owner Q2).
#include <QCryptographicHash>
#include <QFileInfo>
#include <algorithm>

#include "midigenesis/ai/model_names.h"
#include "midigenesis/qt/claude_cli.h"

namespace mg::qt {

using namespace mg::ai;

namespace {

std::string argvSha256(const std::vector<std::string>& args) {
    QByteArray joined;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) joined.append('\0');
        joined.append(args[i].data(), static_cast<qsizetype>(args[i].size()));
    }
    return QCryptographicHash::hash(joined, QCryptographicHash::Sha256).toHex().toStdString();
}

// The fixed isolation flags of research amendment v2 section 3 (owner Q8), as they appear on every command line; the
// --settings value carries the built-in plugins switched off (MG-3768).
const std::vector<std::string>& isolationFlags() {
    static const std::vector<std::string> flags = {
        "--tools \"\"", "--setting-sources project,local", "--settings " + ai::cliSettingsJson(), "--disable-slash-commands",
        "--disallowedTools Skill,Agent", "--permission-mode dontAsk", "--no-session-persistence", "--strict-mcp-config",
        "--verbose", "--include-hook-events"};
    return flags;
}

// MG-4067: how a complete reply is kept when the program did not exit by itself. A reply is complete when its closing
// result line arrived and reports success (the parser's own verdict); text from earlier lines alone does not count.
// MG-4227: a program that Offline ended leaves its complete reply usable; the person's own Cancel (byPerson) does not.
std::string keptReplyKind(const CliRunResult& run, const CliStreamRecord& stream, bool byPerson) {
    if (!run.started || run.failure.kind == FailureKind::None || !stream.sawResult || !stream.response.ok) return {};
    if (run.end == CliRunEnd::IdleTimeout || run.end == CliRunEnd::Timeout) return "complete_after_end";
    if (run.end == CliRunEnd::Cancelled) return byPerson ? "unused_after_cancel" : "complete_after_offline";
    return {};
}

}  // namespace

namespace {
// The first model of the stream that is not `pinned`. A name in angle brackets ("<synthetic>") marks Claude Code's own
// message to the person, not a model.
std::string otherStreamModel(const CliStreamRecord& rec, const std::string& pinned) {
    if (!rec.initModel.empty() && rec.initModel != pinned) return clipModelName(rec.initModel);
    for (const auto& m : rec.servedModels)
        if (!m.empty() && m != pinned && m.front() != '<') return clipModelName(m);
    return {};
}
}  // namespace

ClaudeCodeCliProvider::ClaudeCodeCliProvider(ClaudeCodeCliConfig cfg) : cfg_(std::move(cfg)) {}

ProviderCapabilities ClaudeCodeCliProvider::capabilities() const {
    ProviderCapabilities c;
    c.kind = ProviderKind::Claude;
    c.remote = true;
    c.toolUse = false;
    c.structuredOutput = false;
    c.streaming = false;
    c.systemPrompt = true;
    c.requiresCredential = false;  // Claude Code signs in by itself; MidiGenesis never reads its credentials (owner Q6)
    c.requiresConsent = true;
    c.maxOutputTokens = cfg_.maxTokens;
    return c;
}

StructuredResponse ClaudeCodeCliProvider::send(const StructuredRequest& req) {
    lastStarted_ = false;  // MG-3719
    lastStreamModel_.clear();
    // FR-013 order: shape, model, consent, pending cancel. Nothing is started before all pass.
    bool single = req.turns.size() == 1 && req.turns[0].role == "user" && req.turns[0].toolCalls.empty() &&
                  req.turns[0].toolResults.empty() && req.tools.empty() && !req.outputSchema.has_value();
    if (!single)
        return failedResponse(*this, makeFailure(FailureKind::Unsupported, "cli.unsupported_request",
                                                 "the CLI backend runs single-turn requests only (one user turn, no tools, no output schema); nothing was started"));
    const std::string pinned = cfg_.model.toStdString();
    if (!req.model.empty() && req.model != pinned)
        return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "cli.model_invalid",
                                                 "the request model differs from the CLI provider's pinned model; nothing was started"));
    if (!cfg_.consent || !cfg_.consent())
        return failedResponse(*this, makeFailure(FailureKind::ConsentRequired, "consent.required",
                                                 "allow use of Claude Code for this lane and model first; nothing was started"));
    if (cancel_.load())
        return failedResponse(*this, makeFailure(FailureKind::Cancelled, "cli.cancelled", "the request was cancelled before it started"));

    CliInvocation inv;
    inv.model = pinned;
    const bool alias = cfg_.allowModelAlias && isCliModelAlias(pinned);  // MG-3909
    inv.allowModelAlias = alias;
    inv.systemPrompt = req.system;
    inv.maxTurns = cfg_.maxTurns;
    inv.effort = cfg_.effort.toStdString();
    inv.support = cfg_.support;
    ClaudeCliConfig run = cfg_.run;
    run.maxOutputTokens = cfg_.maxTokens > 0 ? std::min(cfg_.maxTokens, req.maxTokens > 0 ? req.maxTokens : cfg_.maxTokens) : 0;
    CliRunResult r = runClaudeCli(run, inv, req.turns[0].text, &cancel_);

    CliExpectations expect;
    expect.model = alias ? std::string() : pinned;  // MG-3909: an alias is checked by its family, not by equality
    if (alias) expect.modelAlias = pinned;
    CliStreamRecord stream = parseCliStream(r.out, expect, cfg_.fake);
    std::string otherModel;
    if (cfg_.keepOtherModel && stream.response.failure.code == "cli.model_swap") {  // MG-1329 FR-012: a paid answer is kept
        expect.model.clear();  // every other rule of the stream still holds
        otherModel = otherStreamModel(stream, pinned);
        stream = parseCliStream(r.out, expect, cfg_.fake);
        if (!otherModel.empty()) stream.response.model = otherModel;
    }
    // MG-4369 FR-009 (B): the stream began, no result line, the program ended by itself with a non-zero exit: a break
    if (r.started) (void)cliMarkNoResultBreak(stream, r.exitCode, r.end == CliRunEnd::Exited && r.failure.kind == FailureKind::None);
    StructuredResponse resp;
    lastRawStream_ = r.started ? r.out : std::string();  // MG-4067
    lastKeptReply_.clear();
    const std::string kept = keptReplyKind(r, stream, personCancel_.load());  // MG-4067, MG-4227
    if (r.started) {
        lastRecord_ = cliCellRecordJson(cfg_, r, stream);
        if (!kept.empty()) {
            JsonObject rec = lastRecord_.asObject();
            rec["reply_kept"] = kept;
            lastRecord_ = Json(std::move(rec));
        }
    }
    lastStarted_ = r.started;                               // MG-3719
    lastTranscriptUnsaved_ = r.started && !run.transcriptDir.isEmpty() && r.transcriptPath.isEmpty();  // MG-3930
    lastOutput_ = std::move(r.out);
    if (r.started) lastStreamModel_ = stream.response.model;  // as the stream reported it (before the pinned fill-in)
    if (kept == "complete_after_end" || kept == "complete_after_offline") {
        resp = std::move(stream.response);  // the whole reply arrived; the limit or Offline only ended a program that did not exit
    } else if (r.failure.kind != FailureKind::None) {
        if (kept == "unused_after_cancel") lastKeptReply_ = stream.response.text;  // saved by the route, never used
        resp = failedResponse(*this, r.failure);
    } else {
        resp = std::move(stream.response);
    }
    resp.providerName = name();
    resp.providerKind = ProviderKind::Claude;
    resp.isMock = cfg_.fake;
    if (resp.model.empty() && !alias) resp.model = pinned;  // MG-3909: an alias is not the name of the model that answered
    return resp;
}

Json cliCellRecordJson(const ClaudeCodeCliConfig& cfg, const CliRunResult& run, const CliStreamRecord& stream) {
    JsonArray flags;
    for (const auto& f : isolationFlags()) flags.push_back(Json(f));
    JsonArray vars;
    for (const auto& [k, v] : cliIsolationVariables()) vars.push_back(Json(k));
    const ProviderFailure& f = run.failure.kind != FailureKind::None ? run.failure : stream.response.failure;
    const bool isVoid = f.code == "cli.isolation_void" || f.code == "cli.api_key_source";
    return Json(JsonObject{
        {"schema", "mg.claude_cli.cell_record/1"},
        {"backend", "cli"},
        {"arm_backend", "cli"},
        {"mock", cfg.fake},
        {"model", cfg.model.toStdString()},
        {"cli_version", cfg.cliVersion.empty() ? stream.cliVersion : cfg.cliVersion},
        {"auth_mode", cfg.authMode.empty() ? run.authMode : cfg.authMode},
        {"binary_sha256", cfg.binarySha256.empty() ? run.binarySha256 : cfg.binarySha256},
        {"isolation", Json(JsonObject{{"flags", Json(std::move(flags))}, {"variables", Json(std::move(vars))}})},
        {"repeats", cliRepeatsJson(stream.repeatLines, run.repeatNotPassed)},  // MG-4369: beside isolation, never in it
        {"argv_sha256", argvSha256(run.args)},
        {"stdout_sha256", run.stdoutSha256},
        {"transcript_sha256", run.transcriptSha256},
        {"transcript_file", run.transcriptPath.isEmpty() ? std::string{} : QFileInfo(run.transcriptPath).fileName().toStdString()},
        {"run_end", cliRunEndName(run.end)},
        {"exit_code", run.exitCode},
        {"elapsed_ms", static_cast<std::int64_t>(run.elapsedMs)},
        {"max_turns", cfg.maxTurns},
        {"max_turns_control", run.maxTurnsControl},
        {"effort_control", run.effortControl},
        {"effort", run.effortControl == "passed" ? cfg.effort.toStdString() : std::string()},  // MG-3915: the level passed
        {"void", isVoid},
        {"attempt", 1},
        {"switched_from", ""},
        {"failure_code", f.code},
        {"stream", streamRecordJson(stream)},
    });
}

}  // namespace mg::qt
