// MG-697 (R6-070): batch and script mode of the studio command family.
//   studio run --script FILE --transcript FILE [--atomic] [--continue-on-error] [--branch TARGET]
//   studio replay --transcript FILE
// A script is JSON lines, one mg.studio.cli/1 request envelope per line. Every line runs through executeRequest (the
// same parameter check, base-revision check and handler as `studio <command>`). `--atomic` runs the lines on a new draft
// branch and, only when every line succeeded, appends ONE version to the target whose content equals the draft head
// (ws::restoreVersion on the person's DocumentBridge, the R6-068 restore path) after checking the target head is still
// the one read at the start; otherwise the target is untouched and the draft is kept. The transcript (header with the
// build identity, one record per line, summary) is written like every studio output. Replay re-executes a transcript's
// requests from the recorded start and reports per-line identity; with --require-build (MG-2669) it is refused unless
// the running build recorded the transcript. Contract:
// specs/697-mg-697-batch-and-script-mode-with-transactional-executi/contracts/studio-script.md. Qt-free, offline.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/revision_restore.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace mg::studio {

using namespace mg::ws;

namespace {

constexpr const char* kTranscriptSchema = "mg.studio.script.transcript/1";
constexpr std::size_t kMaxScriptBytes = 4u * 1024u * 1024u;
constexpr std::size_t kMaxScriptLines = 10000;

std::function<void(std::string_view, int)>& probe() {
    static std::function<void(std::string_view, int)> p;
    return p;
}

void callProbe(std::string_view point, int line) {
    if (probe()) probe()(point, line);
}

Result<Json> fail(std::string code, std::string message) { return Result<Json>::fail(std::move(code), std::move(message)); }

std::string hashOf(const Json& j) { return sha256Hex(j.dump()); }

Result<std::string> readFileText(const std::string& path, std::size_t limit, const char* what) {
    auto t = readText(path, limit + 1);
    if (!t.ok()) return Result<std::string>::fail("studio.io.input", std::string("cannot read the ") + what + ": " + t.error().message);
    if (t.value().size() > limit)
        return Result<std::string>::fail("studio.usage.script_size", std::string("the ") + what + " is larger than 4 MiB; nothing was executed");
    return t.value();
}

// Splits JSON lines; a trailing newline is allowed, a blank line is not.
Result<std::vector<Json>> parseLines(const std::string& text, const char* what) {
    using R = Result<std::vector<Json>>;
    std::vector<Json> out;
    std::size_t start = 0, lineNo = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++lineNo;
        start = end + 1;
        if (out.size() >= kMaxScriptLines)
            return R::fail("studio.usage.script_size", std::string("the ") + what + " has more than 10000 lines; nothing was executed");
        if (line.find_first_not_of(" \t") == std::string::npos)
            return R::fail("studio.parse.script", std::string("line ") + std::to_string(lineNo) + " of the " + what + " is blank; nothing was executed");
        auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject())
            return R::fail("studio.parse.script", std::string("line ") + std::to_string(lineNo) + " of the " + what +
                                                      " is not a JSON object (comments are not allowed); nothing was executed");
        out.push_back(j.value());
    }
    if (out.empty()) return R::fail("studio.parse.script", std::string("the ") + what + " has no line; nothing was executed");
    return out;
}

// ---------------- $ref ----------------
bool isRef(const Json& v) { return v.isObject() && v.size() == 1 && v.contains("$ref"); }

Result<Json> lookup(const Json& root, const std::string& path) {
    const Json* cur = &root;
    std::size_t pos = 0;
    while (pos <= path.size()) {
        std::size_t dot = path.find('.', pos);
        if (dot == std::string::npos) dot = path.size();
        const std::string key = path.substr(pos, dot - pos);
        if (key.empty()) return fail("studio.usage.script_ref", "the reference path '" + path + "' has an empty key");
        if (cur->isArray()) {
            bool digits = key.find_first_not_of("0123456789") == std::string::npos && key.size() <= 9;
            if (!digits) return fail("studio.usage.script_ref", "'" + key + "' is not an array index in the reference path '" + path + "'");
            const std::size_t i = static_cast<std::size_t>(std::stoul(key));
            if (i >= cur->size()) return fail("studio.usage.script_ref", "index " + key + " is outside the array in '" + path + "'");
            cur = &cur->asArray()[i];
        } else if (cur->isObject() && cur->contains(key)) {
            cur = &(*cur)[key];
        } else {
            return fail("studio.usage.script_ref", "the reference path '" + path + "' does not exist in that line's response");
        }
        pos = dot + 1;
    }
    return *cur;
}

