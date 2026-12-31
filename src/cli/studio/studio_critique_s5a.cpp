// critique facts and critique s5a (MG-1196, research RP-212 E1-E5). Contract:
// specs/1196-mg-1196-offline-s5a-local-qwen-critic-command/contracts/critique-s5a.md.
// `critique facts --song PLAN.mgl` compiles the plan (seed 1 unless --seed), measures it the way the full-song runner's
// S3/S4 stages do and prints the S5a fact lines exactly as the runner gives them to its first-pass critic; the text, the
// measurement and the line format come from the prompt kit, the runner's own source (core.s5a_reference).
// `critique s5a --song PLAN.mgl --out DIR` sends the runner's S5a system text, the plan and the facts to local:qwen on a
// loopback server, once. Order: the song and its facts, consent (a provider grant recorded in the one consent store,
// MG-896, given under the consent text that names the whole plan; the command line never asks), the loopback check,
// prompt.json written, one request through the host (Host::localModel), then reply.txt and hashes.json. Only local:qwen is accepted; 0 USD; no retry, no resend, no
// switch to another provider, no remote fallback. A run on a build with MG-1196 is a new segment: hashes.json names the
// build and such runs are never pooled with runs of record made on the frozen binaries. Qt-free, network-free: the
// request itself is made by the host.
// MG-4036 send-rights: unmarked-plan: W5 sends an MGL plan file, which carries no import mark today (MG-4320).
// A plan made from an imported file with `mgl decompile` no longer says it was imported, so W5 cannot ask; an imported song
// in a workspace is reached through `critique run` (W4), which asks.
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "studio_core.h"
#include "studio_provider.h"
#include "studio_local_endpoint.h"

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/s5a_findings.h"
#include "midigenesis/workspace/consent_store.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;
using R = Result<Json>;

constexpr const char* kS5aProvider = "local:qwen";
constexpr const char* kS5aDefaultModel = "qwen/qwen3.8-27b";  // the runner's local model
constexpr const char* kS5aDefaultEndpoint = "http://127.0.0.1:1234";
constexpr int kS5aDefaultTimeoutSeconds = 300;
// The consent text names these limits (ai/privacy_summary.h), so they must be the ones used here.
static_assert(ai::kLocalCriticPlanChars == orch::kS5aPlanBound && ai::kLocalCriticMaxFacts == orch::kS5aMaxFacts &&
              ai::kLocalCriticMessageChars == orch::kS5aUserTextBound && ai::kLocalCriticMaxOutputTokens == orch::kS5aMaxOutputTokens);
constexpr int kS5aMaxTimeoutSeconds = 900;  // the local provider's 15 minute maximum
constexpr const char* kSegmentNote =
    "a run on a build containing MG-1196 is a new segment: never pooled with runs of record made on the frozen binaries";

R failJ(std::string code, std::string message) { return R::fail(std::move(code), std::move(message)); }

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Holdout material is never read or written (CLAUDE.md): any path naming a holdout (the sealed one or its backup) is refused.
bool holdoutPath(const std::string& p) {
    return lower(p).find("holdout") != std::string::npos;
}

struct SongInput {
    std::string text;
    std::string sha256;
    std::vector<orch::CriticFact> facts;
    std::uint64_t seed = 1;
    double targetSeconds = orch::kS5aDefaultTargetSeconds;
};

Result<SongInput> readSong(Invocation& inv) {
    using RS = Result<SongInput>;
    const std::string path = inv.params["song"].asString();
    if (holdoutPath(path)) return RS::fail("studio.refused.holdout_path", "the song path names holdout material, which is never read; nothing was read");
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    if (!in) return RS::fail("studio.io.song", "the song file '" + path + "' does not exist or cannot be read; nothing was measured");
    std::ostringstream ss;
    ss << in.rdbuf();
    SongInput s;
    s.text = ss.str();
    s.sha256 = sha256Hex(s.text);
    s.seed = inv.seed.value_or(1);
    if (inv.params["target_seconds"].isNumber()) s.targetSeconds = inv.params["target_seconds"].asDouble();
    s.facts = orch::s5aFactsOfPlan(s.text, s.seed, s.targetSeconds);
    return s;
}

