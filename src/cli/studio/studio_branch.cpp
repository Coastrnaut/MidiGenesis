// MG-690 (R6-068): studio branch, revision and history commands (studio family mg.studio.cli/1).
//   branch list | create | switch | diff | merge | promote, revision restore | show, history list | search
// Thin handlers over the Qt-free workspace service. Merge and promote run through ws::runMergeAction, the one
// merge-and-promote action that `midigenesis_ws merge|promote` and the MCP tools song.merge|song.promote use as well
// (merge_action.h), so the studio family has no second implementation. Promotion is a person's action named explicitly:
// `--branch <target> --promote`; merge and promote need `--base-revision` (the target head the caller read) unless
// --dry-run; while any conflict remains nothing is committed and the conflict report is printed as the envelope's
// `result` beside the error (ws.merge.conflicts, exit 7). Restore appends one new version through the studio's restore
// path (ws::restoreVersion on a person's DocumentBridge) and never rewrites history. Switching is view state in the
// studio, so `branch switch` verifies the branch and reports its state without writing anything. Offline; no provider.
// Contract: specs/690-mg-690-branch-promote-merge-restore-and-history-command/contracts/studio-branch.md. Qt-free.
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/orchestration/restore_difference.h"
#include "midigenesis/workspace/album_record.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/diff_locks.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::studio {

using namespace mg::ws;

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

std::string str(const Json& params, const char* key) { return params[key].isString() ? params[key].asString() : std::string(); }

std::string_view actorKindText(ActorKind k) {
    switch (k) {
        case ActorKind::User: return "user";
        case ActorKind::Agent: return "agent";
        case ActorKind::System: return "system";
    }
    return "user";
}

std::optional<ActorKind> actorKindFrom(std::string_view s) {
    if (s == "user") return ActorKind::User;
    if (s == "agent") return ActorKind::Agent;
    if (s == "system") return ActorKind::System;
    return std::nullopt;
}

Json providerJson(const std::optional<ProviderRef>& p) {
    if (!p) return Json();  // callers set the key only when there is a provider
    Json j = Json::object();
    j["profile"] = p->profile;
    j["model"] = p->model;
    return j;
}

// Whole number from a digits-only option (the params schema already checked the pattern).
std::optional<std::uint64_t> number(const Json& params, const char* key) {
    const std::string s = str(params, key);
    if (s.empty() || s.size() > 19) return std::nullopt;
    std::uint64_t v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        v = v * 10 + static_cast<std::uint64_t>(c - '0');
    }
    return v;
}

Result<UtcTime> utcOption(const std::string& text) {
    std::string t = text;
    if (t.size() == 20 && t[19] == 'Z' && t[10] == 'T') t.insert(19, ".000");  // whole seconds, as --clock
    return parseUtc(t);
}

// Branch JSON without null values (an absent head or fork point is omitted), so it stays inside the catalog schema subset.
Json branchJson(const BranchRecord& b) {
    Json j = Json::object();
    j["id"] = b.id.str();
    j["name"] = b.name;
    j["kind"] = std::string(branchKindName(b.kind));
    if (b.head) j["head"] = b.head->str();
    if (b.forkedFrom) j["forkedFrom"] = b.forkedFrom->str();
    j["archived"] = b.archived;
    j["createdAt"] = formatUtc(b.createdAt);
    return j;
}

std::string branchName(WorkspaceService& svc, const BranchId& id) {
    auto bs = svc.branches();
    if (bs.ok())
        for (const auto& b : bs.value())
            if (b.id == id) return b.name;
    return {};
}

// MG-3038: the workspace's album, shown beside the branches that are its tracks. A workspace without one shows nothing new.
std::optional<ws::AlbumRecord> shownAlbum(Invocation& inv) {
    auto album = ws::albumRecord(inv.service);
    if (album.ok()) return album.value();
    inv.warnings.push_back("the album of this workspace could not be read: " + album.error().code);
    return std::nullopt;
}

// ---------------- branch list ----------------
Result<Json> cmdBranchList(Invocation& inv) {
    auto branches = inv.service.branches();
    if (!branches.ok()) return Result<Json>(branches.error());
    Json arr = Json::array();
    const auto album = shownAlbum(inv);
    for (const auto& b : branches.value()) {
        Json j = branchJson(b);
        if (album && album->trackOf(b.id.str())) j["album"] = ws::albumOfBranch(*album, b.id.str());
        if (b.head) {
            auto h = inv.service.history(b.id.str(), 1);
            if (!h.ok()) return Result<Json>(h.error());
            if (!h->empty()) j["head_sequence"] = Json(h->front().record.sequence);
        }
        arr.push(j);
    }
    Json out = Json::object();
    out["branches"] = arr;
    return out;
}

// ---------------- branch create ----------------
Result<Json> cmdBranchCreate(Invocation& inv) {
    const std::string name = str(inv.params, "name");
    const std::string kindText = inv.params["kind"].isString() ? inv.params["kind"].asString() : std::string("draft");
    const BranchKind kind = kindText == "alternative" ? BranchKind::Alternative : BranchKind::Draft;
    const std::string from = inv.params["from"].isString() ? inv.params["from"].asString() : inv.branch();
    auto created = inv.service.createBranch(name, kind, from, Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
    if (!created.ok() && (created.error().code == "ws.service.branch" || created.error().code == "ws.service.revision") &&
        from.rfind("rev_", 0) != 0 && inv.service.findVersionName(from).ok())
        created = inv.service.createBranchFromVersion(name, kind, from, Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));  // a named version
    if (!created.ok()) return Result<Json>(created.error());
    return branchJson(created.value());
}

