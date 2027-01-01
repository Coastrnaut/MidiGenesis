// MG-4151: `studio motif answer` answers bars of one part at a later bar, a number of semitones or scale steps away, with
// the motif library (src/generators/motif_develop.cpp answerProposal). The answer is stored as a candidate beside the song
// and listed by `studio proposals`, where the person accepts or rejects it; the song itself does not change. The relation
// report is printed, and notes the move takes out of the key are warnings. Qt-free, offline.
#include <optional>
#include <string>
#include <utility>

#include "studio_core.h"
#include "studio_proposal_records.h"

#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/workspace/answer_source.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::studio {

namespace {

constexpr const char* kAuthor = ws::kAnswerRole;  // made by the app, so an agent is the author, as for `studio part`

std::string text(const Json& params, const char* key) { return params[key].isString() ? params[key].asString() : std::string(); }

Error wrong(std::string message) { return Error{"studio.validation.motif", std::move(message) + "; nothing was written"}; }

// A whole number of at most 6 digits, with an optional leading minus when `signedOk`; nullopt for anything else.
std::optional<int> wholeNumber(std::string s, bool signedOk = false) {
    bool negative = false;
    if (signedOk && !s.empty() && (s[0] == '-' || s[0] == '+')) {
        negative = s[0] == '-';
        s.erase(0, 1);
    }
    if (s.empty() || s.size() > 6) return std::nullopt;
    int value = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        value = value * 10 + (c - '0');
    }
    return negative ? -value : value;
}

Result<Json> cmdMotifAnswer(Invocation& inv) {
    const auto track = wholeNumber(text(inv.params, "track")), start = wholeNumber(text(inv.params, "start_bar")),
               end = wholeNumber(text(inv.params, "end_bar")), at = wholeNumber(text(inv.params, "at_bar"));
    if (!track || !start || !end || !at)
        return wrong("--track, --start-bar, --end-bar and --at-bar must be whole numbers (bars from 0, the end bar is not included)");
    const std::string semitones = text(inv.params, "semitones"), steps = text(inv.params, "steps");
    if (semitones.empty() == steps.empty()) return wrong("give exactly one of --semitones N (a real answer) and --steps N (a diatonic answer)");
    const auto interval = wholeNumber(semitones.empty() ? steps : semitones, true);
    if (!interval) return wrong(std::string(semitones.empty() ? "--steps" : "--semitones") + " must be a whole number");
    if (!inv.dryRun && !inv.baseRevision)
        return Error{"studio.usage.base_revision", "give --base-revision ID, the head you reviewed (or --dry-run); nothing was written"};
    auto head = inv.service.snapshot("main");
    if (!head.ok()) return head.error();
    gen::motif::AnswerRequest request;
    request.track = static_cast<StableId>(*track);
    request.startBar = *start;
    request.endBar = *end;
    request.atBar = *at;
    request.mode = semitones.empty() ? gen::motif::AnswerMode::Diatonic : gen::motif::AnswerMode::Real;
    (semitones.empty() ? request.steps : request.semitones) = *interval;
    request.allowOctave = inv.params["allow_octave"].isBool() && inv.params["allow_octave"].asBool();
    auto made = gen::motif::answerProposal(head->envelope.score, head->token.str(), request);
    if (!made.ok()) {
        const Error& e = made.error();
        if (e.code == "motif.locked" || e.code == "regen.locked" || e.code == "regen.lock_violation")
            return Error{"ws.service.locked", e.message + "; nothing was written"};
        return wrong(e.message);
    }
    for (const auto& w : made->report.warnings) inv.warnings.push_back(w);
    Json out = Json::object();
    if (!inv.dryRun) {
        // MG-4968: the text names the source bars; the acceptance reads them back.
        const std::string what = ws::answerScope(request.startBar + 1, request.endBar, request.atBar + 1, made->report.relation);
        auto envelope = ws::candidateEnvelope(head->envelope, made->proposal.result, what);
        if (!envelope.ok()) return envelope.error();
        auto saved = ws::saveCandidate(inv.service, head.value(), "motif", envelope.value(), kAuthor, what, what, std::nullopt);
        if (!saved.ok()) return saved.error();
        ProposalRecord record;
        record.id = saved->revision.str();
        record.role = kAuthor;
        record.task = what;
        record.baseRevision = head->revision.id.str();
        record.candidateBranch = saved->branch;
        record.candidateHash = saved->hash;
        record.tool = "motif.answer";
        if (auto st = appendProposalEvent(inv, kProposalStagedEvent, record); !st.ok()) return st.error();
        Json proposal = Json::object();
        proposal["id"] = record.id;
        proposal["candidate_branch"] = record.candidateBranch;
        proposal["candidate_hash"] = record.candidateHash;
        out["proposal"] = proposal;
    }
    out["base_revision"] = head->revision.id.str();
    out["track"] = Json(static_cast<std::uint64_t>(request.track));
    out["relation"] = made->report.relation;
    out["holds"] = Json(made->report.holds);
    out["notes"] = Json(static_cast<std::int64_t>(made->notes));
    out["report"] = made->reportText;
    return out;
}

const char* kAnswerParams = R"js({"type": "object", "additionalProperties": false, "required": ["track", "start_bar", "end_bar", "at_bar"], "properties": {
    "track": {"type": "string", "minLength": 1, "maxLength": 32, "description": "track id of the part (ids: studio snapshot --out song.json)"},
    "start_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "first source bar, 0-based"},
    "end_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "end source bar, exclusive"},
    "at_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "bar the answer starts at, 0-based; its bars must not overlap the source bars"},
    "semitones": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--semitones N: a real answer N semitones away"},
    "steps": {"type": "string", "minLength": 1, "maxLength": 8, "description": "--steps N: a diatonic answer N scale steps away"},
    "allow_octave": {"type": "boolean", "description": "--allow-octave: move the whole answer by octaves to fit the part's range"}}})js";
const char* kAnswerOutput = R"js({"type": "object", "required": ["base_revision", "track", "relation", "holds", "notes", "report"], "properties": {
    "proposal": {"type": "object", "required": ["id", "candidate_branch", "candidate_hash"], "properties": {"id": {"type": "string"}, "candidate_branch": {"type": "string"}, "candidate_hash": {"type": "string"}}},
    "base_revision": {"type": "string"}, "track": {"type": "integer"}, "relation": {"type": "string"}, "holds": {"type": "boolean"},
    "notes": {"type": "integer"}, "report": {"type": "string"}}})js";

}  // namespace

void addMotifCommands(Registry& r) {
    CommandRow row{"motif answer",
                   "answer bars of one part at a later bar, as a proposal (--track ID --start-bar A --end-bar B --at-bar T --semitones N | --steps N "
                   "[--allow-octave]); prints the relation report and warns about notes that leave the key (needs --base-revision unless --dry-run)",
                   [](const Json&) { return true; }, false, {0, 1, 2, 3, 4, 5, 7}, cmdMotifAnswer};
    row.catalog.params = Json::parse(kAnswerParams).value();
    row.catalog.output = Json::parse(kAnswerOutput).value();
    row.catalog.sideEffect = "write";
    row.catalog.baseRevision = "required";
    row.catalog.examples = {{{"studio", "motif", "answer", "--track", "999999", "--start-bar", "0", "--end-bar", "1", "--at-bar", "2", "--semitones", "5",
                              "--input", "{song}", "--dry-run", "--json"},
                             5, "a track that the song does not have exits 5 and writes nothing (ids: studio snapshot --out song.json)"}};
    r.add(std::move(row));
}

}  // namespace mg::studio
