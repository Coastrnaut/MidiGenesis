// Proposals commands (MG-688, R6-065): studio proposals list|show|check|accept|reject over the proposal records of
// studio_proposal_records.h. `accept` is the only command of the feature that commits a proposal: one proposal per call,
// --base must be the reviewed main head (stale: ws.service.stale, 7) and the candidate is promoted through the MG-654
// merge action, which refuses a change to locked material (ws.merge.locked, 7, the lock named) and conflicts
// (ws.merge.conflicts, 7). MG-2169: --merge-stale also takes an earlier version of main as --base and refuses a proposal
// whose surroundings changed since it was made (ws.proposal.context_stale, ws.proposal.semantic, 7). `reject` records a
// decision and leaves the song unchanged. A decided proposal is never decided again (studio.proposals.not_staged, 7).
// Qt-free, network-free; no provider is contacted.
#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "studio_core.h"
#include "studio_proposal_records.h"

#include "midigenesis/core/text.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/answer_source.h"
#include "midigenesis/orchestration/restore_difference.h"
#include "midigenesis/workspace/decided_drafts.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/proposal_change.h"
#include "midigenesis/workspace/stale_edit.h"
#include "midigenesis/workspace/stale_parts.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

namespace {

using R = Result<Json>;
constexpr std::size_t kMaxEventsScanned = 100000;

// MG-2169: where a conflict of the merge report is, in the person's words: track names and bar numbers. The item is looked up in
// the first of `songs` that has it.
std::string conflictPlace(const Json& conflict, const std::vector<const Composition*>& songs) {
    const std::string kind = conflict["kind"].asString(), id = conflict["identity"].asString();
    const auto track = [](const Track& t) { return "track '" + text::oneLine(t.name) + "'"; };
    for (const Composition* song : songs) {
        const auto bar = [&](Tick tick) { return " in bar " + std::to_string(song->timeMap.tickToBar(tick).bar + 1); };
        for (const Track& t : song->tracks) {
            if (kind == "track" && std::to_string(t.id) == id) return track(t);
            if (kind == "note")
                for (const Note& n : t.notes)
                    if (std::to_string(n.id) == id) return "a note of " + track(t) + bar(n.start);
        }
        if (kind == "chord")
            for (const ChordEvent& c : song->chords)
                if (std::to_string(c.start) == id) return "the chord" + bar(c.start);
        if (kind == "section")
            for (const Section& s : song->sections)
                if (std::to_string(s.startBar) == id) return "the section from bar " + std::to_string(s.startBar + 1);
    }
    return kind == "constraint" ? "a rule of the song" : kind == "plan" ? "the song's plan" : "a " + kind;
}

std::string argWord(const Json& params, std::size_t i) {
    const Json& a = params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

std::string str(const Json& j, const char* k) { return j[k].isString() ? j[k].asString() : std::string(); }

ProposalRecord fromJson(const Json& j) {
    ProposalRecord r;
    r.id = str(j, "id");
    r.role = str(j, "role");
    r.task = str(j, "task");
    r.baseRevision = str(j, "base_revision");
    r.candidateBranch = str(j, "candidate_branch");
    r.candidateHash = str(j, "candidate_hash");
    r.tool = str(j, "tool");
    r.state = str(j, "state");
    r.at = str(j, "at");
    r.reason = str(j, "reason");
    r.acceptedRevision = str(j, "accepted_revision");
    r.budgetSession = str(j, "budget_session");
    for (const auto& a : j["provider_attempts"].asArray())
        if (a.isString()) r.providerAttempts.push_back(a.asString());
    r.refusal = str(j, "refusal");
    r.refusedBase = str(j, "base");
    return r;
}

// MG-2901: one damaged record doesn't take the list away; the answer says that the song could not be asked.
Result<std::vector<ProposalRecord>> listedProposals(Invocation& inv, Status* checked = nullptr) {
    Status asked = okStatus();
    auto all = loadProposals(inv.service, &asked);
    if (all.ok() && !asked.ok())
        inv.warnings.push_back("it could not be checked whether a waiting proposal is already in the song or was rejected (" + asked.error().code + ")");
    if (checked) *checked = asked;
    return all;
}

Result<ProposalRecord> findProposal(Invocation& inv, Status* checked = nullptr) {
    const std::string id = argWord(inv.params, 0);
    auto all = listedProposals(inv, checked);
    if (!all.ok()) return all.error();
    for (const auto& p : all.value())
        if (p.id == id) return p;
    return Result<ProposalRecord>::fail("studio.usage.proposal", "no proposal '" + id + "' in this song; list them with: studio proposals list");
}

Status requireStaged(const ProposalRecord& p) {
    if (p.state == "staged") return okStatus();
    return Status(Error{"studio.proposals.not_staged",
                        "proposal " + p.id + " is already " + p.state + "; a decided proposal is never decided again (nothing was changed)"});
}

// For accept and reject. MG-2901: when the song can't say whether it holds the proposal already, nothing is decided on a guess.
Result<ProposalRecord> findToDecide(Invocation& inv) {
    Status checked = okStatus();
    auto found = findProposal(inv, &checked);
    if (!found.ok()) return found.error();
    if (auto s = requireStaged(found.value()); !s.ok()) return s.error();
    if (!checked.ok()) return checked.error();
    return found;
}

// ---------------- list / show ----------------
// MG-3014: the one report both list and show give: the record (its decision in `state`, as before) and, apart from it, what
// the candidate changes against its base. Computed on read, never stored (the event payload stays proposalJson).
Json proposalReport(Invocation& inv, const ProposalRecord& p) {
    Json j = proposalJson(p);
    j["change"] = ws::proposalChangeJson(ws::proposalChange(inv.service, p.baseRevision, p.id));
    return j;
}

R cmdProposalsList(Invocation& inv) {
    auto all = listedProposals(inv);
    if (!all.ok()) return all.error();
    const std::string state = str(inv.params, "state");
    Json list = Json::array();
    for (const auto& p : all.value())
        if (state.empty() || p.state == state) list.push(proposalReport(inv, p));
    Json out = Json::object();
    out["count"] = Json(static_cast<std::uint64_t>(list.size()));
    out["proposals"] = list;
    return out;
}

R cmdProposalsShow(Invocation& inv) {
    auto p = findProposal(inv);
    if (!p.ok()) return p.error();
    return proposalReport(inv, p.value());
}

// ---------------- check (MG-3050) ----------------
R cmdProposalsCheck(Invocation& inv) {
    auto all = listedProposals(inv);
    if (!all.ok()) return all.error();
    auto head = inv.service.snapshot("main");
    if (!head.ok()) return head.error();
    Json list = Json::array();
    std::int64_t admitted = 0;
    for (const auto& p : all.value()) {
        if (p.state != "staged") continue;
        const auto c = ws::checkProposal(inv.service, p.id, p.candidateHash);
        admitted += c.admitted();
        Json j = Json::object();
        j["proposal"] = p.id;
        j["role"] = p.role;
        j["state"] = c.state;
        j["code"] = c.code;
        j["detail"] = c.detail;
        j["proposal_base"] = c.proposalBase.empty() ? p.baseRevision : c.proposalBase;
        list.push(j);
    }
    Json out = Json::object();
    out["schema"] = "mg.studio.proposals_check/1";
    out["head"] = head->revision.id.str();
    out["count"] = Json(static_cast<std::uint64_t>(list.size()));
    out["admitted"] = Json(admitted);
    out["stale"] = Json(static_cast<std::int64_t>(list.size()) - admitted);
    out["proposals"] = list;
    out["note"] = "Nothing was decided or stored. A proposal that fits can be accepted with: studio proposals accept ID --base REVISION --merge-stale";
    return out;
}

// ---------------- accept ----------------
R cmdProposalsAccept(Invocation& inv) {
    auto found = findToDecide(inv);
    if (!found.ok()) return found.error();
    ProposalRecord p = std::move(found).take();
    const std::string base = str(inv.params, "base");
    if (base.empty())
        return R::fail("studio.usage.base", "give --base REVISION, the head of main you reviewed; nothing was changed");
    auto head = inv.service.snapshot("main");
    if (!head.ok()) return head.error();
    // MG-1260: a stale or locked refusal is recorded (not on a dry run), so its spend stays visible in budget show.
    auto recordRefusal = [&](const std::string& code) {
        if (inv.dryRun) return;
        ProposalRecord refused = p;
        refused.refusal = code;
        refused.refusedBase = base;
        if (auto s = appendProposalEvent(inv, kProposalRefusedEvent, refused); !s.ok())
            inv.warnings.push_back("the refusal of proposal " + p.id + " could not be recorded: " + s.error().code);
    };
    const bool mergeStale = inv.params["merge_stale"].asBool(false);  // MG-2169: --merge-stale
    if (head->revision.id.str() != base && mergeStale) {
        auto versions = inv.service.history("main", ws::kMaxHistoryLimit);
        if (!versions.ok()) return versions.error();
        if (std::none_of(versions->begin(), versions->end(), [&](const auto& v) { return v.record.id.str() == base; })) {
            recordRefusal("ws.service.stale");
            return R::fail("ws.service.stale", "--base " + base + " is not a version of main (head is " + head->revision.id.str() +
                                                   "); nothing was changed");
        }
    } else if (head->revision.id.str() != base) {
        recordRefusal("ws.service.stale");
        return R::fail("ws.service.stale", "--base " + base + " is not the head of main (head is " + head->revision.id.str() +
                                               "); review the current song and accept again; nothing was changed");
    }
    ws::MergeActionRequest req;
    req.promote = true;
    req.into = "main";
    req.candidate = p.id;
    req.candidateHash = p.candidateHash;
    req.apply = !inv.dryRun;  // a dry run stages and reports only
    req.baseToken = head->token.str();
    req.label = "accept proposal " + p.id + " (" + p.role + ", studio cli)";
    // MG-4968: a motif answer to bars that were rewritten meanwhile answers a motif that is gone, so the merge option does not matter.
    const auto refuseChangedSource = [&](const Composition& song) -> std::optional<Error> {
        const std::string changed = ws::changedAnswerSource(inv.service, p.id, song);
        if (changed.empty()) return std::nullopt;
        recordRefusal("ws.proposal.context_stale");
        return Error{"ws.proposal.context_stale", changed + "; make the answer again; nothing was changed"};
    };
    if (const auto refused = refuseChangedSource(head->envelope.score)) return *refused;
    Json staleCheck;
    if (mergeStale) {
        // Conflicts, locks and staging errors are left to runMergeAction below, which reports them.
        auto staged = ws::stagePromotion(inv.service, "main", p.id, p.candidateHash);
        if (staged.ok() && staged->merge.clean()) {
            const ws::StagedMerge& m = staged->merge;
            req.baseToken = m.currentToken;  // the version checked here is the one the commit must still find
            const bool moved = m.baseRevision != m.currentRevision;
            if (moved) {
                auto from = inv.service.snapshotAt(m.baseRevision.str());
                if (!from.ok()) return from.error();
                auto candidate = inv.service.snapshotAt(p.id);
                if (!candidate.ok()) return candidate.error();
                if (auto s = ws::checkStaleCandidate(from->envelope.score, candidate->envelope.score, m.current.score, m.proposed.score);
                    !s.ok()) {
                    recordRefusal(s.error().code);
                    return R::fail(s.error().code, s.error().message + "; review the current song; nothing was changed");
                }
                if (m.currentRevision != head->revision.id)  // another program saved in between
                    if (const auto refused = refuseChangedSource(m.current.score)) return *refused;
                req.label += ", merged onto a newer version";
            }
            staleCheck = Json::object();
            staleCheck["status"] = moved ? "passed" : "not_needed";
            staleCheck["proposal_base"] = m.baseRevision.str();
            staleCheck["head"] = m.currentRevision.str();
        }
    }
    ws::MergeActionOutcome act = ws::runMergeAction(inv.service, req);
    if (act.error) {
        if (act.report && !act.committed) inv.errorResult = *act.report;
        // A conflict on locked material is named as a lock refusal (the lock and its unit in the message).
        std::string locked;
        if (mergeStale && act.report && !act.committed) {  // MG-2169: named by track and bar
            const auto candidate = inv.service.snapshotAt(p.id);
            std::vector<const Composition*> songs{&head->envelope.score};
            if (candidate.ok()) songs.push_back(&candidate->envelope.score);
            std::vector<std::string> places;
            bool isLocked = false;
            for (const bool wanted : {true, false}) {  // locks first; other conflicts only when nothing is locked
                if (isLocked) break;
                for (const auto& c : (*act.report)["conflicts"].asArray()) {
                    if ((c["reason"].asString() == "locked") != wanted) continue;
                    isLocked = wanted;
                    const std::string place = conflictPlace(c, songs);
                    if (std::find(places.begin(), places.end(), place) == places.end()) places.push_back(place);
                }
            }
            if (!places.empty()) {
                std::string names;
                for (std::size_t i = 0; i < places.size() && i < 8; ++i) names += (i ? ", " : "") + places[i];
                if (places.size() > 8) names += " and " + std::to_string(places.size() - 8) + " more";
                const std::string code = isLocked ? "ws.merge.locked" : "ws.merge.conflicts";
                recordRefusal(code);
                return R::fail(code, (isLocked ? "the proposal changes locked material (lock on " + names + "); unlock it in the studio first"
                                               : "the song and the proposal both changed " + names + "; choose in the studio") +
                                         " or reject the proposal; nothing was changed");
            }
        }
        if (act.report)
            for (const auto& c : (*act.report)["conflicts"].asArray())
                if (c["reason"].asString() == "locked") locked += (locked.empty() ? "" : ", ") + c["kind"].asString() + " " + c["identity"].asString();
        if (!locked.empty()) {
            recordRefusal("ws.merge.locked");
            return R::fail("ws.merge.locked", "the proposal changes locked material (lock on " + locked +
                                                  "); unlock it in the studio first or reject the proposal; nothing was changed");
        }
        if (mergeStale && exitCodeFor(act.error->code) == kExitRefused) recordRefusal(act.error->code);
        return Result<Json>(*act.error);
    }
    // MG-4156: accepted against the newest version although the proposal was made on an older one: the check of changes around
    // it and of clashes did not run, and the answer says so.
    if (!mergeStale && act.report) {
        const std::string from = (*act.report)["ancestor_revision"].asString(), to = (*act.report)["target"]["revision"].asString();
        if (!from.empty() && from != to) {
            staleCheck = Json::object();
            staleCheck["status"] = "skipped";
            staleCheck["proposal_base"] = from;
            staleCheck["head"] = to;
            staleCheck["note"] = "the head moved since the proposal was made; the check of changes around it and of clashes was not run; run it with "
                                 "--merge-stale --base " + from + " --dry-run";
        }
    }
    Json out = Json::object();
    out["report"] = act.report ? *act.report : Json::object();
    if (staleCheck.isObject()) out["stale_check"] = staleCheck;
    if (inv.dryRun) {
        out["proposal"] = proposalJson(p);
        out["revision"] = Json();
        out["content_hash"] = Json();
        out["applied"] = false;
        return out;
    }
    const Json& result = out["report"]["result"];
    p.acceptedRevision = str(result, "revision");
    if (auto s = appendProposalEvent(inv, kProposalAcceptedEvent, p); !s.ok())
        inv.warnings.push_back("the proposal was committed but its accepted record could not be written: " + s.error().code);
    p.state = "accepted";
    out["proposal"] = proposalJson(p);
    out["revision"] = p.acceptedRevision;
    out["content_hash"] = result["envelope_hash"].isString() ? result["envelope_hash"] : Json();
    out["applied"] = true;
    return out;
}

// ---------------- reject ----------------
R cmdProposalsReject(Invocation& inv) {
    auto found = findToDecide(inv);
    if (!found.ok()) return found.error();
    ProposalRecord p = std::move(found).take();
    p.reason = str(inv.params, "reason");
    if (!inv.dryRun)
        if (auto s = appendProposalEvent(inv, kProposalRejectedEvent, p); !s.ok()) return s.error();
    p.state = "rejected";
    Json out = Json::object();
    out["proposal"] = proposalJson(p);
    out["state"] = inv.dryRun ? "staged" : "rejected";
    out["note_difference"] = orch::noteDifferenceJson(orch::RestoreAction::Reject, orch::rejectDifference(inv.service, p.baseRevision, p.id));  // MG-5376
    return out;
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

constexpr const char* kIdArgs =
    R"J("args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 64},
        "description": "the proposal id (the candidate revision id rev_...)"})J";