// ---------------- branch switch ----------------
Result<Json> cmdBranchSwitch(Invocation& inv) {
    if (!inv.params["branch"].isString())
        return Result<Json>::fail("studio.usage.branch", "name the branch to switch to: --branch NAME");
    auto target = resolveSwitchTarget(inv.service, inv.params["branch"].asString());
    if (!target.ok()) return Result<Json>(target.error());
    auto pending = pendingWork(inv.service, target->branch.id.str());
    if (!pending.ok()) return Result<Json>(pending.error());
    Json out = Json::object();
    out["branch"] = branchJson(target->branch);
    Json head = Json::object();
    head["revision"] = target->head.revision.id.str();
    head["sequence"] = Json(target->head.revision.sequence);
    head["content_hash"] = target->head.revision.envelopeHash;
    out["head"] = head;
    Json undo = Json::object();
    undo["can_undo"] = target->undo.canUndo();
    undo["can_redo"] = target->undo.canRedo();
    undo["undo_depth"] = Json(static_cast<std::uint64_t>(target->undo.undoDepth));
    undo["redo_depth"] = Json(static_cast<std::uint64_t>(target->undo.redoDepth));
    out["undo"] = undo;
    Json p = Json::object();
    p["sessions"] = Json(static_cast<std::uint64_t>(pending->sessions.size()));
    p["tasks"] = Json(static_cast<std::uint64_t>(pending->tasks.size()));
    p["proposals"] = Json(static_cast<std::uint64_t>(pending->proposals.size()));
    if (pending->checkpoint) p["checkpoint"] = pending->checkpoint->id.str();
    Json keys = Json::array();
    for (const auto& k : pending->draftKeys) keys.push(k);
    p["draft_keys"] = keys;
    out["pending"] = p;
    out["written"] = false;  // switching is view state of a studio window; the song history is not changed
    return out;
}

// ---------------- branch diff ----------------
// MG-3017: --request-tracks "3,5" (track numbers) and --request-bars FROM-TO (from 1, both included, FROM <= TO).
Result<std::optional<DiffRequest>> diffRequestOf(const Json& params) {
    const bool hasTracks = params["request_tracks"].isString(), hasBars = params["request_bars"].isString();
    if (!hasTracks && !hasBars) return std::optional<DiffRequest>{};
    DiffRequest r;
    if (hasTracks) {
        const std::string text = params["request_tracks"].asString();
        std::size_t at = 0;
        while (at <= text.size()) {
            const std::size_t comma = std::min(text.find(',', at), text.size());
            std::string item = text.substr(at, comma - at);
            while (!item.empty() && item.front() == ' ') item.erase(item.begin());
            while (!item.empty() && item.back() == ' ') item.pop_back();
            if (item.empty() || item.size() > 19 || item.find_first_not_of("0123456789") != std::string::npos)
                return Result<std::optional<DiffRequest>>::fail("studio.usage.request", "--request-tracks takes track numbers separated by commas, such as 3,5; nothing was compared");
            r.tracks.push_back(std::stoull(item));
            at = comma + 1;
        }
    }
    if (hasBars) {
        const std::string text = params["request_bars"].asString();
        auto bars = parseMergeBars(text);
        const std::size_t dash = text.find('-');
        const bool reversed = bars.ok() && dash != std::string::npos && text.substr(0, dash).find_first_not_of(" 0123456789") == std::string::npos &&
                              !text.substr(0, dash).empty() && std::stoll(text.substr(0, dash)) != bars->first;
        if (!bars.ok() || reversed)
            return Result<std::optional<DiffRequest>>::fail("studio.usage.request", "--request-bars takes FROM-TO with 1 <= FROM <= TO, such as 9-16; nothing was compared");
        r.fromBar = bars->first;
        r.toBar = bars->second;
    }
    return std::optional<DiffRequest>{r};
}

Result<Json> cmdBranchDiff(Invocation& inv) {
    const std::string from = str(inv.params, "from");
    const std::string to = inv.params["to"].isString() ? inv.params["to"].asString() : inv.branch();
    auto request = diffRequestOf(inv.params);  // MG-3017: a bad request is refused before anything is compared
    if (!request.ok()) return Result<Json>(request.error());
    // Both versions are read once: the counts, the note list and the bars describe the same two versions even when a
    // branch moves on while the command runs (MG-1789 FR-005).
    auto a = resolveVersionRef(inv.service, from);
    if (!a.ok()) return Result<Json>(a.error());
    auto b = resolveVersionRef(inv.service, to);
    if (!b.ok()) return Result<Json>(b.error());
    const VersionDiff v = diffEnvelopes(a->envelope, b->envelope);
    Json out = Json::object();
    out["from"] = from;
    out["to"] = to;
    out["from_hash"] = v.fromHash;
    out["to_hash"] = v.toHash;
    out["empty"] = v.empty();
    Json c = Json::object();
    c["notes_added"] = Json(static_cast<std::uint64_t>(v.count(DiffKind::Added)));
    c["notes_removed"] = Json(static_cast<std::uint64_t>(v.count(DiffKind::Removed)));
    c["notes_modified"] = Json(static_cast<std::uint64_t>(v.count(DiffKind::Modified)));
    c["notes_moved"] = Json(static_cast<std::uint64_t>(v.count(DiffKind::Moved)));
    c["notes_renumbered"] = Json(static_cast<std::uint64_t>(v.renumbered.size()));  // MG-4161
    c["tracks"] = Json(static_cast<std::uint64_t>(v.tracks.size()));
    c["chords"] = Json(static_cast<std::uint64_t>(v.chords.size()));
    c["sections"] = Json(static_cast<std::uint64_t>(v.sections.size()));
    c["constraints"] = Json(static_cast<std::uint64_t>(v.constraints.size()));
    c["locks"] = Json(static_cast<std::uint64_t>(v.locks.size()));
    c["plan"] = v.plan.has_value();
    c["song"] = Json(static_cast<std::uint64_t>(v.song.size()));
    out["counts"] = c;
    out["summary"] = v.summary();
    {  // MG-3017: locked material of the older version, and the person's request (read only)
        if (request.value()) {
            auto scope = requestScope(*request.value(), a->envelope.score, b->envelope.score);
            if (!scope.ok()) return Result<Json>::fail("studio.usage.request", scope.error().message + "; nothing was compared");
        }
        const DiffLocks locks = checkLocksAndRequest(a->envelope.score, b->envelope.score, request.value());
        out["locks"] = diffLocksJson(locks);
        out["region_locks_not_checked"] = locks.regionLocks ? Json(static_cast<std::uint64_t>(*locks.regionLocks)) : Json(nullptr);
        if (locks.request) out["request"] = diffRequestJson(*locks.request);
    }
    // MG-1789: --notes adds the changed notes of the same comparison and a per-bar note F1; without it the output is
    // unchanged. Read only.
    if (inv.params["notes"].asBool(false)) {
        const Composition& fromScore = a->envelope.score;
        const Composition& toScore = b->envelope.score;
        auto noteJson = [](const std::optional<Note>& n, StableId track) {
            if (!n) return Json(nullptr);
            Json j = Json::object();
            j["track"] = Json(static_cast<std::uint64_t>(track));
            j["start"] = Json(static_cast<std::int64_t>(n->start));
            j["pitch"] = Json(static_cast<std::int64_t>(n->pitch));
            j["duration"] = Json(static_cast<std::int64_t>(n->duration));
            j["velocity"] = Json(static_cast<std::int64_t>(n->velocity));
            return j;
        };
        Json notes = Json::array();
        for (const auto& nc : v.notes) {
            const bool removed = nc.kind == DiffKind::Removed;
            const Composition& shown = removed ? fromScore : toScore;
            const std::optional<Note>& side = removed ? nc.before : nc.after;
            const Tick at = side ? side->start : 0;
            const auto pos = shown.timeMap.positionAt(at < 0 ? 0 : at);
            Json e = Json::object();
            e["id"] = Json(static_cast<std::uint64_t>(nc.note));
            e["kind"] = Json(diffKindName(nc.kind));
            e["track"] = Json(static_cast<std::uint64_t>(removed ? nc.fromTrack : nc.toTrack));
            e["bar"] = Json(static_cast<std::int64_t>(pos.bar + 1));
            e["beat"] = Json(static_cast<std::int64_t>(pos.beat + 1));
            Json fields = Json::array();
            for (const auto& f : nc.fields) fields.push(Json(f));
            e["fields"] = fields;
            e["before"] = noteJson(nc.before, nc.fromTrack);
            e["after"] = noteJson(nc.after, nc.toTrack);
            notes.push(e);
        }
        out["notes"] = notes;
        Json bars = Json::array();
        for (const auto& m : barMatches(fromScore, toScore)) {
            Json r = Json::object();
            r["bar"] = Json(static_cast<std::int64_t>(m.bar));
            r["from_notes"] = Json(static_cast<std::uint64_t>(m.fromNotes));
            r["to_notes"] = Json(static_cast<std::uint64_t>(m.toNotes));
            r["matched"] = Json(static_cast<std::uint64_t>(m.matched));
            r["f1"] = Json(std::round(m.f1 * 1e6) / 1e6);
            bars.push(r);
        }
        out["bars"] = bars;
        out["f1_rule"] = "notes match by track, onset tick and pitch";
    }
    return out;
}

