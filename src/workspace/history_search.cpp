// History search (MG-387). Contract: specs/387-mg-387-history-search/contracts/history-search.md.
#include "midigenesis/workspace/history_search.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <limits>
#include <set>

#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {
namespace {

std::string fold(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && s[b] == ' ') ++b;
    while (e > b && s[e - 1] == ' ') --e;
    std::string out(s.substr(b, e - b));
    for (auto& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

std::optional<long long> number(std::string_view s) {
    if (s.empty() || s.size() > 18) return std::nullopt;
    long long v = 0;
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || p != s.data() + s.size()) return std::nullopt;
    return v;
}

// Parsed instrument / section filters.
struct Instrument {
    enum Kind { None, Track, Program, Name } kind = None;
    long long value = 0;
    std::string name;
};
struct SectionFilter {
    enum Kind { None, Bar, Label } kind = None;
    long long bar = 0;
    std::string label;
};
struct Parsed {
    Instrument instrument;
    SectionFilter section;
    std::string role, profile, model;
    std::optional<BranchId> branch;
};

Result<Parsed> parseQuery(const HistoryQuery& q, const std::vector<BranchRecord>& branches) {
    using R = Result<Parsed>;
    if (q.limit < 1 || q.limit > kMaxHistoryPage) return R::fail("ws.search.query", "limit must be 1..1000");
    if (q.before && *q.before < 1) return R::fail("ws.search.query", "the cursor must be a version sequence (>= 1)");
    if (q.from && q.to && *q.to < *q.from) return R::fail("ws.search.query", "the time window ends before it starts");
    Parsed p;
    p.role = fold(q.role);
    p.profile = fold(q.providerProfile);
    p.model = fold(q.model);
    const std::string inst = fold(q.instrument);
    if (!inst.empty()) {
        if (inst.rfind("trk:", 0) == 0) {
            auto v = number(std::string_view(inst).substr(4));
            if (!v || *v < 1) return R::fail("ws.search.query", "instrument trk:<id> needs a positive track id");
            p.instrument = {Instrument::Track, *v, {}};
        } else if (inst.rfind("program:", 0) == 0) {
            auto v = number(std::string_view(inst).substr(8));
            if (!v || *v < 0 || *v > 127) return R::fail("ws.search.query", "instrument program:<n> needs 0..127");
            p.instrument = {Instrument::Program, *v, {}};
        } else {
            p.instrument = {Instrument::Name, 0, inst};
        }
    }
    const std::string sec = fold(q.section);
    if (!sec.empty()) {
        if (sec.rfind("bar:", 0) == 0) {
            auto v = number(std::string_view(sec).substr(4));
            if (!v || *v < 0) return R::fail("ws.search.query", "section bar:<n> needs a bar number >= 0");
            p.section = {SectionFilter::Bar, *v, {}};
        } else {
            p.section = {SectionFilter::Label, 0, sec};
        }
    }
    if (!q.branch.empty()) {
        for (const auto& b : branches)
            if (b.name == q.branch || b.id.str() == q.branch) p.branch = b.id;
        if (!p.branch) return R::fail("ws.service.branch", "no branch '" + q.branch + "'");
    }
    return p;
}

std::string key(std::string_view category, std::string_view value) {
    std::string k(category);
    k += '\x1f';
    k += value;
    return k;
}

std::string_view actorName(ActorKind k) {
    switch (k) {
        case ActorKind::User: return "user";
        case ActorKind::Agent: return "agent";
        case ActorKind::System: return "system";
    }
    return "user";
}

// Every lookup-list key an entry is filed under.
std::vector<std::string> keysOf(const HistoryEntry& e) {
    std::vector<std::string> out;
    out.push_back(key("author", actorName(e.authorType)));
    out.push_back(key("branch", e.branch.str()));
    if (!e.role.empty()) out.push_back(key("role", fold(e.role)));
    if (e.provider) {
        out.push_back(key("profile", fold(e.provider->profile)));
        out.push_back(key("model", fold(e.provider->model)));
    }
    for (const auto& t : e.tracks) {
        out.push_back(key("track", std::to_string(t.id)));
        out.push_back(key("program", std::to_string(t.program)));
        out.push_back(key("tname", fold(t.name)));
    }
    for (const auto& s : e.sections) {
        out.push_back(key("bar", std::to_string(s.startBar)));
        out.push_back(key("label", fold(s.label)));
    }
    for (auto d : e.decisions) out.push_back(key("decision", decisionKindName(d)));
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

// Direct predicate used by the reference scan (no lookup lists).
bool matches(const HistoryEntry& e, const HistoryQuery& q, const Parsed& p) {
    if (q.before && e.sequence >= *q.before) return false;
    if (q.authorType && e.authorType != *q.authorType) return false;
    if (!p.role.empty() && fold(e.role) != p.role) return false;
    if (!p.profile.empty() && (!e.provider || fold(e.provider->profile) != p.profile)) return false;
    if (!p.model.empty() && (!e.provider || fold(e.provider->model) != p.model)) return false;
    if (q.from && e.createdAt < *q.from) return false;
    if (q.to && *q.to < e.createdAt) return false;
    if (p.branch && e.branch != *p.branch) return false;
    if (q.decision && std::find(e.decisions.begin(), e.decisions.end(), *q.decision) == e.decisions.end()) return false;
    switch (p.instrument.kind) {
        case Instrument::None: break;
        case Instrument::Track:
            if (std::none_of(e.tracks.begin(), e.tracks.end(), [&](const TouchedTrack& t) { return static_cast<long long>(t.id) == p.instrument.value; })) return false;
            break;
        case Instrument::Program:
            if (std::none_of(e.tracks.begin(), e.tracks.end(), [&](const TouchedTrack& t) { return t.program == p.instrument.value; })) return false;
            break;
        case Instrument::Name:
            if (std::none_of(e.tracks.begin(), e.tracks.end(), [&](const TouchedTrack& t) { return fold(t.name) == p.instrument.name; })) return false;
            break;
    }
    switch (p.section.kind) {
        case SectionFilter::None: break;
        case SectionFilter::Bar:
            if (std::none_of(e.sections.begin(), e.sections.end(), [&](const TouchedSection& s) { return s.startBar == p.section.bar; })) return false;
            break;
        case SectionFilter::Label:
            if (std::none_of(e.sections.begin(), e.sections.end(), [&](const TouchedSection& s) { return fold(s.label) == p.section.label; })) return false;
            break;
    }
    return true;
}

// MG-1619: sections of `score` whose bar range [start, end) overlaps [from, to) (to > from).
void sectionsOverlapping(const Composition& score, Tick from, Tick to, std::vector<TouchedSection>& out) {
    for (const auto& s : score.sections) {
        if (s.bars <= 0) continue;
        const Tick a = score.timeMap.barToTick(s.startBar);
        const Tick b = score.timeMap.barToTick(s.startBar + s.bars);
        if (from < b && to > a) out.push_back({s.label, s.startBar});
    }
}

// Sections of `score` whose bar range contains `tick`.
void sectionsAt(const Composition& score, Tick tick, std::vector<TouchedSection>& out) { sectionsOverlapping(score, tick, tick + 1, out); }

// MG-1619: sections of `score` that start in [from, to) (to < 0: to the end of the song).
void sectionsStartingIn(const Composition& score, Tick from, Tick to, std::vector<TouchedSection>& out) {
    for (const auto& s : score.sections) {
        if (s.bars <= 0) continue;
        const Tick a = score.timeMap.barToTick(s.startBar);
        if (a >= from && (to < 0 || a < to)) out.push_back({s.label, s.startBar});
    }
}

// MG-1619: a tempo or key change present on one side only (added, removed or changed) touches the sections it lies in, on
// both sides, and the sections of its own side whose first beat it governs (those starting before that side's next change).
template <class Change, class TickOf, class Same>
void changedSpans(const Composition& older, const Composition& newer, const std::vector<Change>& olderList,
                  const std::vector<Change>& newerList, TickOf tickOf, Same same, std::vector<TouchedSection>& out) {
    auto sideOnly = [&](const std::vector<Change>& mine, const std::vector<Change>& other, const Composition& side) {
        for (std::size_t i = 0; i < mine.size(); ++i) {
            if (std::any_of(other.begin(), other.end(), [&](const Change& o) { return same(o, mine[i]); })) continue;
            const Tick t = tickOf(side, mine[i]);
            sectionsAt(older, t, out);
            sectionsAt(newer, t, out);
            sectionsStartingIn(side, t, i + 1 < mine.size() ? tickOf(side, mine[i + 1]) : Tick(-1), out);
        }
    };
    sideOnly(olderList, newerList, older);
    sideOnly(newerList, olderList, newer);
}

void addTrack(const Composition* score, StableId id, std::vector<TouchedTrack>& out) {
    if (!score) return;
    for (const auto& t : score->tracks)
        if (t.id == id) out.push_back({t.id, t.name, t.program});
}

void decisionsInto(const std::vector<DecisionRecord>& decisions, const RevisionId& rev, std::vector<DecisionKind>& out) {
    out.clear();
    for (const auto& d : decisions) {
        if (d.kind == DecisionKind::Reject) {
            if (d.baseRevision == rev) out.push_back(d.kind);
        } else if (d.resultRevision && *d.resultRevision == rev) {
            out.push_back(d.kind);
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
}

// MG-1642: every version reachable from `start` through parent links (itself included).
std::set<RevisionId> ancestorsOf(const RevisionGraph& graph, const RevisionId& start) {
    std::set<RevisionId> seen;
    std::vector<RevisionId> todo{start};
    while (!todo.empty()) {
        RevisionId id = std::move(todo.back());
        todo.pop_back();
        const RevisionRecord* node = graph.node(id);
        if (!node || !seen.insert(id).second) continue;
        for (const auto& p : node->parents) todo.push_back(p);
    }
    return seen;
}

Result<std::vector<DecisionRecord>> allDecisions(WorkspaceService& service) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    return rd.value()->decisions(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
}

}  // namespace

HistoryEntry historyFacts(const RevisionMetadata& meta, const RevisionEnvelope* parent, const RevisionEnvelope& self) {
    HistoryEntry e;
    e.sequence = meta.sequence;
    e.revision = meta.revision;
    e.branch = meta.branch;
    e.authorType = meta.authorType;
    e.role = meta.role;
    e.author = meta.author;
    e.operation = meta.operation;
    e.provider = meta.provider;
    e.planOrigin = meta.planOrigin;  // MG-1236
    e.createdAt = meta.createdAt;
    e.recorded = meta.recorded;
    RevisionEnvelope empty;
    const RevisionEnvelope& from = parent ? *parent : empty;
    const VersionDiff d = diffEnvelopes(from, self);
    e.summary = d.summary();
    // MG-1643: a section reorder is one change per moved section; the notes it shifted are not listed again.
    VersionDiff rest;
    e.sectionMoves = detectSectionMoves(from, self, &rest);
    if (!e.sectionMoves.empty()) {
        std::string text;
        for (const auto& m : e.sectionMoves) text += (text.empty() ? "" : " ") + sectionMoveText(m) + ".";
        if (!rest.empty()) text += " " + rest.summary();
        e.summary = std::move(text);
    }
    const Composition* older = &from.score;
    const Composition* newer = &self.score;
    // Touched tracks: note changes on either side's track and track setting changes.
    std::vector<TouchedTrack> tracks;
    for (const auto& n : d.notes) {
        if (n.toTrack != 0) addTrack(newer, n.toTrack, tracks);
        if (n.fromTrack != 0) {
            const std::size_t before = tracks.size();
            addTrack(newer, n.fromTrack, tracks);
            if (tracks.size() == before) addTrack(older, n.fromTrack, tracks);
        }
    }
    for (const auto& t : d.tracks) {
        const std::size_t before = tracks.size();
        addTrack(newer, t.track, tracks);
        if (tracks.size() == before) addTrack(older, t.track, tracks);
    }
    std::sort(tracks.begin(), tracks.end(), [](const TouchedTrack& a, const TouchedTrack& b) { return a.id < b.id; });
    tracks.erase(std::unique(tracks.begin(), tracks.end(), [](const TouchedTrack& a, const TouchedTrack& b) { return a.id == b.id; }),
                 tracks.end());
    e.tracks = std::move(tracks);
    // Touched sections: changed note starts and chord starts within a section of either side; changed sections.
    std::vector<TouchedSection> sections;
    auto at = [&](Tick tick) {
        sectionsAt(*older, tick, sections);
        sectionsAt(*newer, tick, sections);
    };
    // MG-1619: a changed note counts for every section it sounds in, on the older and the newer side.
    auto sounding = [&](const Note& n) {
        const Tick to = n.start + std::max<Tick>(n.duration, 1);
        sectionsOverlapping(*older, n.start, to, sections);
        sectionsOverlapping(*newer, n.start, to, sections);
    };
    for (const auto& n : d.notes) {
        if (n.before) sounding(*n.before);
        if (n.after) sounding(*n.after);
    }
    for (const auto& c : d.chords) at(c.start);
    auto songChanged = [&](std::string_view what) { return std::find(d.song.begin(), d.song.end(), what) != d.song.end(); };
    if (songChanged("tempos"))  // MG-1619 FR-002
        changedSpans(*older, *newer, older->timeMap.tempos(), newer->timeMap.tempos(),
                     [](const Composition&, const TempoChange& c) { return c.tick; },
                     [](const TempoChange& a, const TempoChange& b) { return a.tick == b.tick && a.microsPerQuarter == b.microsPerQuarter; },
                     sections);
    if (songChanged("key_changes")) {  // MG-1619 FR-003
        changedSpans(*older, *newer, older->keyChanges, newer->keyChanges,
                     [](const Composition& side, const KeyChange& c) { return side.timeMap.barToTick(c.bar); },
                     [](const KeyChange& a, const KeyChange& b) { return a == b; }, sections);
    }
    if (songChanged("key")) {  // MG-1619 FR-003: the opening key governs every section before the first key change
        for (const Composition* side : {older, newer}) {
            const Tick firstChange = side->keyChanges.empty() ? Tick(-1) : side->timeMap.barToTick(side->keyChanges.front().bar);
            sectionsStartingIn(*side, 0, firstChange, sections);
        }
    }
    for (const auto& s : d.sections) {
        if (s.before) sections.push_back({s.before->label, s.before->startBar});
        if (s.after) sections.push_back({s.after->label, s.after->startBar});
    }
    std::sort(sections.begin(), sections.end(), [](const TouchedSection& a, const TouchedSection& b) {
        return a.startBar != b.startBar ? a.startBar < b.startBar : a.label < b.label;
    });
    sections.erase(std::unique(sections.begin(), sections.end()), sections.end());
    e.sections = std::move(sections);
    return e;
}

void HistoryIndex::file(const HistoryEntry& e) {
    for (const auto& k : keysOf(e)) {
        auto& list = lists_[k];
        if (list.empty() || list.back() < e.sequence) list.push_back(e.sequence);
        else list.insert(std::lower_bound(list.begin(), list.end(), e.sequence), e.sequence);
    }
    const std::pair<std::int64_t, std::uint64_t> t{e.createdAt.ms, e.sequence};
    times_.insert(std::lower_bound(times_.begin(), times_.end(), t), t);
}

const HistoryEntry* HistoryIndex::bySequence(std::uint64_t seq) const {
    auto it = std::lower_bound(entries_.begin(), entries_.end(), seq,
                               [](const HistoryEntry& e, std::uint64_t s) { return e.sequence < s; });
    return it != entries_.end() && it->sequence == seq ? &*it : nullptr;
}

Result<HistoryIndex> HistoryIndex::build(WorkspaceService& service) {
    HistoryIndex index;
    if (auto st = index.extend(service); !st.ok()) return st.error();
    return index;
}

Status HistoryIndex::extend(WorkspaceService& service) {
    auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    auto decisions = allDecisions(service);
    if (!decisions.ok()) return decisions.error();
    // Small cache of verified contents: a version's first parent is usually the version indexed just before it.
    std::map<RevisionId, RevisionEnvelope> cache;
    auto load = [&](const RevisionId& id) -> Result<const RevisionEnvelope*> {
        if (auto it = cache.find(id); it != cache.end()) return &it->second;
        auto snap = service.snapshotAt(id.str());
        if (!snap.ok()) return snap.error();
        if (cache.size() >= 32) cache.clear();
        auto [it, inserted] = cache.emplace(id, std::move(snap.value().envelope));
        (void)inserted;
        return &it->second;
    };
    std::vector<HistoryEntry> added;
    for (const auto& rec : graph.value().records()) {
        if (rec.sequence <= last_) continue;
        auto meta = service.revisionMetadata(rec.id.str());
        if (!meta.ok()) return meta.error();
        const RevisionEnvelope* parent = nullptr;
        if (!rec.parents.empty()) {
            auto p = load(rec.parents.front());
            if (!p.ok()) return p.error();
            parent = p.value();
        }
        auto self = load(rec.id);
        if (!self.ok()) return self.error();
        // `parent` may have been evicted by loading `self` when the cache was cleared: reload in that case.
        if (!rec.parents.empty() && !cache.count(rec.parents.front())) {
            auto p = load(rec.parents.front());
            if (!p.ok()) return p.error();
            parent = p.value();
            self = load(rec.id);
            if (!self.ok()) return self.error();
        }
        added.push_back(historyFacts(meta.value(), parent, *self.value()));
    }
    // Decisions may be recorded later for versions indexed earlier (a rejection): refresh every entry's decisions and
    // the decision lookup lists.
    for (auto& e : entries_) decisionsInto(decisions.value(), e.revision, e.decisions);
    for (auto& e : added) decisionsInto(decisions.value(), e.revision, e.decisions);
    for (auto it = lists_.begin(); it != lists_.end();) {
        if (it->first.rfind("decision\x1f", 0) == 0) it = lists_.erase(it);
        else ++it;
    }
    for (const auto& e : entries_)
        for (auto d : e.decisions) lists_[key("decision", decisionKindName(d))].push_back(e.sequence);
    for (auto& e : added) {
        file(e);
        last_ = std::max(last_, e.sequence);
        entries_.push_back(std::move(e));
    }
    // MG-1642: merge links of every indexed version, recomputed so a later merge also links older versions.
    std::map<RevisionId, std::size_t> at;
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        entries_[i].mergedVia.clear();
        at.emplace(entries_[i].revision, i);
    }
    for (const auto& rec : graph.value().records()) {  // ascending sequence, so each list stays ascending
        if (rec.parents.size() < 2) continue;
        const std::set<RevisionId> onTarget = ancestorsOf(graph.value(), rec.parents.front());
        std::set<RevisionId> carried;
        for (std::size_t k = 1; k < rec.parents.size(); ++k)
            for (const auto& v : ancestorsOf(graph.value(), rec.parents[k]))
                if (!onTarget.count(v)) carried.insert(v);
        for (const auto& v : carried)
            if (auto it = at.find(v); it != at.end()) entries_[it->second].mergedVia.push_back(MergeLink{rec.sequence, rec.branch});
    }
    branches_ = std::move(branches).take();
    return okStatus();
}

std::string branchLabel(const std::vector<BranchRecord>& branches, const BranchId& id) {
    for (const auto& b : branches)
        if (b.id == id) return b.archived ? b.name + " (archived)" : b.name;
    return id.str() + " (removed)";
}

Result<HistoryPage> HistoryIndex::query(const HistoryQuery& q) const {
    auto parsed = parseQuery(q, branches_);
    if (!parsed.ok()) return parsed.error();
    const Parsed& p = parsed.value();
    static const std::vector<std::uint64_t> kEmpty;
    auto listOf = [&](const std::string& k) -> const std::vector<std::uint64_t>& {
        auto it = lists_.find(k);
        return it == lists_.end() ? kEmpty : it->second;
    };
    // Lookup lists of every active filter (each ascending). The time window becomes one list of its own.
    std::vector<const std::vector<std::uint64_t>*> lists;
    if (q.authorType) lists.push_back(&listOf(key("author", actorName(*q.authorType))));
    if (!p.role.empty()) lists.push_back(&listOf(key("role", p.role)));
    if (!p.profile.empty()) lists.push_back(&listOf(key("profile", p.profile)));
    if (!p.model.empty()) lists.push_back(&listOf(key("model", p.model)));
    if (p.branch) lists.push_back(&listOf(key("branch", p.branch->str())));
    if (q.decision) lists.push_back(&listOf(key("decision", decisionKindName(*q.decision))));
    switch (p.instrument.kind) {
        case Instrument::None: break;
        case Instrument::Track: lists.push_back(&listOf(key("track", std::to_string(p.instrument.value)))); break;
        case Instrument::Program: lists.push_back(&listOf(key("program", std::to_string(p.instrument.value)))); break;
        case Instrument::Name: lists.push_back(&listOf(key("tname", p.instrument.name))); break;
    }
    switch (p.section.kind) {
        case SectionFilter::None: break;
        case SectionFilter::Bar: lists.push_back(&listOf(key("bar", std::to_string(p.section.bar)))); break;
        case SectionFilter::Label: lists.push_back(&listOf(key("label", p.section.label))); break;
    }
    std::vector<std::uint64_t> window;
    if (q.from || q.to) {
        const std::int64_t lo = q.from ? q.from->ms : std::numeric_limits<std::int64_t>::min();
        const std::int64_t hi = q.to ? q.to->ms : std::numeric_limits<std::int64_t>::max();
        auto a = std::lower_bound(times_.begin(), times_.end(), std::pair<std::int64_t, std::uint64_t>{lo, 0});
        auto b = std::upper_bound(times_.begin(), times_.end(),
                                  std::pair<std::int64_t, std::uint64_t>{hi, std::numeric_limits<std::uint64_t>::max()});
        for (auto it = a; it != b; ++it) window.push_back(it->second);
        std::sort(window.begin(), window.end());
        lists.push_back(&window);
    }
    std::vector<std::uint64_t> everything;
    if (lists.empty()) {
        everything.reserve(entries_.size());
        for (const auto& e : entries_) everything.push_back(e.sequence);
        lists.push_back(&everything);
    }
    std::sort(lists.begin(), lists.end(), [](const auto* a, const auto* b) { return a->size() < b->size(); });
    const auto& driver = *lists.front();
    HistoryPage page;
    auto start = q.before ? std::lower_bound(driver.begin(), driver.end(), *q.before) : driver.end();
    for (auto it = std::make_reverse_iterator(start); it != driver.rend(); ++it) {
        ++page.examined;
        const std::uint64_t seq = *it;
        bool all = true;
        for (std::size_t i = 1; i < lists.size() && all; ++i) all = std::binary_search(lists[i]->begin(), lists[i]->end(), seq);
        if (!all) continue;
        if (page.entries.size() == q.limit) {
            page.next = page.entries.back().sequence;
            break;
        }
        page.entries.push_back(*bySequence(seq));
    }
    return page;
}

Result<HistoryPage> scanHistory(const std::vector<HistoryEntry>& entries, const std::vector<BranchRecord>& branches,
                                const HistoryQuery& q) {
    auto parsed = parseQuery(q, branches);
    if (!parsed.ok()) return parsed.error();
    std::vector<const HistoryEntry*> hits;
    for (const auto& e : entries)
        if (matches(e, q, parsed.value())) hits.push_back(&e);
    std::sort(hits.begin(), hits.end(), [](const HistoryEntry* a, const HistoryEntry* b) { return a->sequence > b->sequence; });
    HistoryPage page;
    page.examined = entries.size();
    for (const auto* e : hits) {
        if (page.entries.size() == q.limit) {
            page.next = page.entries.back().sequence;
            break;
        }
        page.entries.push_back(*e);
    }
    return page;
}

}  // namespace mg::ws