constexpr const char* kProposalItem =
    R"J({"type": "object", "required": ["id", "role", "task", "base_revision", "candidate_branch", "candidate_hash", "tool", "state", "at"],
        "properties": {"id": {"type": "string"}, "role": {"type": "string"}, "task": {"type": "string"}, "base_revision": {"type": "string"},
        "candidate_branch": {"type": "string"}, "candidate_hash": {"type": "string"}, "tool": {"type": "string"},
        "state": {"type": "string", "enum": ["staged", "accepted", "rejected"]}, "at": {"type": "string"}, "reason": {"type": "string"},
        "accepted_revision": {"type": "string"}, "budget_session": {"type": "string"},
        "provider_attempts": {"type": "array", "items": {"type": "string"}},
        "change": {"type": "object", "description": "MG-3014 (list and show only): what the candidate changes against its base, apart from the decision: kind (notes, sound, both, other, nothing, unknown), base, notes, sound_tracks (track, fields), other, song_fields, reason (unknown only)"}}})J";

std::string closed(const std::string& props, const char* required = nullptr) {
    std::string s = R"J({"type": "object", "additionalProperties": false, )J";
    if (required) s += std::string(R"J("required": [)J") + required + "], ";
    return s + R"J("properties": {)J" + props + "}}";
}

