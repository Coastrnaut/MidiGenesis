// MG-3521 and MG-1663: `studio part add` writes one new part for the song, `studio part alternatives` several versions of
// chosen bars of a part (src/arrange/part_proposals.cpp). Each result is stored as a candidate beside the song and listed by
// `studio proposals`, where the person accepts or rejects it; the song itself does not change. Qt-free, offline.
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"
#include "studio_proposal_records.h"

#include "midigenesis/arrange/part_proposals.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::studio {

namespace {

constexpr const char* kAuthor = "arranger";  // the candidates are made by the app, so an agent is their author

std::string text(const Json& params, const char* key) { return params[key].isString() ? params[key].asString() : std::string(); }

std::string allRoles() {
    std::string names;
    for (int r = 0; r <= static_cast<int>(TrackRole::Other); ++r) names += (r == 0 ? "" : ", ") + roleName(static_cast<TrackRole>(r));
    return names;
}

Error wrong(std::string message) { return Error{"studio.validation.part", std::move(message) + "; nothing was written"}; }

// Refusals of the core keep their words; locks keep their own code and exit.
Error refusal(const Error& e) {
    if (e.code == "regen.locked" || e.code == "regen.lock_violation") return Error{"ws.service.locked", e.message + "; nothing was written"};
    if (e.code == "regen.context_section" || e.code == "regen.context_required") return Error{e.code, e.message + "; nothing was written"};  // MG-3852
    if (e.code == "regen.bad_register" || e.code == "regen.context_conflict") return Error{e.code, e.message + "; nothing was written"};  // MG-4918
    return wrong(e.message);
}

// A whole number of at most 6 digits; nullopt for anything else.
std::optional<int> wholeNumber(const std::string& s) {
    if (s.empty() || s.size() > 6) return std::nullopt;
    int value = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        value = value * 10 + (c - '0');
    }
    return value;
}

Result<ws::Snapshot> reviewedHead(Invocation& inv) {
    if (!inv.dryRun && !inv.baseRevision)
        return Result<ws::Snapshot>::fail("studio.usage.base_revision", "give --base-revision ID, the head you reviewed (or --dry-run); nothing was written");
    return inv.service.snapshot("main");
}

// Stores `song` as a candidate on a draft branch and records it as a proposal.
Result<Json> propose(Invocation& inv, const ws::Snapshot& head, const Composition& song, const std::string& what, const char* tool) {
    auto envelope = ws::candidateEnvelope(head.envelope, song, what);
    if (!envelope.ok()) return envelope.error();
    auto saved = ws::saveCandidate(inv.service, head, "part", envelope.value(), kAuthor, what, what, std::nullopt);
    if (!saved.ok()) return saved.error();
    ProposalRecord record;
    record.id = saved->revision.str();
    record.role = kAuthor;
    record.task = what;
    record.baseRevision = head.revision.id.str();
    record.candidateBranch = saved->branch;
    record.candidateHash = saved->hash;
    record.tool = tool;
    if (auto st = appendProposalEvent(inv, kProposalStagedEvent, record); !st.ok()) return st.error();
    Json out = Json::object();
    out["id"] = record.id;
    out["candidate_branch"] = record.candidateBranch;
    out["candidate_hash"] = record.candidateHash;
    return out;
}

Result<Json> cmdPartAdd(Invocation& inv) {
    auto role = roleFromName(text(inv.params, "role"));
    if (!role.ok()) return wrong("--role must be one of: " + allRoles());
    auto head = reviewedHead(inv);
    if (!head.ok()) return head.error();
    arrange::NewPartRequest request;
    request.role = role.value();
    request.name = text(inv.params, "name");
    request.engine = text(inv.params, "engine");
    request.seed = inv.seed.value_or(1);
    for (const auto& label : inv.params["section"].isArray() ? inv.params["section"].asArray() : JsonArray{}) request.sections.push_back(label.asString());
    auto part = arrange::composeNewPart(head->envelope.score, request);
    if (!part.ok()) return refusal(part.error());
    const std::string what = "new part " + part->name + " (" + part->engine + ", seed " + std::to_string(request.seed) + ")";
    auto proposal = propose(inv, head.value(), part->song, what, "part.add");
    if (!proposal.ok()) return proposal.error();
    for (const auto& remark : part->remarks) inv.warnings.push_back(remark);
    Json out = Json::object();
    out["proposal"] = proposal.value();
    out["base_revision"] = head->revision.id.str();
    out["track"] = Json(static_cast<std::uint64_t>(part->track));
    out["name"] = part->name;
    out["role"] = roleName(request.role);
    out["engine"] = part->engine;
    out["seed"] = Json(request.seed);
    out["notes"] = Json(static_cast<std::int64_t>(part->notes));
    out["left_out_for_locks"] = Json(static_cast<std::int64_t>(part->leftOutForLocks));
    Json sections = Json::array();
    for (const auto& label : part->sections) sections.push(label);
    out["sections"] = sections;
    return out;
}

