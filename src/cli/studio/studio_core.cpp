// Studio command family core (MG-662, R6-061): exit-code table, registry, envelope and run(). See studio_core.h.
// Qt-free and network-free: links only mg_core and mg_mcp.
#include "studio_core.h"
#include "studio_request_read.h"

#include "studio_catalog.h"
#include "../option_table.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <istream>
#include <iterator>
#include <map>
#include <optional>
#include <ostream>
#include <random>
#include <set>
#include <sstream>

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

namespace fs = std::filesystem;
using namespace mg::ws;

// ---------------- exit-code tables ----------------
const std::vector<ExitRow>& exitTable() {
    static const std::vector<ExitRow> rows = {
        {0, "ok", "success; a check that ran reports its verdict in result.outcome"},
        {1, "internal", "internal error (a bug, never a verdict)"},
        {2, "usage", "usage error: unknown command, bad option or parameter"},
        {3, "io", "I/O error: file or folder missing or unreadable, store not openable"},
        {4, "parse", "parse error: request or input document is not valid"},
        {5, "validation", "validation error: content fails a workspace or plan check"},
        {6, "export", "export error: an export or generation produced no usable output"},
        {7, "refused", "refused: stale, locked, in use, read-only, existing target, path too long or no persistent store"},
        {8, "consent_required", "consent required before a provider may be contacted"},
        {9, "budget", "budget limit reached; nothing further was sent"},
        {10, "provider_failure", "provider failure without fallback (no silent switch, no automatic resend)"},
    };
    return rows;
}

const std::vector<ExitRow>& legacyExitTable() {
    static const std::vector<ExitRow> rows = {
        {0, "ok", "success"},
        {2, "usage", "usage error"},
        {3, "io", "I/O error"},
        {4, "parse", "parse error"},
        {5, "validation", "validation error"},
        {6, "export", "generation or export failure"},
    };
    return rows;
}

const std::vector<ExitRow>& workspaceExitTable() {
    static const std::vector<ExitRow> rows = {
        {0, "ok", "success"},
        {2, "usage", "usage error"},
        {3, "io", "I/O error"},
        {4, "parse", "parse error"},
        {5, "validation", "validation error"},
        {6, "export", "export error"},
        {7, "refused", "refused (in use, stale, locked, read-only, busy, existing target)"},
    };
    return rows;
}

bool inExitTable(int code) {
    for (const auto& r : exitTable())
        if (r.code == code) return true;
    return false;
}

const std::vector<ErrorCodeRow>& studioErrorCodes() {
    static const std::vector<ErrorCodeRow> rows = {
        {"studio.internal", kExitInternal},
        {"studio.registry.*", kExitInternal},
        {"range.not_gated", kExitRefused},         // MG-3706/MG-3707: an ungated range profile as an optimisation target
        {"range.agreement_failed", kExitRefused},
        {"range.candidate_not_target", kExitRefused},  // amendment 15: a candidate profile is never a target  // amendment 11: refused again after a failed listening agreement
        {"range.declaration_late", kExitRefused},  // MG-3706
        {"range.genre_ineligible", kExitRefused},  // MG-3706
        {"range.too_few_terms", kExitRefused},     // MG-3706
        {"range.*", kExitValidation},              // MG-3706: statistics_field, declaration, screen_pins, genre_unknown
        {"studio.usage.*", kExitUsage},
        {"studio.io.*", kExitIo},
        {"studio.parse.*", kExitParse},
        {"studio.validation.*", kExitValidation},
        {"studio.toolsafety.*", kExitValidation},  // MG-692: a failed tool-safety check of the shipped tables
        {"studio.export.*", kExitExport},
        {"studio.output.exists", kExitRefused},
        {"studio.output.inside_project", kExitRefused},
        {"studio.host.no_persistent_store", kExitRefused},
        {"studio.replay.start", kExitRefused},  // MG-697: the song does not start where the transcript started
        {"studio.replay.build", kExitRefused},  // MG-2669: --require-build and the transcript was recorded by another build
        {"studio.host.no_key_store", kExitRefused},           // MG-872
        {"studio.keys.combined_cap_fixed", kExitRefused},     // MG-872
        {"studio.keys.key_on_command_line", kExitUsage},      // MG-872
        {"studio.role.provider_required", kExitRefused},      // MG-688
        {"studio.role.tool_refused", kExitRefused},           // MG-688
        {"studio.proposals.not_staged", kExitRefused},        // MG-688
        {"studio.critique.provider_required", kExitRefused},  // MG-731
        {"studio.critique.no_facts", kExitRefused},           // MG-1196: nothing measurable to critique
        {"studio.critique.plan_too_long", kExitRefused},      // MG-4314: the plan is over the limit; refused, never cut
        {"studio.critique.reply_not_json", kExitProvider},    // MG-1196: the reply is written but is not one JSON object
        {"studio.host.no_local_model", kExitRefused},         // MG-1196: this host has no network code
        {"studio.provider.not_loopback", kExitRefused},       // MG-1196: exact code ahead of studio.provider.*
        {"studio.provider.offline", kExitRefused},          // MG-4227: Offline is stored in the studio; nothing was sent
        {"studio.provider.unavailable_in_cli", kExitRefused},  // MG-685: exact code ahead of studio.provider.*
        {"studio.rights.not_imported", kExitRefused},   // MG-1290: a song of the person's own has no rights question
        {"studio.provider.unavailable", kExitRefused},  // MG-1459: the local model is not reachable; nothing was sent
        {"studio.song.plan", kExitValidation},     // MG-696: the reviewed or refused plan does not validate
        {"studio.song.attempts_failed", kExitValidation},  // MG-5330: no attempt of the plan gave a song
        {"studio.song.uncertain", kExitRefused},   // MG-696: an uncertain plan request on resume
        {"studio.song.plan_stored", kExitRefused}, // MG-4416: a paid plan waits, or none with the given ID
        {"studio.song.exists", kExitRefused},      // MG-696: the brief's draft flow exists; add --resume
        {"studio.theory.realisation_unknown", kExitRefused},  // MG-757: --humanize off on a recorded song
        {"studio.report.false", kExitValidation},  // MG-3039, MG-2992, MG-3048: a report that does not match the song is not shown
        {"orch.auto.provider_refused", kExitRefused},  // MG-767: auto group, offline and mock only
        {"orch.auto.limit", kExitRefused},             // MG-767: the run's session is stopped or at a limit
        {"orch.auto.not_started", kExitRefused},       // MG-767
        {"orch.auto.budget_cap", kExitBudget},         // MG-767: budget outside the CLI caps
        {"orch.auto.run_unknown", kExitValidation},    // MG-767: no such autonomous run
        {"orch.auto.loop.*", kExitValidation},         // MG-767: loop option and brief refusals
        {"orch.auto.log.*", kExitValidation},          // MG-767: decision log refusals
        {"orch.session.corrupt", kExitValidation},     // MG-767
        {"orch.session.*", kExitRefused},              // MG-767: closed, paused, not_found, branch, actor
        {"orch.controls.*", kExitRefused},             // MG-767
        {"orch.cancel.*", kExitRefused},               // MG-767
        {"listen.usage", kExitUsage},             // MG-1140
        {"listen.io", kExitIo},                   // MG-1140
        {"listen.validation", kExitValidation},   // MG-1140
        {"listen.pool_mismatch", kExitValidation},
        {"listen.input_hash", kExitValidation},
        {"listen.clipping", kExitValidation},
        {"listen.render_failed", kExitValidation},
        {"listen.sheet", kExitValidation},
        {"listen.*", kExitRefused},  // forbidden_path, key_inside, exists, bin_manifest, renderer_unavailable,
                                     // mixed_renderer, sheet_changed, limitation_changed, packet_id, not_owner_run
        {"capability.*", kExitRefused},  // MG-1155: capability.unsupported|unknown|changed, refused before any send
        {"send.rights_record_failed", kExitConsent},  // MG-4616: the send confirmation could not be saved, nothing sent
        {"studio.consent.*", kExitConsent},
        {"studio.budget.*", kExitBudget},
        {"studio.provider.*", kExitProvider},
    };
    return rows;
}

namespace {
bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
}  // namespace