CatalogInfo info(const std::string& params, const std::string& output, const char* side, std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(output);
    c.sideEffect = side;
    c.baseRevision = "none";  // accept names its reviewed base with --base
    c.examples = std::move(examples);
    return c;
}

void add(Registry& r, std::string name, std::string summary, bool writes, Handler h, CatalogInfo c) {
    CommandRow row;
    row.name = std::move(name);
    row.summary = std::move(summary);
    if (writes) row.writes = [](const Json&) { return true; };
    row.exitCodes = {0, 1, 2, 3, 4, 7};
    row.handler = std::move(h);
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace

// ---------------- records ----------------
Json proposalJson(const ProposalRecord& r) {
    Json j = Json::object();
    j["id"] = r.id;
    j["role"] = r.role;
    j["task"] = r.task;
    j["base_revision"] = r.baseRevision;
    j["candidate_branch"] = r.candidateBranch;
    j["candidate_hash"] = r.candidateHash;
    j["tool"] = r.tool;
    j["state"] = r.state;
    j["at"] = r.at;
    if (!r.reason.empty()) j["reason"] = r.reason;
    if (!r.acceptedRevision.empty()) j["accepted_revision"] = r.acceptedRevision;
    if (!r.budgetSession.empty()) j["budget_session"] = r.budgetSession;  // MG-1260
    if (!r.providerAttempts.empty()) {
        Json a = Json::array();
        for (const auto& x : r.providerAttempts) a.push(Json(x));
        j["provider_attempts"] = a;
    }
    return j;
}

Status appendProposalEvent(Invocation& inv, const char* kind, ProposalRecord r) {
    const std::string k(kind);
    r.state = k == kProposalAcceptedEvent ? "accepted" : k == kProposalRejectedEvent ? "rejected" : "staged";
    if (r.task.size() > kMaxTaskBytes) r.task.resize(kMaxTaskBytes);
    if (r.reason.size() > kMaxReasonBytes) r.reason.resize(kMaxReasonBytes);
    const ws::UtcTime at = inv.now ? inv.now() : ws::utcNow();
    r.at = ws::formatUtc(at);
    ws::IdGenerator fallback;
    ws::IdGenerator& ids = inv.ids ? *inv.ids : fallback;
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json payload = proposalJson(r);
    payload["schema"] = kProposalSchema;
    if (k == kProposalRefusedEvent) {  // MG-1260
        payload["refusal"] = r.refusal;
        payload["base"] = r.refusedBase;
    }
    std::vector<ws::EventRecord> events;
    if (k == kProposalRejectedEvent) {  // MG-4888: the window's record first; the check before every promotion reads it
        auto id = ws::RevisionId::parse(r.id);
        if (!id.ok()) return id.error();
        auto rid = ids.next<ws::IdKind::Event>();
        if (!rid.ok()) return rid.error();
        events.push_back(ws::EventRecord{rid.value(), ws::kCandidateRejectedEvent, r.id,
                                         orch::rejectionPayload(id.value(), r.candidateHash, {}, ws::Actor::user(), r.reason), at});
    }
    auto tx = inv.service.store().write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    for (const auto& e : events)
        if (auto s = w.appendEvent(e); !s.ok()) return s.error();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), k, r.id, payload.dump(), at}); !s.ok()) return s.error();
    return w.commit();
}

