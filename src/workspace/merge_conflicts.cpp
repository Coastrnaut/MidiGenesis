// Three-way conflict contract (MG-385). See include/midigenesis/workspace/merge_conflicts.h.
#include "midigenesis/workspace/merge_conflicts.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/orchestration/state.h"

namespace mg::ws {

std::string_view conflictChoiceName(ConflictChoice c) {
    switch (c) {
        case ConflictChoice::KeepCurrent: return "keep_current";
        case ConflictChoice::TakeIncoming: return "take_incoming";
        case ConflictChoice::TakeBase: return "take_base";
        case ConflictChoice::Manual: return "manual";
    }
    return "keep_current";
}

namespace {

std::string reasonText(const std::string& r) {
    if (r == "both_changed") return "Changed differently on both branches since they split.";
    if (r == "delete_modify") return "Removed on one branch and changed on the other.";
    if (r == "add_add") return "Added differently on both branches.";
    if (r == "locked") return "Locked on the target branch; unlock it there first to take the incoming change.";
    if (r == "plan_not_merged") return "Plans are never merged; the target keeps its plan.";
    if (r == "missing_track") return "Its track is not part of the merged result.";
    return r;
}

std::string conflictKey(const MergeConflict& c) { return std::string(mergeItemKindName(c.kind)) + ":" + c.identity; }

bool keepOnly(MergeItemKind k) { return k == MergeItemKind::Plan; }

}  // namespace

std::string describeMergeValue(MergeItemKind kind, const MergeValue& v) {
    std::ostringstream s;
    switch (kind) {
        case MergeItemKind::Note:
            if (!v.note) return "(absent)";
            s << "pitch " << v.note->pitch << ", start " << v.note->start << ", length " << v.note->duration << ", velocity "
              << v.note->velocity << ", track " << v.noteTrack << (v.note->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Track:
            if (!v.track) return "(absent)";
            s << "'" << v.track->name << "', channel " << v.track->channel + 1 << ", program " << v.track->program
              << (v.track->muted ? ", muted" : "") << (v.track->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Chord:
            if (!v.chord) return "(absent)";
            s << v.chord->symbol << " for " << v.chord->duration << " ticks" << (v.chord->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Section:
            if (!v.section) return "(absent)";
            s << v.section->label << " (" << v.section->type << "), " << v.section->bars << " bars" << (v.section->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Constraint:
            if (!v.constraint) return "(absent)";
            s << (v.constraint->hard ? "hard: " : "soft: ") << v.constraint->value;
            return s.str();
        case MergeItemKind::Plan:
            if (!v.planHash) return "(absent)";
            return "plan " + v.planHash->substr(0, std::min<std::size_t>(v.planHash->size(), 24));
    }
    return "(absent)";
}

std::vector<ConflictRow> conflictRows(const StagedMerge& staged) {
    std::vector<ConflictRow> rows;
    for (const auto& c : staged.conflicts) {
        ConflictRow r;
        r.key = conflictKey(c);
        r.kind = c.kind;
        switch (c.kind) {
            case MergeItemKind::Note: {
                StableId track = c.current.note ? c.current.noteTrack : c.incoming.note ? c.incoming.noteTrack : c.base.noteTrack;
                r.title = "Note " + c.identity + " (track " + std::to_string(track) + ")";
                break;
            }
            case MergeItemKind::Track: r.title = "Track " + c.identity; break;
            case MergeItemKind::Chord: r.title = "Chord at tick " + c.identity; break;
            case MergeItemKind::Section: r.title = "Section at bar " + std::to_string(std::stoi(c.identity) + 1); break;
            case MergeItemKind::Constraint: r.title = "Constraint " + c.identity; break;
            case MergeItemKind::Plan: r.title = "Plan"; break;
        }
        r.reason = c.reason;
        r.reasonText = reasonText(c.reason);
        r.baseText = describeMergeValue(c.kind, c.base);
        r.currentText = describeMergeValue(c.kind, c.current);
        r.incomingText = describeMergeValue(c.kind, c.incoming);
        r.options = {ConflictChoice::KeepCurrent};
        if (!keepOnly(c.kind) && c.reason != "locked")
            r.options.insert(r.options.end(), {ConflictChoice::TakeIncoming, ConflictChoice::TakeBase, ConflictChoice::Manual});
        rows.push_back(std::move(r));
    }
    return rows;
}

namespace {
bool valueKindMatches(MergeItemKind k, const MergeValue& v) {
    const int set = (v.note ? 1 : 0) + (v.track ? 1 : 0) + (v.chord ? 1 : 0) + (v.section ? 1 : 0) + (v.constraint ? 1 : 0) +
                    (v.planHash ? 1 : 0);
    if (set == 0) return true;  // absent = remove the item
    if (set > 1) return false;
    switch (k) {
        case MergeItemKind::Note: return v.note.has_value();
        case MergeItemKind::Track: return v.track.has_value();
        case MergeItemKind::Chord: return v.chord.has_value();
        case MergeItemKind::Section: return v.section.has_value();
        case MergeItemKind::Constraint: return v.constraint.has_value();
        case MergeItemKind::Plan: return false;
    }
    return false;
}
}  // namespace

Result<StagedMerge> resolveConflicts(const StagedMerge& staged, const std::vector<ConflictResolution>& resolutions) {
    auto bad = [](std::string m) { return Error{"ws.merge.resolution", std::move(m)}; };
    std::map<std::string, const ConflictResolution*> byKey;
    for (const auto& r : resolutions) {
        if (byKey.count(r.key)) return bad("conflict " + r.key + " is resolved twice");
        byKey[r.key] = &r;
    }
    const auto rows = conflictRows(staged);
    for (const auto& r : resolutions) {
        bool known = false;
        for (const auto& row : rows) known = known || row.key == r.key;
        if (!known) return bad("there is no conflict " + r.key);
    }
    RevisionEnvelope result = staged.proposed;
    for (std::size_t k = 0; k < staged.conflicts.size(); ++k) {
        const MergeConflict& c = staged.conflicts[k];
        const ConflictRow& row = rows[k];
        auto it = byKey.find(row.key);
        if (it == byKey.end()) return bad("conflict " + row.key + " has no resolution");
        const ConflictResolution& r = *it->second;
        if (std::find(row.options.begin(), row.options.end(), r.choice) == row.options.end())
            return bad(std::string(conflictChoiceName(r.choice)) + " is not allowed for " + row.key);
        const MergeValue* chosen = nullptr;
        switch (r.choice) {
            case ConflictChoice::KeepCurrent: chosen = &c.current; break;
            case ConflictChoice::TakeIncoming: chosen = &c.incoming; break;
            case ConflictChoice::TakeBase: chosen = &c.base; break;
            case ConflictChoice::Manual:
                if (!r.manual || !valueKindMatches(c.kind, *r.manual)) return bad("the manual value for " + row.key + " is not a " + std::string(mergeItemKindName(c.kind)));
                chosen = &*r.manual;
                break;
        }
        if (auto s = applyMergeValue(result, c.kind, c.identity, *chosen); !s.ok()) return s.error();
    }
    auto env = envelopeWithScore(staged.current, result.score, "merge with resolved conflicts");
    if (!env.ok()) return env.error();
    RevisionEnvelope finalEnv = std::move(env).take();
    if (result.constraints != staged.current.constraints) {
        auto with = withConstraints(finalEnv, result.constraints);
        if (!with.ok()) return with.error();
        finalEnv = std::move(with).take();
    }
    const auto violations = orch::lockViolations(staged.current.score, finalEnv.score);
    if (!violations.empty()) return Error{"ws.merge.locked", "the choices would change locked material: " + violations.front()};
    StagedMerge out = staged;
    out.proposed = std::move(finalEnv);
    out.conflicts.clear();
    for (const auto& r : resolutions) out.resolved.push_back(r.key + "=" + std::string(conflictChoiceName(r.choice)));
    return out;
}

}  // namespace mg::ws
