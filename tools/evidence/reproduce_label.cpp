// `mg_evidence reproduce label` (Round 8 MG-1162). Reads one leg input (mg.reproduce_leg_input/1), the leg's MG-954
// track document (midigenesis.r7.reproduce_track.v1 or .v2) when it ran, and the RP-222 leg map (protocol.tsv), and writes one
// leg record (mg.reproduce_leg/1). The rules, first match wins (FR-016):
//
//   origin:  did not run -> not_run; patched -> patched; Windows on the record host -> same-host; WSL host -> WSL host
//            and toolchain change; macOS with its own build log and host record (FR-015) -> independent (verified);
//            other macOS or native Linux -> same-team cross-platform (independence not verified). A Windows leg off the
//            record host is refused (FR-017): no label is invented.
//   outcome: did not run, patched or inputs missing -> unavailable; no compared entry -> unavailable; any failed or
//            not reproduced entry -> failed; any reproduced within tolerance entry -> tolerance; otherwise exact.
//
// Patched (FR-009): the build lists an applied patch, or its source_tree_hash differs from the tree of source_sha
// (`git rev-parse <sha>^{tree}` in --root). label_conflict (FR-018) is yes when the origin is not allowed for the leg
// id in the protocol file (patched and not_run always are) or the id is not there. Exit codes follow the MG-1023 table:
// 0 written, 7 refused, 2 usage, 3 write error.
#include "reproduce_label.h"

#include "canonjson.h"
#include "files.h"
#include "proc.h"
#include "refusals.h"

#include <array>
#include <map>
#include <sstream>

