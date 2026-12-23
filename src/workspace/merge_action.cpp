// The one merge-and-promote action (MG-690, R6-068; extracted from MG-654). See merge_action.h.
#include "midigenesis/workspace/merge_action.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/stale_parts.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

Json mergeActionReport(const StagedMerge& s, const StagedPromotion* promotion, bool promote, bool acceptSemantic) {
    Json j = Json::object();
    j["operation"] = Json(std::string(promote ? "promote" : "merge"));
    j["applied"] = Json(false);
    Json target = Json::object();
    target["branch"] = Json(s.target.name);
    target["branch_id"] = Json(s.target.id.str());
    target["revision"] = Json(s.currentRevision.str());
    target["token"] = Json(s.currentToken);
    j["target"] = target;
    j["incoming_revision"] = Json(s.incomingRevision.str());
    j["ancestor_revision"] = Json(s.baseRevision.str());
    JsonArray taken;
    for (const auto& t : s.applied) taken.emplace_back(t);
    j["taken"] = Json(std::move(taken));
    JsonArray conflicts;
    for (const auto& cf : s.conflicts) {
        Json o = Json::object();
        o["kind"] = Json(std::string(mergeItemKindName(cf.kind)));
        o["identity"] = Json(cf.identity);
        o["reason"] = Json(cf.reason);
        conflicts.push_back(std::move(o));
    }
    j["conflicts"] = Json(std::move(conflicts));
    JsonArray ren;
    for (const auto& [from, to] : s.renumbered) {
        Json o = Json::object();
        o["from"] = Json(static_cast<std::int64_t>(from));
        o["to"] = Json(static_cast<std::int64_t>(to));
        ren.push_back(std::move(o));
    }
    j["renumbered"] = Json(std::move(ren));
    JsonArray left;  // MG-3563: song-wide parts of the other version that the merge does not bring
    for (const auto& l : s.leftOut) {
        Json o = Json::object();
        o["part"] = Json(l.part);
        o["reason"] = Json(l.reason);
        left.push_back(std::move(o));
    }
    j["left_out"] = Json(std::move(left));
    j["partial"] = Json(s.partial());  // MG-4263: part of the other version stays mergeable (one parent)
    {
        // MG-4263 (contract): the rest grouped by track and bars (1-based, from the other version's notes, or the
        // current one's for a note the other version removed); a change that is no note is grouped under track 0.
        std::map<std::pair<StableId, std::pair<int, int>>, int> groups;
        const auto noteAt = [](const Composition& song, StableId id) -> std::optional<std::pair<StableId, Tick>> {
            for (const Track& t : song.tracks)
                for (const Note& n : t.notes)
                    if (n.id == id) return std::pair{t.id, n.start};
            return std::nullopt;
        };
        std::map<StableId, std::pair<int, int>> spans;
        int other = 0;
        for (const std::string& k : s.rest) {
            std::optional<std::pair<StableId, Tick>> at;
            if (k.rfind("note:", 0) == 0 && k.size() > 5 && k.find_first_not_of("0123456789", 5) == std::string::npos) {
                const StableId id = std::stoull(k.substr(5));
                at = noteAt(s.incoming.score, id);
                if (!at) at = noteAt(s.current.score, id);
            }
            if (!at) {
                ++other;
                continue;
            }
            const int bar = s.incoming.score.timeMap.tickToBar(at->second).bar + 1;
            auto [it, fresh] = spans.emplace(at->first, std::pair{bar, bar});
            if (!fresh) it->second = {std::min(it->second.first, bar), std::max(it->second.second, bar)};
            ++groups[{at->first, {0, 0}}];
        }
        JsonArray rest;
        for (const auto& [track, span] : spans) {
            Json o = Json::object();
            o["track"] = Json(static_cast<std::int64_t>(track));
            o["bars"] = Json(std::to_string(span.first) + "-" + std::to_string(span.second));
            o["changes"] = Json(static_cast<std::int64_t>(groups[{track, {0, 0}}]));
            rest.push_back(std::move(o));
        }
        if (other) {
            Json o = Json::object();
            o["track"] = Json(static_cast<std::int64_t>(0));
            o["bars"] = Json(std::string());
            o["changes"] = Json(static_cast<std::int64_t>(other));
            rest.push_back(std::move(o));
        }
        j["rest"] = Json(std::move(rest));
    }
    {
        JsonArray kept;  // MG-4263 (FR-006): decided in an earlier partial merge of this draft, not asked again
        for (const auto& k : s.decidedEarlier) {
            Json e = Json::object();
            e["item"] = Json(k.item);
            e["version"] = Json(k.merge);
            kept.push_back(std::move(e));
        }
        j["decided_earlier"] = Json(std::move(kept));
    }
    for (const auto* list : {&s.earlierPartial, &s.unclear}) {  // MG-4263 (D4): an older program's limited merge
        JsonArray items;
        for (const auto& e : *list) {
            Json o = Json::object();
            o["item"] = Json(e.item);
            o["reason"] = Json(e.reason);
            o["merge"] = Json(e.merge);
            items.push_back(std::move(o));
        }
        j[list == &s.unclear ? "unclear" : "earlier_partial"] = Json(std::move(items));
    }
    if (!promote) {  // MG-745
        JsonArray sem;
        for (const auto& f : semanticFindings(s)) sem.push_back(semanticFindingJson(f));
        j["semantic"] = Json(std::move(sem));
        j["accept_semantic"] = Json(acceptSemantic);
        if (const auto stale = staleParts(s); !stale.empty()) j["stale_parts"] = stalePartsJson(stale);  // MG-3050: a warning, never a refusal
    }
    if (promotion) {
        Json cand = Json::object();
        cand["revision"] = Json(promotion->candidate.str());
        cand["hash"] = Json(promotion->candidateHash);
        cand["author"] = Json(promotion->author);
        j["candidate"] = cand;
    }
    return j;
}

