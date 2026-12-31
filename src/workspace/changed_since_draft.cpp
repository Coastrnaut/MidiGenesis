#include "midigenesis/workspace/changed_since_draft.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/answer_source.h"
#include "midigenesis/workspace/moved_section.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

// MG-1240: the candidate with only the notes this merge takes from it, so that tracks and regions left out of the
// merge are not reported. It has the numbers of the merged song (MG-3559).
Composition mergedPartOf(const StagedMerge& merge) {
    const std::set<std::string> applied(merge.applied.begin(), merge.applied.end());
    Composition out = merge.incoming.score;
    for (auto& t : out.tracks)
        std::erase_if(t.notes, [&](const Note& n) { return !applied.count("note:" + std::to_string(n.id)); });
    return out;
}

// MG-4967: the bars the merge writes in, and what stands there now. Sections that the draft moves itself count as they are in the draft and in
// the result.
std::vector<std::string> movedUnderTheDraft(const StagedMerge& merge, const Composition& taken) {
    std::set<int> bars;
    for (const Track& t : taken.tracks)
        for (const Note& n : t.notes) bars.insert(taken.timeMap.tickToBar(n.start).bar);
    Composition older = merge.base.score, newer = merge.current.score;
    older.sections = merge.incoming.score.sections;
    newer.sections = merge.proposed.score.sections;
    std::vector<std::string> out;
    for (const MovedSection& m : movedSections(older, newer, bars)) out.push_back(describeMovedSection(m));
    return out;
}

std::optional<mgl::Document> planOf(const RevisionEnvelope& e) {
    if (e.plan) return e.plan;
    const auto read = orch::wb::planState(e.score);  // a song from a project file has its plan as text
    if (read.project) return read.project->plan;
    return std::nullopt;
}

// The parts of a plan by the name a person knows: "tempo", "section Chorus".
std::map<std::string, std::string> partsOf(const mgl::Document& plan) {
    static const std::map<std::string, std::string> kNamed{
        {"sections", "section "}, {"harmonies", "harmony "}, {"themes", "theme "}, {"phrases", "phrase "}, {"tracks", "track "}};
    static const std::map<std::string, std::string> kWords{{"mgl_version", "format version"}, {"tempos", "tempo"},      {"meters", "metre"},
                                                           {"arrange", "arrangement"},        {"cue_seconds", "cue length"}, {"ppq", "resolution"},
                                                           {"patches", "fine edits"}};
    std::map<std::string, std::string> out;
    const Json json = mgl::toJson(plan);
    for (const auto& [key, value] : json.asObject()) {
        if (const auto named = kNamed.find(key); named != kNamed.end() && value.isArray()) {
            std::string order;
            for (const Json& item : value.asArray()) {
                const std::string name = item["name"].asString();
                out[named->second + name] += item.dump();
                order += name + "\n";
            }
            if (key == "sections") out["order of the sections"] = order;
            continue;
        }
        const auto word = kWords.find(key);
        out[word == kWords.end() ? key : word->second] = value.dump();
    }
    return out;
}

}  // namespace

std::vector<std::string> planChangesBetween(const RevisionEnvelope& older, const RevisionEnvelope& newer) {
    const std::string before = mergePlanKey(older), now = mergePlanKey(newer);
    if (before == now) return {};
    if (now == "none") return {"plan removed"};
    if (before == "none") return {"plan added"};
    const auto old = planOf(older), current = planOf(newer);
    if (!old || !current) return {"the plan cannot be read"};
    const auto a = partsOf(*old), b = partsOf(*current);
    std::vector<std::string> out;
    bool moved = false, sectionsDiffer = false;
    const auto add = [&](const std::string& name, const char* how) {
        if (name == "order of the sections") {
            moved = true;
            return;
        }
        sectionsDiffer = sectionsDiffer || (*how && name.rfind("section ", 0) == 0);
        out.push_back(name + how);
    };
    for (const auto& [name, value] : a) {
        const auto it = b.find(name);
        if (it == b.end()) add(name, " (removed)");
        else if (it->second != value) add(name, "");
    }
    for (const auto& [name, value] : b)
        if (!a.count(name)) add(name, " (added)");
    if (moved && !sectionsDiffer) out.push_back("order of the sections");
    std::sort(out.begin(), out.end());
    return out;
}

namespace {

// The record of a version (its number, what came before) without its content.
std::optional<RevisionRecord> recordOf(WorkspaceService& service, const RevisionId& id) {
    auto reader = service.store().read();
    if (!reader.ok()) return std::nullopt;
    auto record = reader.value()->revision(id);
    return record.ok() ? record.value() : std::nullopt;
}

// Fills `newer`, `incomplete` and `unread`.
void findNewerNotes(WorkspaceService& service, const StagedMerge& merge, ChangedSinceDraft& out) {
    // A result that has every note of the song takes none out, so no older version has to be read.
    if (newerNotesGone({}, merge.current.score, merge.proposed.score).empty()) return;
    const auto base = service.snapshotAt(merge.baseRevision.str());  // as stored: merge.base can have other track numbers
    if (!base.ok()) {
        out.incomplete = out.unnumbered = true;
        return;
    }
    const Composition& common = base->envelope.score;
    std::optional<RevisionRecord> record = base->revision;
    for (int i = 0; i < kMaxOlderVersions && record && !record->parents.empty(); ++i) {
        const RevisionId id = record->parents.front();
        const auto at = service.snapshotAt(id.str());
        record = at.ok() ? std::optional(at->revision) : recordOf(service, id);
        if (!at.ok()) {  // MG-4930: the search goes on with the version before it, and the answer says so
            out.incomplete = true;
            if (record) out.unread.insert(out.unread.begin(), record->sequence);
            continue;
        }
        if (sameNotes(at->envelope.score, common)) continue;  // another kind of change: a chord, a name, a lock
        // A version that does not fit does not end the search: after an undo or a change back, an older one can fit.
        if (!hasNoneOfTheChanges(at->envelope.score, common, merge.incoming.score)) continue;
        auto gone = newerNotesGone(at->envelope.score, merge.current.score, merge.proposed.score);
        if (!gone.empty()) out.newer = NewerNotesGone{at->revision.id, at->revision.sequence, std::move(gone)};  // the oldest stays
    }
    if (!record) out.incomplete = out.unnumbered = true;  // the record is damaged too: its number and what came before are unknown
}

}  // namespace

