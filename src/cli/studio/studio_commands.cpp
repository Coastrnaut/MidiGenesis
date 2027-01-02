// Built-in studio commands (MG-662, R6-061): info, snapshot, do. Later features add one studio_<name>.cpp each and
// one row through their own add function called from addBuiltinCommands; every row fills its catalog record (MG-684:
// row.catalog, see studio_core.h) and then regenerates tests/resources/generated/reference/cli/command-catalog.md. Qt-free.
// Where the commands live: each add*Commands function named in addBuiltinCommands is declared in studio_core.h with
// its file (studio_<name>.cpp in this folder; the role and tool-safety families, which use the MCP tool registry, in
// src/mcp/studio, rule cli-core-only). Workspace commands reached through `studio do` are a separate table
// (src/workspace/commands.cpp); MCP tools are registered in src/mcp/tool_registry.cpp.
#include <filesystem>

#include "studio_core.h"
#include "studio_toolsafety.h"  // MG-1355: addLabProposeFuzzCommand

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

using namespace mg::ws;

namespace {

Result<Json> fromError(const Error& e) { return Result<Json>(e); }

Json headJson(const Snapshot& s) {
    Json h = Json::object();
    h["branch"] = s.branch.name;
    h["revision"] = s.revision.id.str();
    h["sequence"] = Json(static_cast<std::uint64_t>(s.revision.sequence));
    h["content_hash"] = s.revision.envelopeHash;
    return h;
}

Result<Json> cmdInfo(Invocation& inv) {
    WorkspaceService& svc = inv.service;
    Json j = Json::object();
    Json w = Json::object();
    w["id"] = svc.info().id.str();
    w["title"] = svc.info().title;
    w["createdAt"] = formatUtc(svc.info().createdAt);
    w["schemaVersion"] = svc.info().schemaVersion;
    j["workspace"] = w;
    auto branches = svc.branches();
    if (!branches.ok()) return fromError(branches.error());
    Json arr = Json::array();
    for (const auto& b : branches.value()) arr.push(branchToJson(b));
    j["branches"] = arr;
    auto snap = svc.snapshot(inv.branch());
    if (!snap.ok()) return fromError(snap.error());
    j["head"] = headJson(snap.value());
    return j;
}

std::string lowerExt(const std::string& path) {
    std::string e = mg::pathFromUtf8(path).extension().string();
    for (auto& ch : e) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return e;
}

Result<Json> cmdSnapshot(Invocation& inv) {
    WorkspaceService& svc = inv.service;
    const Json& rev = inv.params["revision"];
    if (rev.isString() && inv.params["branch"].isString())
        return Result<Json>::fail("studio.usage.snapshot", "give either --branch or --revision, not both");
    auto snap = rev.isString() ? svc.snapshotAt(rev.asString()) : svc.snapshot(inv.branch());
    if (!snap.ok()) return fromError(snap.error());
    if (inv.params["out"].isString()) snap->envelope.score = ws::withPresentPrivateMarks(std::move(snap->envelope.score), svc.presentPrivateMarks().marks);  // MG-4340
    const Composition& score = snap->envelope.score;
    Json j = headJson(snap.value());
    j["score_hash"] = snap->revision.scoreHash;
    std::uint64_t notes = 0;
    for (const auto& t : score.tracks) notes += t.notes.size();
    j["tracks"] = Json(static_cast<std::uint64_t>(score.tracks.size()));
    j["notes"] = Json(notes);
    const Json& outParam = inv.params["out"];
    if (outParam.isString()) {
        const std::string path = outParam.asString();
        std::string format = inv.params["format"].asString();
        if (format.empty()) {
            const std::string e = lowerExt(path);
            format = (e == ".mid" || e == ".midi") ? "mid" : e == ".mgproj" ? "mgproj" : e == ".json" ? "json" : "";
        }
        if (format != "mid" && format != "mgproj" && format != "json")
            return Result<Json>::fail("studio.usage.format", "unknown output format; use --format mid, mgproj or json (or a .mid, .mgproj or .json name)");
        std::string bytes;
        midi::SmfExportReport smfReport;  // MG-891: same-pitch overlaps the SMF writer shortened
        if (format == "mgproj") {
            bytes = projectText(score);
            if (auto st = checkProjectText(bytes); !st.ok()) return Result<Json>::fail("studio.export.too_large", st.error().message);  // MG-4922
        } else if (format == "json") {
            bytes = toJson(score).dump();  // canonical score bytes (sorted keys); hash = the version's score hash
        } else {
            const auto smf = midi::writeSmf(midi::compositionToSmf(score, midi::SmfExportVersion::V3, &smfReport));
            bytes.assign(smf.begin(), smf.end());
        }
        if (bytes.empty()) return Result<Json>::fail("studio.export.empty", "the realised output is empty; nothing was written");
        auto written = inv.writeOutput(path, bytes, format);
        if (!written.ok()) return written;
        j["output"] = written.value();
        if (!inv.projectDir.empty()) j["output"]["not_kept"] = ws::rescueNoteResultJson(ws::rescueNote(svc, snap->revision.id));  // MG-1624
        if (format == "mid") j["output"]["overlap_rewrites"] = Json(static_cast<std::uint64_t>(smfReport.rewrites.size()));
        if (format == "mid") {  // MG-4292: each muted part written into the file (snapshot has no --exclude-muted)
            Json muted = Json::array();
            for (const auto& line : exporter::mutedPartLines(score, false, false)) muted.push(line);
            if (muted.size() > 0) j["muted_parts"] = muted;
        }
    }
    if (inv.mglRealisation) j["realisation"] = realisationJson(inv, score);  // MG-891
    return j;
}

std::string doCommandName(const Json& params) {
    if (params["command"].isString()) return params["command"].asString();
    const Json& a = params["args"];
    if (a.isArray() && a.size() > 0 && a.asArray()[0].isString()) return a.asArray()[0].asString();
    return {};
}

bool isWriteCommand(std::string_view name) {
    return name == "branch.create" || name == "change.commit" || name == "revision.restore" || name == "checkpoint.create";
}

Result<Json> cmdDo(Invocation& inv) {
    const std::string name = doCommandName(inv.params);
    if (name.empty()) return Result<Json>::fail("studio.usage.do_command", "name the workspace command: studio do <command>");
    const Json& sub = inv.params["params"];
    if (!sub.isNull() && !sub.isObject()) return Result<Json>::fail("studio.parse.params", "the workspace command params must be an object");
    const Json request = makeCommand(name, sub.isObject() ? sub : Json::object());
    const Json response = executeCommand(inv.service, request, ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
    if (!response["ok"].asBool())
        return Result<Json>::fail(response["error"]["code"].asString(), response["error"]["message"].asString());
    return response["result"];
}

}  // namespace

namespace {

// Catalog records (MG-684, R6-062): parsed from literal JSON; a literal that does not parse leaves the record incomplete,
// which core.r6_studio_catalog_schema reports.
Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

const char* kHeadProps =
    R"("branch": {"type": "string"}, "revision": {"type": "string"}, "sequence": {"type": "integer", "minimum": 0},
       "content_hash": {"type": "string"})";

CatalogInfo infoCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"}}})");
    c.output = schemaOf((std::string(R"({"type": "object", "required": ["workspace", "branches", "head"], "properties": {
        "workspace": {"type": "object", "required": ["id", "title", "createdAt", "schemaVersion"], "properties": {
            "id": {"type": "string"}, "title": {"type": "string"}, "createdAt": {"type": "string"}, "schemaVersion": {"type": "integer"}}},
        "branches": {"type": "array", "items": {"type": "object", "required": ["id", "name", "kind"], "properties": {
            "id": {"type": "string"}, "name": {"type": "string"}, "kind": {"type": "string"}}}},
        "head": {"type": "object", "required": ["branch", "revision", "sequence", "content_hash"], "properties": {)") +
                         kHeadProps + "}}}}")
                            .c_str());
    c.sideEffect = "read";
    c.examples = {{{"studio", "info", "--input", "{song}", "--json"}, 0, "identity, branches and head of the song loaded from a file"}};
    return c;
}

CatalogInfo snapshotCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"},
        "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision token instead of a branch head"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "output file outside the project"},
        "format": {"type": "string", "enum": ["mid", "mgproj", "json"], "description": "output format, default from the file name"},
        "overwrite": {"type": "boolean", "description": "replace an existing output file"},
        "engine_mode": {"type": "string", "enum": ["default", "boundary-aware"], "description": "realise the MGL plan in this engine mode; MGL plan inputs only, MG-891"},
        "humanize": {"type": "string", "enum": ["off"], "description": "assert the unhumanised realisation; MGL plan inputs only"},
        "groove": {"type": "string", "enum": ["0"], "description": "assert no groove; MGL plan inputs only"}}})");
    c.output = schemaOf((std::string(R"({"type": "object", "required": ["branch", "revision", "sequence", "content_hash", "score_hash", "tracks", "notes"],
        "properties": {)") +
                         kHeadProps + R"(, "score_hash": {"type": "string"}, "tracks": {"type": "integer", "minimum": 0},
        "notes": {"type": "integer", "minimum": 0},
        "output": {"type": "object", "required": ["format", "bytes", "sha256", "written"], "properties": {
            "format": {"type": "string"}, "bytes": {"type": "integer", "minimum": 0}, "sha256": {"type": "string"},
            "written": {"type": "boolean"},
            "overlap_rewrites": {"type": "integer", "minimum": 0, "description": "SMF output: same-pitch overlaps the writer shortened, so the file differs from the realised notes there"},
            "not_kept": {"type": "object", "required": ["text"], "description": "with --project: what stays only in the song workspace; complete is false when there may be more than was counted, MG-1624", "properties": {
                "other_versions": {"type": "integer", "minimum": 0}, "other_branches": {"type": "integer", "minimum": 0},
                "pending_proposals": {"type": "integer", "minimum": 0}, "saved_drafts": {"type": "integer", "minimum": 0},
                "unreadable_drafts": {"type": "integer", "minimum": 0}, "complete": {"type": "boolean"}, "text": {"type": "string"}, "error": {"type": "string"}}}}},
        "realisation": {"type": "object", "description": "MGL plan input: source mgl_plan, seed, engine_mode, humanize off, groove 0"}}})")
                            .c_str());
    c.sideEffect = "read";  // the song is never changed; --out writes a copy outside the project
    c.examples = {{{"studio", "snapshot", "--input", "{song}", "--out", "{outdir}/song.mid", "--json"}, 0,
                   "realise the head as a Standard MIDI File in a new output file"}};
    return c;
}