// ---------------- branch merge / promote ----------------
Result<Json> mergeOrPromote(Invocation& inv, bool promote) {
    if (promote && !inv.params["promote"].asBool(false))
        return Result<Json>::fail("studio.usage.promote",
                                  "promotion is the person's explicit action: name it with --promote (and the target with --branch NAME); nothing was written");
    if (!inv.params["branch"].isString() || inv.params["branch"].asString().empty())
        return Result<Json>::fail("studio.usage.branch", std::string(promote ? "promote" : "merge") +
                                                             " needs --branch NAME naming the target branch (never defaulted); nothing was written");
    if (!inv.dryRun && !inv.baseRevision)
        return Result<Json>::fail("studio.usage.base_revision",
                                  "give --base-revision ID, the head of the target branch you reviewed (or --dry-run); nothing was written");
    const std::string into = inv.params["branch"].asString();
    // run() already refused a base revision that is not the head of the target; commit against that head's token.
    auto head = inv.service.snapshot(into);
    if (!head.ok()) return Result<Json>(head.error().code == "ws.service.branch" ? Error{"ws.merge.unknown", head.error().message} : head.error());
    MergeActionRequest req;
    req.promote = promote;
    req.into = into;
    req.apply = true;  // a dry run applies to the copy run() opened, so it reports the version it would store
    req.baseToken = head->token.str();
    if (promote) {
        req.candidate = str(inv.params, "candidate");
        if (req.candidate.rfind("rev_", 0) != 0) {  // a branch name or id: its head is the candidate
            auto bs = inv.service.branches();
            if (!bs.ok()) return Result<Json>(bs.error());
            for (const auto& b : bs.value())
                if ((b.name == req.candidate || b.id.str() == req.candidate) && b.head) req.candidate = b.head->str();
        }
        req.candidateHash = str(inv.params, "hash");
        req.label = "promote candidate (studio cli)";
    } else {
        req.from = str(inv.params, "from");
        req.label = "Merge from " + req.from + " (studio cli)";
        req.acceptSemantic = inv.params["accept_semantic"].asBool(false);  // MG-745: --accept-semantic
        // MG-3564: the window's questions: --track, --bars, --answers.
        auto usage = [](const Error& e) { return Result<Json>::fail("studio.usage.merge_options", e.message); };
        if (inv.params["track"].isString()) {  // a digit string (intProp)
            const std::string t = inv.params["track"].asString();
            const bool digits = !t.empty() && t.size() <= 19 && t.find_first_not_of("0123456789") == std::string::npos;
            if (!digits || std::stoull(t) == 0) return Result<Json>::fail("studio.usage.merge_options", "--track needs a track number; nothing was written");
            req.track = static_cast<StableId>(std::stoull(t));
        }
        if (inv.params["bars"].isString()) {
            auto bars = parseMergeBars(inv.params["bars"].asString());
            if (!bars.ok()) return usage(bars.error());
            req.bars = bars.value();
        }
        if (req.track && req.bars)
            return Result<Json>::fail("studio.usage.merge_options", "give --track or --bars, not both (the window offers one scope at a time); nothing was written");
        if (inv.params["answers"].isString()) {
            auto answers = parseMergeAnswers(inv.params["answers"].asString());
            if (!answers.ok()) return usage(answers.error());
            req.answers = answers->named;
            req.answerRest = answers->rest;
        }
    }
    MergeActionOutcome act = runMergeAction(inv.service, req);
    if (act.error) {
        if (act.report && !act.committed) inv.errorResult = *act.report;  // the conflict or semantic report (nothing was committed)
        return Result<Json>(*act.error);
    }
    return *act.report;
}

Result<Json> cmdBranchMerge(Invocation& inv) { return mergeOrPromote(inv, false); }
Result<Json> cmdBranchPromote(Invocation& inv) { return mergeOrPromote(inv, true); }