int exitCodeFor(std::string_view codeView) {
    const std::string code(codeView);
    // Studio family (MG-662).
    if (startsWith(code, "studio.")) {
        if (code == "studio.internal" || startsWith(code, "studio.registry.")) return kExitInternal;
        if (code == "studio.output.exists" || code == "studio.output.inside_project" || code == "studio.host.no_persistent_store" ||
            code == "studio.replay.start" || code == "studio.replay.build" || code == "studio.provider.unavailable_in_cli" || code == "studio.song.uncertain" ||
            code == "studio.song.exists" || code == "studio.song.plan_stored" || code == "studio.host.no_key_store" || code == "studio.keys.combined_cap_fixed" ||
            code == "studio.role.provider_required" || code == "studio.role.tool_refused" || code == "studio.proposals.not_staged" ||
            code == "studio.theory.realisation_unknown" ||  // MG-757 red-team M1
            code == "studio.critique.provider_required" || code == "studio.critique.no_facts" ||  // MG-1196
            code == "studio.critique.plan_too_long" ||  // MG-4314
            code == "studio.host.no_local_model" || code == "studio.provider.not_loopback" ||
            code == "studio.provider.offline" ||  // MG-4227
            code == "studio.rights.not_imported" ||  // MG-1290
            code == "studio.provider.unavailable")  // MG-1459
            return kExitRefused;
        if (code == "studio.song.plan" || code == "studio.song.attempts_failed" || code == "studio.report.false")
            return kExitValidation;  // MG-696; MG-5330; MG-3039
        if (code == "studio.critique.reply_not_json") return kExitProvider;  // MG-1196
        if (code == "studio.keys.key_on_command_line") return kExitUsage;  // MG-872
        if (startsWith(code, "studio.refused.")) return kExitRefused;  // MG-913: studio.refused.corpus.holdout_path
        if (startsWith(code, "studio.usage.")) return kExitUsage;
        if (startsWith(code, "studio.io.")) return kExitIo;
        if (startsWith(code, "studio.parse.")) return kExitParse;
        if (startsWith(code, "studio.validation.")) return kExitValidation;
        if (startsWith(code, "studio.toolsafety.")) return kExitValidation;  // MG-692
        if (startsWith(code, "studio.export.")) return kExitExport;
        if (startsWith(code, "studio.consent.")) return kExitConsent;
        if (startsWith(code, "studio.budget.")) return kExitBudget;
        if (startsWith(code, "studio.provider.")) return kExitProvider;
        return kExitInternal;  // an undocumented studio code is a bug
    }
    // MG-4716: records of different arms read as one set: refused as the reading command's parse refusals.
    if (code == "gen.arms_mixed") return kExitParse;
    // MG-4616: the send confirmation could not be saved: refused before any send, as the other consent refusals.
    if (code == "send.rights_record_failed") return kExitConsent;
    // MG-4338: a rule of the private marks refused (nothing sent, nothing changed).
    if (startsWith(code, "private.")) return kExitRefused;
    // MG-4172: analyze form-review of a song with no sections keeps the library code (the validation class).
    if (code == "orch.form.no_sections") return kExitValidation;
    // MG-2997: metrics details keeps the library codes: an id without details or a bad --track is a usage error; a parity
    // refusal (details that differ from the metric's value) is a guard that should never fire.
    if (code == "analysis.details.unknown_metric" || code == "analysis.details.track") return kExitUsage;
    if (code == "analysis.details.parity") return kExitInternal;
    // MG-2376: analyze form-review --open-end keeps the form specialist's codes; a lock is a refusal, the rest is validation.
    if (code == "orch.form.locked") return kExitRefused;
    if (startsWith(code, "orch.form.")) return kExitValidation;
    // MG-3852: region regeneration context refusals keep their library code (part alternatives --context-section).
    if (code == "regen.context_section" || code == "regen.context_required") return kExitValidation;
    // MG-4918 (contracts/part-alternatives-options.md: "Refusals (exit 5, ...)"): the register and motif refusals keep their code.
    if (code == "regen.bad_register" || code == "regen.context_conflict") return kExitValidation;
    // MG-1140: studio listen packet|unblind (contracts/studio-listen.md).
    if (startsWith(code, "listen.")) {
        if (code == "listen.usage") return kExitUsage;
        if (code == "listen.io") return kExitIo;
        if (code == "listen.validation" || code == "listen.pool_mismatch" || code == "listen.input_hash" || code == "listen.clipping" ||
            code == "listen.render_failed" || code == "listen.sheet" || code == "listen.bad_excerpt")
            return kExitValidation;
        return kExitRefused;
    }
    // MG-1155: capability.unsupported|unknown|changed, refused before any send.
    if (startsWith(code, "capability.")) return kExitRefused;
    // MG-767 (R6-096): the studio auto group and the session and loop codes it passes through (no new exit code).
    if (startsWith(code, "orch.auto.") || startsWith(code, "orch.session.") || startsWith(code, "orch.controls.") ||
        startsWith(code, "orch.cancel.")) {
        if (code == "orch.auto.budget_cap") return kExitBudget;
        if (code == "orch.auto.run_unknown" || startsWith(code, "orch.auto.loop.") || startsWith(code, "orch.auto.log.") ||
            code == "orch.session.corrupt")
            return kExitValidation;
        return kExitRefused;  // provider_refused, limit, not_started, session closed/paused/not_found, controls, cancel
    }
    // MG-871/872 key ring and key shape codes.
    if (startsWith(code, "keyring.") || startsWith(code, "cred.")) {
        if (code == "keyring.bad_label" || code == "keyring.cap_invalid" || startsWith(code, "cred.")) return kExitValidation;
        if (code == "keyring.ledger_corrupt") return kExitParse;
        if (startsWith(code, "keyring.ledger_") || startsWith(code, "keyring.store_")) return kExitIo;  // read, write, busy, unconfirmed
        return kExitRefused;  // cap_above_default, too_many_keys, duplicate_label, unknown_label, cap_below_spent, ...
    }
    // MG-3706/MG-3707: range profile refusals (rule refusals and the optimisation guard) and malformed range inputs.
    if (startsWith(code, "range.")) {
        if (code == "range.not_gated" || code == "range.agreement_failed" || code == "range.candidate_not_target" || code == "range.declaration_late" || code == "range.genre_ineligible" || code == "range.too_few_terms")
            return kExitRefused;
        return kExitValidation;  // range.statistics_field, range.declaration, range.screen_pins, range.genre_unknown
    }
    // midigenesis_ws codes (MG-332 and later), moved verbatim from src/cli_ws/ws_cli.cpp: numbers unchanged.
    static const std::set<std::string> refused = {"ws.service.stale",    "ws.service.locked",  "ws.service.not_permitted", "ws.service.read_only",
                                                  // RP-179 C07-R3 / C07 #6 lock refusals
                                                  "ws.service.lock_override_required", "ws.service.lock_change_content",
                                                  "ws.service.ai_notes_protected",  // MG-4378: a rule of the song refused, as a lock does
                                                  "ws.service.noop",     "ws.service.exists",  "ws.store.read_only",       "ws.store.busy",
                                                  "ws.open.held",  // MG-4859
                                                  "ws.cli.in_use",       "ws.cli.exists",      "ws.cli.inside_workspace",  "ws.service.merge",
                                                  "ws.import.not_empty",
                                                  // MG-654 merge / promote (mappings only, no new exit code)
                                                  "ws.merge.conflicts", "ws.merge.nothing", "ws.merge.nothing_taken", "ws.merge.locked", "ws.promote.hash",
                                                  "ws.promote.candidate", "ws.bridge.branch", "ws.bridge.noop",
                                                  "ws.merge.semantic",  // MG-745: held until --accept-semantic
                                                  "ws.proposal.context_stale", "ws.proposal.semantic",  // MG-2169
                                                  "ws.reimport.locked", "ws.reimport.unchanged",  // MG-1392
                                                  kArchivePathTooLong};  // MG-1282: refused before anything is written
    static const std::set<std::string> usageCodes = {"ws.cli.usage", "ws.service.branch", "ws.service.revision", "ws.service.limit",
                                                     "ws.service.name", "ws.service.text", "ws.merge.unknown", "ws.merge.scope",
                                                     "ws.bridge.token",
                                                     "key.unknown_option", "key.invalid_option"};  // MG-757: theory key options
    if (refused.count(code)) return kExitRefused;
    if (code == "ws.schema.newer") return kExitRefused;  // MG-4909: a song of a newer program version
    // MG-629 album layer.
    if (code == "ws.album.stale" || code == "ws.album.not_permitted" || code == "ws.album.noop" || code == "ws.album.none") return kExitRefused;
    if (code == "ws.album.token") return kExitUsage;
    if (code == "ws.album.parse") return kExitParse;
    if (code.rfind("ws.album.export", 0) == 0) return kExitExport;
    if (code.rfind("ws.album.", 0) == 0) return kExitValidation;
    if (code.rfind("album_stage.", 0) == 0) return kExitValidation;  // MG-4117: a refused album-stage record (album stage --check)
    if (usageCodes.count(code)) return kExitUsage;
    if (code == "ws.merge.no_ancestor" || code == "ws.merge.track") return kExitValidation;
    // MG-690 (R6-068): exact mappings for the branch, revision and history commands (no new exit code).
    if (code == "ws.restore.unknown" || code == "ws.switch.unknown" || code == "ws.search.query" || code == "ws.diff.unknown" ||
        code == "ws.version.unknown")
        return kExitUsage;
    if (code == "ws.restore.nothing" || code == "ws.switch.archived") return kExitRefused;
    // MG-4263: storage cleanup (no new exit code).
    if (code == "ws.cleanup.empty" || code == "ws.cleanup.too_many") return kExitUsage;
    if (code.rfind("ws.cleanup.", 0) == 0) return kExitRefused;  // ineligible, left_over, changed
    // MG-686 (R6-066): plan apply/diff (no new exit code).
    if (code == "ws.plan.replace") return kExitRefused;
    if (code == "ws.plan.invalid" || code == "ws.plan.compile" || code == "ws.plan.print") return kExitValidation;
    if (code == "ws.plan.too_large") return kExitUsage;
    if (code.rfind("ws.command.", 0) == 0) return kExitParse;
    if (code.rfind("ws.blob.", 0) == 0 || code.rfind("ws.envelope.", 0) == 0 || code == "ws.store.corrupt") return kExitValidation;
    if (code == "ws.cli.export") return kExitExport;
    if (code == "ws.import.format" || code == "ws.import.none") return kExitUsage;
    if (code == "ws.import.plan" || code == "ws.import.journal") return kExitValidation;
    if (code == "ws.import.too_large") return kExitValidation;  // MG-2445: a project file or song over its size limit
    if (code == "ws.health.corrupt" || code == "ws.health.integrity_unknown") return kExitValidation;
    if (code == "ws.health.low_space" || code == "ws.health.save_failed" || code == "ws.health.read_only") return kExitRefused;
    return kExitIo;
}

// ---------------- registry ----------------
void Registry::add(CommandRow row) { rows_.push_back(std::move(row)); }

const CommandRow* Registry::find(std::string_view name) const {
    for (const auto& r : rows_)
        if (r.name == name) return &r;
    return nullptr;
}

const CommandRow* Registry::match(const std::vector<std::string>& words, std::size_t* consumed) const {
    const CommandRow* best = nullptr;
    std::size_t bestWords = 0;
    for (const auto& r : rows_) {
        std::vector<std::string> parts;
        std::istringstream ss(r.name);
        for (std::string w; ss >> w;) parts.push_back(w);
        if (parts.empty() || parts.size() > words.size()) continue;
        bool same = true;
        for (std::size_t i = 0; i < parts.size() && same; ++i) same = parts[i] == words[i];
        if (same && parts.size() > bestWords) {
            best = &r;
            bestWords = parts.size();
        }
    }
    if (consumed) *consumed = bestWords;
    return best;
}

Status Registry::validate() const {
    std::set<std::string> seen;
    for (const auto& r : rows_) {
        if (r.name.empty() || !seen.insert(r.name).second)
            return Status::fail("studio.registry.name", "command name '" + r.name + "' is empty or registered twice");
        if (!r.handler) return Status::fail("studio.registry.handler", "command '" + r.name + "' has no handler");
        std::set<int> codes(r.exitCodes.begin(), r.exitCodes.end());
        for (int c : codes)
            if (!inExitTable(c))
                return Status::fail("studio.registry.exit_code", "command '" + r.name + "' declares exit code " + std::to_string(c) +
                                                                     ", which is not in the studio exit-code table (0-10)");
        for (int must : {kExitOk, kExitInternal, kExitUsage})
            if (!codes.count(must))
                return Status::fail("studio.registry.exit_code",
                                    "command '" + r.name + "' must declare exit codes 0, 1 and 2 (missing " + std::to_string(must) + ")");
    }
    return okStatus();
}

const Registry& builtinRegistry() {
    static const Registry r = [] {
        Registry x;
        addBuiltinCommands(x);
        return x;
    }();
    return r;
}

// ---------------- invocation helpers ----------------
Json realisationJson(const Invocation& inv, const Composition& score) {
    std::string all;
    for (const auto& t : score.tracks) {
        std::vector<Note> notes = t.notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        std::string lines;
        for (const auto& n : notes)
            lines += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" +
                     std::to_string(n.velocity) + "\n";
        all += sha256Hex(lines) + "\n";
    }
    Json r = Json::object();
    r["notes_sha256"] = sha256Hex(all);
    r["source"] = "mgl_plan";
    r["seed"] = Json(static_cast<std::uint64_t>(inv.seed.value_or(1)));
    r["engine_mode"] = gen::engineModeName(inv.engineMode);
    r["humanize"] = "off";
    r["groove"] = Json(static_cast<std::int64_t>(0));
    return r;
}

std::optional<Error> missingInputs(const Json& params, std::initializer_list<RequiredInput> inputs) {
    std::string message;
    for (const auto& in : inputs) {
        const Json& v = params[in.key];
        if (v.isString() && !v.asString().empty()) continue;
        std::string option = in.key;
        for (char& c : option)
            if (c == '_') c = '-';
        if (!message.empty()) message += '\n';
        message += "missing input --" + option + " (" + in.what + ")";
    }
    if (message.empty()) return std::nullopt;
    return Error{"studio.usage.input_missing", message};
}

std::string Invocation::branch() const {
    const Json& b = params["branch"];
    return b.isString() && !b.asString().empty() ? b.asString() : std::string("main");
}

namespace {

}  // namespace

void Invocation::warnFolderNotFlushed(const std::string& reason) {
    const std::string code = "studio.io.folder_flush: ";
    for (const auto& w : warnings)
        if (startsWith(w, code)) return;
    warnings.push_back(code + "the output is in place, but its folder could not be flushed to the disk; it may be missing after a power loss (" +
                       reason + ")");
}