ChangedSinceDraft changedSinceDraft(WorkspaceService& service, const StagedMerge& merge) {
    ChangedSinceDraft out;
    findNewerNotes(service, merge, out);
    if (merge.baseRevision == merge.currentRevision) return out;  // the song is as it was
    const Composition taken = mergedPartOf(merge);
    out.chords = harmonicInterference(merge.base.score, merge.current.score, taken);
    out.sections = movedUnderTheDraft(merge, taken);
    out.answer = changedAnswerSource(service, merge.incomingRevision.str(), merge.current.score);
    for (StalePart& part : stalePartsSinceDraft(merge)) {
        const bool named = std::any_of(out.chords.begin(), out.chords.end(), [&](const HarmonicInterference& f) { return f.track == part.track; });
        if (named && part.kinds == std::vector<std::string>{"chords"}) continue;
        out.parts.push_back(std::move(part));
    }
    if (mergePlanKey(merge.incoming) != mergePlanKey(merge.current)) out.plan = planChangesBetween(merge.base, merge.current);
    return out;
}

ChangedSinceDraft newerNotesOfMerge(WorkspaceService& service, const StagedMerge& merge) {
    ChangedSinceDraft out;
    out.merge = true;
    findNewerNotes(service, merge, out);
    return out;
}

std::vector<std::string> changedSinceDraftSentences(const ChangedSinceDraft& changed) {
    std::vector<std::string> out;
    if (changed.newer)
        out.push_back((changed.merge ? "This merge takes out newer notes of the song: " : "This draft takes out newer notes of the song: ") +
                      describeNotesGone(changed.newer->parts) + (changed.merge ? ". What it brings has none" : ". It has none") +
                      " of the changes made to the song's notes since version " + std::to_string(changed.newer->sinceVersion) + ".");
    if (changed.incomplete) {
        std::string which;
        for (const std::uint64_t n : changed.unread) which += (which.empty() ? "" : ", ") + std::to_string(n);
        if (!which.empty()) which = (changed.unread.size() > 1 ? "Versions " : "Version ") + which + (changed.unnumbered ? " and an older version" : "");
        out.push_back((which.empty() ? std::string("An older version") : which) +
                      " of the song cannot be read, so this comparison is incomplete: newer notes that would go may not be named here.");
    }
    if (!changed.chords.empty())
        out.push_back("The song's chords have changed since this draft was written; its notes may not fit in: " +
                      harmonicInterferencePlaces(changed.chords) + ".");
    if (!changed.sections.empty()) {
        std::string places;
        for (const std::string& place : changed.sections) places += (places.empty() ? "" : "; ") + place;
        out.push_back("Other sections stand where this draft writes: " + places + ".");
    }
    if (!changed.answer.empty()) out.push_back("T" + changed.answer.substr(1) + ".");  // "The answer was made from ..."
    if (!changed.parts.empty()) out.push_back("Look at these parts again: " + describeStaleParts(changed.parts) + ".");
    if (!changed.plan.empty()) {
        std::string names;
        for (const std::string& name : changed.plan) names += (names.empty() ? "" : ", ") + name;
        out.push_back("The song's plan has changed since this draft was written: " + names + ".");
    }
    return out;
}

void addChangedSinceDraft(Json& report, const ChangedSinceDraft& changed) {
    if (changed.empty()) return;
    if (!changed.chords.empty()) {
        Json list = Json::array();
        for (const auto& f : changed.chords) list.push(harmonicInterferenceJson(f));
        report["interference"] = list;
    }
    if (!changed.parts.empty()) report["stale_parts"] = stalePartsJson(changed.parts);
    if (!changed.sections.empty()) {
        Json list = Json::array();
        for (const std::string& place : changed.sections) list.push(Json(place));
        report["moved_sections"] = list;
    }
    if (!changed.plan.empty()) {
        Json list = Json::array();
        for (const std::string& name : changed.plan) list.push(Json(name));
        report["plan_changes"] = list;
    }
    if (changed.newer) {
        Json newer = Json::object();
        newer["since_version"] = Json(changed.newer->sinceVersion);
        newer["since_revision"] = Json(changed.newer->sinceRevision.str());
        newer["parts"] = notesGoneJson(changed.newer->parts);
        report["newer_notes"] = newer;
    }
    if (changed.incomplete) {
        Json list = Json::array();
        for (const std::uint64_t n : changed.unread) list.push(Json(n));
        report["unread_versions"] = list;
    }
    std::string text;
    for (const std::string& sentence : changedSinceDraftSentences(changed)) text += (text.empty() ? "" : " ") + sentence;
    report["changed_since_draft"] = Json(text);
}

}  // namespace mg::ws
