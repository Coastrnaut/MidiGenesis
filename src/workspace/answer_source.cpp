#include "midigenesis/workspace/answer_source.h"

#include <algorithm>
#include <vector>

#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/stale_proposal.h"

namespace mg::ws {

namespace {
const std::string kStart = "answer of bars ";

// Reads a whole number of 1 to 6 digits from the front of `text`; 0 when there is none.
int takeNumber(std::string_view& text) {
    int value = 0;
    std::size_t digits = 0;
    while (digits < text.size() && digits < 6 && text[digits] >= '0' && text[digits] <= '9') value = value * 10 + (text[digits++] - '0');
    text.remove_prefix(digits);
    return value;
}

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

std::string barsText(int first, int last) {
    return first == last ? "bar " + std::to_string(first) : "bars " + std::to_string(first) + "-" + std::to_string(last);
}
}  // namespace

std::string answerScope(int firstBar, int lastBar, int atBar, const std::string& relation) {
    return kStart + std::to_string(firstBar) + "-" + std::to_string(lastBar) + " at bar " + std::to_string(atBar) + " (" + relation + ")";
}

std::optional<std::pair<int, int>> answerSourceBars(const RevisionMetadata& version) {
    if (version.authorType != ActorKind::Agent || version.role != kAnswerRole || version.scope.rfind(kStart, 0) != 0) return std::nullopt;
    std::string_view text = version.scope;
    text.remove_prefix(kStart.size());
    const int first = takeNumber(text);
    if (text.empty() || text.front() != '-') return std::nullopt;
    text.remove_prefix(1);
    const int last = takeNumber(text);
    if (first < 1 || last < first) return std::nullopt;
    return std::pair{first, last};
}

std::string changedAnswerSource(const Composition& madeOn, const Composition& now, const edit::RegenScope& source) {
    ProposalContext read;
    read.scopeTracks = source.tracks;
    read.begin = source.begin;
    read.end = source.end;
    for (const ContextFinding& f : contextFindings(madeOn, now, read)) {
        if (f.kind != ContextKind::Scope) continue;  // chords, key and sections of the source bars do not count
        const Track* part = trackOf(madeOn, f.tracks.front());
        std::string changed;
        for (const std::string& range : barRanges(f.bars)) changed += (changed.empty() ? "" : ", ") + range;
        return "the answer was made from " +
               barsText(madeOn.timeMap.tickToBar(source.begin).bar + 1, madeOn.timeMap.tickToBar(source.end - 1).bar + 1) + " of \"" +
               (part ? part->name : std::string()) + "\", and " + (f.bars.size() == 1 ? "bar " + changed + " has" : "bars " + changed + " have") +
               " changed since";
    }
    return {};
}

std::string changedAnswerSource(WorkspaceService& service, std::string_view version, const Composition& now) {
    const auto stored = service.revisionMetadata(version);
    if (!stored.ok() || !stored->baseRevision) return {};
    const auto bars = answerSourceBars(stored.value());
    if (!bars) return {};
    const auto madeOn = service.snapshotAt(stored->baseRevision->str());
    const auto answer = service.snapshotAt(version);
    if (!madeOn.ok() || !answer.ok()) return {};
    const Composition& before = madeOn->envelope.score;
    edit::RegenScope source;
    source.begin = before.timeMap.barToTick(bars->first - 1);
    source.end = before.timeMap.barToTick(bars->second);
    for (const Track& t : answer->envelope.score.tracks)  // the answer is written into the part it was made from
        if (const Track* old = trackOf(before, t.id); old && old->notes != t.notes) source.tracks.push_back(t.id);
    std::sort(source.tracks.begin(), source.tracks.end());
    return changedAnswerSource(before, now, source);
}

}  // namespace mg::ws