namespace {
std::string trimmed(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return std::string(s);
}
std::optional<int> wholeNumber(const std::string& s) {
    if (s.empty() || s.size() > 6 || !std::all_of(s.begin(), s.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; })) return std::nullopt;
    return std::stoi(s);
}
Error optionsError(const std::string& message) { return Error{"ws.merge.options", message + "; nothing was written"}; }
}  // namespace

Result<std::pair<int, int>> parseMergeBars(std::string_view text) {
    const std::string t = trimmed(text);
    const auto dash = t.find('-');
    const auto from = dash == std::string::npos ? std::nullopt : wholeNumber(trimmed(std::string_view(t).substr(0, dash)));
    const auto to = dash == std::string::npos ? std::nullopt : wholeNumber(trimmed(std::string_view(t).substr(dash + 1)));
    if (!from || !to || *from < 1 || *to < 1) return optionsError("the bar range must be FROM-TO with whole bar numbers from 1, such as 5-8");
    return std::make_pair(std::min(*from, *to), std::max(*from, *to));
}

Result<MergeAnswers> parseMergeAnswers(std::string_view text) {
    MergeAnswers out;
    std::string all(text);
    if (trimmed(all).empty()) return optionsError("the answers are empty; give KEY=CHOICE, such as note:42=take_incoming");
    std::size_t start = 0;
    while (start <= all.size()) {
        const auto comma = all.find(',', start);
        const std::string item = trimmed(std::string_view(all).substr(start, comma == std::string::npos ? std::string::npos : comma - start));
        start = comma == std::string::npos ? all.size() + 1 : comma + 1;
        const auto eq = item.find('=');
        if (eq == std::string::npos) return optionsError("the answer '" + item + "' is not KEY=CHOICE");
        const std::string key = trimmed(std::string_view(item).substr(0, eq)), name = trimmed(std::string_view(item).substr(eq + 1));
        std::optional<ConflictChoice> choice;
        for (ConflictChoice c : {ConflictChoice::KeepCurrent, ConflictChoice::TakeIncoming, ConflictChoice::TakeBase})
            if (name == conflictChoiceName(c)) choice = c;
        if (key.empty() || !choice) return optionsError("the answer '" + item + "' needs a key and one of keep_current, take_incoming, take_base");
        if (key == "*") {
            if (out.rest) return optionsError("'*' is answered twice");
            out.rest = choice;
        } else {
            out.named.emplace_back(key, *choice);
        }
    }
    return out;
}