// envelopes[i] is line i+1's response when it succeeded, nullopt when it failed.
Result<Json> resolve(const Json& v, const std::vector<std::optional<Json>>& envelopes, std::size_t current) {
    if (isRef(v)) {
        if (!v["$ref"].isString()) return fail("studio.usage.script_ref", "a $ref must be a string like \"3.result.revision\"");
        const std::string ref = v["$ref"].asString();
        const std::size_t dot = ref.find('.');
        const std::string num = ref.substr(0, dot);
        if (num.empty() || num.size() > 9 || num.find_first_not_of("0123456789") != std::string::npos || dot == std::string::npos)
            return fail("studio.usage.script_ref", "the reference '" + ref + "' must be LINE.path with LINE a line number from 1");
        const std::size_t n = static_cast<std::size_t>(std::stoul(num));
        if (n == 0 || n >= current)
            return fail("studio.usage.script_ref", "the reference '" + ref + "' must name an earlier line (1.." + std::to_string(current - 1) + ")");
        if (n > envelopes.size() || !envelopes[n - 1])
            return fail("studio.usage.script_ref", "the reference '" + ref + "' names line " + num + ", which failed");
        return lookup(*envelopes[n - 1], ref.substr(dot + 1));
    }
    if (v.isObject()) {
        Json o = Json::object();
        for (const auto& [k, x] : v.asObject()) {
            auto r = resolve(x, envelopes, current);
            if (!r.ok()) return r;
            o[k] = std::move(r).take();
        }
        return o;
    }
    if (v.isArray()) {
        Json a = Json::array();
        for (const auto& x : v.asArray()) {
            auto r = resolve(x, envelopes, current);
            if (!r.ok()) return r;
            a.push(std::move(r).take());
        }
        return a;
    }
    return v;
}

Json providerLabels(const Json& result) {
    Json out = Json::array();
    const Json& p = result["provider"];
    if (p.isString()) out.push(p.asString());
    if (p.isObject() && p["label"].isString()) out.push(p["label"].asString());
    return out;
}

bool schemaHasBranch(const CommandRow& row) { return row.catalog.params["properties"].contains("branch"); }

// Pre-checks of every line before any line runs (FR-002).
Status preflight(const Registry& registry, const std::vector<Json>& lines) {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const Json& l = lines[i];
        const std::string at = "line " + std::to_string(i + 1);
        if (!l["command"].isString()) return Status::fail("studio.parse.script", at + " has no string 'command'; nothing was executed");
        const std::string cmd = l["command"].asString();
        if (cmd == "run" || cmd == "replay") return Status::fail("studio.usage.nested_script", at + " names '" + cmd + "': scripts cannot be nested; nothing was executed");
        const CommandRow* row = registry.find(cmd);
        if (!row) return Status::fail("studio.usage.unknown_command", at + ": unknown studio command '" + cmd + "'; nothing was executed");
        if (row->catalog.needsConsent || row->catalog.needsBudget) {
            const std::string prov = l["params"]["provider"].asString();
            if (prov != "mock" && prov != "replay")
                return Status::fail("studio.consent.script_provider", at + " ('" + cmd + "') may contact a provider; a script allows only the mock and "
                                                                       "replay providers, checked before the first line; nothing was executed");
        }
    }
    return okStatus();
}

struct ScriptRun {
    std::vector<Json> records;
    std::vector<std::optional<Json>> envelopes;
    int ok = 0, failed = 0;
    std::optional<int> firstFailed;
    std::optional<Error> firstError;
    std::string draft;
    std::optional<Json> commit;
    std::optional<Error> commitError;
    std::string outcome;
    // MG-4811: what stays in the song.
    int changedLines = 0;                        // lines after which a branch other than the draft had another newest version
    std::map<std::string, std::string> changed;  // those branches, each with its newest version
    bool versionsKnown = true;                   // false: the versions could not be read, so nothing is claimed
};

using Heads = std::map<std::string, std::string>;  // branch name -> newest version

std::optional<Heads> headsOf(WorkspaceService& svc) {
    auto branches = svc.branches();
    if (!branches.ok()) return std::nullopt;
    Heads out;
    for (const auto& b : branches.value()) out[b.name] = b.head ? b.head->str() : std::string();
    return out;
}

