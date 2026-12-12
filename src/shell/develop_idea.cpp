#include "midigenesis/shell/develop_idea.h"

#include <algorithm>

namespace mg::shell {

namespace {
const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}
std::string joinNames(const std::vector<std::string>& names) {
    std::string s;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i) s += i + 1 == names.size() ? " and " : ", ";
        s += names[i];
    }
    return s;
}
std::string barsText(const Composition& c, const edit::RegenScope& s) {
    const int a = c.timeMap.tickToBar(s.begin).bar + 1;
    const int b = s.end > s.begin ? c.timeMap.tickToBar(s.end - 1).bar + 1 : a;
    return a == b ? "bar " + std::to_string(a) : "bars " + std::to_string(a) + "-" + std::to_string(b);
}
std::vector<std::string> scopeNames(const edit::ScopedProposal& p, const Composition& base) {
    std::vector<std::string> names;
    for (StableId id : p.scope.tracks) {
        const Track* t = trackById(p.result, id);
        if (!t) t = trackById(base, id);
        names.push_back(t ? t->name : "track " + std::to_string(id));
    }
    return names;
}
}  // namespace

Result<HookBars> hookBars(const Composition& c) {
    HookBars h;
    Tick first = 0, last = 0;
    bool any = false;
    auto take = [&](const Track& t) {
        for (const auto& n : t.notes) {
            if (!any || n.start < first) first = n.start;
            if (!any || n.end() > last) last = n.end();
            any = true;
        }
        h.sourceTracks.push_back(t.id);
    };
    for (const auto& t : c.tracks)
        if (t.locked && !t.notes.empty()) take(t);
    if (!any)
        for (const auto& t : c.tracks)
            if (!t.notes.empty()) {
                take(t);
                break;
            }
    if (!any) return Result<HookBars>::fail("shell.develop.no_hook", "the song has no notes to develop");
    h.startBar = c.timeMap.tickToBar(first).bar;
    h.endBar = c.timeMap.tickToBar(last > first ? last - 1 : first).bar + 1;
    return h;
}

std::vector<StableId> ensureAccompanimentTracks(Composition& c) {
    std::vector<StableId> added;
    auto has = [&](TrackRole r) { return std::any_of(c.tracks.begin(), c.tracks.end(), [r](const Track& t) { return t.role == r; }); };
    if (!has(TrackRole::Bass)) {
        Track t;
        t.id = c.allocateId();
        t.name = "Bass";
        t.role = TrackRole::Bass;
        t.channel = 1;
        t.program = 33;
        c.tracks.push_back(t);
        added.push_back(t.id);
    }
    if (!has(TrackRole::Drums)) {
        Track t;
        t.id = c.allocateId();
        t.name = "Drums";
        t.role = TrackRole::Drums;
        t.channel = 9;
        c.tracks.push_back(t);
        added.push_back(t.id);
    }
    return added;
}

std::vector<std::string> scopeDisplay(const edit::ScopedProposal& p, const Composition& base) {
    std::vector<std::string> lines;
    lines.push_back("Changes: " + joinNames(scopeNames(p, base)) + " in " + barsText(base, p.scope) + ".");
    std::vector<std::string> open;
    for (const auto& t : base.tracks) {
        if (t.notes.empty() || std::find(p.scope.tracks.begin(), p.scope.tracks.end(), t.id) != p.scope.tracks.end()) continue;
        if (t.locked)
            lines.push_back("Protected: " + t.name + " (locked, " + std::to_string(t.notes.size()) + " notes unchanged).");
        else
            open.push_back(t.name);
    }
    if (!open.empty()) lines.push_back("Not protected: " + joinNames(open) + " (not locked).");
    std::string s;
    for (const auto& [id, strategy] : p.report.strategies) {
        const Track* t = trackById(p.result, id);
        if (!s.empty()) s += ", ";
        s += (t ? t->name : "track " + std::to_string(id)) + " " + strategy.text();
    }
    if (!s.empty()) lines.push_back("Strategies: " + s + ".");
    return lines;
}

std::string undoScopeText(const edit::ScopedProposal& p, const Composition& base) {
    return "Undo takes back: " + joinNames(scopeNames(p, base)) + " in " + barsText(base, p.scope) + ".";
}

std::optional<std::string> staleMessage(std::string_view baseToken, std::string_view currentToken) {
    if (baseToken == currentToken) return std::nullopt;
    return "Not accepted: the song changed after this proposal was made (it was based on version " + std::string(baseToken) +
           ", the song is now at " + std::string(currentToken) + "). Nothing was changed. Make a new proposal on the current version.";
}

}  // namespace mg::shell
