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
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "studio_core.h"

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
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
struct Endpoint {
    std::string scheme, host, port, authority, origin;
};

// http://HOST[:PORT][/path]; HOST may be a bracketed IPv6 literal. Errors: studio.usage.endpoint.
Result<Endpoint> parseEndpoint(const std::string& url) {
    using RE = Result<Endpoint>;
    const auto sep = url.find("://");
    if (sep == std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint must be an http:// URL such as http://127.0.0.1:1234");
    Endpoint e;
    e.scheme = lower(url.substr(0, sep));
    if (e.scheme != "http") return RE::fail("studio.usage.endpoint", "--endpoint must use http:// (a loopback LM Studio server); got '" + e.scheme + "'");
    std::string rest = url.substr(sep + 3);
    rest = rest.substr(0, rest.find_first_of("/?#"));
    if (rest.find('@') != std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint must not carry user information");
    if (!rest.empty() && rest.front() == '[') {
        const auto close = rest.find(']');
        if (close == std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint has an unclosed [ in its host");
        e.host = lower(rest.substr(1, close - 1));
        rest = rest.substr(close + 1);
        if (!rest.empty() && rest.front() != ':') return RE::fail("studio.usage.endpoint", "--endpoint has text after its host");
        e.port = rest.empty() ? std::string() : rest.substr(1);
    } else {
        const auto colon = rest.rfind(':');
        e.host = lower(colon == std::string::npos ? rest : rest.substr(0, colon));
        e.port = colon == std::string::npos ? std::string() : rest.substr(colon + 1);
    }
    if (e.host.empty()) return RE::fail("studio.usage.endpoint", "--endpoint has no host");
    if (e.port.empty()) e.port = "80";
    if (e.port.size() > 5 || !std::all_of(e.port.begin(), e.port.end(), [](char c) { return c >= '0' && c <= '9'; }) || std::stoi(e.port) < 1 ||
        std::stoi(e.port) > 65535)
        return RE::fail("studio.usage.endpoint", "--endpoint has an invalid port");
    const std::string hostText = e.host.find(':') != std::string::npos ? "[" + e.host + "]" : e.host;
    e.authority = hostText + ":" + e.port;
    e.origin = e.scheme + "://" + e.authority;  // the studio window's consent destination (scheme://host:port)
    return e;
}

bool loopbackName(const std::string& host) { return host == "127.0.0.1" || host == "::1" || host == "localhost"; }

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

    // ---- consent, then loopback (FR-004) ----
    const std::string endpointText = inv.params["endpoint"].isString() ? inv.params["endpoint"].asString() : std::string(kS5aDefaultEndpoint);
    auto ep = parseEndpoint(endpointText);
    if (!ep.ok()) return ep.error();
    {
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        // A grant given under the earlier consent text (a short summary of the song) does not cover the whole plan.
        auto g = store.findProvider("openai-compatible@" + ep->authority, ep->origin, model, ws::kLocalConsentTextVersion);
        if (!g.ok() || !g.value())
            return failJ("studio.consent.required",
                         "no consent is recorded for " + ep->origin + " and model " + model +
                             " that covers sending the whole plan (allow this local server and model in the studio window and choose \"Always allow\": "
                             "\"Allow for this session only\" counts only inside the window, and a consent given before its text named the plan does not count); the command line never asks; nothing was sent");
    }
    if (!loopbackName(ep->host))
        return failJ("studio.provider.not_loopback", "critique s5a reaches only a loopback server (127.0.0.1, ::1 or localhost); '" + ep->host +
                                                         "' was refused before any connection; nothing was sent");
    if (!inv.host || !inv.host->localModel)
        return failJ("studio.host.no_local_model", (inv.host ? inv.host->program : std::string("this host")) +
                                                       " has no network code, so it cannot reach a local model; nothing was sent or written");

    // ---- prompt.json before the request (FR-006) ----
    const std::string plan = orch::boundedText(song->text, orch::kS5aPlanBound);
    LocalModelCall call;
    call.endpoint = ep->origin;
    call.timeoutSeconds = timeout;
    call.request.model = model;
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
    for (const char* name : {"prompt.json", "reply.txt", "hashes.json"})
        if (fs::exists(dir / name, ec) && !inv.params["overwrite"].asBool())
            return failJ("studio.output.exists", std::string(name) + " already exists in the output folder; pass --overwrite or choose a new folder; nothing was sent");
    if (inv.dryRun) {
        Json out = Json::object();
        out["sent"] = false;
        out["prompt_sha256"] = sha256Hex(promptBytes);
        out["facts"] = Json(static_cast<std::uint64_t>(song->facts.size()));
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