// ---------------- revision restore ----------------
Result<Json> cmdRevisionRestore(Invocation& inv) {
    const std::string target = str(inv.params, "target");
    const std::string branch = inv.branch();
    auto preview = previewRestore(inv.service, branch, target);
    if (!preview.ok()) return Result<Json>(preview.error());
    auto bridge = DocumentBridge::attach(inv.service, branch);
    if (!bridge.ok()) return Result<Json>(bridge.error());
    const std::string reason = inv.params["reason"].isString() ? inv.params["reason"].asString() : "restore " + target;
    auto committed = restoreVersion(bridge.value(), target, reason);
    if (!committed.ok()) return Result<Json>(committed.error());
    auto snap = inv.service.snapshotAt(committed->revision.str());
    if (!snap.ok()) return Result<Json>(snap.error());
    Json out = Json::object();
    out["branch"] = snap->branch.name;
    out["revision"] = committed->revision.str();
    out["sequence"] = Json(committed->sequence);
    out["token"] = committed->token.str();
    out["content_hash"] = snap->revision.envelopeHash;
    out["score_hash"] = snap->revision.scoreHash;
    Json from = Json::object();
    from["revision"] = preview->target.revision.id.str();
    from["content_hash"] = preview->target.revision.envelopeHash;
    out["restored_from"] = from;
    out["summary"] = preview->summary;
    return out;
}

// MG-4147: an approval naming the draft it accepted (MG-2887) shows the draft, the draft's role and model (read from the
// draft version's own record; left out when it cannot be read or names none) and whether the person edited it. Other
// versions show none of these keys.
void addDraft(Json& out, WorkspaceService& service, const RevisionMetadata& meta) {
    if (!meta.draftSource) return;
    Json d = Json::object();
    d["revision"] = meta.draftSource->revision.str();
    d["hash"] = meta.draftSource->hash;
    out["draft"] = d;
    if (auto dm = service.revisionMetadata(meta.draftSource->revision.str()); dm.ok()) {
        if (!dm->role.empty()) out["draft_role"] = dm->role;
        if (dm->provider && !dm->provider->model.empty()) out["draft_model"] = dm->provider->model;
    }
    if (meta.editedKnown) out["edited"] = Json(meta.editedBeforeApproval);  // MG-4319: never guessed
}

// ---------------- revision show ----------------
Result<Json> cmdRevisionShow(Invocation& inv) {
    auto snap = inv.params["revision"].isString() ? inv.service.snapshotAt(inv.params["revision"].asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)  // a malformed id is a usage error, as in candidate_branch.cpp
        return Result<Json>::fail("ws.service.revision", "malformed version id: " + snap.error().message);
    if (!snap.ok()) return Result<Json>(snap.error());
    const RevisionRecord& r = snap->revision;
    auto meta = inv.service.revisionMetadata(r.id.str());
    if (!meta.ok()) return Result<Json>(meta.error());
    Json out = Json::object();
    out["revision"] = r.id.str();
    out["sequence"] = Json(r.sequence);
    out["token"] = snap->token.str();
    out["branch"] = r.branch.str();
    out["branch_name"] = branchName(inv.service, r.branch);
    out["content_hash"] = r.envelopeHash;
    out["score_hash"] = r.scoreHash;
    out["operation"] = meta->operation;
    out["author"] = r.author;
    out["author_type"] = std::string(actorKindText(meta->authorType));
    out["role"] = meta->role;
    out["reason"] = r.reason;
    Json parents = Json::array();
    for (const auto& p : r.parents) parents.push(p.str());
    out["parents"] = parents;
    if (meta->target) out["restore_target"] = meta->target->str();
    if (meta->provider) out["provider"] = providerJson(meta->provider);
    if (meta->planOrigin) {  // MG-1236: the model and audit row of the exchange that wrote the compiled plan
        out["plan_model"] = meta->planOrigin->model;
        out["plan_audit_id"] = Json(meta->planOrigin->auditId);
    }
    addDraft(out, inv.service, meta.value());  // MG-4147
    out["created_at"] = formatUtc(r.createdAt);
    std::uint64_t notes = 0;
    for (const auto& t : snap->envelope.score.tracks) notes += t.notes.size();
    out["tracks"] = Json(static_cast<std::uint64_t>(snap->envelope.score.tracks.size()));
    out["notes"] = Json(notes);
    if (const auto album = shownAlbum(inv); album && album->trackOf(r.branch.str())) out["album"] = ws::albumOfBranch(*album, r.branch.str());
    if (meta->operation == "undo" || meta->operation == "redo") {  // MG-5376
        const auto action = meta->operation == "undo" ? orch::RestoreAction::Undo : orch::RestoreAction::Redo;
        out["note_difference"] = orch::noteDifferenceJson(action, orch::undoDifference(inv.service, r.id.str(), action));
    }
    return out;
}

// ---------------- history list ----------------
Result<Json> cmdHistoryList(Invocation& inv) {
    const auto limit = inv.params["limit"].isString() ? number(inv.params, "limit") : std::optional<std::uint64_t>(50);
    if (!limit || *limit < 1 || *limit > kMaxHistoryPage)
        return Result<Json>::fail("studio.usage.limit", "--limit must be a whole number from 1 to 1000");
    auto h = inv.service.history(inv.branch(), static_cast<std::size_t>(*limit));
    if (!h.ok()) return Result<Json>(h.error());
    Json arr = Json::array();
    for (const auto& r : h.value()) {
        Json row = revisionToJson(r.record, r.token);
        // MG-1236 (FR-006): a compiled version whose plan a provider wrote names that model and audit row.
        if (auto meta = inv.service.revisionMetadata(r.record.id.str()); meta.ok()) {
            if (meta->planOrigin) {
                row["plan_model"] = meta->planOrigin->model;
                row["plan_audit_id"] = Json(meta->planOrigin->auditId);
            }
            addDraft(row, inv.service, meta.value());  // MG-4147
        }
        arr.push(row);
    }
    Json out = Json::object();
    out["branch"] = inv.branch();
    out["revisions"] = arr;
    return out;
}