Result<std::vector<ProposalRecord>> loadProposals(ws::WorkspaceService& service, Status* checked) {
    using RP = Result<std::vector<ProposalRecord>>;
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxEventsScanned);  // newest first
    if (!evs.ok()) return evs.error();
    std::vector<ProposalRecord> out, asStaged;  // asStaged: the staged record of each, for a withdrawn rejection
    std::map<std::string, std::size_t> index;
    for (auto it = evs.value().rbegin(); it != evs.value().rend(); ++it) {  // oldest first
        const auto& e = *it;
        if (e.kind == ws::kCandidateRejectedEvent || e.kind == ws::kCandidateReinstatedEvent) {  // MG-4888: decided in the window
            auto f = e.subject ? index.find(*e.subject) : index.end();
            auto j = Json::parse(e.payload);
            const bool readable = j.ok() && j.value().isObject() && j.value()["schema"].asString() == orch::kRejectionSchema;
            if (f == index.end()) continue;
            ProposalRecord& p = out[f->second];
            if (e.kind == ws::kCandidateRejectedEvent && p.state == "staged") {
                p.state = "rejected";
                p.reason = readable ? j.value()["rationale"].asString() : std::string();  // a damaged rejection still counts
                p.at = ws::formatUtc(e.createdAt);
            } else if (e.kind == ws::kCandidateReinstatedEvent && readable && p.state == "rejected") {
                p = asStaged[f->second];
                p.at = ws::formatUtc(e.createdAt);
            }
            continue;
        }
        if (e.kind != kProposalStagedEvent && e.kind != kProposalAcceptedEvent && e.kind != kProposalRejectedEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kProposalSchema) {
            auto f = e.kind == kProposalRejectedEvent && e.subject ? index.find(*e.subject) : index.end();
            if (f != index.end() && out[f->second].state == "staged") {  // MG-4888: damaged, still a rejection
                out[f->second].state = "rejected";
                out[f->second].at = ws::formatUtc(e.createdAt);
            }
            continue;
        }
        ProposalRecord r = fromJson(j.value());
        if (r.id.empty()) continue;
        auto f = index.find(r.id);
        if (f == index.end()) {
            if (e.kind != kProposalStagedEvent) continue;  // a decision without a staged record is ignored
            index[r.id] = out.size();
            asStaged.push_back(r);
            out.push_back(std::move(r));
        } else if (out[f->second].state == "staged") {  // only the first decision counts
            out[f->second] = std::move(r);
        }
    }
    const auto unchecked = [checked](const Error& e) {
        if (checked && checked->ok()) *checked = e;
    };
    // MG-2901: accepted, but stopped before the accepted record was stored: the version names the proposal.
    if (std::any_of(out.begin(), out.end(), [](const ProposalRecord& p) { return p.state == "staged"; })) {
        auto decided = ws::decidedDrafts(*rd.value());
        if (!decided.ok()) unchecked(decided.error());
        for (ProposalRecord& p : out) {
            if (!decided.ok()) break;
            auto id = ws::RevisionId::parse(p.id);
            const auto taken = id.ok() ? decided->taken.find(id.value()) : decided->taken.end();
            if (p.state != "staged" || taken == decided->taken.end()) continue;
            for (const ws::TakenDraft& t : taken->second) {
                if (t.chosenParts) continue;
                p.state = "accepted";
                p.acceptedRevision = t.version.str();
                p.at = ws::formatUtc(t.at);
                break;
            }
        }
    }
    // MG-2900: the shared reader has the last word on rejected or not, also for a rejection made in the composer session.
    auto steps = ws::rejectionSteps(*rd.value());
    if (!steps.ok()) {
        unchecked(steps.error());
        return RP(std::move(out));
    }
    if (auto s = rd.value()->whole(); !s.ok()) unchecked(s.error());  // MG-5313: a decision may stand in the part that wasn't read
    for (std::size_t i = 0; i < out.size(); ++i) {
        ProposalRecord& p = out[i];
        if (p.state == "accepted") continue;
        auto id = ws::RevisionId::parse(p.id);
        const auto of = id.ok() ? steps->find(id.value()) : steps->end();
        const bool rejected = of != steps->end() && of->second.back().rejected;
        if (rejected == (p.state == "rejected")) continue;
        const std::string at = of != steps->end() ? ws::formatUtc(of->second.back().at) : p.at;
        const std::string reason = rejected ? of->second.back().reason : std::string();
        p = asStaged[i];
        p.at = at;
        if (rejected) p.state = "rejected", p.reason = reason;
    }
    return RP(std::move(out));
}