Status Invocation::keepInputs(const std::vector<std::string>& outputs) const {
    std::error_code ec;
    if (outputs.size() > 1 && outputs.size() <= 16) {  // MG-4870: two outputs of one name, also when neither exists yet. A longer list is a set with names of its own
        std::vector<NamedFile> named;
        std::set<std::string> taken;
        for (const auto& output : outputs) {
            std::string what = "an output";
            for (const auto& [key, value] : params.asObject())
                if (outputOptions.count(key) && value.isString() && value.asString() == output && taken.insert(key).second) {
                    what = "--" + key;
                    std::replace(what.begin(), what.end(), '_', '-');
                    break;
                }
            named.push_back({what, output});
        }
        if (const std::string why = outputClash(named, {}); !why.empty()) return Status::fail("studio.usage.output_is_input", why);
    }
    for (const auto& output : outputs) {
        if (output.empty() || !fs::exists(pathFromUtf8(output), ec)) continue;  // a new file replaces nothing
        std::vector<NamedFile> inputs;
        const auto add = [&](const std::string& what, std::string text) {
            for (const std::string kind : {"mock:", "replay:"})  // MG-4870: --provider replay:FILE reads FILE
                if (startsWith(text, kind)) text.erase(0, kind.size());
            if (!text.empty() && text.size() <= 4096 && text.find('\n') == std::string::npos && fs::is_regular_file(pathFromUtf8(text), ec))
                inputs.push_back({what, text});
        };
        add("the song", inputPath);
        for (const auto& [key, value] : params.asObject()) {
            // `range gate --append FILE --out FILE` adds a record to FILE and keeps the others.
            if (key == "append") continue;
            std::string what = key == "args" ? std::string("the input") : "the --" + key + " file";
            std::replace(what.begin(), what.end(), '_', '-');
            for (const auto& one : value.isArray() ? value.asArray() : JsonArray{value}) {
                if (!one.isString()) continue;
                const std::string text = one.asString();
                if (outputOptions.count(key) && text == output) continue;
                add(what, text);
                // SET=FILE, SET=FILE,FILE,... and FILE,FILE,...: each file, and each rest, because a name can hold a comma.
                // A text above 32 KiB is no list of files but data, such as a score given in --params.
                if (text.size() > 32768) continue;
                const auto eq = text.find('=');
                std::size_t from = eq == std::string::npos ? 0 : eq + 1;
                if (from > 0) add(what, text.substr(from));
                for (auto comma = text.find(',', from); comma != std::string::npos; comma = text.find(',', from)) {
                    add(what, text.substr(from, comma - from));
                    from = comma + 1;
                    add(what, text.substr(from));
                }
            }
        }
        for (const auto& file : alsoReads) add("a file that this command reads", file);
        if (const std::string why = outputClash({{"the output", output}}, inputs); !why.empty())
            return Status::fail("studio.usage.output_is_input", why.find("choose another") == std::string::npos ? why + "; choose another name" : why);
    }
    return okStatus();
}

Status Invocation::checkOutputPlace(const std::string& path, bool probe, const OutputSave* save) const {
    const fs::path target = pathFromUtf8(path);
    std::error_code ec;
    if (const fs::path project = pathFromUtf8(projectDir); !projectDir.empty() && isInsideDir(target, project, CaseRule::Exact))  // MG-1025, MG-4870
        return Status::fail("studio.output.inside_project",
                            placeText(compareInside(target, project, CaseRule::Exact), target,
                                      "outputs are copies and are never written inside the project directory; choose a path outside it"));
    if (auto kept = keepInputs({path}); !kept.ok()) return kept;
    if (fs::exists(target, ec) && !params["overwrite"].asBool())
        return Status::fail("studio.output.exists", "the output file already exists and was not changed; pass --overwrite to replace it");
    if (fs::is_directory(target, ec)) return Status::fail("studio.io.output", path + " is a folder; choose another file name");  // MG-4811
    const fs::path parent = fs::absolute(target, ec).parent_path();
    if (!fs::is_directory(parent, ec)) return Status::fail("studio.io.output", "the output folder does not exist; create it first");
    if (probe && !dryRun) {  // MG-4363: a file can be made there; the probe is removed at once
        if (save && save->failAt == platform::SaveStep::Create)
            return Status::fail("studio.io.output", "no file can be made in the output folder (planted fault)");
        fs::path probePath;
        for (int i = 0; i < 100; ++i) {
            probePath = target;
            probePath += ".mg-probe-" + std::to_string(i);
            if (!fs::exists(probePath, ec)) break;
        }
        bool made = false;
        {
            std::ofstream f(probePath, std::ios::binary);
            made = static_cast<bool>(f);
        }
        fs::remove(probePath, ec);
        if (!made) return Status::fail("studio.io.output", "no file can be made in the output folder " + pathToUtf8(parent));
        if (const Status s = platform::checkReplaceable(target); !s.ok())  // MG-4811
            return Status::fail("studio.io.output", path + " cannot be replaced: " + s.error().message);
    }
    return okStatus();
}

Result<Json> Invocation::writeOutput(const std::string& path, const std::string& bytes, const std::string& format, OutputSave* save) {
    const fs::path target = pathFromUtf8(path);
    if (auto place = checkOutputPlace(path); !place.ok()) return Result<Json>(place.error());
    bool written = false;
    if (!dryRun) {
        const platform::SaveStep failAt = save ? save->failAt : platform::SaveStep::None;
        // MG-3922: a test fault runs through the real atomic writer and fails at that step (its temporary file is made
        // and removed as in a real failure), instead of skipping the write. No product host sets the switch.
        Status s = failAt == platform::SaveStep::None ? writeTextAtomic(pathToUtf8(target), bytes, false) : [&] {
            platform::SaveOptions options;
            options.failAt = failAt;
            Status f = platform::saveAtomic(target, bytes, options);
            if (!f.ok() && f.error().code == "io.write") return Status::fail("io.write", "write failed; original preserved");
            return f;
        }();
        if (!s.ok() && s.error().code == "io.folder_flush") {  // the file is in place
            warnFolderNotFlushed(s.error().message);
        } else if (!s.ok()) {
            if (save) save->cause = s.error();
            return Result<Json>::fail("studio.io.output", "the output file " + path + " was not written: " + s.error().message);
        }
        written = true;
    }
    Json j = Json::object();
    j["format"] = format;
    j["bytes"] = Json(static_cast<std::uint64_t>(bytes.size()));
    j["sha256"] = sha256Hex(bytes);
    j["written"] = written;
    return j;
}

namespace {
std::function<void(const std::vector<OutputItem>&)>& outputProbe() {
    static std::function<void(const std::vector<OutputItem>&)> p;
    return p;
}
}  // namespace
void setOutputProbeForTest(std::function<void(const std::vector<OutputItem>& items)> p) { outputProbe() = std::move(p); }

Result<std::vector<Json>> Invocation::writeOutputs(const std::vector<OutputItem>& items) {
    if (outputProbe()) outputProbe()(items);
    std::vector<Json> done;
    std::string written, replaced, missing;
    const auto name = [](std::string& list, const std::string& path) { list += (list.empty() ? "" : ", ") + path; };
    for (std::size_t i = 0; i < items.size(); ++i) {
        std::error_code ec;
        const bool older = fs::exists(pathFromUtf8(items[i].path), ec);
        auto w = writeOutput(items[i].path, items[i].bytes, items[i].format, items[i].save);
        if (w.ok()) {
            done.push_back(w.value());
            name(older ? replaced : written, items[i].path);
            continue;
        }
        for (std::size_t k = i; k < items.size(); ++k) name(missing, items[k].path);
        std::string text = w.error().message;
        if (dryRun || i == 0) text += "; no file was written";
        else text += (written.empty() ? "" : "; already written: " + written) + (replaced.empty() ? "" : "; already replaced: " + replaced);
        return Result<std::vector<Json>>::fail(w.error().code, text + "; not written: " + missing);
    }
    return done;
}

// ---------------- MG-4363: the replies a command received ----------------
Json ArrivedReply::toJson() const {
    Json r = Json::object();
    r["text"] = text;
    r["bytes"] = static_cast<std::int64_t>(text.size());
    r["sha256"] = sha256;
    r["stop_reason"] = stopReason;
    r["turn"] = turn;
    r["usable"] = usable();
    if (line > 0) r["line"] = line;
    return r;
}

void ArrivedReplies::add(const std::string& text, const std::string& stopReason, const std::string& kind) {
    ArrivedReply r;
    r.text = text;
    r.sha256 = sha256Hex(text);
    r.stopReason = stopReason;
    r.turn = static_cast<int>(replies.size());
    r.kind = kind;
    replies.push_back(std::move(r));
}

void ArrivedReplies::refuseLast() {
    if (!replies.empty() && replies.back().kind == "whole") replies.back().kind = "refused";
}

void ArrivedReplies::markInResult() {
    for (auto& r : replies) r.inResult = true;
}

void ArrivedReplies::resultLost() {
    for (auto& r : replies) r.inResult = false;
}

std::vector<const ArrivedReply*> ArrivedReplies::unaccounted() const {
    std::vector<const ArrivedReply*> u;
    if (!keptDraft.empty()) return u;
    for (const auto& r : replies)
        if (!r.inResult) u.push_back(&r);
    return u;
}

void ArrivedReplies::fill(Json& result) const {
    if (!result.isObject()) return;
    const auto u = unaccounted();
    if (!u.empty()) {
        result["received"] = u.back()->toJson();  // MG-4205's object, plus usable
        if (u.size() > 1) {
            Json earlier = Json::array();
            for (std::size_t i = 0; i + 1 < u.size(); ++i) earlier.push(u[i]->toJson());
            result["received_earlier"] = earlier;
        }
    }
    if (!keptDraft.empty() && !result.contains("draft")) result["draft"] = keptDraft;
}

std::string ArrivedReplies::blocks() const {
    std::string o;
    for (const ArrivedReply* r : unaccounted()) {
        const std::string facts = (r->line > 0 ? "script line " + std::to_string(r->line) + ", " : std::string()) + "stop reason " + r->stopReason +
                                  ", " + std::to_string(r->text.size()) + " bytes, SHA-256 " + r->sha256;
        if (r->kind == "cut") {  // MG-4205's lines, unchanged
            if (r->text.empty()) o += "----- cut-off reply without any text (" + facts + ") -----\n";
            else
                o += "----- start of the cut-off reply: not complete, not used (" + facts + ") -----\n" + r->text +
                     "\n----- end of the cut-off reply: it is not stored in the song -----\n";
            continue;
        }
        const char* what = r->kind == "prose" ? "not a JSON object, not usable" : r->kind == "refused" ? "refused, not usable" : "received, not used";
        o += std::string("----- start of the provider's reply: ") + what + " (" + facts + ") -----\n" + r->text +
             "\n----- end of the provider's reply: it is not stored in the song -----\n";
    }
    return o;
}

std::string ArrivedReplies::storedNote() const {
    return storedPlan.empty() ? "" : "; the plan made from it is stored in the song on " + storedPlan + ": --resume takes it up and sends nothing";
}

std::string ArrivedReplies::returnedNote() const {
    return "; the provider's reply is returned with this error" + (storedPlan.empty() ? std::string(" and is not stored in the song") : storedNote());
}

