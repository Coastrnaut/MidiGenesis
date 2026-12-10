// Layered piano roll proposal overlay (MG-427): diff by stable note ID, content fingerprints, overlay draw commands
// and the accessible textual diff. Qt-free; never modifies either song.
#include "midigenesis/pianoroll/proposal.h"

#include <algorithm>
#include <set>
#include <tuple>
#include <unordered_map>

#include "midigenesis/core/hash.h"
#include "midigenesis/pianoroll/keyboard.h"

namespace mg::roll {

namespace {

struct Fnv {
    std::uint64_t h = kMgFnvBasis;
    void byte(std::uint8_t b) {  // MG-1026: shared helper
        const char c = static_cast<char>(b);
        h = fnv1a64Update(h, std::string_view(&c, 1));
    }
    void u64(std::uint64_t v) {
        for (int i = 0; i < 8; ++i) byte(std::uint8_t(v >> (8 * i)));
    }
    void i64(std::int64_t v) { u64(std::uint64_t(v)); }
};

struct Located {
    const NoteItem* item = nullptr;
    std::size_t trackOrder = 0;
};

std::unordered_map<StableId, Located> index(const Scene& s) {
    std::unordered_map<StableId, Located> m;
    m.reserve(s.noteCount());
    for (std::size_t t = 0; t < s.tracks().size(); ++t)
        for (const NoteItem& n : s.tracks()[t].items) m.emplace(n.noteId, Located{&n, t});
    return m;
}

bool sameContent(const NoteItem& a, const NoteItem& b) {
    return a.trackId == b.trackId && a.start == b.start && a.duration == b.duration && a.pitch == b.pitch &&
           a.velocity == b.velocity;
}

int shownPitch(const ProposalEntry& e) { return e.kind == ChangeKind::Removed ? e.before.pitch : e.after.pitch; }

std::string trackName(const Composition& names, StableId id) {
    const std::string num = "track " + std::to_string(id);
    for (const Track& t : names.tracks)
        if (t.id == id) return t.name.empty() ? num : num + " " + t.name;
    return num;
}

std::string position(const TimeMap& map, Tick t) {
    const MusicalPosition p = map.positionAt(std::max<Tick>(0, t));
    std::string s = "bar " + std::to_string(p.bar + 1) + " beat " + std::to_string(p.beat + 1);
    if (p.tick != 0) s += " +" + std::to_string(p.tick) + " ticks";
    return s;
}

std::string length(const TimeMap& map, Tick start, Tick duration) {
    const int bar = map.tickToBar(std::max<Tick>(0, start)).bar;
    const Tick beat = map.ticksPerBeat(bar);
    if (beat > 0 && duration % beat == 0) {
        const Tick n = duration / beat;
        return std::to_string(n) + (n == 1 ? " beat" : " beats");
    }
    return std::to_string(duration) + " ticks";
}

std::string pitchText(int p) { return keyLabel(p) + " (" + std::to_string(p) + ")"; }

bool layerVisible(const LayerOrder* order, StableId track) {
    if (!order) return true;
    const LayerView* v = order->find(track);
    return v && v->visible;
}

}  // namespace

std::uint64_t sceneFingerprint(const Scene& scene, const TimeMap* timeMap) {
    Fnv f;
    f.u64(scene.tracks().size());
    for (const TrackItems& t : scene.tracks()) {
        f.u64(t.trackId);
        f.byte(t.trackLocked ? 1 : 0);
        f.i64(t.channel);
        f.u64(t.items.size());
        for (const NoteItem& n : t.items) {
            f.u64(n.noteId);
            f.u64(n.trackId);
            f.i64(n.start);
            f.i64(n.duration);
            f.i64(n.pitch);
            f.i64(n.velocity);
            f.byte(n.locked ? 1 : 0);
        }
    }
    if (timeMap) {
        f.byte(0xA5);
        f.i64(timeMap->ppq());
        f.u64(timeMap->meters().size());
        for (const MeterChange& m : timeMap->meters()) {
            f.i64(m.bar);
            f.i64(m.numerator);
            f.i64(m.denominator);
        }
    }
    return f.h;
}

Result<ProposalDiff> diffProposal(const Composition& base, const Composition& candidate) {
    auto b = Scene::build(base);
    if (!b.ok())
        return Result<ProposalDiff>::fail("pianoroll.proposal_invalid_base", "base song: " + b.error().code + ": " + b.error().message);
    auto c = Scene::build(candidate);
    if (!c.ok())
        return Result<ProposalDiff>::fail("pianoroll.proposal_invalid_candidate",
                                          "candidate song: " + c.error().code + ": " + c.error().message);
    if (b.value().rejected() || c.value().rejected())
        return Result<ProposalDiff>::fail("pianoroll.proposal_invalid_note",
                                          std::to_string(b.value().rejected() + c.value().rejected()) +
                                              " note(s) lie outside the roll's domain (length, pitch or tick range)");
    const Scene& bs = b.value();
    const Scene& cs = c.value();
    ProposalDiff d;
    d.baseFingerprint = sceneFingerprint(bs, &base.timeMap);
    d.candidateFingerprint = sceneFingerprint(cs, &candidate.timeMap);
    const auto bi = index(bs);
    const auto ci = index(cs);
    for (const auto& [id, loc] : bi) {
        auto it = ci.find(id);
        if (it == ci.end()) {
            ProposalEntry e;
            e.kind = ChangeKind::Removed;
            e.noteId = id;
            e.before = *loc.item;
            e.trackOrder = loc.trackOrder;
            d.entries.push_back(e);
        } else if (!sameContent(*loc.item, *it->second.item)) {
            ProposalEntry e;
            e.kind = ChangeKind::Changed;
            e.noteId = id;
            e.before = *loc.item;
            e.after = *it->second.item;
            e.trackOrder = it->second.trackOrder;
            d.entries.push_back(e);
        }
    }
    for (const auto& [id, loc] : ci) {
        if (bi.count(id)) continue;
        ProposalEntry e;
        e.kind = ChangeKind::Added;
        e.noteId = id;
        e.after = *loc.item;
        e.trackOrder = loc.trackOrder;
        d.entries.push_back(e);
    }
    std::set<StableId> tracks;
    for (ProposalEntry& e : d.entries) {
        e.locked = (e.kind != ChangeKind::Added && e.before.locked) || (e.kind != ChangeKind::Removed && e.after.locked);
        d.added += e.kind == ChangeKind::Added;
        d.removed += e.kind == ChangeKind::Removed;
        d.changed += e.kind == ChangeKind::Changed;
        d.locked += e.locked;
        tracks.insert(e.shownTrack());
        if (e.kind == ChangeKind::Changed) tracks.insert(e.before.trackId);
    }
    d.tracks = tracks.size();
    std::sort(d.entries.begin(), d.entries.end(), [](const ProposalEntry& x, const ProposalEntry& y) {
        return std::make_tuple(x.sortTick(), x.trackOrder, shownPitch(x), x.noteId) <
               std::make_tuple(y.sortTick(), y.trackOrder, shownPitch(y), y.noteId);
    });
    return d;
}

std::string proposalSummary(const ProposalDiff& d) {
    if (d.empty()) return "Proposal: no changes";
    std::string s = "Proposal: " + std::to_string(d.added) + " added, " + std::to_string(d.removed) + " removed, " +
                    std::to_string(d.changed) + " changed in " + std::to_string(d.tracks) + (d.tracks == 1 ? " track" : " tracks");
    if (d.locked) s += ", " + std::to_string(d.locked) + " locked";
    return s;
}

std::vector<std::string> proposalLines(const ProposalDiff& d, const Composition& names, std::size_t cap,
                                       const LayerOrder* order) {
    std::vector<std::string> out;
    const TimeMap& map = names.timeMap;
    for (std::size_t i = 0; i < d.entries.size(); ++i) {
        if (i == cap) {
            out.push_back("and " + std::to_string(d.entries.size() - cap) + " more changes");
            break;
        }
        const ProposalEntry& e = d.entries[i];
        std::string line;
        if (e.kind == ChangeKind::Added || e.kind == ChangeKind::Removed) {
            const NoteItem& n = e.kind == ChangeKind::Added ? e.after : e.before;
            line = std::string(e.kind == ChangeKind::Added ? "Added: " : "Removed: ") + trackName(names, n.trackId) + ", " +
                   position(map, n.start) + ", " + pitchText(n.pitch) + ", length " + length(map, n.start, n.duration) +
                   ", velocity " + std::to_string(n.velocity);
        } else {
            std::vector<std::string> parts;
            if (e.before.trackId != e.after.trackId)
                parts.push_back(trackName(names, e.before.trackId) + " -> " + trackName(names, e.after.trackId));
            if (e.before.start != e.after.start) parts.push_back(position(map, e.before.start) + " -> " + position(map, e.after.start));
            if (e.before.pitch != e.after.pitch) parts.push_back(pitchText(e.before.pitch) + " -> " + pitchText(e.after.pitch));
            if (e.before.duration != e.after.duration)
                parts.push_back("length " + length(map, e.before.start, e.before.duration) + " -> " +
                                length(map, e.after.start, e.after.duration));
            if (e.before.velocity != e.after.velocity)
                parts.push_back("velocity " + std::to_string(e.before.velocity) + " -> " + std::to_string(e.after.velocity));
            line = "Changed: " + trackName(names, e.after.trackId) + ", note " + std::to_string(e.noteId) + ": ";
            for (std::size_t k = 0; k < parts.size(); ++k) line += (k ? ", " : "") + parts[k];
        }
        if (!layerVisible(order, e.shownTrack())) line += " (track hidden)";
        if (e.locked) line += " (locked: cannot be applied)";
        out.push_back(std::move(line));
    }
    return out;
}

void appendProposalOverlay(DrawList& list, const ProposalDiff& d, const LayerOrder& order, const Viewport& vp,
                           const RenderTheme& theme) {
    if (d.empty()) return;
    struct Key {
        StableId track;
        int kind;  // 0 added, 1 removed, 2 changed-old, 3 changed-new
        bool operator<(const Key& o) const { return std::tie(track, kind) < std::tie(o.track, o.kind); }
    };
    std::vector<std::pair<Key, RectCmd>> rects;
    std::vector<TextCmd> badges;
    const std::int64_t w = list.width, h = list.height;
    auto visibleRect = [&](const NoteItem& n, RectCmd& out) {
        const PixelRect r = vp.noteRect(n);
        if (r.x >= w || r.y >= h || r.x + r.w <= 0 || r.y + r.h <= 0) return false;
        const std::int64_t x0 = std::max<std::int64_t>(r.x, -kClipGuardPx);
        const std::int64_t x1 = std::min<std::int64_t>(r.x + r.w, w + kClipGuardPx);
        out = {std::int32_t(x0), std::int32_t(r.y), std::int32_t(x1 - x0), std::int32_t(r.h), n.noteId};
        return true;
    };
    for (const ProposalEntry& e : d.entries) {
        const StableId track = e.shownTrack();
        const LayerView* lv = order.find(track);
        if (!lv || !lv->visible) continue;
        RectCmd rc;
        const char* badge = e.kind == ChangeKind::Added ? "+" : e.kind == ChangeKind::Removed ? "x" : "~";
        if (e.kind == ChangeKind::Changed) {
            const bool moved = e.before.start != e.after.start || e.before.duration != e.after.duration ||
                               e.before.pitch != e.after.pitch;
            if (moved && visibleRect(e.before, rc)) rects.push_back({{track, 2}, rc});
        }
        const NoteItem& shown = e.kind == ChangeKind::Removed ? e.before : e.after;
        if (!visibleRect(shown, rc)) continue;
        rects.push_back({{track, e.kind == ChangeKind::Added ? 0 : e.kind == ChangeKind::Removed ? 1 : 3}, rc});
        if (rc.w >= theme.labelMinWidth && vp.rowHeight >= theme.labelMinRowHeight)
            badges.push_back({rc.x + 2, rc.y, std::string(e.locked ? "L " : "") + badge});
    }
    if (rects.empty()) return;
    std::stable_sort(rects.begin(), rects.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<DrawBatch> add;
    for (std::size_t i = 0; i < rects.size();) {
        const Key k = rects[i].first;
        const Rgba colour = theme.trackColor ? theme.trackColor(k.track) : theme.selection;
        DrawStyle st;
        st.stroke = colour;
        switch (k.kind) {
            case 0: st.fill = colour; st.fill.a = 160; st.pattern = FillPattern::Diagonal; st.outline = Outline::Thick; break;
            case 1: st.fill = colour; st.fill.a = 160; st.pattern = FillPattern::CrossHatch; st.outline = Outline::Dashed; break;
            case 2: st.fill = {0, 0, 0, 0}; st.pattern = FillPattern::Solid; st.outline = Outline::Dashed; break;
            default: st.fill = colour; st.fill.a = 160; st.pattern = FillPattern::Dots; st.outline = Outline::Thick; break;
        }
        list.styles.push_back(st);
        DrawBatch b;
        b.layer = DrawLayer::Overlay;
        b.kind = CmdKind::Rects;
        b.style = std::uint32_t(list.styles.size() - 1);
        for (; i < rects.size() && !(k < rects[i].first) && !(rects[i].first < k); ++i) b.rects.push_back(rects[i].second);
        add.push_back(std::move(b));
    }
    if (!badges.empty()) {
        list.styles.push_back({theme.text, theme.text, FillPattern::Solid, Outline::None});
        DrawBatch t;
        t.layer = DrawLayer::Label;
        t.kind = CmdKind::Texts;
        t.style = std::uint32_t(list.styles.size() - 1);
        t.texts = std::move(badges);
        add.push_back(std::move(t));
    }
    // Overlay batches before the first Label batch; badge texts after every existing batch.
    auto it = std::find_if(list.batches.begin(), list.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
    std::vector<DrawBatch> overlays, labels;
    for (DrawBatch& b : add) (b.layer == DrawLayer::Label ? labels : overlays).push_back(std::move(b));
    it = list.batches.insert(it, std::make_move_iterator(overlays.begin()), std::make_move_iterator(overlays.end()));
    for (DrawBatch& b : labels) list.batches.push_back(std::move(b));
}

}  // namespace mg::roll