namespace mgevidence {

namespace {

using mg::Json;

constexpr const char* kSchema = "mg.reproduce_leg/1";
constexpr const char* kInputSchema = "mg.reproduce_leg_input/1";
// Both versions give the same entries and labels; v2 (MG-1115) only adds the commit of the rules.
constexpr const char* kTrackSchemaV1 = "midigenesis.r7.reproduce_track.v1";
constexpr const char* kTrackSchemaV2 = "midigenesis.r7.reproduce_track.v2";

const char* const kSameHost = "same-host";
const char* const kWsl = "WSL host and toolchain change";
const char* const kIndependent = "independent (verified)";
const char* const kSameTeam = "same-team cross-platform (independence not verified)";
const char* const kPatched = "patched";
const char* const kNotRun = "not_run";

// The MG-954 track tokens and their FR-011 spellings (one to one, FR-018).
const std::array<std::pair<const char*, const char*>, 4> kVerdicts = {{{"reproduced", "reproduced"},
                                                                       {"reproduced_within_tolerance", "reproduced within tolerance"},
                                                                       {"failed", "failed"},
                                                                       {"not_reproduced", "not reproduced"}}};

[[noreturn]] void refuse(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.refused." + code, message);
}

Json readJson(const fs::path& p, const std::string& what) {
    const auto bytes = readBytes(p);
    if (!bytes) refuse("unreadable", what + " cannot be read: " + pathToUtf8(p));
    auto j = Json::parse(*bytes);
    if (!j.ok() || !j.value().isObject()) refuse("unreadable", what + " is not a JSON object: " + pathToUtf8(p));
    return j.value();
}

std::string str(const Json& o, const char* key) { return o.contains(key) && o[key].isString() ? o[key].asString() : std::string(); }
bool flag(const Json& o, const char* key) { return o.contains(key) && o[key].isBool() && o[key].asBool(); }

std::string trimmed(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

// protocol.tsv: `leg_id<TAB>allowed_origins`, labels separated by `|`.
std::map<std::string, std::vector<std::string>> readProtocol(const fs::path& p) {
    const auto bytes = readBytes(p);
    if (!bytes) refuse("unreadable", "protocol file cannot be read: " + pathToUtf8(p));
    std::map<std::string, std::vector<std::string>> legs;
    std::istringstream in(*bytes);
    std::string line;
    int n = 0;
    while (std::getline(in, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (n == 1) {
            if (line != "leg_id\tallowed_origins") refuse("protocol", "protocol file line 1: bad header");
            continue;
        }
        if (line.empty()) continue;
        const auto tab = line.find('\t');
        if (tab == std::string::npos) refuse("protocol", "protocol file line " + std::to_string(n) + ": missing field");
        std::vector<std::string> allowed;
        std::string rest = line.substr(tab + 1);
        for (std::size_t at = 0;;) {
            const auto bar = rest.find('|', at);
            allowed.push_back(rest.substr(at, bar == std::string::npos ? std::string::npos : bar - at));
            if (bar == std::string::npos) break;
            at = bar + 1;
        }
        legs[line.substr(0, tab)] = allowed;
    }
    return legs;
}

// FR-015: both files exist beside the leg input (or absolute), hash to the given values, and the build log names the
// leg's source_sha.
bool macosEvidence(const Json& leg, const fs::path& legDir, const std::string& sourceSha) {
    const Json* logRef = leg.contains("macos_build_log") ? &leg["macos_build_log"] : nullptr;
    const Json* hostRef = leg.contains("macos_host_record") ? &leg["macos_host_record"] : nullptr;
    if (!logRef || !hostRef || !logRef->isObject() || !hostRef->isObject()) return false;
    for (const Json* ref : {logRef, hostRef}) {
        const std::string path = str(*ref, "path"), sha = str(*ref, "sha256");
        if (path.empty() || sha.empty()) return false;
        const fs::path p = pathFromUtf8(path).is_absolute() ? pathFromUtf8(path) : legDir / pathFromUtf8(path);
        const auto got = fileSha256(p);
        if (!got || *got != sha) return false;
        if (ref == logRef) {
            const auto bytes = readBytes(p);
            if (!bytes || sourceSha.empty() || bytes->find(sourceSha) == std::string::npos) return false;
        }
    }
    return true;
}

struct Derived {
    std::string origin, outcome, patchStatus, patchReason;
    Json verdicts = Json::array();
    std::map<std::string, std::int64_t> counts;
};

}  // namespace

Command reproduceLabelCommand() {
    Command c;
    c.name = "reproduce label";
    c.summary = "label one reproduction leg: one origin label and one outcome label with its identity (MG-1162)";
    c.schema = kSchema;
    c.usage = "--leg LEG.json [--track TRACK.json] --protocol PROTOCOL.tsv --out RECORD.json [--claim-origin LABEL] [--root DIR]";
    c.valueOptions = {"leg", "track", "protocol", "out", "claim-origin", "root"};
    c.run = [](const Args& a) {
        for (const char* req : {"leg", "protocol", "out"})
            if (!a.value(req))
                throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("the following arguments are required: --") + req);
        const fs::path root = fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal();
        const fs::path out = fs::absolute(pathFromUtf8(*a.value("out"))).lexically_normal();
        // FR-019: never the sealed holdout, the frozen bin-root or a run of record; never over an existing record
        if (auto r = refusedPath(out, root, "--out")) throw EvidenceError(kExitRefused, r->code, r->message);
        for (fs::path p = out; !p.empty(); p = p.parent_path()) {
            std::error_code ec;
            const std::string name = p.filename().string();
            if (name == "bin-root" || name == "freeze-mg769" || fs::is_regular_file(p / "summary.json", ec) ||
                fs::is_regular_file(p / "journal.jsonl", ec))
                refuse("run_of_record", "--out lies under the frozen bin-root or a run of record");
            if (p == p.parent_path()) break;
        }
        {
            std::error_code ec;
            if (fs::exists(out, ec)) refuse("exists", "the leg record already exists: " + pathToUtf8(out));
        }
        const fs::path legPath = fs::absolute(pathFromUtf8(*a.value("leg"))).lexically_normal();
        const Json leg = readJson(legPath, "leg input");
        if (str(leg, "schema") != kInputSchema) refuse("leg", "leg input schema is not " + std::string(kInputSchema));
        const auto protocol = readProtocol(fs::absolute(pathFromUtf8(*a.value("protocol"))));

        const std::string legId = str(leg, "leg_id");
        const bool ran = flag(leg, "ran");
        const Json host = leg.contains("host") ? leg["host"] : Json::object();
        const Json build = leg.contains("build") ? leg["build"] : Json::object();
        const std::string os = str(host, "os"), sourceSha = str(build, "source_sha");
        if (legId.empty()) refuse("leg", "leg input has no leg_id");
        if (os != "windows" && os != "linux" && os != "macos") refuse("leg", legId + ": host.os must be windows, linux or macos");

        Derived d;
        // FR-009: patch detection; a build record without a source tree hash is refused
        const std::string treeHash = str(build, "source_tree_hash");
        if (treeHash.empty()) refuse("tree_hash", legId + ": the build record has no source_tree_hash");
        const ProcResult tree = runGit(root, {"rev-parse", "--verify", "--quiet", sourceSha + "^{tree}"});
        if (sourceSha.empty() || tree.rc != 0) refuse("commit", legId + ": unknown commit " + sourceSha);
        const Json patches = build.contains("applied_patches") ? build["applied_patches"] : Json::array();
        if (patches.isArray() && !patches.asArray().empty()) {
            d.patchReason = "applied patch " + (patches.asArray()[0].isString() ? patches.asArray()[0].asString() : std::string("?"));
        } else if (trimmed(tree.out) != treeHash) {
            d.patchReason = "source tree " + treeHash.substr(0, 12) + " differs from the tree of " + sourceSha.substr(0, 12);
        }
        const bool patched = !d.patchReason.empty();
        d.patchStatus = patched ? "patched" : "none";

        // origin, first match wins (FR-016)
        const bool verified = os == "macos" && macosEvidence(leg, legPath.parent_path(), sourceSha);
        if (!ran) d.origin = kNotRun;
        else if (patched) d.origin = kPatched;
        else if (os == "windows") {
            if (!flag(host, "record_host")) refuse("off_record_host", legId + ": a Windows leg off the record host has no origin label");
            d.origin = kSameHost;
        } else if (os == "linux" && flag(host, "wsl")) d.origin = kWsl;
        else if (verified) d.origin = kIndependent;
        else d.origin = kSameTeam;

        // --claim-origin: refused when the rules do not give it (FR-004, FR-015)
        if (auto claim = a.value("claim-origin")) {
            if (patched && (*claim == "same-host" || *claim == "same-commit"))
                refuse("claim", legId + ": " + *claim + " refused, the leg is patched (" + d.patchReason + ")");
            if (*claim == kIndependent && !verified)
                refuse("claim", legId + ": independent (verified) refused, no macOS build log and host record sha256 of its own unpatched build");
            const bool sameCommitOk = *claim == "same-commit" && !patched;
            if (!sameCommitOk && *claim != d.origin)
                refuse("claim", legId + ": " + *claim + " is not given by the rules (origin " + d.origin + ")");
        }

        // entry verdicts from the MG-954 track document (FR-018), read only when the leg ran
        for (const auto& [token, spelling] : kVerdicts) d.counts[spelling] = 0;
        if (ran) {
            if (!a.value("track")) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--track is required when the leg ran");
            const Json track = readJson(fs::absolute(pathFromUtf8(*a.value("track"))), "track document");
            const std::string trackSchema = str(track, "schema");
            if (trackSchema != kTrackSchemaV1 && trackSchema != kTrackSchemaV2)
                refuse("track", "track document schema is not " + std::string(kTrackSchemaV1) + " or .v2");
            const Json entries = track.contains("entries") ? track["entries"] : Json::array();
            for (const auto& e : entries.asArray()) {
                const std::string id = str(e, "id"), label = str(e, "label");
                const char* spelling = nullptr;
                for (const auto& [token, sp] : kVerdicts)
                    if (label == token) spelling = sp;
                if (!spelling) refuse("verdict", legId + ": entry " + id + " has an unknown verdict " + label);
                Json v = Json::object();
                v["entry"] = Json(id);
                v["verdict"] = Json(std::string(spelling));
                d.verdicts.push(v);
                ++d.counts[spelling];
            }
        }

        // outcome, first match wins (FR-016)
        const std::int64_t compared = static_cast<std::int64_t>(d.verdicts.asArray().size());
        if (!ran || patched || !flag(leg, "inputs_present")) d.outcome = "unavailable";
        else if (compared == 0) d.outcome = "unavailable";
        else if (d.counts["failed"] > 0 || d.counts["not reproduced"] > 0) d.outcome = "failed";
        else if (d.counts["reproduced within tolerance"] > 0) d.outcome = "tolerance";
        else d.outcome = "exact";

        // label_conflict (FR-012, FR-018)
        bool allowed = d.origin == kPatched || d.origin == kNotRun;
        if (auto it = protocol.find(legId); it != protocol.end())
            for (const auto& o : it->second)
                if (o == d.origin) allowed = true;

        Json rec = Json::object();
        rec["schema"] = Json(std::string(kSchema));
        rec["leg_id"] = Json(legId);
        rec["origin_label"] = Json(d.origin);
        rec["outcome_label"] = Json(d.outcome);
        rec["source_sha"] = Json(sourceSha);
        rec["manifest_sha256"] = Json(str(build, "manifest_sha256"));
        rec["os"] = Json(os);
        rec["toolchain"] = Json(str(host, "toolchain"));
        rec["patch_status"] = Json(d.patchStatus);
        rec["input_set"] = Json(str(leg, "input_set"));
        rec["input_manifest_sha256"] = Json(str(leg, "input_manifest_sha256"));
        rec["log_path"] = Json(str(leg, "log_path"));
        rec["log_sha256"] = Json(str(leg, "log_sha256"));
        rec["entry_verdicts"] = d.verdicts;
        Json counts = Json::object();
        for (const auto& [k, v] : d.counts) counts[k] = Json(v);
        rec["entry_counts"] = counts;
        rec["label_conflict"] = Json(std::string(allowed ? "no" : "yes"));
        if (leg.contains("macos_build_log") && leg["macos_build_log"].isObject() && !str(leg["macos_build_log"], "sha256").empty())
            rec["macos_build_log_sha256"] = Json(str(leg["macos_build_log"], "sha256"));
        if (leg.contains("macos_host_record") && leg["macos_host_record"].isObject() && !str(leg["macos_host_record"], "sha256").empty())
            rec["macos_host_record_sha256"] = Json(str(leg["macos_host_record"], "sha256"));

        std::error_code ec;
        if (!out.parent_path().empty()) fs::create_directories(out.parent_path(), ec);
        if (!atomicWrite(out, dumps(rec, Form::Pretty)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the leg record");
        Outcome o = Outcome::ok(rec);
        o.text = "reproduce label: " + legId + " origin=" + d.origin + " outcome=" + d.outcome +
                 " conflict=" + (allowed ? "no" : "yes") + "\n";
        return o;
    };
    return c;
}

}  // namespace mgevidence