// MG-4811: compares the newest versions right before and right after a line, so a save by another program between two lines
// isn't taken for the script's own.
void noteChanges(ScriptRun& run, const std::optional<Heads>& before, WorkspaceService& svc) {
    const auto after = headsOf(svc);
    if (!before || !after) {
        run.versionsKnown = false;
        return;
    }
    bool changed = false;
    for (const auto& [name, head] : *after) {
        const auto old = before->find(name);
        if (name == run.draft || (old != before->end() && old->second == head)) continue;
        run.changed[name] = head;
        changed = true;
    }
    if (changed) ++run.changedLines;
}

// MG-4811: after the last line: the versions that are named are the newest now, whoever saved them.
void renewChanges(ScriptRun& run, WorkspaceService& svc) {
    if (run.changed.empty()) return;
    const auto now = headsOf(svc);
    if (!now) return;
    for (auto& [name, head] : run.changed)
        if (const auto at = now->find(name); at != now->end()) head = at->second;
}

std::string changesText(const ScriptRun& run) {
    std::string out;
    for (const auto& [name, head] : run.changed) out += (out.empty() ? "" : ", ") + name + " is now " + head;
    return out;
}

bool onCopy(const Invocation& inv) { return inv.dryRun || !inv.inputPath.empty(); }

// MG-4811: added to the error of a refused line or commit (contracts/texts.md).
std::string keptNote(const Invocation& inv, const ScriptRun& run, const std::string& target) {
    if (onCopy(inv))  // the copy is thrown away, and the draft with it
        return run.changed.empty() && run.draft.empty() && run.versionsKnown ? "" : "; the script ran on a copy; nothing was kept, and the song itself was not changed";
    const std::string draft = run.draft.empty() ? "" : "; the draft '" + run.draft + "' was kept";
    if (!run.versionsKnown) return "; look at the song before you run the script again: it may have changed" + draft;
    if (!run.changed.empty()) {
        const bool one = run.changedLines == 1;
        return "; " + std::to_string(run.changedLines) + (one ? " line changed the song and was kept (" : " lines changed the song and were kept (") +
               changesText(run) + "); running the script again applies " + (one ? "it" : "them") + " again" + draft;
    }
    return draft.empty() ? "" : "; the script did not change '" + target + "'" + draft;
}

// MG-4811: what is true about the song when the transcript could not be written (contracts/texts.md).
std::string missingTranscriptText(const Invocation& inv, const ScriptRun& run, const std::string& target, const std::string& file, const std::string& cause) {
    const std::string missing = "the transcript " + file + " was not written (" + cause + ")";
    if (onCopy(inv)) return "the script ran on a copy; nothing was kept, and the song itself was not changed; " + missing;
    if (!run.changed.empty())
        return "the song was changed (" + changesText(run) + "); only " + missing + "; do not run the script again: its edits would be applied twice";
    if (!run.versionsKnown) return "the lines ran; look at the song before you run the script again; " + missing;
    if (!run.draft.empty()) return "the script did not change '" + target + "'; the draft '" + run.draft + "' was kept; " + missing;
    return "no line changed the song; " + missing;
}

std::string uniqueDraftName(WorkspaceService& svc, const std::string& base) {
    std::set<std::string> names;
    if (auto bs = svc.branches(); bs.ok())
        for (const auto& b : bs.value()) names.insert(b.name);
    if (!names.count(base)) return base;
    for (int n = 2;; ++n)
        if (!names.count(base + "-" + std::to_string(n))) return base + "-" + std::to_string(n);
}