// ---------------- history search ----------------
Result<Json> cmdHistorySearch(Invocation& inv) {
    const Json& p = inv.params;
    HistoryQuery q;
    if (p["author"].isString()) {
        auto k = actorKindFrom(p["author"].asString());
        if (!k) return Result<Json>::fail("ws.search.query", "--author must be user, agent or system");
        q.authorType = k;
    }
    q.role = str(p, "role");
    q.providerProfile = str(p, "provider");
    q.model = str(p, "model");
    q.instrument = str(p, "instrument");
    q.section = str(p, "section");
    q.branch = str(p, "branch");
    for (const char* k : {"since", "until"}) {
        if (!p[k].isString()) continue;
        auto t = utcOption(p[k].asString());
        if (!t.ok()) return Result<Json>::fail("ws.search.query", std::string("--") + k + " must be a UTC time like 2026-01-01T00:00:00Z");
        (std::string(k) == "since" ? q.from : q.to) = t.value();
    }
    if (p["decision"].isString()) {
        auto d = decisionKindFromName(p["decision"].asString());
        if (!d) return Result<Json>::fail("ws.search.query", "--decision must be approve, reject, revise, promote, restore, merge, lock or detach_plan");
        q.decision = d;
    }
    if (p["limit"].isString()) {
        auto n = number(p, "limit");
        if (!n) return Result<Json>::fail("ws.search.query", "--limit must be a whole number from 1 to 1000");
        q.limit = static_cast<std::size_t>(*n);
    }
    if (p["before"].isString()) {
        auto n = number(p, "before");
        if (!n) return Result<Json>::fail("ws.search.query", "--before must be a version sequence (whole number)");
        q.before = *n;
    }
    auto index = HistoryIndex::build(inv.service);
    if (!index.ok()) return Result<Json>(index.error());
    auto page = index->query(q);
    if (!page.ok()) return Result<Json>(page.error());
    Json entries = Json::array();
    for (const auto& e : page->entries) {
        Json j = Json::object();
        j["sequence"] = Json(e.sequence);
        j["revision"] = e.revision.str();
        j["branch"] = e.branch.str();
        j["author_type"] = std::string(actorKindText(e.authorType));
        j["role"] = e.role;
        j["author"] = e.author;
        j["operation"] = e.operation;
        if (e.provider) j["provider"] = providerJson(e.provider);
        if (e.planOrigin) {  // MG-1236
            j["plan_model"] = e.planOrigin->model;
            j["plan_audit_id"] = Json(e.planOrigin->auditId);
        }
        j["created_at"] = formatUtc(e.createdAt);
        Json tracks = Json::array();
        for (const auto& t : e.tracks) {
            Json x = Json::object();
            x["id"] = Json(static_cast<std::uint64_t>(t.id));
            x["name"] = t.name;
            x["program"] = t.program;
            tracks.push(x);
        }
        j["tracks"] = tracks;
        Json sections = Json::array();
        for (const auto& s : e.sections) {
            Json x = Json::object();
            x["label"] = s.label;
            x["start_bar"] = s.startBar;
            sections.push(x);
        }
        j["sections"] = sections;
        Json decisions = Json::array();
        for (const auto& d : e.decisions) decisions.push(std::string(decisionKindName(d)));
        j["decisions"] = decisions;
        j["summary"] = e.summary;
        if (!e.mergedVia.empty()) {  // MG-1642: the merges that carried this change (absent when none)
            Json links = Json::array();
            for (const auto& m : e.mergedVia) {
                Json x = Json::object();
                x["sequence"] = Json(m.sequence);
                x["target_branch"] = m.targetBranch.str();
                x["target_name"] = branchLabel(index->branches(), m.targetBranch);
                links.push(x);
            }
            j["merged_via"] = links;
            j["branch_name"] = branchLabel(index->branches(), e.branch);
        }
        if (!e.sectionMoves.empty()) {  // MG-1643: sections this version moved (absent when none)
            Json moves = Json::array();
            for (const auto& m : e.sectionMoves) {
                Json x = Json::object();
                x["label"] = m.label;
                x["from_bar"] = m.fromBar;
                x["to_bar"] = m.toBar;
                x["notes"] = Json(static_cast<std::uint64_t>(m.notes));
                moves.push(x);
            }
            j["section_moves"] = moves;
        }
        entries.push(j);
    }
    Json out = Json::object();
    out["entries"] = entries;
    if (page->next) out["next"] = Json(*page->next);
    out["examined"] = Json(static_cast<std::uint64_t>(page->examined));
    return out;
}

// ---------------- catalog records ----------------
const char* kBranchProp = R"("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"})";
const char* kRefDesc = "revision id, branch name or id (its head) or named version";

CatalogInfo info(const std::string& params, const std::string& output, const char* sideEffect, std::vector<CatalogExample> examples,
                 const char* base = "optional") {
    CatalogInfo c;
    c.params = schemaOf(params.c_str());
    c.output = schemaOf(output.c_str());
    c.sideEffect = sideEffect;
    c.baseRevision = base;
    c.examples = std::move(examples);
    return c;
}

std::string closed(const std::string& props, const std::string& required = "") {
    return std::string(R"({"type": "object", "additionalProperties": false, )") + (required.empty() ? "" : "\"required\": [" + required + "], ") +
           "\"properties\": {" + props + "}}";
}

std::string strProp(const char* name, int maxLen, const std::string& description) {
    return std::string("\"") + name + R"(": {"type": "string", "minLength": 1, "maxLength": )" + std::to_string(maxLen) +
           R"(, "description": ")" + description + "\"}";
}