Result<Json> cmdPartAlternatives(Invocation& inv) {
    const auto track = wholeNumber(text(inv.params, "track")), start = wholeNumber(text(inv.params, "start_bar")), end = wholeNumber(text(inv.params, "end_bar"));
    if (!track || !start || !end) return wrong("--track, --start-bar and --end-bar must be whole numbers (bars from 0, the end bar is not included)");
    const std::string n = text(inv.params, "n");
    const auto count = n.empty() ? std::optional<int>(arrange::AlternativesRequest{}.count) : wholeNumber(n);
    if (!count) return wrong("--n must be a whole number");
    auto head = reviewedHead(inv);
    if (!head.ok()) return head.error();
    const Composition& song = head->envelope.score;
    arrange::AlternativesRequest request;
    request.track = static_cast<StableId>(*track);
    request.startBar = *start;
    request.endBar = *end;
    request.engine = text(inv.params, "engine");
    request.count = *count;
    request.seed = inv.seed.value_or(1);
    request.contextAware = inv.params["context"].isBool() && inv.params["context"].asBool();  // MG-3852
    if (const std::string section = text(inv.params, "context_section"); !section.empty()) {
        const auto chosen = wholeNumber(section);
        if (!chosen) return wrong("--context-section must be a whole number (the first section of the song is 1)");
        request.contextSection = *chosen;
    }
    request.motif = inv.params["motif"].isBool() && inv.params["motif"].asBool();  // MG-4918
    for (const auto& [key, bound] : {std::pair{"register_low", &request.registerLow}, std::pair{"register_high", &request.registerHigh}}) {
        if (const std::string value = text(inv.params, key); !value.empty()) {
            const auto pitch = wholeNumber(value);
            if (!pitch) return wrong("--register-low and --register-high must be whole MIDI note numbers (0 to 127)");
            *bound = *pitch;
        }
    }
    auto made = arrange::composeAlternatives(song, request);
    if (!made.ok()) return refusal(made.error());
    const auto part = std::find_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.id == request.track; });  // the core found it
    Json versions = Json::array();
    for (const auto& version : made->versions) {
        const std::string what = part->name + " bars " + std::to_string(request.startBar + 1) + "-" + std::to_string(request.endBar) + ", seed " + std::to_string(version.seed);
        auto proposal = propose(inv, head.value(), version.song, what, "part.alternatives");
        if (!proposal.ok()) {
            Error e = proposal.error();
            if (const std::size_t kept = versions.size(); kept > 0)
                e.message += "; " + std::to_string(kept) + " of " + std::to_string(made->versions.size()) + " versions were stored before and are kept (studio proposals list)";
            return e;
        }
        Json row = proposal.value();
        row["seed"] = Json(version.seed);
        row["notes_removed"] = Json(static_cast<std::int64_t>(version.report.notesRemoved));
        row["notes_added"] = Json(static_cast<std::int64_t>(version.report.notesAdded));
        row["event_hash"] = version.report.eventHash;
        if (request.contextSection) {  // MG-3852: the chosen section and the window read on its side
            row["context_section"] = Json(static_cast<std::int64_t>(version.report.contextSection));
            Json window = Json::object();
            window["begin"] = Json(static_cast<std::int64_t>(version.report.contextWindowBegin));
            window["end"] = Json(static_cast<std::int64_t>(version.report.contextWindowEnd));
            row["context_window"] = window;
        }
        versions.push(row);
    }
    if (!made->remark.empty()) inv.warnings.push_back(made->remark);
    Json out = Json::object();
    out["base_revision"] = head->revision.id.str();
    out["track"] = Json(static_cast<std::uint64_t>(request.track));
    out["name"] = part->name;
    out["versions"] = versions;
    return out;
}

// ---------------- catalog ----------------

const char* kAddParams = R"js({"type": "object", "additionalProperties": false, "required": ["role"], "properties": {
    "role": {"type": "string", "minLength": 1, "maxLength": 32, "description": "what the part does: pad, bass, lead, strings, chords, arpeggio, drums ..."},
    "name": {"type": "string", "minLength": 1, "maxLength": 128, "description": "name of the part; without it the role, with a number when it is taken"},
    "engine": {"type": "string", "minLength": 1, "maxLength": 128, "description": "engine id; without it the usual one of the role"},
    "section": {"type": "array", "minItems": 1, "maxItems": 256, "items": {"type": "string", "minLength": 1, "maxLength": 256}, "description": "--section LABEL (repeatable); without it the whole song"}}})js";
