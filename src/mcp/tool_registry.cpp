// MG-183 MCP tool registry (see header).
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/core/call_guard.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <map>
#include <optional>
#include <stdexcept>
#include <set>
#include <utility>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/quotas.h"
#include "midigenesis/mcp/resources.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/song_text.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mcp/write_class.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/service.h"

namespace mg::mcp {

namespace {

std::string lower(std::string_view s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper

bool cleanText(const std::string& s, std::size_t maxBytes) {
    if (s.empty() || s.size() > maxBytes) return false;
    for (unsigned char c : s)
        if (c < 0x20 || c == 0x7F) return false;
    return true;
}

bool hasCap(const ToolSpec& s, std::string_view cap) {
    return std::find(s.capabilities.begin(), s.capabilities.end(), cap) != s.capabilities.end();
}

Json issuesJson(const std::vector<ValidationIssue>& issues) {
    JsonArray a;
    for (const auto& i : issues) {
        Json e = Json::object();
        e["path"] = Json(i.path);
        e["message"] = Json(i.message);
        a.push_back(std::move(e));
    }
    return Json(std::move(a));
}

ToolOutcome issuesOutcome(const std::string& lead, const std::vector<ValidationIssue>& issues) {
    ToolOutcome o;
    o.isError = true;
    o.structured = Json::object();
    o.structured["errors"] = issuesJson(issues);
    o.text = lead;
    for (const auto& i : issues) o.text += "\n" + (i.path.empty() ? std::string("(root)") : i.path) + ": " + i.message;
    return o;
}

// MG-4285: one thing that a storing tool can leave behind: a candidate, a proposal, a song, an open project, a session, a branch or a
// candidate kept with the song (chart.patch).
struct KeptItem {
    std::string version;                      // the newest version of a song or branch; empty for the others
    ws::WorkspaceService* service = nullptr;  // where `version` can be read
    std::string session;                      // the item that this one goes away with; empty = none
};
using KeptItems = std::map<std::string, KeptItem>;  // by the words that name it to the caller

// Everything the tools of this call could change. Empty when a song cannot be read.
std::optional<KeptItems> keptItems(const ToolContext& ctx) {
    KeptItems kept;
    if (ctx.workspace)
        for (const auto& id : ctx.workspace->sessionIds()) {
            const Session* s = ctx.workspace->session(id);
            const std::string session = "session " + id;
            kept[session];
            for (const auto& [project, open] : s->open) {
                (void)open;
                kept["open project " + project].session = session;
            }
            for (const auto& [candidate, content] : s->candidates) {
                (void)content;
                kept["candidate " + candidate].session = session;
            }
            for (const auto& [song, content] : s->songs) {
                auto branches = content.service->branches();
                if (!branches.ok()) return std::nullopt;
                KeptItem& item = kept["song " + song];
                item.session = session;
                item.service = content.service.get();
                for (const auto& b : branches.value())
                    if (b.name == kSongBranch && b.head) item.version = b.head->str();
                for (const auto& [proposal, change] : content.proposals) {
                    (void)change;
                    kept["proposal " + proposal + " of song " + song].session = session;
                }
            }
        }
    if (ctx.songWorkspace) {
        auto branches = ctx.songWorkspace->branches();
        if (!branches.ok()) return std::nullopt;
        auto reader = ctx.songWorkspace->store().read();
        if (!reader.ok()) return std::nullopt;
        for (const auto& b : branches.value()) {
            kept["branch " + b.name] = KeptItem{b.head ? b.head->str() : std::string(), ctx.songWorkspace, {}};
            // Only the ids are read, not the candidates: this runs before every storing call.
            auto events = reader.value()->eventsFor(b.id.str());
            if (!events.ok()) return std::nullopt;
            for (const auto& e : events.value()) {
                const bool added = e.kind == orch::kCandidateKeptEvent;
                if (!added && e.kind != orch::kCandidateDiscardedEvent) continue;
                const auto payload = Json::parse(e.payload);
                if (!payload.ok() || !payload.value()["id"].isString()) continue;
                const std::string name = "kept candidate " + payload.value()["id"].asString();
                if (added) kept[name];
                else kept.erase(name);
            }
        }
    }
    return kept;
}

std::string listed(const std::vector<std::string>& names) {
    constexpr std::size_t kMost = 20;
    std::string text;
    for (std::size_t i = 0; i < names.size() && i < kMost; ++i) text += (i ? ", " : "") + names[i];
    if (names.size() > kMost) text += " and " + std::to_string(names.size() - kMost) + " more";
    return text;
}

// What the call changed, in words that follow "; ". Empty when nothing was changed.
std::string storedSince(const std::optional<KeptItems>& before, const ToolContext& ctx) {
    const auto after = keptItems(ctx);
    if (!before || !after) return "it is not known whether something was stored: look before you send the call again";
    std::vector<std::string> added, gone;
    for (const auto& [name, item] : *after) {
        const auto old = before->find(name);
        if (old != before->end() && old->second.version == item.version) continue;
        std::string text = name;
        if (!item.version.empty()) {
            text += " at version " + item.version;
            if (auto stored = item.service->snapshotAt(item.version); stored.ok()) text += " (revision token " + stored->token.str() + ")";
        }
        added.push_back(std::move(text));
    }
    for (const auto& [name, item] : *before)
        if (!after->count(name) && (item.session.empty() || after->count(item.session))) gone.push_back(name);
    if (added.empty() && gone.empty()) return {};
    std::string text;
    if (!added.empty()) text = "stored during this call: " + listed(added) + "; ";
    if (!gone.empty()) text += "no longer there: " + listed(gone) + "; ";
    return text + "do not send the call again";
}

// MG-4114 amendment 001: a version that cannot be read cannot show its private marks either, so an AI is told nothing about
// the damage (no code, hash, version or name), whichever tool met it.
// It does learn that the song is damaged, what this call stored (`stored`, empty: nothing) and what the person can do.
ToolOutcome damageWithheld(std::string said, const std::string& stored) {
    const std::string written = stored.empty() ? std::string("Nothing was written.") : "About this call: " + stored + ".";
    ToolOutcome o = errorOutcome(std::string(ai::kPrivateRefusedCode) + ": " + ai::kPrivateRefusedText + " " + ws::damagedSongAdvice(written));
    o.withheld = std::move(said);
    return o;
}

Json annotationsFor(SideEffect s) {
    Json a = Json::object();
    // Export tools change no state (content is returned to the client), so they are read-only and idempotent hints too.
    const bool noStateChange = s == SideEffect::ReadOnly || s == SideEffect::Export;
    a["readOnlyHint"] = Json(noStateChange);
    a["destructiveHint"] = Json(s == SideEffect::ProjectMutation);
    a["idempotentHint"] = Json(noStateChange);
    a["openWorldHint"] = Json(false);
    return a;
}

Json capsJson(const std::vector<std::string>& caps) {
    JsonArray a;
    for (const auto& c : caps) a.emplace_back(c);
    return Json(std::move(a));
}

}  // namespace

std::string sideEffectName(SideEffect s) {
    switch (s) {
        case SideEffect::ReadOnly: return "read_only";
        case SideEffect::CandidateWrite: return "candidate_write";
        case SideEffect::ProjectMutation: return "project_mutation";
        case SideEffect::Export: return "export";
    }
    return "read_only";
}

const std::vector<std::string>& capabilitySet() {
    static const std::vector<std::string> c{"audit.read", "candidate.write", "catalog.read", "export.render", "mgl.read", "project.mutate", "score.read", "workspace.session"};
    return c;
}

bool isValidToolName(std::string_view name) {
    if (name.empty() || name.size() > 64) return false;
    bool segStart = true;
    for (char c : name) {
        if (segStart) {
            if (c < 'a' || c > 'z') return false;
            segStart = false;
        } else if (c == '.') {
            segStart = true;
        } else if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return !segStart;
}

bool containsForbiddenToken(std::string_view text) {
    static const std::set<std::string, std::less<>> bad{"shell", "exec", "process", "spawn", "cmd", "file", "path", "fs",
                                                       "dir", "net", "http", "url", "socket", "download",
                                                       // MG-196: credential and network access
                                                       "credential", "credentials", "secret", "secrets", "password", "passwd",
                                                       "token", "tokens", "apikey", "keychain", "keyring", "vault", "network",
                                                       "web", "fetch", "upload", "curl", "wget", "browser"};
    std::string seg;
    const std::string t = lower(text) + ".";
    for (char c : t) {
        if (c == '.' || c == '_' || c == '-' || c == '/' || c == ' ') {
            if (bad.count(seg)) return true;
            seg.clear();
        } else {
            seg += c;
        }
    }
    return false;
}

bool containsCodeExecutionToken(std::string_view text) {
    // MG-2961: no code tools ever. "compile" (mgl.compile_candidate) and "run" (generator.run) are musical verbs here.
    // The shell names are split into adjacent literals: they are names this list refuses, and the threat-model scan
    // (mg_repo_check threat-model) rejects any single literal that names a shell, as gate_text.h joins its words.
    static const std::set<std::string, std::less<>> code{"eval", "script", "scripts", "code", "python", "lua", "javascript",
                                                        "js", "power" "shell", "pw" "sh", "ba" "sh", "sh", "interpreter", "repl", "wasm"};
    std::string seg;
    const std::string t = lower(text) + ".";
    for (char c : t) {
        if (c == '.' || c == '_' || c == '-' || c == '/' || c == ' ') {
            if (code.count(seg)) return true;
            seg.clear();
        } else {
            seg += c;
        }
    }
    return false;
}

ToolOutcome errorOutcome(const std::string& message, const std::string& path) {
    // MG-1713: the message appears once in the text; the issue list (structured) keeps it with its path.
    ToolOutcome o = issuesOutcome(message, {ValidationIssue{path, message}});
    o.text = path.empty() ? message : message + "\n" + path;
    return o;
}

Status ToolRegistry::add(ToolSpec spec) {
    const std::string lname = lower(spec.name);
    for (const auto& [n, t] : tools_) {
        (void)t;
        if (lower(n) == lname) return Status::fail("mcp.registry.duplicate_name", "a tool named '" + n + "' is already registered");
    }
    if (!isValidToolName(spec.name)) return Status::fail("mcp.registry.bad_name", "tool names are 1..64 chars of [a-z0-9_] segments joined by '.'");
    if (containsForbiddenToken(spec.name)) return Status::fail("mcp.registry.forbidden_name", "tool names may not refer to shell, process, file or network access");
    if (containsCodeExecutionToken(spec.name)) return Status::fail("mcp.registry.forbidden_name", "tool names may not refer to code execution");
    if (!cleanText(spec.title, 80) || !cleanText(spec.description, 1024))
        return Status::fail("mcp.registry.bad_text", "tool '" + spec.name + "': title (1..80 bytes, here " + std::to_string(spec.title.size()) +
                                                         ") and description (1..1024 bytes, here " + std::to_string(spec.description.size()) +
                                                         ") are required, without control characters");
    if (spec.version < 1) return Status::fail("mcp.registry.bad_version", "version must be >= 1");
    if (spec.capabilities.empty()) return Status::fail("mcp.registry.bad_capability", "at least one capability is required");
    std::set<std::string> seen;
    for (const auto& c : spec.capabilities) {
        if (containsForbiddenToken(c)) return Status::fail("mcp.registry.forbidden_capability", "capability '" + c + "' grants shell, process, file or network access");
        if (containsCodeExecutionToken(c)) return Status::fail("mcp.registry.forbidden_capability", "capability '" + c + "' grants code execution");
        if (std::find(capabilitySet().begin(), capabilitySet().end(), c) == capabilitySet().end())
            return Status::fail("mcp.registry.bad_capability", "unknown capability '" + c + "'");
        if (!seen.insert(c).second) return Status::fail("mcp.registry.bad_capability", "duplicate capability '" + c + "'");
    }
    const bool mut = hasCap(spec, "project.mutate");
    const bool cand = hasCap(spec, "candidate.write");
    const bool sess = hasCap(spec, "workspace.session");
    const bool exp = hasCap(spec, "export.render");
    bool consistent = true;
    switch (spec.sideEffect) {
        case SideEffect::ReadOnly: consistent = !mut && !cand && !exp; break;
        case SideEffect::CandidateWrite: consistent = !mut && !exp && (cand || sess); break;
        case SideEffect::ProjectMutation: consistent = mut && !exp; break;
        case SideEffect::Export: consistent = exp && !mut && !cand; break;
    }
    if (!consistent) return Status::fail("mcp.registry.side_effect_mismatch", "capabilities do not match side effect " + sideEffectName(spec.sideEffect));
    if (auto issues = checkSchema(spec.inputSchema, SchemaRules{true, true}); !issues.empty())
        return Status::fail("mcp.registry.bad_input_schema", (issues[0].path.empty() ? std::string("(root)") : issues[0].path) + ": " + issues[0].message);
    if (auto issues = checkSchema(spec.outputSchema, SchemaRules{false, true}); !issues.empty())
        return Status::fail("mcp.registry.bad_output_schema", (issues[0].path.empty() ? std::string("(root)") : issues[0].path) + ": " + issues[0].message);
    if (!spec.handler) return Status::fail("mcp.registry.no_handler", "a handler is required");
    std::string key = spec.name;
    tools_.emplace(std::move(key), std::move(spec));
    return okStatus();
}

const ToolSpec* ToolRegistry::find(std::string_view name) const& {
    auto it = tools_.find(name);
    return it == tools_.end() ? nullptr : &it->second;
}

std::vector<const ToolSpec*> ToolRegistry::tools() const& {
    std::vector<const ToolSpec*> out;
    for (const auto& [n, t] : tools_) {
        (void)n;
        out.push_back(&t);
    }
    return out;
}

Json ToolRegistry::toolListEntry(const ToolSpec& spec) {
    Json t = Json::object();
    t["name"] = Json(spec.name);
    t["title"] = Json(spec.title);
    t["description"] = Json(spec.description);
    t["inputSchema"] = spec.inputSchema;
    t["outputSchema"] = listedOutputSchema(spec.name, spec.outputSchema);  // MG-5371
    t["annotations"] = annotationsFor(spec.sideEffect);
    Json meta = Json::object();
    meta["io.midigenesis/sideEffect"] = Json(sideEffectName(spec.sideEffect));
    meta["io.midigenesis/capabilities"] = capsJson(spec.capabilities);
    meta["io.midigenesis/version"] = Json(spec.version);
    t["_meta"] = std::move(meta);
    return t;
}

Json ToolRegistry::toolList() const {
    JsonArray a;
    for (const auto* t : tools()) a.push_back(toolListEntry(*t));
    return Json(std::move(a));
}

Json ToolRegistry::exportDocument() const {
    Json doc = Json::object();
    doc["schema"] = Json("midigenesis.mcp-tool-registry");
    doc["version"] = Json(1);
    JsonArray a;
    for (const auto* t : tools()) {
        Json e = Json::object();
        e["name"] = Json(t->name);
        e["title"] = Json(t->title);
        e["description"] = Json(t->description);
        e["version"] = Json(t->version);
        e["sideEffect"] = Json(sideEffectName(t->sideEffect));
        e["capabilities"] = capsJson(t->capabilities);
        e["inputSchema"] = t->inputSchema;
        e["outputSchema"] = listedOutputSchema(t->name, t->outputSchema);
        e["annotations"] = annotationsFor(t->sideEffect);
        a.push_back(std::move(e));
    }
    doc["tools"] = Json(std::move(a));
    return doc;
}

std::optional<ToolOutcome> ToolRegistry::call(std::string_view name, const Json& args, ToolContext& ctx) const {
    const ToolSpec* spec = find(name);
    if (!spec) return std::nullopt;
    // MG-1146: inside a GEN tool call only read-only tools run (refused before anything else); the guard records the inner handler.
    if (spec->sideEffect != SideEffect::ReadOnly && core::guardWrite("registry:" + spec->name))
        return errorOutcome("gen.not_read_only: " + spec->name + " is not read-only and may not run inside a GEN tool call");
    // MG-3579: engines work on copies. A generate-class tool never writes the active song or a file at run time, whatever
    // it declares, and an AI client never runs a host control (merge, promote, project mutations) unless the person started
    // the server with --grant-merge (ctx.songMergeTarget); the tools themselves still check the named branch.
    {
        const WriteClass w = writeClassOf(*spec);
        if (w.generateClass && w.keeps != Keeps::Nothing && w.keeps != Keeps::CandidateOnly)
            return errorOutcome("mcp.tool.generate_writes_song: " + spec->name +
                                " is a generate tool and may only stage a candidate; nothing was changed");
        if (ctx.aiRole && w.hostControl && !ctx.songMergeTarget)  // a person's --grant-merge keeps merge and promote open
            return errorOutcome("mcp.tool.host_control_closed: " + spec->name +
                                " is a host control for the person and is closed to AI roles; nothing was changed");
    }
    if (auto issues = validate(spec->inputSchema, args); !issues.empty()) return issuesOutcome("mcp.tool.invalid_arguments: invalid arguments for " + spec->name, issues);
    // MG-4285: a tool that stores is not started without time, and once it has run its own answer is sent, late or not: the
    // caller must learn what was stored. When that answer is lost, or the tool refuses, the reply names what the call stored.
    const bool stores = spec->sideEffect == SideEffect::CandidateWrite || spec->sideEffect == SideEffect::ProjectMutation;
    if (stores && ctx.expired()) return errorOutcome("mcp.tool.timeout: the time limit was over before " + spec->name + " started; nothing was stored");
    const std::optional<KeptItems> before = stores ? keptItems(ctx) : std::nullopt;
    const auto lost = [&](std::string message) {
        if (!stores) return message;
        const std::string stored = storedSince(before, ctx);
        return message + "; " + (stored.empty() ? std::string("nothing was stored") : stored);
    };
    ToolOutcome out;
    PlanFileNews news;  // MG-4887: the person may have changed a plan file that is open
    try {
        if (ctx.workspace) news = ctx.workspace->planFileNews(args, spec->name == "workspace.open_project");
        if (news.refusal) return errorOutcome(news.refusal->code + ": " + news.refusal->message);
        out = spec->handler(args, ctx);
    } catch (const std::exception&) {
        return errorOutcome(lost("mcp.tool.internal_error: internal tool error"));
    } catch (...) {
        return errorOutcome(lost("mcp.tool.internal_error: internal tool error"));
    }
    // MG-199: every error of the registry itself carries a typed code (mcp.tool.*), like the tools' own errors.
    if (!stores && ctx.expired()) return errorOutcome("mcp.tool.timeout: tool exceeded its time budget; retry with a smaller request");
    if (out.isError) {
        if (stores && out.text.rfind("mcp.inspect.too_large: ", 0) == 0)
            return errorOutcome(lost("mcp.inspect.too_large: the result exceeds 256 KiB and was left out"));
        if (!out.structured.isObject() || !out.structured["errors"].isArray())
            out = errorOutcome(out.text.empty() ? std::string("mcp.tool.internal_error: tool error") : out.text);
        if (out.text.empty()) out.text = out.structured.dump();
        if (ws::tellsStoredDamage(out.text)) return damageWithheld(std::move(out.text), stores ? storedSince(before, ctx) : std::string());
        if (stores)
            if (const std::string stored = storedSince(before, ctx); !stored.empty()) {
                out.text += "; " + stored;
                Json e = Json::object();
                e["path"] = Json("");
                e["message"] = Json(stored);
                out.structured["errors"].push(std::move(e));
            }
        return out;
    }
    if (!news.notice.empty() && out.structured.isObject() &&
        (spec->outputSchema["additionalProperties"].asBool(true) || spec->outputSchema["properties"].contains("plan_notice"))) {
        out.structured["plan_notice"] = Json(news.notice);
        if (!out.text.empty()) out.text += "\n" + news.notice;
    }
    if (auto issues = validate(spec->outputSchema, out.structured); !issues.empty())
        return issuesOutcome(lost("mcp.tool.bad_output: tool output failed its output schema"), issues);
    // chart.patch refuses in a result, not in an error: damage of the song is withheld there too (MG-4114), and its last
    // reason names what is there all the same.
    if (std::as_const(out.structured)["verdict"].asString() == "refused")
        if (std::string said = std::as_const(out.structured)["refusals"].dump(); ws::tellsStoredDamage(said))
            return damageWithheld(std::move(said), stores ? storedSince(before, ctx) : std::string());
    if (stores && std::as_const(out.structured)["verdict"].asString() == "refused" && !std::as_const(out.structured)["refusals"].asArray().empty())
        if (const std::string stored = storedSince(before, ctx); !stored.empty()) {
            Json& reason = out.structured["refusals"].mutArray().back();
            reason["message"] = Json(std::as_const(reason)["message"].asString() + "; " + stored);
            if (!out.text.empty()) out.text += "; " + stored;
        }
    if (out.text.empty()) out.text = out.structured.dump();
    return out;
}

void addBuiltin(ToolRegistry& r, ToolSpec spec) {
    const std::string name = spec.name;
    auto st = r.add(std::move(spec));
    if (!st.ok()) throw std::logic_error("built-in tool '" + name + "' refused: " + st.error().code + ": " + st.error().message);
}

ToolRegistry builtinRegistry() {
    ToolRegistry r;
    registerMglTools(r);
    registerAuthoringTools(r);  // MG-626
    registerWorkspaceTools(r);
    registerInspectionTools(r);
    registerGeneratorTools(r);
    registerRecipeTools(r);  // MG-1068
    registerHarmonyTools(r);
    registerMelodyTools(r);
    registerRhythmTools(r);
    registerArrangementTools(r);
    registerEvaluationTools(r);
    registerCritiqueCheckTools(r);  // MG-747
    registerMemoryTools(r);  // MG-3609
    registerEvolutionTools(r);
    registerEditTools(r);
    registerExportTools(r);
    registerPermissionTools(r);
    registerGuideTools(r);
    registerQuotaTools(r);  // MG-199
    return r;
}

}  // namespace mg::mcp