std::string intProp(const char* name, const char* description) {
    return std::string("\"") + name + R"(": {"type": "string", "minLength": 1, "maxLength": 19, "pattern": "^[0-9]+$", "description": ")" +
           description + "\"}";
}

const char* kMergeReportOutput = R"({"type": "object", "required": ["operation", "applied", "target", "incoming_revision", "ancestor_revision",
    "taken", "conflicts", "renumbered"], "properties": {
    "operation": {"type": "string", "enum": ["merge", "promote"]}, "applied": {"type": "boolean"},
    "target": {"type": "object", "required": ["branch", "branch_id", "revision", "token"], "properties": {
        "branch": {"type": "string"}, "branch_id": {"type": "string"}, "revision": {"type": "string"}, "token": {"type": "string"}}},
    "incoming_revision": {"type": "string"}, "ancestor_revision": {"type": "string"},
    "taken": {"type": "array", "items": {"type": "string"}},
    "conflicts": {"type": "array", "items": {"type": "object", "required": ["kind", "identity", "reason"], "properties": {
        "kind": {"type": "string"}, "identity": {"type": "string"}, "reason": {"type": "string"}}}},
    "renumbered": {"type": "array", "items": {"type": "object", "properties": {"from": {"type": "integer"}, "to": {"type": "integer"}}}},
    "interference": {"type": "array", "description": "MG-1240, promotions, only when there are any: parts written over chords that have changed since", "items": {"type": "object"}},
    "moved_sections": {"type": "array", "description": "MG-4967, promotions, only when there are any: the bars the draft writes in where another section stands now", "items": {"type": "string"}},
    "plan_changes": {"type": "array", "description": "MG-4737, promotions, only when there are any: what changed in the song's plan since the draft", "items": {"type": "string"}},
    "newer_notes": {"type": "object", "description": "MG-4737 (promotions), MG-4929 (merges), only when there are any: newer notes of the song that the draft or the merge takes out", "required": ["since_version", "since_revision", "parts"], "properties": {
        "since_version": {"type": "integer"}, "since_revision": {"type": "string"}, "parts": {"type": "array", "items": {"type": "object"}}}},
    "unread_versions": {"type": "array", "description": "MG-4930, only when newer notes were looked for and a version of the song could not be read: its number", "items": {"type": "integer"}},
    "changed_since_draft": {"type": "string", "description": "MG-4737, MG-4929: the findings above in words; for a promotion with stale_parts, for a merge only the newer notes"},
    "stale_parts": {"type": "array", "description": "MG-3050, only when there are any: parts that would sound over other chords, another key or metre than in the version their notes come from; a warning", "items": {"type": "object", "required": ["track", "track_name", "from", "kinds", "bars"], "properties": {"track": {"type": "integer"}, "track_name": {"type": "string"}, "from": {"type": "string", "enum": ["song", "draft"]}, "kinds": {"type": "array", "items": {"type": "string"}}, "bars": {"type": "array", "items": {"type": "integer"}}}}},
    "left_out": {"type": "array", "items": {"type": "object", "required": ["part", "reason"], "properties": {"part": {"type": "string"}, "reason": {"type": "string"}}}},
    "semantic": {"type": "array", "items": {"type": "object", "required": ["kind", "rule", "key", "tick", "bar", "beat", "tracks", "track_names", "evidence"],
        "properties": {"kind": {"type": "string", "enum": ["register_collision", "parallel_fifths", "parallel_octaves", "chord_fit_drop"]},
        "rule": {"type": "string"}, "key": {"type": "string"}, "tick": {"type": "integer"}, "bar": {"type": "integer"}, "beat": {"type": "number"},
        "tracks": {"type": "array", "items": {"type": "integer"}}, "track_names": {"type": "array", "items": {"type": "string"}},
        "evidence": {"type": "object"}, "text": {"type": "string"}}}},
    "accept_semantic": {"type": "boolean"},
    "answered": {"type": "array", "items": {"type": "string"}},
    "candidate": {"type": "object", "properties": {"revision": {"type": "string"}, "hash": {"type": "string"}, "author": {"type": "string"}}},
    "result": {"type": "object", "required": ["revision", "token", "sequence", "envelope_hash", "score_hash"], "properties": {
        "revision": {"type": "string"}, "token": {"type": "string"}, "sequence": {"type": "integer"},
        "envelope_hash": {"type": "string"}, "score_hash": {"type": "string"}}}}})";

const char* kBranchItem = R"({"type": "object", "required": ["id", "name", "kind", "archived"], "properties": {
    "id": {"type": "string"}, "name": {"type": "string"}, "kind": {"type": "string"}, "head": {"type": "string"},
    "forkedFrom": {"type": "string"}, "archived": {"type": "boolean"}, "createdAt": {"type": "string"},
    "head_sequence": {"type": "integer"},
    "album": {"type": "object", "description": "MG-3038: only for a track of the workspace's album: id, title, track, track_title, position"}}})";

bool alwaysWrites(const Json&) { return true; }