std::string ArrivedReplies::arrivedNote() const {
    if (replies.empty()) return "";
    const bool several = replies.size() > 1;
    if (!keptDraft.empty())
        return std::string("the plan made from the provider's ") + (several ? "replies" : "reply") + " is kept in the song on draft branch " + keptDraft +
               "; it was booked once and nothing was resent";
    return std::string("the provider's ") + (several ? "replies had arrived and are" : "reply had arrived and is") +
           " returned with this error; " + (several ? "each was" : "it was") + " booked once and nothing was resent" + storedNote();
}

std::string ArrivedReplies::lostNote() const {
    if (replies.empty() || !keptDraft.empty()) return "";
    std::string facts;
    for (const auto& r : replies) facts += (facts.empty() ? "" : "; ") + std::to_string(r.text.size()) + " bytes, SHA-256 " + r.sha256;
    const bool several = replies.size() > 1;
    return std::string("; the provider's ") + (several ? "replies (" : "reply (") + facts + ") could not be shown anywhere and " +
           (several ? "are" : "is") + " not stored; " + (several ? "each was" : "it was") + " booked once and nothing was resent" + storedNote();
}

// ---------------- run ----------------
namespace {

// Options that never take a value.
const std::set<std::string> kFlags = {"json", "dry-run", "overwrite", "help", "allow-lock-override", "promote",
                                      "replace", "all", "i-agree", "owner-override", "clear-exhausted", "events", "apply",  // MG-690: promote; MG-686: replace; MG-730 and MG-691: all; MG-685: i-agree; MG-688: events; MG-691: album order --apply
                                      "accept-semantic",                     // MG-745: accept-semantic
                                      "clear", "keep-sounds", "exclude-muted",  // MG-3542: album lanes, album export-lanes
                                      "merge-stale",                         // MG-2169: proposals accept
                                      "of-record",                           // MG-1140: listen unblind
                                      "atomic", "continue-on-error",  // MG-697: studio run
                                      "approve", "resume", "abandon-uncertain",  // MG-696: song create
                                      "list", "fixes",   // MG-751: mgl diagnostics --list, mgl validate --fixes
                                      "key-report",      // MG-889: lab arm --key-report
                                       "hl",              // MG-899: stats paired --hl
                                       "simulate",        // MG-905: stats validate --simulate
                                       "originality-screen",  // MG-893: export --originality-screen
                                       "ai-provenance",       // MG-1225: export --ai-provenance
                                       "chord-symbols", "no-program-changes", "song-marks", "export-report",  // MG-2246, MG-1532: export
                                       "batch",           // MG-928: theory key --batch
                                       "composite",       // MG-895: studio analyze --composite
                                       "no-regenerate", "self-test",  // MG-926: theory fixtures check
                                       "trace",                 // MG-922: auto log --trace
                                       "findings",              // MG-1055: adherence --findings
                                       "context",               // MG-3852: part alternatives --context
                                       "send-rights-confirmed"};  // MG-4036: critique run / s5a on an imported song

struct Parsed {
    std::vector<std::string> words;
    std::map<std::string, std::string> opts;
    std::set<std::string> repeated;  // MG-891: options given more than once (the last value is kept in opts)
    std::map<std::string, std::vector<std::string>> all;  // chore C28: every value of an option, in order
    std::optional<Error> error;
    bool has(const std::string& k) const { return opts.count(k) > 0; }
    std::string get(const std::string& k) const {
        auto it = opts.find(k);
        return it == opts.end() ? std::string() : it->second;
    }
};

// yesNo (MG-3548): options that mean yes when they stand alone and take a value only when it is true or false.
Parsed parse(const std::vector<std::string>& args, const std::vector<std::string>& extraFlags = {}, const std::vector<std::string>& yesNo = {},
             const std::vector<std::string>& valueOptions = {}) {
    Parsed p;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& s = args[i];
        if (s.size() > 2 && s.rfind("--", 0) == 0) {
            const std::string k = s.substr(2);
            if (p.opts.count(k)) p.repeated.insert(k);
            const bool takesValue = std::find(valueOptions.begin(), valueOptions.end(), k) != valueOptions.end();  // MG-3703
            if (!takesValue && (kFlags.count(k) || std::find(extraFlags.begin(), extraFlags.end(), k) != extraFlags.end())) {
                p.opts[k] = "true";
            } else if (std::find(yesNo.begin(), yesNo.end(), k) != yesNo.end()) {
                const bool given = i + 1 < args.size() && (args[i + 1] == "true" || args[i + 1] == "false");
                p.opts[k] = given ? args[++i] : "true";
                p.all[k].push_back(p.opts[k]);
            } else if (i + 1 < args.size()) {
                p.opts[k] = args[++i];
                p.all[k].push_back(p.opts[k]);
            } else {
                p.error = Error{"studio.usage.option", "option --" + cli::optionNameOnly(k) + " needs a value"};
            }
        } else {
            p.words.push_back(s);
        }
    }
    return p;
}

// MG-685 (R6-063): provider, consent and budget options. Strings as given; whole-number options as integers when they
// are all digits and the cost as a number when it parses (otherwise the string, which the command's schema refuses).
void addProviderOptions(const std::map<std::string, std::string>& opts, Json& params) {
    auto get = [&](const char* k) -> const std::string* {
        auto it = opts.find(k);
        return it == opts.end() ? nullptr : &it->second;
    };
    for (const char* k : {"provider", "scope", "session", "prompt", "model"})
        if (const auto* v = get(k)) params[k] = *v;
    for (const char* k : {"max-tokens", "max-requests", "max-input-tokens", "max-output-tokens"}) {
        const auto* v = get(k);
        if (!v) continue;
        std::string key(k);
        for (auto& ch : key) ch = ch == '-' ? '_' : ch;
        bool digits = !v->empty() && v->size() <= 15;
        for (char ch : *v) digits = digits && ch >= '0' && ch <= '9';
        params[key] = digits ? Json(static_cast<std::int64_t>(std::stoll(*v))) : Json(*v);
    }
    if (const auto* v = get("max-cost-usd")) {
        auto j = Json::parse(*v);
        params["max_cost_usd"] = j.ok() && j.value().isNumber() ? j.value() : Json(*v);
    }
    if (get("i-agree")) params["i_agree"] = true;
}

// MG-872: key-ring options (never a key: --key is refused before parsing, see run()).
void addKeyOptions(const std::map<std::string, std::string>& opts, Json& params) {
    auto get = [&](const char* k) -> const std::string* {
        auto it = opts.find(k);
        return it == opts.end() ? nullptr : &it->second;
    };
    if (const auto* v = get("key-from")) params["key_from"] = *v;
    if (const auto* v = get("ledger")) params["ledger"] = *v;
    if (const auto* v = get("label-prefix")) params["label_prefix"] = *v;  // chore C34: keys import
    for (const char* k : {"cap-usd", "combined-usd"}) {
        const auto* v = get(k);
        if (!v) continue;
        std::string key(k);
        for (auto& ch : key) ch = ch == '-' ? '_' : ch;
        auto j = Json::parse(*v);
        params[key] = j.ok() && j.value().isNumber() ? j.value() : Json(*v);
    }
    if (get("owner-override")) params["owner_override"] = true;
    if (get("clear-exhausted")) params["clear_exhausted"] = true;
}

// splitmix64: a small, fully specified generator so ids derive from --seed alone.
struct SplitMix {
    std::uint64_t state;
    std::uint64_t next() {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
};

std::string usageText(const Host& host, const Registry& reg) {
    std::ostringstream o;
    o << host.program << " studio <command> (--project DIR | --input FILE) [--json] [--dry-run] [--clock UTC] [--seed N]\n"
      << "    [--allow-lock-override] [--request FILE|-] [--params JSON] [--base-revision ID] [--branch B] [--revision ID] [--out FILE] [--format F] [--overwrite]\n"
      << "commands:\n";
    for (const auto& r : reg.rows()) o << "  " << r.name << "  - " << r.summary << "\n";
    o << "exit codes: 0 ok, 1 internal, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export, 7 refused, 8 consent required, 9 budget, "
         "10 provider failure (see docs/cli/README.md#exit-codes)\n";
    return o.str();
}

struct Outcome {
    std::optional<std::string> command;
    std::optional<Json> result;
    std::optional<Error> error;
    std::optional<std::string> revision, contentHash;
    std::vector<std::string> warnings;
    bool dryRun = false;
    std::optional<std::string> text;  // MG-1196: CommandRow::printsText
    const ArrivedReplies* arrived = nullptr;  // MG-4363 (replaces MG-4205's cutReply): the replies the command received
};

// MG-4363: the result with every reply the person has not seen and the song does not keep (MG-4205's received, for every
// kind of reply), and the draft that keeps them on an error.
std::optional<Json> withArrived(std::optional<Json> result, const ArrivedReplies* a, bool failed) {
    if (!a || (a->unaccounted().empty() && (!failed || a->keptDraft.empty()))) return result;
    if (!result) result = Json::object();
    a->fill(*result);
    return result;
}

int emit(const Outcome& o, bool json, std::ostream& out, std::ostream& err) {
    const ArrivedReplies* a = o.arrived;
    const bool shows = a && !a->unaccounted().empty();
    for (const auto& w : o.warnings) err << "warning: " << w << "\n";
    if (o.error) {
        std::string message = o.error->message;
        if (shows && message.find("returned once with this error") == std::string::npos && message.find("returned with this error") == std::string::npos)
            message += a->returnedNote();  // MG-4363
        err << "error: " << o.error->code << ": " << message << "\n";
        if (!json && a && !a->keptDraft.empty() && !a->replies.empty())  // MG-4363 FR-013
            err << "the plan made from the provider's reply is kept in the song on draft branch " << a->keptDraft << "; studio song status shows it\n";
    }
    const std::optional<Json> result = withArrived(o.result, a, o.error.has_value());
    if (json) {
        Json j = Json::object();
        j["schema"] = kEnvelopeSchema;
        j["command"] = o.command ? Json(*o.command) : Json();
        j["ok"] = !o.error.has_value();
        if (o.error) {
            Json e = Json::object();
            e["code"] = o.error->code;
            std::string message = o.error->message;
            if (shows && message.find("returned once with this error") == std::string::npos && message.find("returned with this error") == std::string::npos)
                message += a->returnedNote();  // MG-4363
            e["message"] = message;
            j["error"] = e;
            if (result) j["result"] = *result;  // MG-690: details of a refusal (the merge conflict report); MG-4363: received
        } else {
            j["result"] = result ? *result : Json::object();
        }
        j["revision"] = o.revision ? Json(*o.revision) : Json();
        j["content_hash"] = o.contentHash ? Json(*o.contentHash) : Json();
        Json w = Json::array();
        for (const auto& s : o.warnings) w.push(s);
        j["warnings"] = w;
        j["dry_run"] = o.dryRun;
        out << j.dump(1) << "\n";
    } else if (!o.error && o.text) {
        out << *o.text;  // MG-1196: the command's text only (critique facts)
    } else if (!o.error) {
        out << "ok " << o.command.value_or("") << (o.dryRun ? " (dry run: nothing was written)" : "") << " revision "
            << o.revision.value_or("-") << " content_hash " << o.contentHash.value_or("-") << "\n"
            << (result ? result->dump(1) : std::string("{}")) << "\n";
    } else if (shows) {
        out << a->blocks();  // MG-4205, MG-4363: the person may have paid for it, and nothing else shows it
    }
    // MG-4363 FR-011: a failed or closed standard output is never silent.
    out.flush();
    if (!out) {
        err << "error: studio.io.stdout: standard output could not be written" << (a ? a->lostNote() : std::string()) << "\n";
        return exitCodeFor("studio.io.stdout");
    }
    return o.error ? exitCodeFor(o.error->code) : kExitOk;
}

// Head of a branch (name or id): revision id and envelope hash.
void fillHead(WorkspaceService& svc, const std::string& branch, Outcome& o) {
    auto snap = svc.snapshot(branch);
    if (!snap.ok()) return;
    o.revision = snap->revision.id.str();
    o.contentHash = snap->revision.envelopeHash;
}

}  // namespace