// ---------------- critique facts ----------------
R cmdCritiqueFacts(Invocation& inv) {
    auto song = readSong(inv);
    if (!song.ok()) return song.error();
    Json out = Json::object();
    out["text"] = orch::criticFactsText(song->facts);
    out["facts"] = Json(static_cast<std::uint64_t>(song->facts.size()));
    out["flagged"] = Json(static_cast<std::int64_t>(std::count_if(song->facts.begin(), song->facts.end(), [](const auto& f) { return f.flagged; })));
    out["seed"] = Json(song->seed);
    out["target_seconds"] = song->targetSeconds;
    out["song_sha256"] = song->sha256;
    return out;
}

// ---------------- critique s5a ----------------
// The endpoint rule is shared with `critique run --provider local:qwen` (studio_local_endpoint.h, MG-1459).
R cmdCritiqueS5a(Invocation& inv) {
    // ---- usage: provider, limits, output folder ----
    const std::string provider = inv.params["provider"].isString() ? inv.params["provider"].asString() : std::string(kS5aProvider);
    if (provider != kS5aProvider)
        return failJ("studio.provider.unavailable_in_cli", "critique s5a accepts only --provider local:qwen (got '" + provider +
                                                               "'); no other provider is reached from the studio CLI and nothing was sent");
    const int maxTokens = inv.params["max_output_tokens"].isInt() ? static_cast<int>(inv.params["max_output_tokens"].asInt()) : orch::kS5aMaxOutputTokens;
    const int timeout = inv.params["timeout_s"].isInt() ? static_cast<int>(inv.params["timeout_s"].asInt()) : kS5aDefaultTimeoutSeconds;
    if (timeout < 1 || timeout > kS5aMaxTimeoutSeconds) return failJ("studio.usage.timeout", "--timeout-s must be 1 to 900 seconds");
    const std::string model = inv.params["model"].isString() ? inv.params["model"].asString() : std::string(kS5aDefaultModel);
    const std::string outDir = inv.params["out"].asString();
    if (holdoutPath(outDir)) return failJ("studio.refused.holdout_path", "the output folder names holdout material, which is never written; nothing was sent");

    // ---- the song and its facts (nothing to critique: refused before any contact) ----
    auto song = readSong(inv);
    if (!song.ok()) return song.error();
    if (song->facts.empty())
        return failJ("studio.critique.no_facts", "the plan does not compile, so it has no measured facts to critique; nothing was sent or written");
    if (song->text.size() > orch::kS5aPlanBound)  // MG-4314: refused, never cut
        return failJ("studio.critique.plan_too_long", "the plan has " + std::to_string(song->text.size()) + " bytes, the limit is " +
                                                          std::to_string(orch::kS5aPlanBound) +
                                                          "; it was not cut and nothing was sent or written; use a shorter plan");

    const auto content = ai::SongContent::ofText(song->text);  // MG-4338: a plan written from a song with private parts says so
    if (auto no = ai::privateRefusal(content)) return *no;

    // ---- consent, then loopback (FR-004) ----
    const std::string endpointText = inv.params["endpoint"].isString() ? inv.params["endpoint"].asString() : std::string(kS5aDefaultEndpoint);
    auto ep = parseLocalEndpoint(endpointText);
    if (!ep.ok()) return ep.error();
    {
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        // A grant given under the earlier consent text (a short summary of the song) does not cover the whole plan.
        auto g = store.findProvider("openai-compatible@" + ep->authority, ep->origin, model, ws::kLocalConsentTextVersion);
        if (!g.ok() && g.error().code == ws::kWithdrawalsUnreadable)  // MG-4365: a new consent would not count either
            return failJ("studio.consent.withdrawals_unreadable", ws::withNothingSent(g.error()));
        if (!g.ok() || !g.value())
            return failJ("studio.consent.required",
                         "no consent is recorded for " + ep->origin + " and model " + model +
                             " that covers sending the whole plan (allow this local server and model in the studio window and choose \"Always allow\": "
                             "\"Allow for this session only\" counts only inside the window, and a consent given before its text named the plan does not count); the command line never asks; nothing was sent");
    }
    if (!loopbackHostName(ep->host))
        return failJ("studio.provider.not_loopback", "critique s5a reaches only a loopback server (127.0.0.1, ::1 or localhost); '" + ep->host +
                                                         "' was refused before any connection; nothing was sent");
    if (!inv.host || !inv.host->localModel)
        return failJ("studio.host.no_local_model", (inv.host ? inv.host->program : std::string("this host")) +
                                                       " has no network code, so it cannot reach a local model; nothing was sent or written");

    // ---- prompt.json before the request (FR-006) ----
    const std::string& plan = song->text;  // whole: a longer plan was refused above (MG-4314)
    LocalModelCall call;
    call.endpoint = ep->origin;
    call.timeoutSeconds = timeout;
    call.request.model = model;
    call.request.content = content;
    call.request.system = orch::kS5aSystem;
    call.request.turns.push_back(ai::ChatTurn{"user", orch::s5aUserText(plan, song->facts), {}, {}});
    call.request.maxTokens = maxTokens;
    call.request.reasoning = orch::kDefaultPlanReasoning;  // the runner's local reasoning default

    Json prompt = Json::object();
    prompt["system"] = call.request.system;
    prompt["user"] = call.request.turns.front().text;
    prompt["model"] = model;
    prompt["endpoint"] = ep->origin;
    prompt["max_output_tokens"] = Json(static_cast<std::int64_t>(maxTokens));
    prompt["seed"] = Json(song->seed);
    prompt["song_sha256"] = song->sha256;
    const std::string promptBytes = prompt.dump(1) + "\n";
    std::error_code ec;
    const fs::path dir = pathFromUtf8(outDir);
    if (!fs::is_directory(dir, ec)) return failJ("studio.io.output", "the output folder '" + outDir + "' does not exist; create it first; nothing was sent");
    const auto file = [&](const char* name) { return pathToUtf8(dir / name); };
    if (auto kept = inv.keepInputs({file("prompt.json"), file("reply.txt"), file("hashes.json")}); !kept.ok())  // MG-4917
        return R(Error{kept.error().code, kept.error().message + "; nothing was sent"});
    for (const char* name : {"prompt.json", "reply.txt", "hashes.json"})
        if (fs::exists(dir / name, ec) && !inv.params["overwrite"].asBool())
            return failJ("studio.output.exists", std::string(name) + " already exists in the output folder; pass --overwrite or choose a new folder; nothing was sent");
    if (inv.dryRun) {
        Json out = Json::object();
        out["sent"] = false;
        out["prompt_sha256"] = sha256Hex(promptBytes);
        out["facts"] = Json(static_cast<std::uint64_t>(song->facts.size()));
        out["facts_text"] = orch::criticFactsText(song->facts);  // MG-3283
        out["segment"] = kSegmentNote;
        return out;
    }
    auto wp = inv.writeOutput(file("prompt.json"), promptBytes, "json");
    if (!wp.ok()) return wp.error();

    LocalModelOutcome answer{LocalModelReply{}, false, false, {}};
    auto writeHashes = [&](const std::optional<std::string>& reply, bool truncated, bool parsed) -> R {
        Json h = Json::object();
        h["prompt.json"] = sha256Hex(promptBytes);
        h["reply.txt"] = reply ? Json(sha256Hex(*reply)) : Json();
        // prompt.json holds the plan's own text; these say whether it was sent and whether the sent text differed.
        h["sent"] = answer.requestSent;
        h["redacted"] = answer.textRedacted;
        h["request_body"] = answer.requestSha256.empty() ? Json() : Json(answer.requestSha256);
        h["truncated"] = truncated;
        h["parsed"] = parsed;
        Json build = Json::object();
        build["version"] = std::string(MIDIGENESIS_VERSION);
        build["commit"] = thisBuild().sourceCommit;
        h["build"] = build;
        h["provider"] = kS5aProvider;
        h["cost_usd"] = Json(0);
        h["segment"] = kSegmentNote;
        return inv.writeOutput(file("hashes.json"), h.dump(1) + "\n", "json");
    };

    // ---- one request (the host refuses a non-loopback resolution or a redirect before connecting) ----
    sayPrivateState(inv, content.marksNow());
    answer = inv.host->localModel(call);
    const auto& reply = answer.reply;
    if (answer.textRedacted)
        inv.warnings.push_back("the privacy filter replaced part of the text before sending: prompt.json holds the plan as written, not the "
                               "text that was sent (request_sha256 is the hash of the request sent)");
    Json out = Json::object();
    out["provider"] = kS5aProvider;
    out["model"] = model;
    out["endpoint"] = ep->origin;
    out["facts"] = Json(static_cast<std::uint64_t>(song->facts.size()));
    out["facts_text"] = orch::criticFactsText(song->facts);  // MG-3283: the fact lines that were sent
    out["prompt_sha256"] = sha256Hex(promptBytes);
    out["cost_usd"] = Json(0);
    out["segment"] = kSegmentNote;
    out["sent"] = answer.requestSent;
    out["redacted"] = answer.textRedacted;
    out["request_sha256"] = answer.requestSha256.empty() ? Json() : Json(answer.requestSha256);
    if (!reply.ok()) {
        if (auto w = writeHashes(std::nullopt, false, false); !w.ok()) inv.warnings.push_back("hashes.json was not written: " + w.error().code);
        out["reply_sha256"] = Json();
        inv.errorResult = out;
        std::string code = reply.error().code;
        if (code.rfind("studio.provider.", 0) != 0) code = "studio.provider.failed";
        return failJ(code, reply.error().message + "; it is not retried, resent or sent to another provider");
    }
    auto wr = inv.writeOutput(file("reply.txt"), reply->text, "text");
    if (!wr.ok()) return wr.error();
    std::string trimmed = reply->text;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);
    const auto parsedJson = Json::parse(trimmed);
    const bool parsed = !trimmed.empty() && parsedJson.ok() && parsedJson.value().isObject();
    auto wh = writeHashes(reply->text, reply->truncated, parsed);
    if (!wh.ok()) return wh.error();
    out["reply_sha256"] = sha256Hex(reply->text);
    out["truncated"] = reply->truncated;
    out["parsed"] = parsed;
    if (parsed && parsedJson.value()["findings"].isArray())
        out["findings"] = Json(static_cast<std::uint64_t>(parsedJson.value()["findings"].asArray().size()));
    if (parsed) {  // MG-3283: only a finding with a bar or note, known facts and an uncertainty is presented as advice
        const orch::S5aFindingsCheck checked = orch::checkS5aFindings(parsedJson.value(), song->facts);
        out["accepted_findings"] = checked.accepted;
        out["rejected_findings"] = checked.rejectedJson();
        if (!checked.checks.empty() && checked.accepted < static_cast<int>(checked.checks.size()))
            inv.warnings.push_back(std::to_string(checked.checks.size() - static_cast<std::size_t>(checked.accepted)) +
                                   " finding(s) name no bar or note, no fact of this run or no uncertainty; they are listed in rejected_findings, not as advice");
    }
    if (!parsed) {
        inv.errorResult = out;
        return failJ("studio.critique.reply_not_json", std::string(reply->truncated ? "the reply stopped at the output limit and " : "the reply ") +
                                                           "is not one JSON object; it was written as received with its hash");
    }
    return out;
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