void add(Registry& r, std::string name, std::string summary, bool writes, std::vector<int> exits, Handler h, CatalogInfo c) {
    CommandRow row{std::move(name), std::move(summary), writes ? std::function<bool(const Json&)>(alwaysWrites) : nullptr, false,
                   std::move(exits), std::move(h)};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace

void addBranchCommands(Registry& r) {
    const std::string branch = kBranchProp;
    add(r, "branch list", "every branch with id, name, kind, head, archived flag and head sequence", false, {0, 1, 2, 3, 4, 5, 7}, cmdBranchList,
        info(closed(branch), std::string(R"({"type": "object", "required": ["branches"], "properties": {"branches": {"type": "array", "items": )") +
                                 kBranchItem + "}}}",
             "read", {{{"studio", "branch", "list", "--input", "{song}", "--json"}, 0, "list the branches of the song"}}));

    add(r, "branch create", "new draft (or --kind alternative) branch --name N whose head is --from REF (default: head of --branch)", true,
        {0, 1, 2, 3, 4, 5, 7}, cmdBranchCreate,
        info(closed(branch + ", " + strProp("name", 128, "new branch name, unique ignoring ASCII case") + ", " +
                        strProp("from", 256, kRefDesc) + R"(, "kind": {"type": "string", "enum": ["draft", "alternative"], "description": "default draft"})",
                    "\"name\""),
             kBranchItem, "write",
             {{{"studio", "branch", "create", "--name", "idea", "--input", "{song}", "--json"}, 0,
               "create the draft branch idea from main (in memory with --input)"}}));

    add(r, "branch switch", "verify --branch and report its head, undo state and pending work (switching writes nothing)", false,
        {0, 1, 2, 3, 4, 5, 7}, cmdBranchSwitch,
        info(closed(branch, "\"branch\""), R"({"type": "object", "required": ["branch", "head", "undo", "pending", "written"], "properties": {
            "branch": {"type": "object"}, "head": {"type": "object", "required": ["revision", "sequence", "content_hash"], "properties": {
                "revision": {"type": "string"}, "sequence": {"type": "integer"}, "content_hash": {"type": "string"}}},
            "undo": {"type": "object", "required": ["can_undo", "can_redo", "undo_depth", "redo_depth"], "properties": {
                "can_undo": {"type": "boolean"}, "can_redo": {"type": "boolean"}, "undo_depth": {"type": "integer"}, "redo_depth": {"type": "integer"}}},
            "pending": {"type": "object", "required": ["sessions", "tasks", "proposals", "draft_keys"], "properties": {
                "sessions": {"type": "integer"}, "tasks": {"type": "integer"}, "proposals": {"type": "integer"}, "checkpoint": {"type": "string"},
                "draft_keys": {"type": "array", "items": {"type": "string"}}}},
            "written": {"type": "boolean"}}})",
             "read", {{{"studio", "branch", "switch", "--branch", "main", "--input", "{song}", "--json"}, 0, "check the main branch before working on it"}}));

    add(r, "branch diff", "compare two versions (--from REF [--to REF], default the head of --branch) by stable identity", false,
        {0, 1, 2, 3, 4, 5, 7}, cmdBranchDiff,
        info(closed(branch + ", " + strProp("from", 256, kRefDesc) + ", " + strProp("to", 256, kRefDesc) +
                        R"js(, "notes": {"type": "boolean", "description": "also list every changed note and a note F1 per bar (MG-1789, --notes)"})js" + ", " +
                        strProp("request_tracks", 4096, "MG-3017: the requested tracks, track numbers separated by commas (as branch merge --track)") + ", " +
                        strProp("request_bars", 32, "MG-3017: the requested bars FROM-TO (from 1, both included)"),
                    "\"from\""),
             R"({"type": "object", "required": ["from", "to", "from_hash", "to_hash", "empty", "counts", "summary", "locks", "region_locks_not_checked"], "properties": {
                "from": {"type": "string"}, "to": {"type": "string"}, "from_hash": {"type": "string"}, "to_hash": {"type": "string"},
                "empty": {"type": "boolean"}, "counts": {"type": "object"}, "summary": {"type": "string"},
                "notes": {"type": "array", "items": {"type": "object", "required": ["id", "kind", "track", "bar", "beat", "fields"],
                    "description": "also before and after: the note's track, start, pitch, duration and velocity, or null for an added (before) or removed (after) note",
                    "properties": {"id": {"type": "integer"}, "kind": {"type": "string"}, "track": {"type": "integer"}, "bar": {"type": "integer"},
                        "beat": {"type": "integer"}, "fields": {"type": "array", "items": {"type": "string"}}}}},
                "bars": {"type": "array", "items": {"type": "object", "required": ["bar", "from_notes", "to_notes", "matched", "f1"], "properties": {
                    "bar": {"type": "integer"}, "from_notes": {"type": "integer"}, "to_notes": {"type": "integer"}, "matched": {"type": "integer"},
                    "f1": {"type": "number"}}}},
                "f1_rule": {"type": "string"},
                "locks": {"type": "array", "description": "MG-3017: every track, note, chord and section locked in the older version; region locks are only counted. state speaks of notes and controller events, and of a chord's or section's own fields; subject then identity ascending",
                    "items": {"type": "object", "required": ["subject", "identity", "state", "notes_changed", "controls_changed"], "properties": {
                        "subject": {"type": "string", "enum": ["track", "note", "chord", "section"]}, "identity": {"type": "string"},
                        "state": {"type": "string", "enum": ["identical", "changed", "removed"]},
                        "notes_changed": {"type": "integer"}, "controls_changed": {"type": "integer"},
                        "settings_changed": {"type": "array", "items": {"type": "string", "enum": ["locked", "muted", "solo", "group", "name", "program", "channel", "other"]},
                            "description": "tracks only: the changed track settings"}}}},
                "region_locks_not_checked": {"type": "integer", "description": "MG-3017: the number of region locks of the older version, or null when they can't be read"},
                "request": {"type": "object", "description": "MG-3017, only with --request-tracks or --request-bars; bars null when only tracks were named",
                    "required": ["tracks", "bars", "changed_inside", "took_effect", "changed_outside", "outside", "more", "other_changes"], "properties": {
                        "tracks": {"type": "array", "items": {"type": "integer"}}, "bars": {"type": "array", "items": {"type": "integer"}, "description": "[FROM, TO], or null when only tracks were named"}, "changed_inside": {"type": "integer"}, "took_effect": {"type": "boolean"},
                        "changed_outside": {"type": "integer", "description": "notes and controller events only; other_changes names what else changed"},
                        "other_changes": {"type": "array", "items": {"type": "string", "enum": ["tempo", "metre", "key", "chords", "sections", "tracks"]}}, "more": {"type": "integer"},
                        "outside": {"type": "array", "items": {"type": "object", "required": ["track", "bar"], "properties": {
                            "track": {"type": "integer"}, "bar": {"type": "integer"}}}}}}}})",
             "read", {{{"studio", "branch", "diff", "--from", "main", "--to", "main", "--input", "{song}", "--json"}, 0, "identical versions give an empty diff"},
                      {{"studio", "branch", "diff", "--from", "main", "--to", "main", "--notes", "--input", "{song}", "--json"}, 0,
                       "list the changed notes and a note F1 per bar (none changed: every bar 1.0)"}}));

    add(r, "branch merge",
        "merge --from SOURCE into the target --branch NAME (needs --base-revision unless --dry-run; conflicts: exit 7, nothing committed; "
        "musical clashes: exit 7 unless --accept-semantic; a merge that takes nothing: exit 7 ws.merge.nothing_taken)",
        true, {0, 1, 2, 3, 4, 5, 7}, cmdBranchMerge,
        info(closed(branch + ", " + strProp("from", 256, kRefDesc) +
                        R"js(, "accept_semantic": {"type": "boolean", "description": "explicit approval of the merge's semantic findings (--accept-semantic)"})js" +
                        ", " + intProp("track", "merge only this track (the window's active track): its number in the target version") + ", " +
                        strProp("bars", 32, "merge only bars FROM-TO (from 1, both included, with chords and sections), as the window's bar range") + ", " +
                        strProp("answers", 4096, "answers to the conflicts: KEY=CHOICE,... (keep_current, take_incoming, take_base); *=CHOICE for the rest"),
                    "\"from\""),
             kMergeReportOutput, "write",
             {{{"studio", "branch", "merge", "--branch", "main", "--from", "main", "--input", "{song}", "--dry-run", "--json"}, 7,
               "a source already contained in the target is refused with ws.merge.nothing"}},
             "required"));

    add(r, "branch promote",
        "promote an assistant candidate into --branch NAME; the person names it with --promote (needs --candidate, --hash, --base-revision unless --dry-run)",
        true, {0, 1, 2, 3, 4, 5, 7}, cmdBranchPromote,
        info(closed(branch + ", " + strProp("candidate", 256, "candidate revision id, or the branch whose head it is") + ", " +
                        strProp("hash", 128, "the candidate content hash the person reviewed") +
                        R"js(, "promote": {"type": "boolean", "description": "the explicit promotion flag (--promote)"})js",
                    "\"candidate\", \"hash\""),
             kMergeReportOutput, "write",
             {{{"studio", "branch", "promote", "--branch", "main", "--candidate", "main", "--hash", "none", "--input", "{song}", "--json"}, 2,
               "without --promote nothing is promoted (studio.usage.promote)"}},
             "required"));

    add(r, "revision restore", "append one version to --branch whose content equals --target REF (history is never rewritten)", true,
        {0, 1, 2, 3, 4, 5, 7}, cmdRevisionRestore,
        info(closed(branch + ", " + strProp("target", 256, kRefDesc) + ", " + strProp("reason", 2000, "label stored with the version"), "\"target\""),
             R"({"type": "object", "required": ["branch", "revision", "sequence", "token", "content_hash", "score_hash", "restored_from", "summary"],
                "properties": {"branch": {"type": "string"}, "revision": {"type": "string"}, "sequence": {"type": "integer"},
                "token": {"type": "string"}, "content_hash": {"type": "string"}, "score_hash": {"type": "string"},
                "restored_from": {"type": "object", "required": ["revision", "content_hash"], "properties": {
                "revision": {"type": "string"}, "content_hash": {"type": "string"}}}, "summary": {"type": "string"}}})",
             "write",
             {{{"studio", "revision", "restore", "--target", "main", "--input", "{song}", "--json"}, 7,
               "restoring the head itself is refused with ws.restore.nothing"}}));

    add(r, "revision show", "facts of one version (--revision ID, default the head of --branch): hashes, operation, author, parents", false,
        {0, 1, 2, 3, 4, 5, 7}, cmdRevisionShow,
        info(closed(branch + ", " + strProp("revision", 256, "revision id")),
             R"({"type": "object", "required": ["revision", "sequence", "token", "branch", "content_hash", "score_hash", "operation", "author",
                "author_type", "parents", "created_at"], "properties": {"revision": {"type": "string"},
                "sequence": {"type": "integer"}, "token": {"type": "string"}, "branch": {"type": "string"}, "branch_name": {"type": "string"},
                "content_hash": {"type": "string"}, "score_hash": {"type": "string"}, "operation": {"type": "string"},
                "author": {"type": "string"}, "author_type": {"type": "string"}, "role": {"type": "string"}, "reason": {"type": "string"},
                "parents": {"type": "array", "items": {"type": "string"}}, "restore_target": {"type": "string"},
                "provider": {"type": "object"}, "plan_model": {"type": "string"}, "plan_audit_id": {"type": "integer"},
                "draft": {"type": "object", "description": "MG-4147: only for an approval naming its draft: revision, hash"},
                "draft_role": {"type": "string"}, "draft_model": {"type": "string"}, "edited": {"type": "boolean"},
                "created_at": {"type": "string"}, "tracks": {"type": "integer"}, "notes": {"type": "integer"},
                "note_difference": {"type": "object", "description": "MG-5376: only for a version made by undo or redo: action, before, after, applied, and the ids of the added, removed and changed notes; when a version can't be read, action and an error with code and message"},
                "album": {"type": "object", "description": "MG-3038: only for a track of the workspace's album: id, title, track, track_title, position"}}})",
             "read", {{{"studio", "revision", "show", "--input", "{song}", "--json"}, 0, "facts of the head of main"}}));

    add(r, "history list", "versions of --branch newest first along first parents (--limit 1..1000, default 50)", false, {0, 1, 2, 3, 4, 5, 7},
        cmdHistoryList,
        info(closed(branch + ", " + intProp("limit", "1..1000, default 50")),
             R"({"type": "object", "required": ["branch", "revisions"], "properties": {"branch": {"type": "string"},
                "revisions": {"type": "array", "items": {"type": "object", "required": ["id", "sequence", "token", "branch", "author"], "properties": {
                "id": {"type": "string"}, "sequence": {"type": "integer"}, "token": {"type": "string"}, "branch": {"type": "string"},
                "author": {"type": "string"}, "draft": {"type": "object"}, "draft_role": {"type": "string"},
                "draft_model": {"type": "string"}, "edited": {"type": "boolean"}}}}}})",
             "read", {{{"studio", "history", "list", "--input", "{song}", "--json"}, 0, "the versions of main"}}));

    add(r, "history search",
        "search every version by author kind, role, provider, model, time, instrument, section, decision or branch (newest first, paged)", false,
        {0, 1, 2, 3, 4, 5, 7}, cmdHistorySearch,
        info(closed(std::string(R"("author": {"type": "string", "enum": ["user", "agent", "system"]}, )") +
                    R"("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "only versions recorded on this branch"}, )" +
                    strProp("role", 64, "assistant role") + ", " + strProp("provider", 128, "provider profile") + ", " +
                    strProp("model", 128, "model label") + ", " + strProp("since", 32, "UTC time, inclusive") + ", " +
                    strProp("until", 32, "UTC time, inclusive") + ", " + strProp("instrument", 128, "trk:<id>, program:<0..127> or a track name") +
                    ", " + strProp("section", 128, "bar:<n> or a section label") + ", " +
                    R"("decision": {"type": "string", "enum": ["approve", "reject", "revise", "promote", "restore", "merge", "lock", "detach_plan"]}, )" +
                    intProp("limit", "1..1000, default 200") + ", " + intProp("before", "cursor: versions with a smaller sequence")),
             R"({"type": "object", "required": ["entries", "examined"], "properties": {
                "entries": {"type": "array", "items": {"type": "object", "required": ["sequence", "revision", "branch", "author_type", "operation"], "properties": {
                "sequence": {"type": "integer"}, "revision": {"type": "string"}, "branch": {"type": "string"}, "author_type": {"type": "string"},
                "operation": {"type": "string"}}}},
                "next": {"type": "integer"}, "examined": {"type": "integer"}}})",
             "read", {{{"studio", "history", "search", "--author", "user", "--input", "{song}", "--json"}, 0, "versions made by the person"}}));
}

}  // namespace mg::studio