MergeActionOutcome runMergeAction(WorkspaceService& svc, const MergeActionRequest& r) {
    MergeActionOutcome out;
    std::optional<StagedPromotion> promotion;
    StagedMerge staged;
    if (r.promote) {
        auto s = stagePromotion(svc, r.into, r.candidate, r.candidateHash);
        if (!s.ok()) {
            out.error = s.error();
            return out;
        }
        promotion = std::move(s).take();
        staged = promotion->merge;
    } else {
        // MG-3564: the window's scope.
        MergeScope scope;
        if (r.track && r.bars) {
            out.error = optionsError("give a track or a bar range, not both (the window offers one scope at a time)");
            return out;
        }
        if (r.track) scope.tracks = {*r.track};
        if (r.bars) {
            auto head = svc.snapshot(r.into);
            if (!head.ok()) {
                out.error = head.error().code == "ws.service.branch" ? Error{"ws.merge.unknown", head.error().message} : head.error();
                return out;
            }
            const auto& map = head->envelope.score.timeMap;
            scope.begin = map.barToTick(r.bars->first - 1);
            scope.end = map.barToTick(r.bars->second);
            scope.chords = scope.sections = true;
        }
        // MG-4263 (FR-005): a track or bars that neither song has are refused with that reason, before anything else.
        if (r.track || r.bars) {
            auto target = svc.snapshot(r.into);
            auto other = resolveVersionRef(svc, r.from);
            if (target.ok() && other.ok()) {
                const Composition& a = target->envelope.score;
                const Composition& b = other->envelope.score;
                const auto hasTrack = [](const Composition& c, StableId id) {
                    return std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; });
                };
                if (r.track && !hasTrack(a, *r.track) && !hasTrack(b, *r.track)) {
                    out.error = Error{"ws.merge.scope", "track " + std::to_string(*r.track) + " is in neither song; nothing was written"};
                    return out;
                }
                if (r.bars) {
                    const Tick end = std::max(a.endTick(), b.endTick());
                    if (*scope.begin >= end) {
                        out.error = Error{"ws.merge.scope", "bars " + std::to_string(r.bars->first) + "-" + std::to_string(r.bars->second) +
                                                                " are past the end of both songs; nothing was written"};
                        return out;
                    }
                }
            }
        }
        auto s = stageMerge(svc, r.into, r.from, scope);
        if (!s.ok()) {
            out.error = s.error();
            return out;
        }
        staged = std::move(s).take();
    }
    // MG-4159: a merge that takes nothing says so (not the same as ws.merge.nothing, the source already being part of the target, which
    // stageMerge refuses before staging): nothing taken and no answered conflict that offered a choice. An answer, even "keep
    // current" for every conflict, is the person's decision: that merge is written and the branch counts as merged, as in the
    // window (lead ruling 2026-12-22). A question with keep current as its only answer (the plan, a locked item) is no choice.
    // Promotions keep their own rules.
    bool answeredAny = false;
    // MG-3564: the answers to the conflicts, as the window gives them (every conflict once; plan and lock questions keep current).
    if (!r.promote && (!r.answers.empty() || r.answerRest)) {
        const auto rows = conflictRows(staged);
        std::set<std::string> keys, named;
        for (const auto& row : rows) keys.insert(row.key);
        for (const auto& [key, choice] : r.answers) {
            if (!keys.count(key) || !named.insert(key).second) {
                out.report = mergeActionReport(staged, nullptr, false, r.acceptSemantic);
                out.error = Error{"ws.merge.resolution", (keys.count(key) ? "the conflict " + key + " is answered twice" : key + " is not a conflict of this merge") +
                                                             "; nothing was written"};
                return out;
            }
        }
        std::vector<ConflictResolution> resolutions;
        JsonArray answered;
        for (const auto& row : rows) {
            std::optional<ConflictChoice> choice = r.answerRest;
            for (const auto& [key, c] : r.answers)
                if (key == row.key) choice = c;
            if (!choice) continue;
            answeredAny = answeredAny || row.options.size() > 1;
            resolutions.push_back({row.key, *choice, std::nullopt});
            answered.emplace_back(row.key + "=" + std::string(conflictChoiceName(*choice)));
        }
        if (resolutions.size() == rows.size() && !rows.empty()) {
            auto resolved = resolveConflicts(staged, resolutions);
            if (!resolved.ok()) {
                out.report = mergeActionReport(staged, nullptr, false, r.acceptSemantic);
                out.error = resolved.error();
                return out;
            }
            staged = std::move(resolved).take();
        }
        out.report = mergeActionReport(staged, nullptr, false, r.acceptSemantic);
        (*out.report)["answered"] = Json(std::move(answered));
    } else {
        out.report = mergeActionReport(staged, promotion ? &*promotion : nullptr, r.promote, r.acceptSemantic);
    }
    const bool nothingTaken = !promotion && staged.applied.empty() && staged.clean() && !answeredAny;
    if (out.report) (*out.report)["nothing_taken"] = Json(nothingTaken);
    if (!r.apply) return out;
    if (nothingTaken) {
        std::string left;
        for (const auto& l : staged.leftOut) left += (left.empty() ? "" : ", ") + l.part + " (" + l.reason + ")";
        out.error = Error{"ws.merge.nothing_taken", "the merge takes nothing from '" + r.from + "'; left out: " +
                                                        (left.empty() ? std::string("none (it has no change for this target)") : left) +
                                                        "; nothing was written"};
        return out;
    }
    if (!staged.clean()) {
        out.error = Error{"ws.merge.conflicts", std::to_string(staged.conflicts.size()) +
                                                    " conflict(s) must be resolved in the studio before merging; nothing was written"};
        return out;
    }
    auto bridge = DocumentBridge::attach(svc, r.into);
    if (!bridge.ok()) {
        out.error = bridge.error();
        return out;
    }
    if (auto g = requireOrigin(bridge->head().branch, staged.target.id, staged.target.name); !g.ok()) {
        out.error = g.error();
        return out;
    }
    // The commit is prepared against the token the person reviewed: the service refuses it as stale when the target moved.
    staged.currentToken = r.baseToken;
    Result<CommitResult> committed = Error{"ws.merge.internal", "not committed"};
    if (promotion) {
        StagedPromotion p = *promotion;
        p.merge = staged;
        committed = commitPromotion(bridge.value(), p, r.label);
    } else {
        committed = commitMerge(bridge.value(), staged, r.label, MergeCommitOptions{r.acceptSemantic});
    }
    if (!committed.ok()) {
        out.error = committed.error();
        return out;
    }
    out.committed = committed.value();
    auto snap = svc.snapshotAt(committed->revision.str());
    if (!snap.ok()) {
        out.error = snap.error();
        return out;
    }
    Json result = Json::object();
    result["revision"] = Json(committed->revision.str());
    result["token"] = Json(committed->token.str());
    result["sequence"] = Json(static_cast<std::int64_t>(committed->sequence));
    result["envelope_hash"] = Json(snap->revision.envelopeHash);
    result["score_hash"] = Json(snap->revision.scoreHash);
    (*out.report)["result"] = result;
    (*out.report)["applied"] = Json(true);
    return out;
}

}  // namespace mg::ws
