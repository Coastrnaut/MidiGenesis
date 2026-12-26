#include "midigenesis/workspace/changed_since_draft.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/workbench.h"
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

std::vector<std::string> planChanges(const StagedMerge& merge) {
    const std::string before = mergePlanKey(merge.base), now = mergePlanKey(merge.current);
    if (before == now || mergePlanKey(merge.incoming) == now) return {};
    if (now == "none") return {"plan removed"};
    if (before == "none") return {"plan added"};
    const auto old = planOf(merge.base), current = planOf(merge.current);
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

std::optional<NewerNotesGone> newerNotes(WorkspaceService& service, const StagedMerge& merge) {
    auto at = service.snapshotAt(merge.baseRevision.str());
    if (!at.ok()) return std::nullopt;
    const Composition common = at->envelope.score;
    // A result that has every note of the song takes none out, so no older version has to be read.
    if (newerNotesGone({}, merge.current.score, merge.proposed.score).empty()) return std::nullopt;
    std::optional<NewerNotesGone> out;
    for (int i = 0; i < kMaxOlderVersions && !at->revision.parents.empty(); ++i) {
        at = service.snapshotAt(at->revision.parents.front().str());
        if (!at.ok()) break;
        if (sameNotes(at->envelope.score, common)) continue;  // another kind of change: a chord, a name, a lock
        // A version that does not fit does not end the search: after an undo or a change back, an older one can fit.
        if (!hasNoneOfTheChanges(at->envelope.score, common, merge.incoming.score)) continue;
        auto gone = newerNotesGone(at->envelope.score, merge.current.score, merge.proposed.score);
        if (!gone.empty()) out = NewerNotesGone{at->revision.id, at->revision.sequence, std::move(gone)};  // the oldest stays
    }
    return out;
}

}  // namespace

ChangedSinceDraft changedSinceDraft(WorkspaceService& service, const StagedMerge& merge) {
    ChangedSinceDraft out;
    out.newer = newerNotes(service, merge);
    if (merge.baseRevision == merge.currentRevision) return out;  // the song is as it was
    out.chords = harmonicInterference(merge.base.score, merge.current.score, mergedPartOf(merge));
    for (StalePart& part : stalePartsSinceDraft(merge)) {
        const bool named = std::any_of(out.chords.begin(), out.chords.end(), [&](const HarmonicInterference& f) { return f.track == part.track; });
        if (named && part.kinds == std::vector<std::string>{"chords"}) continue;
        out.parts.push_back(std::move(part));
    }
    out.plan = planChanges(merge);
    return out;
}

ChangedSinceDraft newerNotesOfMerge(WorkspaceService& service, const StagedMerge& merge) {
    ChangedSinceDraft out;
    out.merge = true;
    out.newer = newerNotes(service, merge);
    return out;
}

std::vector<std::string> changedSinceDraftSentences(const ChangedSinceDraft& changed) {
    std::vector<std::string> out;
    if (changed.newer)
        out.push_back((changed.merge ? "This merge takes out newer notes of the song: " : "This draft takes out newer notes of the song: ") +
                      describeNotesGone(changed.newer->parts) + (changed.merge ? ". What it brings has none" : ". It has none") +
                      " of the changes made to the song's notes since version " + std::to_string(changed.newer->sinceVersion) + ".");
    if (!changed.chords.empty())
        out.push_back("The song's chords have changed since this draft was written; its notes may not fit in: " +
                      harmonicInterferencePlaces(changed.chords) + ".");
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
    std::string text;
    for (const std::string& sentence : changedSinceDraftSentences(changed)) text += (text.empty() ? "" : " ") + sentence;
    report["changed_since_draft"] = Json(text);
}

}  // namespace mg::ws