const char* kAddOutput = R"js({"type": "object", "required": ["proposal", "base_revision", "track", "name", "role", "engine", "seed", "notes", "left_out_for_locks", "sections"], "properties": {
    "proposal": {"type": "object", "required": ["id", "candidate_branch", "candidate_hash"], "properties": {"id": {"type": "string"}, "candidate_branch": {"type": "string"}, "candidate_hash": {"type": "string"}}},
    "base_revision": {"type": "string"}, "track": {"type": "integer"}, "name": {"type": "string"}, "role": {"type": "string"}, "engine": {"type": "string"}, "seed": {"type": "integer"},
    "notes": {"type": "integer"}, "left_out_for_locks": {"type": "integer"}, "sections": {"type": "array", "items": {"type": "string"}}}})js";
const char* kAlternativesParams = R"js({"type": "object", "additionalProperties": false, "required": ["track", "start_bar", "end_bar"], "properties": {
    "track": {"type": "string", "minLength": 1, "maxLength": 32, "description": "track id"},
    "start_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "first bar, 0-based"},
    "end_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "end bar, exclusive; bars without notes are filled, so a part can be carried on"},
    "engine": {"type": "string", "minLength": 1, "maxLength": 128, "description": "engine id; without it the one the part was made with"},
    "n": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--n 1 to 5 versions, default 3"},
    "context": {"type": "boolean", "description": "--context: read the music around the bars (the context arm, MG-1061)"},
    "context_section": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--context-section N: with --context, read the whole section N (the first is 1) on its side instead of one bar (MG-2208)"},
    "motif": {"type": "boolean", "description": "--motif: with --context, carry on the hook of the bar before the bars (MG-1062)"},
    "register_low": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--register-low N: with --context and --register-high, the lowest MIDI note (0 to 127) a new note may have (MG-1062)"},
    "register_high": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--register-high N: with --context and --register-low, the highest MIDI note (0 to 127) a new note may have (MG-1062)"}}})js";
const char* kAlternativesOutput = R"js({"type": "object", "required": ["base_revision", "track", "name", "versions"], "properties": {
    "base_revision": {"type": "string"}, "track": {"type": "integer"}, "name": {"type": "string"},
    "versions": {"type": "array", "items": {"type": "object", "required": ["id", "candidate_branch", "candidate_hash", "seed", "notes_removed", "notes_added", "event_hash"], "properties": {
        "id": {"type": "string"}, "candidate_branch": {"type": "string"}, "candidate_hash": {"type": "string"}, "seed": {"type": "integer"},
        "notes_removed": {"type": "integer"}, "notes_added": {"type": "integer"}, "event_hash": {"type": "string"},
        "context_section": {"type": "integer", "minimum": 1}, "context_window": {"type": "object", "required": ["begin", "end"], "properties": {"begin": {"type": "integer"}, "end": {"type": "integer"}}}}}}}})js";

void add(Registry& r, const char* name, const char* summary, Handler handler, const char* params, const char* output, CatalogExample example) {
    CommandRow row{name, summary, [](const Json&) { return true; }, false, {0, 1, 2, 3, 4, 5, 7}, std::move(handler)};
    row.catalog.params = Json::parse(params).value();
    row.catalog.output = Json::parse(output).value();
    row.catalog.sideEffect = "write";
    row.catalog.baseRevision = "required";
    row.catalog.examples = {std::move(example)};
    r.add(std::move(row));
}

}  // namespace

void addPartCommands(Registry& r) {
    add(r, "part add",
        "write one new part that follows the chords, sections and tempo of the song, as a proposal (--role pad [--name TEXT] [--engine ID] "
        "[--section LABEL ...] [--seed N]); every other part stays as it is (needs --base-revision unless --dry-run)",
        cmdPartAdd, kAddParams, kAddOutput,
        {{"studio", "part", "add", "--role", "pad", "--input", "{song}", "--dry-run", "--json"}, 0, "a pad for the whole song (dry run on a copy)"});
    add(r, "part alternatives",
        "write several versions of bars of one part, each as a proposal (--track ID --start-bar A --end-bar B [--n 3] [--engine ID] [--seed N] [--context] [--context-section N] [--motif] [--register-low N --register-high N]); "
        "everything outside the bars stays as it is (needs --base-revision unless --dry-run)",
        cmdPartAlternatives, kAlternativesParams, kAlternativesOutput,
        {{"studio", "part", "alternatives", "--track", "999999", "--start-bar", "0", "--end-bar", "1", "--input", "{song}", "--dry-run", "--json"}, 5,
         "a track that the song does not have exits 5 and writes nothing (ids: studio snapshot --out song.json)"});
}

}  // namespace mg::studio