Result<std::vector<RefusedProposal>> loadRefusedProposals(ws::WorkspaceService& service) {
    using RR = Result<std::vector<RefusedProposal>>;
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxEventsScanned);  // newest first
    if (!evs.ok()) return evs.error();
    struct Track {
        RefusedProposal p;
        std::string latest;  // latest decision kind after staging
    };
    std::vector<Track> order;
    std::map<std::string, std::size_t> index;
    for (auto it = evs.value().rbegin(); it != evs.value().rend(); ++it) {  // oldest first
        const auto& e = *it;
        const bool staged = e.kind == kProposalStagedEvent;
        if (!staged && e.kind != kProposalRefusedEvent && e.kind != kProposalAcceptedEvent && e.kind != kProposalRejectedEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value()["schema"].isString() || j.value()["schema"].asString() != kProposalSchema) continue;
        ProposalRecord r = fromJson(j.value());
        if (r.id.empty()) continue;
        auto f = index.find(r.id);
        if (f == index.end()) {
            if (!staged) continue;
            index[r.id] = order.size();
            order.push_back(Track{RefusedProposal{std::move(r), {}, 0}, {}});
            continue;
        }
        Track& t = order[f->second];
        if (staged) continue;
        t.latest = e.kind;
        if (e.kind == kProposalRefusedEvent) {
            t.p.refusal = r.refusal;
            ++t.p.refusals;
        }
    }
    std::vector<RefusedProposal> out;
    for (auto& t : order)
        if (t.latest == kProposalRefusedEvent) out.push_back(std::move(t.p));
    return RR(std::move(out));
}