// Runs the lines (atomic or per line). `start` is the target head read before any line.
Result<ScriptRun> execute(Invocation& inv, const std::vector<Json>& lines, bool atomic, bool continueOnError, const std::string& target,
                          const Snapshot& start, const std::string& scriptSha) {
    const Registry& registry = inv.registry ? *inv.registry : builtinRegistry();
    ScriptRun run;
    if (atomic) {
        run.draft = uniqueDraftName(inv.service, "script-" + scriptSha.substr(0, 12));
        auto created = inv.service.createBranch(run.draft, BranchKind::Draft, start.revision.id.str(), Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
        if (!created.ok()) return Result<ScriptRun>(created.error());
    }
    RequestOptions opt;
    opt.dryRun = inv.dryRun;
    opt.allowLockOverride = inv.allowLockOverride;
    opt.projectDir = inv.projectDir;
    opt.seed = inv.seed;
    opt.clock = inv.clock;
    opt.inputPath = inv.inputPath;
    opt.registry = &registry;
    opt.alsoReads = inv.alsoReads;  // MG-4917: no line replaces the script or the transcript that is being run
    for (const char* k : {"script", "transcript"})
        if (inv.params[k].isString()) opt.alsoReads.push_back(inv.params[k].asString());
    opt.store = inv.store;  // MG-767: store-backed lines (studio auto) use the same project
    opt.ids = inv.ids;
    opt.now = inv.now;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::size_t lineNo = i + 1;
        const Json& line = lines[i];
        Json record = Json::object();
        record["kind"] = "line";
        record["line"] = Json(static_cast<std::uint64_t>(lineNo));
        record["command"] = line["command"];
        record["request"] = line;
        Executed ex;
        const std::optional<Heads> before = headsOf(inv.service);  // MG-4811
        auto resolved = resolve(line, run.envelopes, lineNo);
        Json request;
        std::optional<Error> early;
        if (!resolved.ok()) {
            early = resolved.error();
        } else {
            request = std::move(resolved).take();
            if (atomic) {
                const CommandRow* row = registry.find(request["command"].asString());
                if (row && schemaHasBranch(*row)) {
                    Json params = request.contains("params") ? request["params"] : Json::object();
                    const Json& b = params["branch"];
                    if (b.isString() && b.asString() != target && b.asString() != run.draft)
                        early = Error{"studio.usage.script_branch", "line " + std::to_string(lineNo) + " names branch '" + b.asString() +
                                                                        "'; an atomic script works only on its target '" + target + "'"};
                    params["branch"] = run.draft;
                    request["params"] = params;
                }
            }
        }
        if (early) {
            Json env = Json::object();
            env["schema"] = kEnvelopeSchema;
            env["command"] = line["command"];
            env["ok"] = false;
            Json e = Json::object();
            e["code"] = early->code;
            e["message"] = early->message;
            env["error"] = e;
            env["revision"] = Json();
            env["content_hash"] = Json();
            env["warnings"] = Json::array();
            env["dry_run"] = inv.dryRun;
            ex.envelope = env;
            ex.exit = exitCodeFor(early->code);
            request = line;
        } else {
            ex = executeRequest(registry, inv.service, request, opt);
            // MG-4363: a reply the line received and neither showed nor kept goes on into this command's own result, named
            // by its line (the runner fills received and received_earlier); the transcript keeps only result_sha256.
            if (inv.arrived)
                for (ArrivedReply r : ex.received) {
                    r.line = static_cast<int>(lineNo);
                    r.inResult = false;
                    inv.arrived->replies.push_back(std::move(r));
                }
        }
        noteChanges(run, before, inv.service);  // also after a refused line
        const bool ok = ex.exit == kExitOk;
        record["request_sha256"] = hashOf(request);
        record["exit"] = Json(static_cast<std::int64_t>(ex.exit));
        record["error_code"] = ok ? Json("") : ex.envelope["error"]["code"];
        record["result_sha256"] = hashOf(ex.envelope["result"]);
        record["branch"] = request["params"]["branch"].isString() ? request["params"]["branch"] : Json(atomic ? run.draft : target);
        record["revision"] = ex.envelope["revision"].asString();  // "" when the line ran on no song
        record["content_hash"] = ex.envelope["content_hash"].asString();
        record["providers"] = providerLabels(ex.envelope["result"]);
        run.records.push_back(record);
        run.envelopes.push_back(ok ? std::optional<Json>(ex.envelope) : std::nullopt);
        if (ok) {
            ++run.ok;
        } else {
            ++run.failed;
            if (!run.firstFailed) {
                run.firstFailed = static_cast<int>(lineNo);
                run.firstError = Error{ex.envelope["error"]["code"].asString(), "line " + std::to_string(lineNo) + " (" +
                                                                                   line["command"].asString() + ") failed: " +
                                                                                   ex.envelope["error"]["message"].asString()};
            }
        }
        callProbe("line", static_cast<int>(lineNo));
        if (!ok && !continueOnError) break;
    }
    renewChanges(run, inv.service);
    if (run.failed > 0) {
        run.outcome = "failed";
        return run;
    }
    if (!atomic) {
        run.outcome = "completed";
        return run;
    }
    const auto notCommitted = [&](const Error& e) -> Result<ScriptRun> {
        run.commitError = e;  // what stays is added by keptNote
        run.outcome = "failed";
        return run;
    };
    auto draftHead = inv.service.snapshot(run.draft);
    if (!draftHead.ok()) return notCommitted(draftHead.error());
    if (draftHead->revision.envelopeHash == start.revision.envelopeHash) {
        run.outcome = "unchanged";
        return run;
    }
    callProbe("commit", 0);
    auto bridge = DocumentBridge::attach(inv.service, target);  // MG-4929: stored on the version that is compared here
    if (!bridge.ok()) return notCommitted(bridge.error());
    if (bridge->head().revision.id.str() != start.revision.id.str()) {
        run.commitError = Error{"ws.service.stale", "the target branch '" + target + "' moved since the script started (head " +
                                                        bridge->head().revision.id.str() + "); nothing was committed"};
        run.outcome = "failed";
        return run;
    }
    callProbe("store", 0);
    auto committed = restoreVersion(bridge.value(), draftHead->revision.id.str(), "script " + scriptSha.substr(0, 12) + " (studio run --atomic)");
    if (!committed.ok()) return notCommitted(committed.error());
    run.changed[target] = committed->revision.str();
    auto snap = inv.service.snapshotAt(committed->revision.str());
    Json c = Json::object();
    c["revision"] = committed->revision.str();
    c["content_hash"] = snap.ok() ? snap->revision.envelopeHash : std::string();  // the commit stands, also when it can't be read now
    run.commit = c;
    run.outcome = "committed";
    return run;
}