void addCritiqueS5aCommands(Registry& r) {
    CommandRow facts;
    facts.name = "critique facts";
    facts.summary = "the S5a fact lines of one MGL plan (compiled with --seed, default 1, and measured as the full-song runner does), "
                    "printed byte for byte as the runner gives them to its first-pass critic; offline";
    facts.exitCodes = {0, 1, 2, 3, 7};
    facts.handler = cmdCritiqueFacts;
    facts.songOptional = true;
    facts.printsText = true;
    facts.catalog.params = schemaOf(
        R"J({"type": "object", "additionalProperties": false, "required": ["song"], "properties": {
            "song": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the MGL plan file (.mgl)"},
            "target_seconds": {"type": "number", "minimum": 1, "maximum": 3600, "description": "target length of the length fact (default 200, the runner's)"}}})J");
    facts.catalog.output = schemaOf(
        R"J({"type": "object", "required": ["text", "facts", "flagged", "seed", "target_seconds", "song_sha256"], "properties": {
            "text": {"type": "string"}, "facts": {"type": "integer"}, "flagged": {"type": "integer"}, "seed": {"type": "integer"},
            "target_seconds": {"type": "number"}, "song_sha256": {"type": "string"}}})J");
    facts.catalog.sideEffect = "read";
    facts.catalog.baseRevision = "none";
    facts.catalog.examples = {{{"studio", "critique", "facts", "--song", "{song}", "--json"}, 0, "the fact lines of one plan, one per line"},
                              {{"studio", "critique", "facts", "--song", "missing.mgl", "--json"}, 3, "a missing song file is an I/O error (studio.io.song)"}};
    r.add(std::move(facts));

    CommandRow s5a;
    s5a.name = "critique s5a";
    s5a.summary = "the S5a first-pass critic on one MGL plan with local:qwen on a loopback server only (consent recorded first, 0 USD, one "
                  "request, never resent or switched); sends the whole plan as written (title, comments and track names included, up to 48000 "
                  "characters) and up to 12 measured facts, after replacing your user and computer name, file paths, e-mail addresses and "
                  "key-like secrets; writes prompt.json before sending, then reply.txt and hashes.json to --out; " +
                  std::string(kSegmentNote);
    s5a.exitCodes = {0, 1, 2, 3, 7, 8, 10};
    s5a.handler = cmdCritiqueS5a;
    s5a.songOptional = true;
    s5a.catalog.params = schemaOf(
        R"J({"type": "object", "additionalProperties": false, "required": ["song", "out"], "properties": {
            "song": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the MGL plan file (.mgl)"},
            "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "an existing folder for prompt.json, reply.txt and hashes.json"},
            "provider": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "local:qwen only (the default); any other is refused"},
            "model": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the local model (default qwen/qwen3.8-27b)"},
            "endpoint": {"type": "string", "minLength": 1, "maxLength": 2048, "description": "the loopback server (default http://127.0.0.1:1234)"},
            "max_output_tokens": {"type": "integer", "minimum": 1, "maximum": 4096, "description": "default 4096, the S5a stage's"},
            "timeout_s": {"type": "integer", "minimum": 1, "maximum": 900, "description": "default 300"},
            "target_seconds": {"type": "number", "minimum": 1, "maximum": 3600},
            "overwrite": {"type": "boolean"}}})J");
    s5a.catalog.output = schemaOf(
        R"J({"type": "object", "description": "besides the typed fields, request_sha256 (the request body sent) and reply_sha256 are strings, null when nothing was sent or received; redacted true means the text sent differs from prompt.json", "required": ["sent", "prompt_sha256", "facts", "segment"], "properties": {
            "sent": {"type": "boolean"}, "redacted": {"type": "boolean"}, "provider": {"type": "string"}, "model": {"type": "string"}, "endpoint": {"type": "string"},
            "facts": {"type": "integer"}, "prompt_sha256": {"type": "string"},
            "truncated": {"type": "boolean"}, "parsed": {"type": "boolean"}, "findings": {"type": "integer"},
            "facts_text": {"type": "string", "description": "MG-3283: the fact lines sent, as critique facts prints them"},
            "accepted_findings": {"type": "integer", "description": "MG-3283: findings that cite a bar or note, only facts of this run and an uncertainty"},
            "rejected_findings": {"type": "array", "description": "MG-3283: the other findings: index and reasons (no bar or note, no fact, unknown fact <id>, no uncertainty, not an object)", "items": {"type": "object"}},
            "cost_usd": {"type": "number"}, "segment": {"type": "string"}}})J");
    s5a.catalog.sideEffect = "write";  // lead decision: the provider census contract (project, mock, replay, budget) does not apply; local:qwen loopback only, consent still required
    s5a.catalog.needsConsent = true;
    s5a.catalog.baseRevision = "none";
    s5a.catalog.examples = {
        {{"studio", "critique", "s5a", "--song", "{song}", "--out", "{outdir}", "--provider", "claude", "--json"}, 7,
         "any provider other than local:qwen is refused before anything is read or sent (studio.provider.unavailable_in_cli)"},
        {{"studio", "critique", "s5a", "--song", "missing.mgl", "--out", "{outdir}", "--json"}, 3, "a missing song file is an I/O error; nothing is sent"}};
    r.add(std::move(s5a));
}

}  // namespace mg::studio