void addProposalCommands(Registry& r) {
    const std::string item = kProposalItem;
    add(r, "proposals list", "the role proposals of the song (staged, accepted, rejected) in staging order; --state filters", false, cmdProposalsList,
        info(closed(R"J("state": {"type": "string", "enum": ["staged", "accepted", "rejected"], "description": "only proposals in this state"})J"),
             R"J({"type": "object", "required": ["count", "proposals"], "properties": {"count": {"type": "integer"}, "proposals": {"type": "array", "items": )J" +
                 item + "}}}",
             "read", {{{"studio", "proposals", "list", "--input", "{song}", "--json"}, 0, "a song without role runs has no proposals"}}));
    add(r, "proposals show", "one proposal record: role, task, base, candidate branch and hash, state and decision", false, cmdProposalsShow,
        info(closed(kIdArgs, "\"args\""), item, "read",
             {{{"studio", "proposals", "show", "rev_00000000-0000-0000-0000-000000000000", "--input", "{song}", "--json"}, 2,
               "an unknown proposal id is a usage error (studio.usage.proposal)"}}));
    add(r, "proposals check",
        "whether each waiting proposal still fits the current song: current, fits, stale, conflict, locked or unknown; nothing is decided or stored", false,
        cmdProposalsCheck,
        info(R"J({"type": "object", "additionalProperties": false, "properties": {}})J",
             R"J({"type": "object", "required": ["schema", "head", "count", "admitted", "stale", "proposals", "note"], "properties": {
                "schema": {"type": "string", "enum": ["mg.studio.proposals_check/1"]}, "head": {"type": "string"},
                "count": {"type": "integer", "minimum": 0}, "admitted": {"type": "integer", "minimum": 0, "description": "current or fits"},
                "stale": {"type": "integer", "minimum": 0, "description": "all the others"},
                "proposals": {"type": "array", "items": {"type": "object", "required": ["proposal", "role", "state", "code", "detail", "proposal_base"], "properties": {
                    "proposal": {"type": "string"}, "role": {"type": "string"},
                    "state": {"type": "string", "enum": ["current", "fits", "stale", "conflict", "locked", "unknown"]},
                    "code": {"type": "string", "description": "the refusal that proposals accept --merge-stale would give; empty when it would accept"},
                    "detail": {"type": "string"}, "proposal_base": {"type": "string"}}}},
                "note": {"type": "string"}}})J",
             "read", {{{"studio", "proposals", "check", "--input", "{song}", "--json"}, 0, "a song without role runs has no waiting proposals"}}));
    add(r, "proposals accept",
        "commit ONE staged proposal into main; --base must be the main head you reviewed (stale or locked material: exit 7, nothing changed)", true,
        cmdProposalsAccept,
        info(closed(std::string(kIdArgs) +
                        R"J(, "base": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the head revision of main the person reviewed"},
        "merge_stale": {"type": "boolean", "description": "--base may be an earlier version of main: merge the proposal into the newer song unless it overlaps the newer edits (--merge-stale)"})J",
                    "\"args\", \"base\""),
             std::string(R"J({"type": "object", "required": ["proposal", "applied", "report"], "properties": {"proposal": )J") + item +
                 R"J(, "applied": {"type": "boolean"},
                 "stale_check": {"type": "object", "properties": {"status": {"type": "string", "enum": ["passed", "not_needed", "skipped"]},
                     "proposal_base": {"type": "string"}, "head": {"type": "string"}, "note": {"type": "string"}}},
                 "report": {"type": "object"}}})J",
             "write",
             {{{"studio", "proposals", "accept", "rev_00000000-0000-0000-0000-000000000000", "--base", "rev_00000000-0000-0000-0000-000000000000",
                "--input", "{song}", "--json"},
               2, "an unknown proposal id is a usage error; nothing is committed"}}));
    add(r, "proposals reject", "record the decision to reject a staged proposal (--reason TEXT); the song is unchanged", true, cmdProposalsReject,
        info(closed(std::string(kIdArgs) +
                        R"J(, "reason": {"type": "string", "maxLength": 500, "description": "why the proposal is rejected (optional)"})J",
                    "\"args\""),
             std::string(R"J({"type": "object", "required": ["proposal", "state"], "properties": {"proposal": )J") + item +
                 R"J(, "state": {"type": "string"},
                 "note_difference": {"type": "object", "description": "MG-5376: what the proposal would have changed, against the version it was made on; applied is false: action, before, after, applied, and the ids of the added, removed and changed notes; when a version can't be read, action and an error with code and message"}}})J",
             "write",
             {{{"studio", "proposals", "reject", "rev_00000000-0000-0000-0000-000000000000", "--input", "{song}", "--json"}, 2,
               "an unknown proposal id is a usage error; nothing is recorded"}}));
}

}  // namespace mg::studio
