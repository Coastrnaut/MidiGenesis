// MG-2206 one-bar diff request. Core module: no Qt, no network, no I/O. See include/midigenesis/ai/bar_diff_request.h.
#include "midigenesis/ai/bar_diff_request.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mg::ai {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

using NoteKey = std::tuple<Tick, Tick, int, int, int, bool>;
using ControlKey = std::tuple<Tick, int, int, int>;

// Per 0-based bar: the sorted note and control keys of one track.
struct BarContent {
    std::vector<NoteKey> notes;
    std::vector<ControlKey> controls;
    bool operator==(const BarContent&) const = default;
};

std::map<int, BarContent> barsOf(const Composition& c, const Track& t) {
    std::map<int, BarContent> out;
    for (const auto& n : t.notes)
        out[c.timeMap.tickToBar(n.start).bar].notes.emplace_back(n.start, n.duration, n.pitch, n.velocity,
                                                                 static_cast<int>(n.articulation), n.locked);
    for (const auto& e : t.controls)
        out[c.timeMap.tickToBar(e.tick).bar].controls.emplace_back(e.tick, static_cast<int>(e.type), e.a, e.b);
    for (auto& [bar, content] : out) {
        std::sort(content.notes.begin(), content.notes.end());
        std::sort(content.controls.begin(), content.controls.end());
    }
    return out;
}

const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

std::set<int> changedZeroBased(const Composition& base, const Composition& edited, const std::set<StableId>& only,
                               const std::set<StableId>& skip) {
    std::set<StableId> ids;
    for (const auto& t : base.tracks) ids.insert(t.id);
    for (const auto& t : edited.tracks) ids.insert(t.id);
    std::set<int> bars;
    for (StableId id : ids) {
        if (skip.count(id) || (!only.empty() && !only.count(id))) continue;
        const Track* a = trackById(base, id);
        const Track* b = trackById(edited, id);
        const auto ba = a ? barsOf(base, *a) : std::map<int, BarContent>{};
        const auto bb = b ? barsOf(edited, *b) : std::map<int, BarContent>{};
        std::set<int> keys;
        for (const auto& [k, v] : ba) keys.insert(k);
        for (const auto& [k, v] : bb) keys.insert(k);
        for (int k : keys) {
            const auto ia = ba.find(k), ib = bb.find(k);
            const BarContent empty;
            if ((ia == ba.end() ? empty : ia->second) != (ib == bb.end() ? empty : ib->second)) bars.insert(k);
        }
    }
    return bars;
}

// Number of bars of the song (0-based end), as the MG-488 context counts them.
int songBars(const Composition& c) {
    Tick last = 0;
    for (const auto& t : c.tracks) {
        for (const auto& n : t.notes) last = std::max(last, n.end());
        for (const auto& e : t.controls) last = std::max(last, e.tick + 1);
    }
    for (const auto& ch : c.chords) last = std::max(last, ch.start + ch.duration);
    int bars = 1;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    if (last > 0) bars = std::max(bars, c.timeMap.tickToBar(last - 1).bar + 1);
    return bars;
}

std::string barList(const std::set<int>& bars) {
    std::string s;
    for (int b : bars) s += (s.empty() ? "" : ", ") + std::to_string(b + 1);
    return s;
}

}  // namespace

std::vector<int> changedBars(const Composition& base, const Composition& edited, const std::vector<StableId>& privateTracks) {
    const auto bars = changedZeroBased(base, edited, {}, std::set<StableId>(privateTracks.begin(), privateTracks.end()));
    std::vector<int> out;
    for (int b : bars) out.push_back(b + 1);
    return out;
}