Json headerJson(const Invocation& inv, const std::string& scriptSha, std::size_t lines, bool atomic, bool continueOnError,
                const std::string& target, const Snapshot& start) {
    Json h = Json::object();
    h["kind"] = "header";
    h["schema"] = kTranscriptSchema;
    h["build"] = thisBuild().toJson();
    h["binary_sha256"] = executableSha256();  // information only; "" when unreadable
    h["script_sha256"] = scriptSha;
    h["lines"] = Json(static_cast<std::uint64_t>(lines));
    h["atomic"] = atomic;
    h["continue_on_error"] = continueOnError;
    h["target_branch"] = target;
    Json s = Json::object();
    std::string inputSha;  // "" with --project
    if (!inv.inputPath.empty()) {
        auto bytes = readText(inv.inputPath, 64u * 1024u * 1024u);
        if (bytes.ok()) inputSha = sha256Hex(bytes.value());
    }
    s["input_sha256"] = inputSha;
    s["branch"] = target;
    s["revision"] = start.revision.id.str();
    s["content_hash"] = start.revision.envelopeHash;
    h["start"] = s;
    h["seed"] = inv.seed ? std::to_string(*inv.seed) : std::string();  // "" = not given (then not replayable)
    h["clock"] = inv.clock ? *inv.clock : std::string();
    h["dry_run"] = inv.dryRun;
    return h;
}

Json summaryJson(const ScriptRun& r, std::size_t lines) {
    Json s = Json::object();
    s["kind"] = "summary";
    s["outcome"] = r.outcome;
    s["lines"] = Json(static_cast<std::uint64_t>(lines));
    s["executed"] = Json(static_cast<std::uint64_t>(r.records.size()));
    s["ok"] = Json(static_cast<std::int64_t>(r.ok));
    s["failed"] = Json(static_cast<std::int64_t>(r.failed));
    // Transcript values are never null (0 / "" = none), so the schema stays strict.
    s["first_failed"] = Json(static_cast<std::int64_t>(r.firstFailed.value_or(0)));
    s["draft"] = r.draft;
    s["commit_revision"] = r.commit ? (*r.commit)["revision"].asString() : std::string();
    s["commit_content_hash"] = r.commit ? (*r.commit)["content_hash"].asString() : std::string();
    s["commit_error"] = r.commitError ? r.commitError->code : std::string();
    return s;
}