CatalogInfo doCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"({"type": "object", "additionalProperties": false, "required": ["command"], "properties": {
        "command": {"type": "string", "minLength": 1, "maxLength": 64, "description": "mg.workspace.command/1 command name, e.g. branch.list"},
        "params": {"type": "object", "description": "that command's own params"},
        "args": {"type": "array", "maxItems": 16, "items": {"type": "string", "maxLength": 256}},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head the envelope reports"}}})");
    c.output = schemaOf(R"({"type": "object", "description": "the workspace command's result object"})");
    c.sideEffect = "write";  // a writing workspace command (branch.create, change.commit, ...) changes the song
    c.examples = {{{"studio", "do", "branch.list", "--input", "{song}", "--json"}, 0, "run the read-only workspace command branch.list"}};
    return c;
}

CommandRow withCatalog(CommandRow row, CatalogInfo info) {
    row.catalog = std::move(info);
    return row;
}

}  // namespace

void addBuiltinCommands(Registry& r) {
    r.add(withCatalog({"info", "workspace identity, branches and the head of the addressed branch", nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdInfo},
                      infoCatalog()));
    r.add(withCatalog({"snapshot", "head (or --revision) summary; --out FILE realises it as SMF, score JSON or project file", nullptr, false,
                       {0, 1, 2, 3, 4, 5, 6, 7}, cmdSnapshot},
                      snapshotCatalog()));
    r.add(withCatalog({"do", "run one mg.workspace.command/1 command as the person (--params: its params)",
                       [](const Json& params) { return isWriteCommand(doCommandName(params)); }, false, {0, 1, 2, 3, 4, 5, 7}, cmdDo},
                      doCatalog()));
    addAnalyzeSeedsCommand(r);  // MG-667
    addAnalyzeSeedsCompareCommand(r);  // MG-2630
    addAnalyzeLeapsCommand(r);  // MG-2630
    addAuditCommands(r);
    addProviderCommands(r);  // MG-685
    addKeysCommands(r);  // MG-872
    addRoleCommands(r);  // MG-688
    addProposalCommands(r);  // MG-688
    addCritiqueCommands(r);  // MG-731
    addCritiqueCheckCommand(r);  // MG-747
    addCritiqueCounterfactualCommand(r);  // MG-748
    addCritiqueConsistencyCommand(r);  // MG-749
    addCritiqueS5aCommands(r);  // MG-1196
    addAdherenceCommand(r);  // MG-668
    addHarmonyCommand(r);  // MG-2303
    addToolSafetyCommands(r);  // MG-692
    addAlbumExportCommands(r);  // MG-691
    addAlbumRelationsCommand(r);  // MG-759
    addBenchCommand(r);  // MG-719
    addMetricCardCommand(r);  // MG-730
    addMetricDetailsCommand(r);  // MG-2997
    addMetricsBatchCommand(r);  // MG-3703
    addRangeCommands(r);        // MG-3706
    addScreenCommand(r);  // MG-669
    addBranchCommands(r);    // MG-690
    addStorageCommands(r);   // MG-4263
    addPlanCommands(r);      // MG-686
    addEditCommands(r);      // MG-689
    addPrivateCommands(r);   // MG-4341
    addLyricCommands(r);     // MG-4123
    addPartCommands(r);      // MG-3521, MG-1663
    addMotifCommands(r);     // MG-4151
    addReproduceCommand(r);  // MG-670
    addLabCommand(r);  // MG-720
    addLabSweepCommand(r);  // MG-3362
    addLabProposeFuzzCommand(r);  // MG-1355 (src/mcp/studio/studio_lab_propose_fuzz.cpp, declared in studio_toolsafety.h)
    addTheoryCommands(r);    // MG-757
    addHarmonyNotesCommand(r);  // MG-3320
    addSongMeasureCommands(r);  // MG-1647..1649
    addSongReportCommands(r);   // MG-3039, MG-2992, MG-3048
    addSongReplayCommand(r);    // MG-2609
    addAlbumRecordCommand(r);   // MG-3038
    addAlbumStageCommand(r);    // MG-3823
    addAlbumBibleCommands(r);   // MG-3825
    addTheoryFixturesCommands(r);  // MG-924..926
    addScriptCommands(r);    // MG-697
    addSongCommands(r);      // MG-696
    addValidityCommands(r);  // MG-722
    addValiditySetCommands(r);  // MG-927..929
    addMglCommands(r);       // MG-751
    addAlbumArcCommand(r);   // MG-702
    addAlbumTimbreCommand(r);  // MG-2667
    addAlbumMotifMapCommand(r);  // MG-703
    addAlbumLinksCommand(r);  // MG-1234
    addAlbumDuplicatesCommand(r);  // MG-746
    addAlbumRepriseCommand(r);  // MG-3338
    addAlbumSequenceCommand(r);  // MG-765
    addAlbumBoundariesCommand(r);  // MG-1422
    addAlbumSeamWindowCommand(r);  // MG-1983
    addAlbumBibleCheckCommand(r);  // MG-1984
    addAlbumCueCommands(r);  // MG-2204
    addAlbumFindingsCommand(r);  // MG-1419
    addAutoCommands(r);      // MG-767
    addAnalyzeFormScoreCommand(r);  // MG-920
    addAnalyzeFormReviewCommand(r);  // MG-4172
    addLabAttributesCommand(r);  // MG-923
    addLabSeamTableCommand(r);  // MG-921
    addLabLockCasesCommand(r);  // MG-922
    addListenCommands(r);  // MG-1140
    addMusicInputCommands(r);  // MG-917..919
    addSmfRisksCommand(r);  // MG-3334
    addPreviewOutcomesCommand(r);  // MG-3327
    addCorpusCommands(r);    // MG-913
    addChartCommands(r);     // MG-3572..3574
    addProofDCommands(r);    // MG-3592
    addAudibilityCommands(r);  // MG-3608
    addSoundCommands(r);       // MG-3678
    addStatsCommands(r);     // MG-898..MG-902
}

}  // namespace mg::studio