Result<BarDiffRequest> buildBarDiffRequest(const BarDiffInput& in) {
    if (!in.base || !in.edited) return fail("ai.bar_diff.no_change", "there is no edited song to compare");
    if (in.baseRevision.empty()) return fail("ai.bar_diff.no_base", "the request needs the version it was prepared against");
    if (!in.headRevision.empty() && in.headRevision != in.baseRevision)
        return fail("ai.bar_diff.stale", "the song changed since version " + in.baseRevision + " (now " + in.headRevision +
                                             "); prepare the request again");
    const std::set<StableId> priv(in.privateTracks.begin(), in.privateTracks.end());
    const auto shared = changedZeroBased(*in.base, *in.edited, {}, priv);
    if (shared.empty()) {
        if (!priv.empty() && !changedZeroBased(*in.base, *in.edited, priv, {}).empty())
            return fail("ai.bar_diff.private_only", "only private tracks changed; nothing of them is shared");
        return fail("ai.bar_diff.no_change", "no notes or controller events changed");
    }
    if (shared.size() > 1)
        return fail("ai.bar_diff.not_one_bar", "bars " + barList(shared) + " changed; a one-bar diff carries one bar (use the region request)");

    const int changed = *shared.begin();  // 0-based
    const int total = std::max(songBars(*in.base), songBars(*in.edited));
    const int first = std::max(0, changed - 1), last = std::min(total - 1, changed + 1);

    ContextScope scope;
    for (const auto& t : in.edited->tracks)
        if (!priv.count(t.id)) scope.tracks.push_back(t.id);
    if (scope.tracks.empty()) return fail("ai.bar_diff.private_only", "every track is private; nothing is shared");
    scope.privateTracks = in.privateTracks;
    scope.startBar = first;
    scope.bars = last - first + 1;
    auto window = buildScopedContext(*in.edited, scope, in.policy);
    if (!window.ok()) return window.error();

    ContextScope beforeScope;
    for (const auto& t : in.base->tracks)
        if (!priv.count(t.id)) beforeScope.tracks.push_back(t.id);
    beforeScope.privateTracks = in.privateTracks;
    beforeScope.startBar = changed;
    beforeScope.bars = 1;
    Json beforeTracks = Json::array();
    if (!beforeScope.tracks.empty()) {
        auto before = buildScopedContext(*in.base, beforeScope, in.policy);
        if (!before.ok()) return before.error();
        beforeTracks = before.value().context["tracks"];
    }

    BarDiffRequest r;
    r.baseRevision = in.baseRevision;
    r.changedBar = changed + 1;
    r.firstBar = first + 1;
    r.lastBar = last + 1;
    r.beforeAvailable = first < changed;
    r.afterAvailable = last > changed;
    Json w = Json::object();
    w["first"] = r.firstBar;
    w["changed"] = r.changedBar;
    w["last"] = r.lastBar;
    w["before_available"] = r.beforeAvailable;
    w["after_available"] = r.afterAvailable;
    Json p = Json::object();
    p["kind"] = Json(std::string(kBarDiffKind));
    p["base_revision"] = Json(in.baseRevision);
    p["window"] = std::move(w);
    p["context"] = window.value().context;
    p["changed_bar_before"] = std::move(beforeTracks);
    r.text = p.dump();
    r.payload = std::move(p);

    r.request.model = in.model;
    r.request.system = in.system;
    r.request.maxTokens = in.maxTokens;
    ChatTurn turn;
    turn.role = "user";
    std::string head = "Version " + in.baseRevision + ", bar " + std::to_string(r.changedBar) + " was edited; window bars " +
                       std::to_string(r.firstBar) + "-" + std::to_string(r.lastBar) +
                       (r.beforeAvailable ? "" : " (no bar before: song start)") + (r.afterAvailable ? "" : " (no bar after: song end)") +
                       ". Bars outside the window are not shared.";
    turn.text = (in.instruction.empty() ? std::string() : in.instruction + "\n\n") + head + "\n\nBAR DIFF\n" + r.text + "\n";
    r.request.turns.push_back(std::move(turn));
    return r;
}

Status checkBarDiffBase(const BarDiffRequest& r, std::string_view headRevision) {
    if (r.baseRevision.empty()) return fail("ai.bar_diff.no_base", "the request needs the version it was prepared against");
    if (headRevision != r.baseRevision)
        return fail("ai.bar_diff.stale", "the song changed since version " + r.baseRevision + " (now " + std::string(headRevision) +
                                             "); nothing was sent");
    return okStatus();
}

Result<StructuredResponse> sendBarDiff(ModelProvider& provider, const BarDiffRequest& r, std::string_view headRevision) {
    auto st = checkBarDiffBase(r, headRevision);
    if (!st.ok()) return st.error();
    return provider.send(r.request);
}

}  // namespace mg::ai