int run(const std::vector<std::string>& line, const Host& host, std::ostream& out, std::ostream& err, std::istream& in,
        const Registry& registry) {
    // MG-4144: asked first, so help never runs a command, wherever it stands. -h after an option that takes a value is
    // that value.
    std::vector<std::string> args = line;
    const bool help = takeHelp(args, 0, [&](const std::string& option) {
        const CommandRow* named = registry.match(parse(line).words);
        if (kFlags.count(option)) return false;
        if (!named) return true;
        const auto yesNo = yesNoOptions(*named);
        return std::find(named->flags.begin(), named->flags.end(), option) == named->flags.end() &&
               std::find(yesNo.begin(), yesNo.end(), option) == yesNo.end();
    });
    if (help && args.empty()) args.push_back("studio");
    Outcome o;
    ArrivedReplies arrived;  // MG-4363: outside the try, so no way the command ends loses a reply
    o.arrived = &arrived;
    Parsed p = parse(args);
    // MG-917: a command's own value-less options and its own --input file (CommandRow::flags, inputIsFile).
    std::optional<std::string> fileInput;
    if (const CommandRow* pre = registry.match(p.words)) {
        p = parse(args, pre->flags, yesNoOptions(*pre), pre->valueOptions);
        if (pre->inputIsFile && p.has("input")) {
            fileInput = p.get("input");
            p.opts.erase("input");
        }
    }
    const bool json = p.has("json");
    o.dryRun = p.has("dry-run");
    // MG-4114: once a stored song is open, a stored-object damage message names the newest version using the object.
    std::shared_ptr<WorkspaceStore> damageStore;
    auto fail = [&](std::string code, std::string message) {
        if (damageStore) message = withDamageContext(*damageStore, code, std::move(message));
        o.error = Error{std::move(code), std::move(message)};
        return emit(o, json, out, err);
    };
    try {
        if (args.empty() || args[0] != "studio") return fail("studio.usage.command", "the first word must be 'studio'");
        // MG-872: a key is never taken from the command line; refused before anything else, without repeating the value.
        for (std::size_t i = 1; i < args.size(); ++i)
            if (args[i] == "--key" || args[i].rfind("--key=", 0) == 0) {
                // The parser may have stopped at the --key=VALUE form, so --json is looked up in the raw words.
                o.error = Error{"studio.keys.key_on_command_line",
                                "a key is never given on the command line; use --key-from stdin or --key-from clipboard (nothing was stored)"};
                return emit(o, json || std::find(args.begin(), args.end(), std::string("--json")) != args.end(), out, err);
            }
        if (auto v = registry.validate(); !v.ok()) return fail(v.error().code, v.error().message);
        if (help) {
            if (!json) {
                const CommandRow* named = registry.match(p.words);
                if (named && !named->details.empty()) out << "usage: " << host.program << " studio " << named->name << "\n" << named->summary << "\n\n" << named->details;
                else out << usageText(host, registry);
                out.flush();  // MG-4363 FR-011: the help page too is never lost silently
                if (!out) {
                    err << "error: studio.io.stdout: standard output could not be written\n";
                    return exitCodeFor("studio.io.stdout");
                }
                return kExitOk;
            }
            // MG-684: the machine-readable catalog of the registration table (one envelope, command "help"); no song opens.
            o.command = "help";
            auto cat = catalogForWords(registry, HostInfo{host.program, static_cast<bool>(host.openProject)}, p.words);
            if (!cat.ok()) return fail(cat.error().code, cat.error().message);
            o.result = std::move(cat).take();
            return emit(o, json, out, err);
        }
        if (p.error) return fail(p.error->code, p.error->message);
        // ---- MG-1646: one rule for a repeated option, before anything is read. Repeatable: the list-typed parameters of
        // the command's catalogue (none when only --request names the command).
        if (!p.repeated.empty()) {
            const CommandRow* named = p.words.empty() ? nullptr : registry.match(p.words);
            const std::set<std::string> lists = named ? repeatableOptions(*named) : std::set<std::string>{};
            std::string command = "studio";
            if (named) command += " " + named->name;
            for (const auto& k : p.repeated)
                if (k != "help" && !lists.count(k)) return fail("studio.usage.repeated_option", cli::repeatedOptionMessage(k, command));
        }

        // ---- request ----
        const CommandRow* row = nullptr;
        Json params = Json::object();
        std::optional<std::string> baseRevision;
        if (p.has("request")) {
            std::string text;
            const std::string src = p.get("request");
            if (src == "-") {
                // MG-2215: bounded in size and time; nothing is opened before the request is read and checked.
                auto got = readBoundedRequest(in, kMaxRequestBytes);
                if (got.outcome == RequestReadOutcome::timeout) return fail(kRequestTimeoutCode, kRequestTimeoutMessage);
                if (got.outcome == RequestReadOutcome::oversize)
                    return fail("ws.command.size", "the request is larger than 1 MiB; nothing was executed");
                text = std::move(got.text);
            } else {
                auto t = readText(src, kMaxRequestBytes + 1);
                if (!t.ok()) return fail("studio.io.request", "cannot read the request file: " + t.error().message);
                text = t.value();
            }
            if (text.size() > kMaxRequestBytes) return fail("ws.command.size", "the request is larger than 1 MiB; nothing was executed");
            auto req = Json::parse(text);
            if (!req.ok()) return fail("studio.parse.json", "the request is not valid JSON: " + req.error().message);
            const Json& r = req.value();
            if (!r.isObject() || !r["command"].isString()) return fail("studio.parse.request", "the request must be an object with a string 'command'");
            if (r.contains("schema") && r["schema"].asString() != kEnvelopeSchema)
                return fail("studio.parse.schema", std::string("the request schema must be ") + kEnvelopeSchema);
            if (r.contains("params") && !r["params"].isObject()) return fail("studio.parse.params", "'params' must be a JSON object");
            if (r.contains("base_revision") && !r["base_revision"].isString())
                return fail("studio.parse.request", "'base_revision' must be a string");
            const std::string command = r["command"].asString();
            std::string joined;
            for (const auto& w : p.words) joined += (joined.empty() ? "" : " ") + w;
            if (!joined.empty() && joined != command)
                return fail("studio.usage.request_mismatch", "the command words '" + joined + "' differ from the request command '" + command + "'");
            row = registry.find(command);
            if (!row) return fail("studio.usage.unknown_command", "unknown studio command '" + command + "'");
            o.command = row->name;
            if (r.contains("params")) params = r["params"];
            if (r.contains("base_revision")) baseRevision = r["base_revision"].asString();
        } else {
            if (p.words.empty()) {
                err << usageText(host, registry);
                return fail("studio.usage.command", "no studio command given");
            }
            std::size_t consumed = 0;
            row = registry.match(p.words, &consumed);
            if (!row) return fail("studio.usage.unknown_command", "unknown studio command '" + p.words[0] + "'");
            o.command = row->name;
            Json given = Json::object();
            if (p.has("params")) {
                auto pj = Json::parse(p.get("params"));
                if (!pj.ok() || !pj.value().isObject()) return fail("studio.parse.params", "--params must be a JSON object");
                given = pj.value();
            }
            Json rest = Json::array();
            for (std::size_t i = consumed; i < p.words.size(); ++i) rest.push(p.words[i]);
            if (row->name == "do") {
                // `studio do <workspace command> --params JSON`: --params are the workspace command's own params.
                if (rest.size() != 1) return fail("studio.usage.do_command", "give exactly one workspace command after 'do'");
                params["command"] = rest.asArray()[0];
                params["params"] = given;
            } else {
                params = given;
                if (rest.size() > 0) params["args"] = rest;
            }
            for (const char* k : {"branch", "revision", "out", "format"})
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("overwrite")) params["overwrite"] = true;
            if (p.has("originality-screen")) params["originality_screen"] = true;  // MG-893: export
            if (p.has("ai-provenance")) params["ai_provenance"] = true;  // MG-1225: export
            for (const auto& [opt, key] : {std::pair<const char*, const char*>{"chord-symbols", "chord_symbols"}, {"no-program-changes", "no_program_changes"},
                                           {"exclude-muted", "exclude_muted"}, {"song-marks", "song_marks"}, {"export-report", "export_report"}, {"keep-sounds", "keep_sounds"}, {"clear", "clear"}})  // MG-2246: export; MG-3542: album lanes
                if (p.has(opt)) params[key] = true;
            for (const char* k : {"articulations", "assign", "clips", "licence"})  // MG-2246, MG-3555, MG-2120: export; MG-3542: album export-lanes
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("all")) params["all"] = true;  // MG-730: metrics card --all
            for (const char* k : {"results", "markdown"})  // MG-733: metrics card --results, --markdown
                if (p.has(k)) params[k] = p.get(k);
            for (const char* k : {"spec", "n", "against"})  // MG-667: analyze seeds; MG-2630: analyze seeds-compare --against
                if (p.has(k)) params[k] = p.get(k);
            for (const char* k : {"references", "threshold"})  // MG-669: screen
                if (p.has(k)) params[k] = p.get(k);
            for (const char* k : {"plan", "brief"})  // MG-668: adherence
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("findings")) params["findings"] = true;  // MG-1055: adherence --findings
            for (const char* k : {"seeds", "mgl", "file", "title", "keys", "id", "slot", "reason"})  // MG-691
                if (p.has(k)) params[k] = p.get(k);
            for (const auto& [opt, key] : {std::pair<const char*, const char*>{"album-base", "album_base"}, {"album-revision", "album_revision"}})
                if (p.has(opt)) params[key] = p.get(opt);
            for (const char* k : {"all", "apply", "composite"})  // MG-895: analyze --composite
                if (p.has(k)) params[k] = true;
            if (p.has("weights")) params["weights"] = p.get("weights");  // MG-895: analyze --composite --weights NAME
            // MG-690: branch, revision and history commands.
            for (const char* k : {"from", "to", "name", "kind", "candidate", "hash", "target", "reason", "limit", "before", "author", "role",
                                  "provider", "model", "since", "until", "instrument", "section", "decision"})
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("promote")) params["promote"] = true;
            if (p.has("accept-semantic")) params["accept_semantic"] = true;  // MG-745
            if (p.has("merge-stale")) params["merge_stale"] = true;          // MG-2169: proposals accept
            if (p.has("mgl")) params["mgl"] = p.get("mgl");  // MG-686: plan commands
            if (p.has("replace")) params["replace"] = true;
            if (p.has("plan-audit-id")) params["plan_audit_id"] = p.get("plan-audit-id");  // MG-1236: plan apply
            if (p.has("made-from")) params["made_from"] = p.get("made-from");              // MG-4772: plan apply
            for (const char* k : {"ops", "track", "tracks", "notes", "chord", "lock"})  // MG-689: edit and lock commands
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("start-bar")) params["start_bar"] = p.get("start-bar");
            if (p.has("end-bar")) params["end_bar"] = p.get("end-bar");
            if (p.has("lyrics")) params["lyrics"] = p.get("lyrics");  // MG-4123: lyric fit
            if (p.has("context")) params["context"] = true;                                // MG-3852: part alternatives
            if (p.has("context-section")) params["context_section"] = p.get("context-section");
            if (p.has("recorded")) params["recorded"] = p.get("recorded");  // MG-670: reproduce
            if (row->name == "reproduce" && p.has("archive")) params["archive"] = p.get("archive");  // MG-3832
            if (row->name == "reproduce" && p.has("other-plan")) {                                    // MG-3832: repeatable
                Json files = Json::array();
                for (const auto& f : p.all["other-plan"]) files.push(f);
                params["other_plan"] = files;
            }
            if (p.has("expect-sha256")) params["expect_sha256"] = p.get("expect-sha256");
            if (p.has("engine-mode")) params["engine_mode"] = p.get("engine-mode");  // MG-760: reproduce
            if (p.has("engine-family")) params["engine_family"] = p.get("engine-family");  // MG-897: reproduce, validity matrix
            for (const char* k : {"metrics", "relation", "component", "cases", "construct", "levels"})  // MG-722: validity commands
                if (p.has(k)) params[k] = p.get(k);
            for (const char* k : {"arm", "ablation"})  // MG-700: toolsafety inject
                if (p.has(k)) params[k] = p.get(k);
            // MG-720: lab commands.
            for (const char* k : {"budget", "replay", "prompts", "song", "transform", "level", "detector", "labels", "pool", "ranker",
                                  "objectives", "mode", "rounds", "method", "evaluations", "script", "automatic", "max"})
                if (p.has(k)) params[k] = p.get(k);
            for (const auto& [opt, key] : {std::pair<const char*, const char*>{"prompt-id", "prompt_id"}, {"tempo-hint", "tempo_hint"},
                                           {"genre-hint", "genre_hint"}, {"song-id", "song_id"}, {"compile-seed", "compile_seed"},
                                           {"labels-out", "labels_out"}, {"motif-track", "motif_track"}, {"motif-bar", "motif_bar"},
                                           {"motif-bars", "motif_bars"}})
                if (p.has(opt)) params[key] = p.get(opt);
            if (row->name == "lab rank" && p.all["compile-seed"].size() > 1) {  // chore C28: one compile seed per candidate
                Json seeds = Json::array();
                for (const auto& v : p.all["compile-seed"]) seeds.push(v);
                params["compile_seeds"] = seeds;
            }
            if (p.has("key-report")) params["key_report"] = true;  // MG-889: lab arm, opt-in
            if (p.has("reference-policy")) params["reference_policy"] = p.get("reference-policy");  // MG-1245: lab qd
            for (const char* k : {"rules", "mode", "profile"})  // MG-757: theory commands
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("bass-weight")) params["bass_weight"] = p.get("bass-weight");
            if (p.has("passage-id")) params["passage_id"] = p.get("passage-id");
            if (p.has("humanize")) params["humanize"] = p.get("humanize");  // MG-757 red-team M1
            if (p.has("groove")) params["groove"] = p.get("groove");  // MG-891: analyze and snapshot
            for (const char* k : {"script", "transcript"})  // MG-697: studio run / replay
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("atomic")) params["atomic"] = true;
            if (p.has("continue-on-error")) params["continue_on_error"] = true;
            if (p.has("tuning")) params["tuning"] = p.get("tuning");  // MG-3538: song create; MG-3549: edit tuning
            if (p.has("layers")) {                                      // MG-3538: song create; a number, else refused by the schema
                auto j = Json::parse(p.get("layers"));
                params["layers"] = j.ok() && j.value().isInt() ? j.value() : Json(p.get("layers"));
            }
            if (row->name.rfind("part ", 0) == 0 && p.has("engine")) params["engine"] = p.get("engine");  // MG-3521, MG-1663
            if (row->name == "part add" && p.has("section")) {  // repeatable here
                Json labels = Json::array();
                for (const auto& label : p.all["section"]) labels.push(label);
                params["section"] = labels;
            }
            if (p.has("fallback")) params["fallback"] = p.get("fallback");  // MG-696: song create
            if (p.has("plan-out")) params["plan_out"] = p.get("plan-out");
            if (p.has("approve")) params["approve"] = true;
            if (p.has("resume")) params["resume"] = true;
            if (p.has("abandon-uncertain")) params["abandon_uncertain"] = true;
            if (p.has("abandon-stored-plan")) params["abandon_stored_plan"] = p.get("abandon-stored-plan");  // MG-4416
            if (p.has("accept-plan-value")) {  // MG-1279: song create, one field per flag, repeatable
                Json fields = Json::array();
                for (const auto& v : p.all["accept-plan-value"]) fields.push(v);
                params["accept_plan_value"] = fields;
            }
            // MG-702/703/746/765: album analysis commands.
            if (p.has("order-profile")) params["order_profile"] = p.get("order-profile");
            if (p.has("album")) params["album"] = p.get("album");
            if (row->name == "album stage" && p.has("check")) {  // MG-4117: reads a written record and opens no project
                if (p.has("project") || p.has("album") || p.has("out") || p.has("input"))
                    return fail("studio.usage.album_stage_check", "--check FILE reads a written record; give it without --project, --album, --out and --input");
                params["check"] = p.get("check");
            }
            if (p.has("approval")) params["approval"] = p.get("approval");  // MG-3825: album bible, album opinion
            if (p.has("base-revision")) baseRevision = p.get("base-revision");
            for (const char* k : {"explain", "info"})  // MG-751: mgl diagnostics --explain, mgl repair --info
                if (p.has(k)) params[k] = p.get(k);
            for (const char* k : {"list", "fixes"})
                if (p.has(k)) params[k] = true;
            addProviderOptions(p.opts, params);  // MG-685
            addKeyOptions(p.opts, params);       // MG-872
            for (const char* k : {"task", "base", "state"})  // MG-688: role run, proposals
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("max-turns")) {
                auto j = Json::parse(p.get("max-turns"));
                params["max_turns"] = j.ok() && j.value().isInt() ? j.value() : Json(p.get("max-turns"));
            }
            // MG-767: studio auto group (--plan, --brief, --budget, --arm, --provider are mapped above).
            if (p.has("mock-script")) params["mock_script"] = p.get("mock-script");
            if (p.has("stop")) params["stop"] = p.get("stop");
            for (const char* k : {"album-brief", "scripts"})  // MG-768: studio auto album
                if (p.has(k)) params[k == std::string("album-brief") ? "album_brief" : "scripts"] = p.get(k);
            if (row->name == "auto album" && p.has("guard")) params["guard"] = p.get("guard");  // chore C57
            if (row->name == "auto run" && p.has("novelty-guard")) params["novelty_guard"] = p.get("novelty-guard");  // MG-1256
            if ((row->name == "auto run" || row->name == "auto album" || row->name == "auto revise") && p.has("key-recheck"))
                params["key_recheck"] = p.get("key-recheck");  // MG-4237
            if (row->name == "role run" && p.has("content-scope")) params["content_scope"] = p.get("content-scope");  // MG-1227
            if (row->name == "role run" && p.has("prices")) {  // MG-1319: one JSON array; anything else is refused by the schema
                if (p.repeated.count("prices")) return fail("studio.usage.repeated_option", cli::repeatedOptionMessage("prices", "studio role run"));
                auto j = Json::parse(p.get("prices"));
                params["prices"] = j.ok() ? j.value() : Json(p.get("prices"));
            }
            if (row->name.rfind("auto ", 0) == 0)
                for (const auto& [opt, key] : {std::pair<const char*, const char*>{"n", "n"}, {"run", "run"}, {"continue-run", "continue_run"}, {"passes", "passes"},
                                                                                         {"album-patience", "album_patience"},
                                                                                         {"album-run", "album_run"}})  // MG-1137: auto log --album-run
                    if (p.has(opt)) {
                        auto j = Json::parse(p.get(opt));
                        params[key] = j.ok() && j.value().isInt() ? j.value() : Json(p.get(opt));
                    }
            if (p.has("trace")) params["trace"] = true;  // MG-922: auto log --trace, --trace-budget, --census-runs
            if (p.has("trace-budget")) {
                auto j = Json::parse(p.get("trace-budget"));
                params["trace_budget"] = j.ok() && j.value().isInt() ? j.value() : Json(p.get("trace-budget"));
            }
            if (p.has("census-runs")) params["census_runs"] = p.get("census-runs");
            if (p.has("events")) params["events"] = true;
            if (p.has("send-rights-confirmed")) params["send_rights_confirmed"] = true;  // MG-4036
            if (p.has("critic")) params["critic"] = p.get("critic");  // MG-731: critique run|list
            for (const char* k : {"critique", "facts"})  // MG-747: critique check
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("facts-song")) params["facts_song"] = p.get("facts-song");
            if (p.has("tool-results")) params["tool_results"] = p.get("tool-results");  // MG-2705: critique check, critique rates
            if (p.has("labelled")) params["labelled"] = p.get("labelled");
            if (row->name == "critique facts" || row->name == "critique s5a") {  // MG-1196: numbers parsed, else the string
                for (const auto& [opt, key] : {std::pair<const char*, const char*>{"target-seconds", "target_seconds"}, {"timeout-s", "timeout_s"}})
                    if (p.has(opt)) {
                        auto j = Json::parse(p.get(opt));
                        params[key] = j.ok() && j.value().isNumber() ? j.value() : Json(p.get(opt));
                    }
                if (p.has("endpoint")) params["endpoint"] = p.get("endpoint");
            }
            for (const char* k : {"classes", "sizes", "arms", "mapping"})  // MG-748: critique counterfactual
                if (p.has(k)) params[k] = p.get(k);
            // MG-927..929 (Round 7 G5b): validity critique-set, paraphrase-audit, plan-fields, levels --summary, theory key
            // --batch, lab check-set.
            for (const auto& [opt, key] : {std::pair<const char*, const char*>{"templates", "templates"}, {"set", "set"}, {"briefs", "briefs"},
                                           {"paraphrases", "paraphrases"}, {"sidecars", "sidecars"}, {"a", "a"}, {"b", "b"}, {"genre-a", "genre_a"},
                                           {"genre-b", "genre_b"}, {"probe", "probe"}, {"genre-probe", "genre_probe"}, {"targets", "targets"},
                                           {"text", "text"}, {"announced", "announced"}, {"inputs", "inputs"}, {"estimator", "estimator"},
                                           {"summary", "summary"}, {"recorded", "recorded"}, {"stratum", "stratum"},
                                           {"min-clusters", "min_clusters"}, {"manifest", "manifest"}, {"regenerate-from", "regenerate_from"},
                                           {"frozen", "frozen"}})
                if (p.has(opt)) params[key] = p.get(opt);
            if (p.has("batch")) params["batch"] = true;
            // MG-924..926: theory fixtures generate | check | check-definitions | write-manifest.
            for (const char* k : {"split", "definitions", "root"})
                if (p.has(k)) params[k] = p.get(k);
            if (row->name.rfind("theory fixtures", 0) == 0 && p.has("version")) {
                auto j = Json::parse(p.get("version"));
                params["version"] = j.ok() && j.value().isInt() ? j.value() : Json(p.get("version"));
            }
            if (p.has("no-regenerate")) params["no_regenerate"] = true;
            if (p.has("self-test")) params["self_test"] = true;
            if (p.has("tools")) params["tools"] = p.get("tools");  // MG-698: toolsafety fuzz
            if (row->name.rfind("stats ", 0) == 0)  // MG-899..MG-902: stats options (numbers and booleans parsed, else the string)
                for (const auto& [opt, key] : {std::pair<const char*, const char*>{"data", "data"}, {"test", "test"}, {"zero-method", "zero_method"},
                                               {"alternative", "alternative"}, {"hl", "hl"}, {"resamples", "resamples"}, {"seed", "seed"},
                                               {"level", "level"}, {"mde-power", "mde_power"}, {"alpha", "alpha"}, {"reps", "reps"},
                                               {"tost-margin", "tost_margin"}, {"p0", "p0"},
                                               {"registry", "registry"}, {"p-file", "p_file"}, {"correction", "correction"}, {"statistic", "statistic"}})
                    if (p.has(opt)) {
                        auto j = Json::parse(p.get(opt));
                        params[key] = j.ok() && (j.value().isNumber() || j.value().isBool()) ? j.value() : Json(p.get(opt));
                    }
            if (row->name.rfind("corpus ", 0) == 0)  // MG-913: corpus census|read|attributes|taxonomy|holdout-verify
                for (const auto& [opt, key] : {std::pair<const char*, const char*>{"sources", "sources"}, {"source", "source"}, {"registry", "registry"},
                                               {"p1", "p1"}, {"json-out", "json_out"}, {"md", "md"}, {"check", "check"},
                                               // MG-1022: the explicit research inputs
                                               {"tuning-prompts", "tuning_prompts"}, {"holdout-prompts", "holdout_prompts"},
                                               {"preregistration", "preregistration"}, {"evidence-build", "evidence_build"}})
                    if (p.has(opt)) params[key] = p.get(opt);
            if (row->name.rfind("stats ", 0) == 0) {  // MG-903..MG-905: entry ids and file paths stay strings
                for (const auto& [opt, key] : {std::pair<const char*, const char*>{"entry", "entry"}, {"experiments", "experiments"},
                                               {"declaration", "declaration_file"}, {"raw", "raw"}, {"manifest", "manifest"},
                                               {"result", "result"}, {"reference-dir", "reference_dir"}, {"record", "record"},
                                               {"record-out", "record_out"}})
                    if (p.has(opt)) params[key] = p.get(opt);
                if (p.has("simulate")) params["simulate"] = true;
            }
            if (p.has("per-tool")) {
                auto j = Json::parse(p.get("per-tool"));
                params["per_tool"] = j.ok() && j.value().isInt() ? j.value() : Json(p.get("per-tool"));
            }
        }

        if (!p.has("request")) {
            // MG-917..919 (Round 7 G3): smf, mgl ablate, plan set and lab control|perturb options.
            for (const char* k : {"a", "b", "what", "layout", "like", "param", "value", "energy", "strength"})
                if (p.has(k)) params[k] = p.get(k);
            if (p.has("drop-report")) params["drop_report"] = p.get("drop-report");
            if (fileInput) params["input"] = *fileInput;
            if (fileInput && row->catalog.params["properties"]["input"]["type"].asString() == "array") {  // MG-3327: a list of files
                params["input"] = Json::array();
                for (const auto& one : p.all["input"]) params["input"].push(one);
            }
            if (row->name.rfind("listen ", 0) == 0)  // MG-1140: listen packet|unblind
                for (const char* k : {"config", "packet", "key-dir", "bin-manifest", "build-branch", "build-commit", "renderer",
                                      "packet-id", "sheet", "locked-sha256", "save-as"})  // MG-5012: save-as
                    if (p.has(k)) {
                        std::string name(k);
                        std::replace(name.begin(), name.end(), '-', '_');
                        params[name] = p.get(k);
                    }
            if (row->name == "listen unblind" && p.has("of-record")) params["of_record"] = true;  // MG-1140
            if (row->name == "proof-d record")  // MG-3592
                for (const char* k : {"budget", "run", "outcomes"})
                    if (p.has(k)) params[k] = p.get(k);
            if (row->name.rfind("audibility ", 0) == 0)  // MG-3608
                for (const char* k : {"parent", "setup", "receipts", "cells", "rule", "template", "kit", "mix", "permit", "root"})
                    if (p.has(k)) params[k] = p.get(k);
            for (const auto& f : row->flags)  // MG-2673: a hyphenated flag maps to its underscore key (--suggest-order)
                if (p.has(f)) {
                    std::string name(f);
                    std::replace(name.begin(), name.end(), '-', '_');
                    params[name] = true;
                }
            for (const auto& v : row->valueOptions)  // MG-3703: after the generic mapping (--list is a flag elsewhere)
                if (p.has(v)) {
                    std::string name(v);
                    std::replace(name.begin(), name.end(), '-', '_');
                    params[name] = p.get(v);
                    const bool alwaysList = row->name.rfind("range ", 0) == 0 && (std::string(v) == "set" || std::string(v) == "scored" || std::string(v) == "variants");
                    if (const auto av = p.all.find(v); av != p.all.end() && (av->second.size() > 1 || alwaysList)) {  // MG-3706: a repeated value option (--set, --scored, --variants) keeps every value
                        Json all = Json::array();
                        for (const auto& one : av->second) all.push(one);
                        params[name] = all;
                    }
                }
        }

        // ---- MG-891: realisation options of analyze and snapshot; MGL plan inputs only, checked before the schema ----
        const bool realises = row->name == "analyze" || row->name == "snapshot";
        gen::EngineMode engineMode = gen::EngineMode::Default;
        if (realises) {
            for (const auto& [opt, code] : {std::pair<const char*, const char*>{"engine-mode", "studio.usage.engine_mode"},
                                            {"humanize", "studio.usage.humanize"}, {"groove", "studio.usage.groove"}})
                if (p.repeated.count(opt)) return fail(code, std::string("--") + opt + " was given more than once");
            if (p.has("engine-mode")) {
                auto m = gen::engineModeFromName(p.get("engine-mode"));
                if (!m) return fail("studio.usage.engine_mode", std::string("--engine-mode must be one of ") + gen::kEngineModeValues);
                engineMode = *m;
            }
            if (p.has("humanize") && p.get("humanize") != "off")
                return fail("studio.usage.humanize", "--humanize takes only off: an MGL plan realisation never humanises");
            if (p.has("groove") && p.get("groove") != "0")
                return fail("studio.usage.groove", "--groove takes only 0: an MGL plan realisation applies no groove");
            const char* songOpt = p.has("project") ? nullptr
                                  : p.has("input") ? "input"
                                  : p.has("score") ? "score"
                                  : p.has("spec")  ? "spec"
                                  : p.has("mgl")   ? "mgl"
                                                   : nullptr;
            const auto songFmt = songOpt ? legacyFormatForPath(p.get(songOpt)) : std::nullopt;
            if (!(songFmt && *songFmt == LegacyFormat::Mgl)) {
                const std::string why = " applies only to realising an MGL plan (--input PLAN.mgl, --mgl or --spec)";
                if (p.has("engine-mode")) return fail("studio.usage.engine_mode", "--engine-mode" + why);
                if (p.has("humanize")) return fail("studio.usage.humanize", "--humanize" + why);
                if (p.has("groove")) return fail("studio.usage.groove", "--groove" + why);
            }
        }

        // ---- MG-3548: no option is dropped ----
        std::map<std::string, std::vector<std::string>> options;
        for (const auto& [name, value] : p.opts) {
            const auto it = p.all.find(name);
            options[name] = it == p.all.end() ? std::vector<std::string>{value} : it->second;
        }
        if (fileInput && p.has("request")) return fail(kInvalidParamsCode, "option --input does not go with --request; put it in the request; nothing was run");
        if (auto v = takeOptions(*row, options, p.has("request"), params); !v.ok()) return fail(v.error().code, v.error().message);

        // ---- MG-684: parameters against the command's catalog schema, before anything opens or runs ----
        if (auto v = validateParams(*row, params); !v.ok()) return fail(v.error().code, v.error().message);

        // ---- determinism: --clock and --seed ----
        std::optional<UtcTime> fixed;
        if (p.has("clock")) {
            std::string clockText = p.get("clock");
            // Accept whole seconds too: 2026-01-01T00:00:00Z means 2026-01-01T00:00:00.000Z.
            if (clockText.size() == 20 && clockText[19] == 'Z' && clockText[10] == 'T') clockText.insert(19, ".000");
            auto t = parseUtc(clockText);
            if (!t.ok()) return fail("studio.usage.clock", "--clock must be a UTC time like 2026-01-01T00:00:00Z (" + t.error().message + ")");
            fixed = t.value();
        }
        std::optional<std::uint64_t> seed;
        if (p.has("seed")) {
            const std::string s = p.get("seed");
            std::uint64_t v = 0;
            bool okSeed = !s.empty() && s.size() <= 20;
            for (char ch : s) okSeed = okSeed && ch >= '0' && ch <= '9';
            if (okSeed) {
                try {
                    v = std::stoull(s);
                } catch (...) {
                    okSeed = false;
                }
            }
            if (!okSeed) return fail("studio.usage.seed", "--seed must be a whole number from 0 to 18446744073709551615");
            seed = v;
        }
        auto rng = std::make_shared<SplitMix>(SplitMix{seed.value_or(std::random_device{}() ^ (std::uint64_t(std::random_device{}()) << 32))});
        IdGenerator ids(
            [fixed]() -> std::int64_t { return fixed ? fixed->ms : utcNow().ms; },
            [rng](std::uint8_t* buf, std::size_t n) {
                for (std::size_t i = 0; i < n; ++i) buf[i] = static_cast<std::uint8_t>(rng->next() >> 56);
                return true;
            });
        WorkspaceService::Clock clock;
        if (fixed) clock = [t = *fixed] { return t; };

        // ---- open the song ----
        const bool hasProject = p.has("project");
        if (row->refusesHoldout)
            for (const char* k : {"project", "input", "score", "out"})
                if (p.has(k) && !analysis::corpus::holdoutGuard(p.get(k)).ok())
                    return fail("studio.refused.holdout_path", std::string("--") + k + " names the sealed holdout or its backup; nothing was opened");
        // MG-668: --score FILE is the song, exactly like --input FILE; never together with --project or --input.
        if (p.has("score") && (hasProject || p.has("input")))
            return fail("studio.usage.song", "give the song once: --score FILE, --input FILE or --project DIR");
        // MG-667: --spec FILE (a generator spec) also opens the song when neither --project nor --input is given.
        const bool scoreAsInput = !hasProject && !p.has("input") && p.has("score");
        const bool specAsInput = !hasProject && !p.has("input") && !scoreAsInput && p.has("spec");
        // MG-691: --mgl FILE opens the song like --input for analyze and metrics only; album add-track reads it with
        // --project, and plan and reproduce (MG-686, MG-670) read --mgl as their own plan file beside the song.
        const bool mglOpensSong = row->name == "metrics" || row->name.rfind("analyze", 0) == 0;
        if (p.has("mgl") && mglOpensSong && (hasProject || p.has("input") || p.has("score")))
            return fail("studio.usage.song", "give the song once: --mgl FILE, --input FILE or --project DIR");
        const bool mglAsInput = !hasProject && !p.has("input") && !scoreAsInput && !specAsInput && p.has("mgl") && mglOpensSong;
        const bool hasInput = p.has("input") || specAsInput || scoreAsInput || mglAsInput;
        if (hasProject && hasInput) return fail("studio.usage.song", "give either --project DIR or --input FILE, not both");
        const bool songless = !hasProject && !hasInput && row->songOptional;  // MG-677
        if (!hasProject && !hasInput && !songless) return fail("studio.usage.song", "give --project DIR or --input FILE");
        if ((hasProject || row->needsPersistentStore) && !host.openProject)
            return fail("studio.host.no_persistent_store",
                        host.program + " has no persistent project store; use midigenesis_ws for --project, or --input FILE here");
        if (row->needsPersistentStore && !hasProject)
            return fail("studio.host.no_persistent_store", "'" + row->name + "' needs a persistent project (--project DIR)");
        const bool write = row->writes && row->writes(params);

        std::unique_ptr<MemoryWorkspaceStore> memory;
        ProjectAccess access;
        std::optional<std::string> inputFamily;  // MG-897
        mgl::FamilyCounts inputFamilyCounts;
        std::optional<WorkspaceService> svc;
        std::string projectDir;
        bool mglSong = false;  // MG-891: the song is the realisation of an MGL plan
        if (hasProject) {
            projectDir = p.get("project");
            auto a = host.openProject(projectDir, write, o.dryRun);
            if (!a.ok()) return fail(a.error().code, a.error().message);
            access = std::move(a).take();
            if (!access.note.empty()) err << access.note << "\n";  // MG-5235
            damageStore = access.store;  // MG-4114
            // MG-883: a pinned run (--seed and --clock) on a project derives its identifier stream from the number of
            // stored events created at the pinned clock, so a repeated pinned run never re-mints an earlier run's
            // identifiers; a first pinned run (ordinal 0) is unchanged.
            if (fixed && seed) {
                auto rd = access.store->read();
                if (!rd.ok()) return fail(rd.error().code, rd.error().message);
                auto ordinal = pinnedRunOrdinal(*rd.value(), *fixed);
                if (!ordinal.ok()) return fail(ordinal.error().code, ordinal.error().message);
                *rng = SplitMix{pinnedRunSeed(*seed, ordinal.value())};
            }
            auto s = WorkspaceService::open(*access.store, ids, clock);
            if (!s.ok()) return fail(s.error().code, s.error().message);
            svc.emplace(std::move(s).take());
        } else if (songless) {
            memory = std::make_unique<MemoryWorkspaceStore>();
            auto s = WorkspaceService::create(*memory, "studio", ids, clock);
            if (!s.ok()) return fail(s.error().code, s.error().message);
            svc.emplace(std::move(s).take());
        } else {
            const std::string input = scoreAsInput ? p.get("score") : specAsInput ? p.get("spec") : mglAsInput ? p.get("mgl") : p.get("input");
            auto fmt = legacyFormatForPath(input);
            if (!fmt) return fail("studio.usage.input_format", "--input must be a .mgl, .json (MGL plan), .mid, .midi or .mgproj file");
            mglSong = *fmt == LegacyFormat::Mgl;
            // MG-897: --engine-family realises an MGL plan with the named engine family (absent: as before).
            gen::EngineFamily family = gen::EngineFamily::Declared;
            if (p.has("engine-family")) {
                auto f = gen::engineFamilyFromName(p.get("engine-family"));
                if (!f) return fail("studio.usage.engine_family", std::string("--engine-family must be one of ") + gen::kEngineFamilyValues);
                family = *f;
            }
            auto read = readLegacy(input, *fmt, seed.value_or(1), engineMode, family);  // MG-891: the mode reaches the realisation only
            if (!read.ok()) return fail(read.error().code, read.error().message);
            if (p.has("engine-family") && *fmt == LegacyFormat::Mgl) {
                inputFamily = gen::engineFamilyName(family);
                inputFamilyCounts = read->familyCounts;
            }
            memory = std::make_unique<MemoryWorkspaceStore>();
            auto s = WorkspaceService::create(*memory, read->title.empty() ? std::string("studio") : read->title, ids, clock);
            if (!s.ok()) return fail(s.error().code, s.error().message);
            svc.emplace(std::move(s).take());
            auto imported = importLegacy(*svc, read.value(), std::nullopt, hostActor(ws::Host::Cli));
            if (!imported.ok()) return fail(imported.error().code, imported.error().message);
            for (const auto& w : read->warnings) o.warnings.push_back("input: " + w);
        }

        Invocation inv(*svc, params);
        inv.dryRun = o.dryRun;
        inv.inputEngineFamily = inputFamily;  // MG-897
        inv.inputFamilyCounts = inputFamilyCounts;
        inv.baseRevision = baseRevision;
        inv.seed = seed;  // MG-686
        inv.engineMode = engineMode;  // MG-891
        inv.mglRealisation = mglSong;
        inv.ids = &ids;
        inv.now = [fixed]() { return fixed ? *fixed : utcNow(); };
        inv.allowLockOverride = p.has("allow-lock-override");
        inv.projectDir = projectDir;
        inv.registry = &registry;  // MG-697
        if (p.has("clock")) inv.clock = p.get("clock");
        if (hasInput) inv.inputPath = scoreAsInput ? p.get("score") : specAsInput ? p.get("spec") : p.get("input");
        inv.store = hasProject ? access.store.get() : memory.get();  // MG-691
        inv.host = &host;  // MG-872, MG-691
        inv.in = &in;
        inv.err = &err;  // MG-688
        inv.arrived = &arrived;  // MG-4363
        if (p.has("request") && p.get("request") != "-") inv.alsoReads.push_back(p.get("request"));  // MG-4917

        // ---- base revision (compare-and-run) ----
        if (baseRevision) {
            auto snap = svc->snapshot(inv.branch());
            if (!snap.ok()) return fail(snap.error().code, snap.error().message);
            if (snap->revision.id.str() != *baseRevision)
                return fail("ws.service.stale", "base_revision " + *baseRevision + " is not the head of '" + inv.branch() +
                                                    "' (head is " + snap->revision.id.str() + "); nothing was changed");
        }

        auto result = row->handler(inv);
        if (result.ok() && !songless && inv.params["out"].isString() && !inv.params["out"].asString().empty())  // MG-4340
            if (const std::string note = privateFileNote(svc->presentPrivateMarks().marks); !note.empty()) inv.warnings.push_back("private_parts: " + note);
        for (auto& w : inv.warnings) o.warnings.push_back(std::move(w));
        if (!songless) fillHead(*svc, inv.branch(), o);
        if (!result.ok()) {
            o.error = result.error();
            if (damageStore) o.error->message = withDamageContext(*damageStore, o.error->code, o.error->message);  // MG-4114
            o.result = std::move(inv.errorResult);  // MG-690; emit adds the replies (MG-4205, MG-4363)
            return emit(o, json, out, err);
        }
        o.result = std::move(result).take();
        if (row->printsText && o.result->contains("text") && (*o.result)["text"].isString()) o.text = (*o.result)["text"].asString();  // MG-1196
        return emit(o, json, out, err);
    } catch (const std::exception& e) {  // MG-4363: after a send, the reply is returned and the message is true
        arrived.resultLost();
        return fail("studio.internal", std::string("unexpected failure: ") + e.what() + "; " +
                                           (arrived.replies.empty() ? std::string("nothing further was written") : arrived.arrivedNote()));
    } catch (...) {
        arrived.resultLost();
        return fail("studio.internal", "unexpected failure; " + (arrived.replies.empty() ? std::string("nothing further was written") : arrived.arrivedNote()));
    }
}