// ---------------- studio run ----------------
Result<Json> cmdRun(Invocation& inv) {
    const std::string scriptPath = inv.params["script"].asString();
    const std::string transcriptPath = inv.params["transcript"].asString();
    if (scriptPath.empty() || transcriptPath.empty())
        return fail("studio.usage.script", "give --script FILE and --transcript FILE; nothing was executed");
    const bool atomic = inv.params["atomic"].asBool(false);
    const bool continueOnError = inv.params["continue_on_error"].asBool(false);
    auto text = readFileText(scriptPath, kMaxScriptBytes, "script");
    if (!text.ok()) return Result<Json>(text.error());
    auto lines = parseLines(text.value(), "script");
    if (!lines.ok()) return Result<Json>(lines.error());
    const Registry& registry = inv.registry ? *inv.registry : builtinRegistry();
    if (auto s = preflight(registry, lines.value()); !s.ok()) return Result<Json>(s.error());
    // The transcript's place is tried before any line (FR-009; MG-4811: also whether an existing file can be replaced).
    if (auto place = inv.checkOutputPlace(transcriptPath, true); !place.ok()) return Result<Json>(place.error());
    const std::string target = inv.branch();
    auto start = inv.service.snapshot(target);
    if (!start.ok()) return Result<Json>(start.error());
    const std::string scriptSha = sha256Hex(text.value());
    auto ran = execute(inv, lines.value(), atomic, continueOnError, target, start.value(), scriptSha);
    if (!ran.ok()) return Result<Json>(ran.error());
    const ScriptRun& r = ran.value();

    std::string bytes = headerJson(inv, scriptSha, lines->size(), atomic, continueOnError, target, start.value()).dump() + "\n";
    for (const auto& rec : r.records) bytes += rec.dump() + "\n";
    bytes += summaryJson(r, lines->size()).dump() + "\n";
    OutputSave save;
    auto written = inv.writeOutput(transcriptPath, bytes, "jsonl", &save);
    std::optional<Error> refused = r.firstError ? r.firstError : r.commitError;
    Json transcript;
    if (written.ok()) {
        transcript = written.value();
        if (refused) refused->message += keptNote(inv, r, target);
    } else {  // MG-4811: the lines ran; the error says what stays, and the result comes with it
        transcript = Json::object();
        transcript["format"] = "jsonl";
        transcript["bytes"] = Json(static_cast<std::uint64_t>(bytes.size()));
        transcript["sha256"] = sha256Hex(bytes);
        transcript["written"] = false;
        const std::string what = missingTranscriptText(inv, r, target, transcriptPath, save.cause ? save.cause->message : written.error().message);
        refused = Error{written.error().code, (refused ? refused->message + "; " : std::string()) + what};
    }

    Json out = Json::object();
    out["outcome"] = r.outcome;
    out["lines"] = Json(static_cast<std::uint64_t>(lines->size()));
    out["executed"] = Json(static_cast<std::uint64_t>(r.records.size()));
    out["ok"] = Json(static_cast<std::int64_t>(r.ok));
    out["failed"] = Json(static_cast<std::int64_t>(r.failed));
    out["first_failed"] = r.firstFailed ? Json(static_cast<std::int64_t>(*r.firstFailed)) : Json();
    out["target_branch"] = target;
    out["atomic"] = atomic;
    out["draft"] = r.draft.empty() ? Json() : Json(r.draft);
    out["commit"] = r.commit ? *r.commit : Json();
    out["script_sha256"] = scriptSha;
    out["transcript"] = transcript;
    if (refused) {
        inv.errorResult = out;
        return Result<Json>(*refused);
    }
    return out;
}