// ---------------- MG-697: one request against an opened song ----------------
Executed executeRequest(const Registry& registry, WorkspaceService& service, const Json& request, const RequestOptions& options) {
    Executed ex;
    ArrivedReplies arrived;  // MG-4363: outside the try
    Json env = Json::object();
    env["schema"] = kEnvelopeSchema;
    env["command"] = Json();
    std::vector<std::string> warnings;
    auto finish = [&](std::optional<Error> error, std::optional<Json> result, const std::string& branch) {
        result = withArrived(std::move(result), &arrived, error.has_value());  // MG-4205, MG-4363
        for (const ArrivedReply* r : arrived.unaccounted()) ex.received.push_back(*r);  // MG-4363: for studio run and replay
        env["ok"] = !error.has_value();
        if (error) {
            Json e = Json::object();
            e["code"] = error->code;
            e["message"] = error->message;
            env["error"] = e;
            if (result) env["result"] = *result;
        } else {
            env["result"] = result ? *result : Json::object();
        }
        env["revision"] = Json();
        env["content_hash"] = Json();
        if (!branch.empty()) {
            auto snap = service.snapshot(branch);
            if (snap.ok()) {
                env["revision"] = snap->revision.id.str();
                env["content_hash"] = snap->revision.envelopeHash;
            }
        }
        Json w = Json::array();
        for (const auto& s : warnings) w.push(s);
        env["warnings"] = w;
        env["dry_run"] = options.dryRun;
        ex.exit = error ? exitCodeFor(error->code) : kExitOk;
        ex.envelope = env;
        return ex;
    };
    try {
        if (!request.isObject() || !request["command"].isString())
            return finish(Error{"studio.parse.request", "the request must be an object with a string 'command'"}, std::nullopt, {});
        if (request.contains("schema") && request["schema"].asString() != kEnvelopeSchema)
            return finish(Error{"studio.parse.schema", std::string("the request schema must be ") + kEnvelopeSchema}, std::nullopt, {});
        if (request.contains("params") && !request["params"].isObject())
            return finish(Error{"studio.parse.params", "'params' must be a JSON object"}, std::nullopt, {});
        if (request.contains("base_revision") && !request["base_revision"].isString())
            return finish(Error{"studio.parse.request", "'base_revision' must be a string"}, std::nullopt, {});
        const CommandRow* row = registry.find(request["command"].asString());
        if (!row) return finish(Error{"studio.usage.unknown_command", "unknown studio command '" + request["command"].asString() + "'"}, std::nullopt, {});
        env["command"] = row->name;
        const Json params = request.contains("params") ? request["params"] : Json::object();
        if (auto v = validateParams(*row, params); !v.ok()) return finish(v.error(), std::nullopt, {});
        if (row->needsPersistentStore && options.projectDir.empty())
            return finish(Error{"studio.host.no_persistent_store", "'" + row->name + "' needs a persistent project (--project DIR)"}, std::nullopt, {});
        Invocation inv(service, params);
        inv.dryRun = options.dryRun;
        inv.allowLockOverride = options.allowLockOverride;
        inv.projectDir = options.projectDir;
        inv.seed = options.seed;
        inv.clock = options.clock;
        inv.inputPath = options.inputPath;
        inv.registry = &registry;
        inv.alsoReads = options.alsoReads;  // MG-4917
        inv.store = options.store;  // MG-767
        inv.ids = options.ids;
        inv.now = options.now;
        inv.arrived = &arrived;  // MG-4363
        if (request.contains("base_revision")) inv.baseRevision = request["base_revision"].asString();
        const std::string branch = inv.branch();
        if (inv.baseRevision) {
            auto snap = service.snapshot(branch);
            if (!snap.ok()) return finish(snap.error(), std::nullopt, branch);
            if (snap->revision.id.str() != *inv.baseRevision)
                return finish(Error{"ws.service.stale", "base_revision " + *inv.baseRevision + " is not the head of '" + branch + "' (head is " +
                                                            snap->revision.id.str() + "); nothing was changed"},
                              std::nullopt, branch);
        }
        auto result = row->handler(inv);
        for (auto& w : inv.warnings) warnings.push_back(std::move(w));
        if (!result.ok()) return finish(result.error(), std::move(inv.errorResult), branch);
        return finish(std::nullopt, std::move(result).take(), branch);
    } catch (const std::exception& e) {
        arrived.resultLost();  // MG-4363
        return finish(Error{"studio.internal", std::string("unexpected failure: ") + e.what() + (arrived.replies.empty() ? std::string() : "; " + arrived.arrivedNote())},
                      std::nullopt, {});
    }
}

}  // namespace mg::studio