// ---------------- studio replay ----------------
Result<Json> cmdReplay(Invocation& inv) {
    const std::string transcriptPath = inv.params["transcript"].asString();
    if (transcriptPath.empty()) return fail("studio.usage.transcript", "give --transcript FILE");
    if (!inv.projectDir.empty() && !inv.dryRun)
        return fail("studio.usage.replay_project", "replay never changes a project: with --project add --dry-run (it runs on a scratch copy)");
    auto text = readFileText(transcriptPath, 64u * 1024u * 1024u, "transcript");
    if (!text.ok()) return Result<Json>(text.error());
    auto recs = parseLines(text.value(), "transcript");
    if (!recs.ok()) return fail("studio.parse.transcript", recs.error().message);
    const Json& header = recs.value().front();
    if (header["kind"].asString() != "header" || header["schema"].asString() != kTranscriptSchema)
        return fail("studio.parse.transcript", std::string("the first transcript line must be a header of schema ") + kTranscriptSchema);
    std::vector<Json> lines, recorded;
    for (std::size_t i = 1; i < recs->size(); ++i) {
        const Json& r = recs.value()[i];
        if (r["kind"].asString() == "line") {
            if (!r["request"].isObject()) return fail("studio.parse.transcript", "a line record has no request object");
            lines.push_back(r["request"]);
            recorded.push_back(r);
        }
    }
    if (lines.empty()) return fail("studio.parse.transcript", "the transcript has no line record");
    // MG-2669: --require-build pins the comparison to the build that recorded the transcript; refused before any line.
    if (inv.params["require_build"].asBool() && !(header["build"] == thisBuild().toJson())) {
        const Json& rec = header["build"]["compiler"];
        return fail("studio.replay.build", "the transcript was recorded by another build (recorded compiler " +
                                               (rec.isString() ? rec.asString() : std::string("none")) + ", this build " +
                                               thisBuild().toJson()["compiler"].asString() + "); nothing was replayed");
    }
    if (header["seed"].asString().empty() || header["clock"].asString().empty())
        return fail("studio.usage.replay_pins", "the transcript was recorded without --seed and --clock, so it cannot be replayed identically");
    const std::string seedText = inv.seed ? std::to_string(*inv.seed) : std::string();
    if (seedText != header["seed"].asString() || !inv.clock || *inv.clock != header["clock"].asString())
        return fail("studio.usage.replay_pins", "replay needs the recorded pins: --seed " + header["seed"].asString() + " --clock " + header["clock"].asString());
    const std::string target = header["target_branch"].isString() ? header["target_branch"].asString() : inv.branch();
    auto start = inv.service.snapshot(target);
    if (!start.ok()) return Result<Json>(start.error());
    if (start->revision.envelopeHash != header["start"]["content_hash"].asString())
        return fail("studio.replay.start", "the song does not start where the transcript started (content hash " + start->revision.envelopeHash +
                                               ", recorded " + header["start"]["content_hash"].asString() + "); nothing was replayed");
    const Registry& registry = inv.registry ? *inv.registry : builtinRegistry();
    if (auto s = preflight(registry, lines); !s.ok()) return Result<Json>(s.error());
    auto ran = execute(inv, lines, header["atomic"].asBool(false), header["continue_on_error"].asBool(false), target, start.value(),
                       header["script_sha256"].asString());
    if (!ran.ok()) return Result<Json>(ran.error());
    const ScriptRun& r = ran.value();
    Json differing = Json::array();
    std::size_t identical = 0;
    for (std::size_t i = 0; i < recorded.size(); ++i) {
        Json fields = Json::array();
        if (i >= r.records.size()) {
            fields.push("missing");
        } else {
            for (const char* f : {"exit", "result_sha256", "content_hash"})
                if (!(recorded[i][f] == r.records[i][f])) fields.push(f);
        }
        if (fields.size() == 0) {
            ++identical;
        } else {
            Json d = Json::object();
            d["line"] = recorded[i]["line"];
            d["fields"] = fields;
            differing.push(d);
        }
    }
    if (r.records.size() > recorded.size()) {
        Json d = Json::object();
        d["line"] = Json(static_cast<std::uint64_t>(recorded.size() + 1));
        Json f = Json::array();
        f.push("extra");
        d["fields"] = f;
        differing.push(d);
    }
    const bool buildMatch = header["build"] == thisBuild().toJson();
    if (!buildMatch) inv.warnings.push_back("the transcript was recorded by another build; identity is reported, not assumed");
    Json out = Json::object();
    out["outcome"] = differing.size() == 0 ? "identical" : "differs";
    out["lines"] = Json(static_cast<std::uint64_t>(recorded.size()));
    out["identical"] = Json(static_cast<std::uint64_t>(identical));
    out["identity_rate"] = recorded.empty() ? 0.0 : static_cast<double>(identical) / static_cast<double>(recorded.size());
    out["differing"] = differing;
    out["build_match"] = buildMatch;
    out["replay_outcome"] = r.outcome;
    return out;
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

// The binary's own bytes (information only; never compared).
std::string executableSha256() {
#ifdef _WIN32
    wchar_t buf[32768];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    if (n == 0 || n >= sizeof(buf) / sizeof(buf[0])) return std::string();
    std::ifstream f(std::filesystem::path(std::wstring(buf, n)), std::ios::binary);
    if (!f) return std::string();
    std::ostringstream ss;
    ss << f.rdbuf();
    return sha256Hex(ss.str());
#elif defined(__linux__)
    // MG-991: /proc/self/exe opens the running image itself.
    std::ifstream f("/proc/self/exe", std::ios::binary);
    if (!f) return std::string();
    std::ostringstream ss;
    ss << f.rdbuf();
    return sha256Hex(ss.str());
#elif defined(__APPLE__)
    // MAC-RUN-005: dyld's path of the running image.
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string image(size, '\0');
    if (size == 0 || _NSGetExecutablePath(image.data(), &size) != 0) return std::string();
    std::ifstream f(std::filesystem::path(image.c_str()), std::ios::binary);
    if (!f) return std::string();
    std::ostringstream ss;
    ss << f.rdbuf();
    return sha256Hex(ss.str());
#else
    return std::string();
#endif
}


void setScriptProbeForTest(std::function<void(std::string_view point, int line)> p) { probe() = std::move(p); }

void addScriptCommands(Registry& r) {
    {
        CommandRow row{"run",
                       "run a JSON-lines script of studio requests (--script FILE --transcript FILE); --atomic: on a draft branch, one commit to "
                       "--branch only when every line succeeds",
                       [](const Json&) { return true; }, false, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, cmdRun};
        CatalogInfo c;
        c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["script", "transcript"], "properties": {
            "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "target branch, default main"},
            "script": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the script (JSON lines, docs/cli/schema/studio-script.schema.json)"},
            "transcript": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the transcript output file (JSON lines)"},
            "atomic": {"type": "boolean", "description": "all or nothing on the target branch (--atomic)"},
            "continue_on_error": {"type": "boolean", "description": "run the later lines after a failing line (--continue-on-error)"},
            "overwrite": {"type": "boolean", "description": "replace an existing transcript file"}}})js");
        // first_failed, draft and commit are always present but may be null; the bounded subset has no union type, so they
        // are documented in the contract rather than typed here.
        c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "lines", "executed", "ok", "failed", "target_branch",
            "atomic", "script_sha256", "transcript"], "properties": {
            "outcome": {"type": "string", "enum": ["committed", "unchanged", "completed", "failed"]},
            "lines": {"type": "integer", "minimum": 1}, "executed": {"type": "integer", "minimum": 0}, "ok": {"type": "integer", "minimum": 0},
            "failed": {"type": "integer", "minimum": 0}, "target_branch": {"type": "string"}, "atomic": {"type": "boolean"},
            "script_sha256": {"type": "string"},
            "transcript": {"type": "object", "required": ["format", "bytes", "sha256", "written"], "properties": {"format": {"type": "string"},
                "bytes": {"type": "integer", "minimum": 0}, "sha256": {"type": "string"}, "written": {"type": "boolean"}}},
            "received": {"type": "object", "description": "MG-4363: the last provider reply a line received that was neither shown nor kept: text, bytes, sha256, stop_reason, turn, usable and line (the script line); returned here once, never in the transcript (which keeps result_sha256 only)"},
            "received_earlier": {"type": "array", "items": {"type": "object"}, "description": "MG-4363: the replies before it, in order, when there were several"}}})js");
        c.outcomes = {"committed", "unchanged", "completed", "failed"};
        c.sideEffect = "write";
        c.baseRevision = "none";
        c.examples = {{{"studio", "run", "--script", "{outdir}/missing.jsonl", "--transcript", "{outdir}/t.jsonl", "--atomic", "--input", "{song}", "--json"},
                       3, "a missing script file is an I/O error (studio.io.input); nothing runs"}};
        row.catalog = std::move(c);
        r.add(std::move(row));
    }
    {
        CommandRow row{"replay",
                       "re-execute a script transcript (--transcript FILE) from its recorded start with its recorded --seed and --clock and report "
                       "per-line identity (exit code, result hash, content hash); writes nothing",
                       nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdReplay};
        CatalogInfo c;
        c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["transcript"], "properties": {
            "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: the target branch is the recorded one"},
            "require_build": {"type": "boolean", "description": "MG-2669: refuse (studio.replay.build) unless the running build is the one that recorded the transcript"},
            "transcript": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a transcript written by studio run"}}})js");
        c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "lines", "identical", "identity_rate", "differing", "build_match"], "properties": {
            "outcome": {"type": "string", "enum": ["identical", "differs"]}, "lines": {"type": "integer", "minimum": 1},
            "identical": {"type": "integer", "minimum": 0}, "identity_rate": {"type": "number", "minimum": 0, "maximum": 1},
            "differing": {"type": "array", "items": {"type": "object", "required": ["line", "fields"], "properties": {"line": {"type": "integer"},
                "fields": {"type": "array", "items": {"type": "string"}}}}},
            "build_match": {"type": "boolean"}, "replay_outcome": {"type": "string"},
            "received": {"type": "object", "description": "MG-4363: as in studio run: a reply a replayed line received and that was neither shown nor kept"},
            "received_earlier": {"type": "array", "items": {"type": "object"}, "description": "MG-4363: the replies before it, when there were several"}}})js");
        c.outcomes = {"identical", "differs"};
        c.sideEffect = "read";
        c.baseRevision = "none";
        c.examples = {{{"studio", "replay", "--transcript", "{outdir}/missing.jsonl", "--input", "{song}", "--json"}, 3,
                       "a missing transcript is an I/O error (studio.io.input)"},
                      {{"studio", "replay", "--transcript", "{outdir}/missing.jsonl", "--require-build", "--input", "{song}", "--json"}, 3,
                       "MG-2669: with --require-build a missing transcript is still an I/O error; another build is refused (studio.replay.build, 7)"}};
        row.catalog = std::move(c);
        r.add(std::move(row));
    }
}

}  // namespace mg::studio
