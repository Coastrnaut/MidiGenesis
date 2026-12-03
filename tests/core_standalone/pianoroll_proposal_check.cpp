// Qt-free layered piano roll proposal overlay check (MG-427): links only mg_core; runs in every preset.
// Acceptance: current score unchanged; accessible textual diff; stale preview invalidated.
// - diffProposal against a brute-force map oracle over >= 500 random base/candidate pairs (added/removed/changed by
//   stable ID, nothing else), FR-009 order, lock marks, counts; invalid inputs refused; inputs never modified;
// - sceneFingerprint: equal for identical rebuilds, different after each of >= 1,000 random single-field mutations;
// - overlay: only Overlay/Label batches appended, styles per kind in the track colour, culling, hidden layers skipped,
//   drawnNotes() and hitTest() unchanged (overlay is never a hit target);
// - text: committed fixture (argv[1]) for a fixed proposal, every change in exactly one line, cap;
// - timing: diff of two 100,000-note songs measured and printed (NFR-002 target < 1 s on this host).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/pianoroll/proposal.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

static_assert(kProposalTextCap == 500);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

Composition randomSong(Lcg& rng, int maxTracks, int maxNotes) {
    Composition c;
    const int tracks = int(rng.range(1, maxTracks));
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "T" + std::to_string(t);
        tr.channel = int(rng.range(0, 15));
        tr.locked = rng.range(0, 9) == 0;
        const int n = int(rng.range(0, maxNotes));
        for (int i = 0; i < n; ++i) {
            Note note;
            note.id = c.allocateId();
            note.start = rng.range(0, 7680);
            note.duration = rng.range(1, 960);
            note.pitch = int(rng.range(30, 90));
            note.velocity = int(rng.range(1, 127));
            note.locked = rng.range(0, 14) == 0;
            tr.notes.push_back(note);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

Composition mutate(Lcg& rng, const Composition& base) {
    Composition c = base;
    const int ops = int(rng.range(0, 12));
    for (int k = 0; k < ops; ++k) {
        Track& t = c.tracks[std::size_t(rng.range(0, std::int64_t(c.tracks.size()) - 1))];
        const int op = int(rng.range(0, 5));
        if (op == 0 || t.notes.empty()) {  // add
            Note n;
            n.id = c.allocateId();
            n.start = rng.range(0, 7680);
            n.duration = rng.range(1, 960);
            n.pitch = int(rng.range(30, 90));
            n.velocity = int(rng.range(1, 127));
            t.notes.push_back(n);
        } else {
            const std::size_t i = std::size_t(rng.range(0, std::int64_t(t.notes.size()) - 1));
            Note& n = t.notes[i];
            switch (op) {
                case 1: t.notes.erase(t.notes.begin() + std::ptrdiff_t(i)); break;
                case 2: n.start = rng.range(0, 7680); break;
                case 3: n.pitch = int(rng.range(30, 90)); break;
                case 4: n.velocity = int(rng.range(1, 127)); break;
                default: {  // move to another track
                    Track& u = c.tracks[std::size_t(rng.range(0, std::int64_t(c.tracks.size()) - 1))];
                    if (&u != &t) {
                        u.notes.push_back(n);
                        t.notes.erase(t.notes.begin() + std::ptrdiff_t(i));
                    } else {
                        n.duration = rng.range(1, 960);
                    }
                }
            }
        }
    }
    return c;
}

struct Flat {
    StableId track;
    Tick start, duration;
    int pitch, velocity;
    bool locked;
};
std::map<StableId, Flat> flatten(const Composition& c) {
    std::map<StableId, Flat> m;
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes) m[n.id] = {t.id, n.start, n.duration, n.pitch, n.velocity, n.locked || t.locked};
    return m;
}

std::size_t trackOrder(const Composition& base, const Composition& cand, StableId id, bool useCandidate) {
    const Composition& c = useCandidate ? cand : base;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].id == id) return i;
    return c.tracks.size();
}

int diffOracle() {
    Lcg rng{0x427427u};
    std::size_t totalChanges = 0;
    for (int iter = 0; iter < 600; ++iter) {
        const Composition base = randomSong(rng, 4, 40);
        const Composition cand = mutate(rng, base);
        const std::string baseJson = toJson(base).dump(), candJson = toJson(cand).dump();
        auto r = diffProposal(base, cand);
        CHECK(r.ok());
        const ProposalDiff& d = r.value();
        CHECK(toJson(base).dump() == baseJson && toJson(cand).dump() == candJson);  // inputs untouched
        const auto fb = flatten(base), fc = flatten(cand);
        std::map<StableId, ChangeKind> want;
        for (const auto& [id, b] : fb) {
            auto it = fc.find(id);
            if (it == fc.end()) want[id] = ChangeKind::Removed;
            else {
                const Flat& c = it->second;
                if (b.track != c.track || b.start != c.start || b.duration != c.duration || b.pitch != c.pitch ||
                    b.velocity != c.velocity)
                    want[id] = ChangeKind::Changed;
            }
        }
        for (const auto& [id, c] : fc)
            if (!fb.count(id)) want[id] = ChangeKind::Added;
        CHECK(d.entries.size() == want.size());
        std::size_t a = 0, rm = 0, ch = 0, lk = 0;
        std::set<StableId> tracks;
        for (const ProposalEntry& e : d.entries) {
            auto it = want.find(e.noteId);
            CHECK(it != want.end() && it->second == e.kind);
            if (e.kind != ChangeKind::Added) {
                const Flat& b = fb.at(e.noteId);
                CHECK(e.before.trackId == b.track && e.before.start == b.start && e.before.duration == b.duration &&
                      e.before.pitch == b.pitch && e.before.velocity == b.velocity && e.before.locked == b.locked);
            }
            if (e.kind != ChangeKind::Removed) {
                const Flat& c = fc.at(e.noteId);
                CHECK(e.after.trackId == c.track && e.after.start == c.start && e.after.pitch == c.pitch &&
                      e.after.velocity == c.velocity && e.after.locked == c.locked);
            }
            const bool locked = (e.kind != ChangeKind::Added && e.before.locked) || (e.kind != ChangeKind::Removed && e.after.locked);
            CHECK(e.locked == locked);
            CHECK(e.trackOrder == trackOrder(base, cand, e.shownTrack(), e.kind != ChangeKind::Removed));
            a += e.kind == ChangeKind::Added;
            rm += e.kind == ChangeKind::Removed;
            ch += e.kind == ChangeKind::Changed;
            lk += e.locked;
            tracks.insert(e.shownTrack());
            if (e.kind == ChangeKind::Changed) tracks.insert(e.before.trackId);
        }
        CHECK(d.added == a && d.removed == rm && d.changed == ch && d.locked == lk && d.tracks == tracks.size());
        // FR-009 order.
        for (std::size_t i = 1; i < d.entries.size(); ++i) {
            const ProposalEntry& p = d.entries[i - 1];
            const ProposalEntry& q = d.entries[i];
            const int pp = p.kind == ChangeKind::Removed ? p.before.pitch : p.after.pitch;
            const int qp = q.kind == ChangeKind::Removed ? q.before.pitch : q.after.pitch;
            CHECK(std::make_tuple(p.sortTick(), p.trackOrder, pp, p.noteId) < std::make_tuple(q.sortTick(), q.trackOrder, qp, q.noteId));
        }
        // Fingerprints of the scenes the roll would show.
        CHECK(d.baseFingerprint == sceneFingerprint(Scene::build(base).value(), &base.timeMap));
        CHECK(d.candidateFingerprint == sceneFingerprint(Scene::build(cand).value(), &cand.timeMap));
        if (d.empty()) CHECK(d.baseFingerprint == d.candidateFingerprint);  // same notes, tracks, locks and meter
        else CHECK(d.baseFingerprint != d.candidateFingerprint);
        totalChanges += d.entries.size();
    }
    CHECK(totalChanges > 2000);
    std::printf("diff oracle: 600 pairs, %zu changes compared\n", totalChanges);
    return 0;
}

int invalidInputs() {
    Composition base;
    Track t;
    t.id = 1;
    t.notes.push_back(Note{});
    t.notes[0].id = 2;
    t.notes[0].duration = 10;
    base.tracks.push_back(t);
    base.nextId = 3;
    Composition dup = base;
    dup.tracks[0].notes.push_back(dup.tracks[0].notes[0]);  // duplicate note ID
    auto r1 = diffProposal(base, dup);
    CHECK(!r1.ok() && r1.error().code == "pianoroll.proposal_invalid_candidate");
    auto r2 = diffProposal(dup, base);
    CHECK(!r2.ok() && r2.error().code == "pianoroll.proposal_invalid_base");
    Composition bad = base;
    bad.tracks[0].notes[0].pitch = 200;  // outside the scene domain
    auto r3 = diffProposal(base, bad);
    CHECK(!r3.ok() && r3.error().code == "pianoroll.proposal_invalid_note");
    auto r4 = diffProposal(base, base);
    CHECK(r4.ok() && r4.value().empty());
    CHECK(proposalSummary(r4.value()) == "Proposal: no changes");
    CHECK(proposalLines(r4.value(), base).empty());
    return 0;
}

int fingerprints() {
    Lcg rng{0xF1F1u};
    int mutations = 0;
    for (int iter = 0; iter < 1200; ++iter) {
        Composition c = randomSong(rng, 3, 12);
        if (c.tracks[0].notes.empty()) {
            Note n;
            n.id = c.allocateId();
            n.duration = 10;
            c.tracks[0].notes.push_back(n);
        }
        c.tracks[0].locked = false;  // a note lock under a track lock is invisible in the scene (locked = note || track)
        const std::uint64_t f0 = sceneFingerprint(Scene::build(c).value(), &c.timeMap);
        Composition same = c;  // identical rebuild
        CHECK(sceneFingerprint(Scene::build(same).value(), &same.timeMap) == f0);
        Note& n = c.tracks[0].notes[0];
        switch (iter % 10) {
            case 0: n.start += 1; break;
            case 1: n.duration += 1; break;
            case 2: n.pitch = n.pitch == 60 ? 61 : 60; break;
            case 3: n.velocity = n.velocity == 1 ? 2 : 1; break;
            case 4: n.locked = !n.locked; break;
            case 5: c.tracks[0].locked = !c.tracks[0].locked; break;
            case 6: c.tracks[0].channel = (c.tracks[0].channel + 1) % 16; break;
            case 7: c.timeMap.setMeter(1, 3, 4); break;
            case 8: n.id = c.allocateId(); break;
            default: c.tracks[0].id = c.allocateId(); break;
        }
        CHECK(sceneFingerprint(Scene::build(c).value(), &c.timeMap) != f0);
        ++mutations;
    }
    CHECK(mutations >= 1000);
    // Track order is part of the content.
    Composition two = randomSong(rng, 1, 3);
    Track extra;
    extra.id = two.allocateId();
    two.tracks.push_back(extra);
    Composition swapped = two;
    std::swap(swapped.tracks[0], swapped.tracks[1]);
    CHECK(sceneFingerprint(Scene::build(two).value(), nullptr) != sceneFingerprint(Scene::build(swapped).value(), nullptr));
    return 0;
}

Composition fixtureBase() {
    Composition c;
    c.title = "fixture";
    Track lead;
    lead.id = 1;
    lead.name = "Lead";
    Track bass;
    bass.id = 2;
    bass.name = "Bass";
    bass.locked = false;
    auto note = [](StableId id, Tick s, Tick d, int p, int v, bool locked = false) {
        Note n;
        n.id = id;
        n.start = s;
        n.duration = d;
        n.pitch = p;
        n.velocity = v;
        n.locked = locked;
        return n;
    };
    lead.notes = {note(10, 0, 480, 62, 90), note(11, 480, 480, 64, 90), note(12, 960, 240, 65, 80, true),
                  note(13, 1920, 960, 67, 100)};
    bass.notes = {note(20, 0, 1920, 38, 100), note(21, 1920, 1920, 43, 100)};
    c.tracks = {lead, bass};
    c.nextId = 30;
    return c;
}

Composition fixtureCandidate() {
    Composition c = fixtureBase();
    Track& lead = c.tracks[0];
    Track& bass = c.tracks[1];
    lead.notes[0].pitch = 64;      // 10: D4 -> E4
    lead.notes[1].start = 2400;    // 11: bar 1 beat 2 -> bar 2 beat 2, length unchanged
    lead.notes.erase(lead.notes.begin() + 2);  // 12 removed (locked)
    lead.notes[2].velocity = 70;   // 13: velocity only (index 2 after the erase: 10, 11, 13)
    Note added;
    added.id = 30;
    added.start = 3840;
    added.duration = 480;
    added.pitch = 40;
    added.velocity = 90;
    bass.notes.push_back(added);   // 30 added to Bass in bar 3
    Note moved = bass.notes[0];    // 20 moves to Lead
    bass.notes.erase(bass.notes.begin());
    lead.notes.push_back(moved);
    c.nextId = 31;
    return c;
}

int textFixture(const char* path) {
    const Composition base = fixtureBase(), cand = fixtureCandidate();
    auto r = diffProposal(base, cand);
    CHECK(r.ok());
    const ProposalDiff& d = r.value();
    std::vector<std::string> got{proposalSummary(d)};
    for (const std::string& l : proposalLines(d, base)) got.push_back(l);
    std::ifstream in(path);
    CHECK(in.good());
    std::vector<std::string> want;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        want.push_back(line);
    }
    if (got != want) {
        for (const std::string& g : got) std::fprintf(stderr, "got:  %s\n", g.c_str());
        for (const std::string& w : want) std::fprintf(stderr, "want: %s\n", w.c_str());
    }
    CHECK(got == want);
    CHECK(got.size() == d.entries.size() + 1);  // every change in exactly one line
    // Hidden layer suffix.
    LayerOrder order = LayerOrder::fromScene(Scene::build(base).value());
    order.layers[1].visible = false;  // Bass hidden
    const auto hidden = proposalLines(d, base, kProposalTextCap, &order);
    std::size_t suffixed = 0;
    for (const std::string& l : hidden) suffixed += l.find(" (track hidden)") != std::string::npos;
    CHECK(suffixed == 1);  // only the note added to Bass is shown on Bass
    // Cap.
    const auto capped = proposalLines(d, base, 2);
    CHECK(capped.size() == 3 && capped[2] == "and " + std::to_string(d.entries.size() - 2) + " more changes");
    return 0;
}

int overlay() {
    const Composition base = fixtureBase(), cand = fixtureCandidate();
    const Scene scene = Scene::build(base).value();
    const ProposalDiff d = diffProposal(base, cand).value();
    LayerOrder order = LayerOrder::fromScene(scene);
    Viewport vp;
    vp.width = 1200;
    vp.height = 800;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};
    vp.scrollY = std::int64_t(127 - 80) * vp.rowHeight;
    RenderTheme theme;
    theme.trackColor = [](StableId id) { return id == 1 ? Rgba{200, 30, 30, 255} : Rgba{30, 30, 200, 255}; };
    DrawList list = buildDrawList(scene, order, vp, theme, &base.timeMap);
    const auto notesBefore = drawnNotes(list, scene);
    const std::size_t batchesBefore = list.batches.size();
    appendProposalOverlay(list, d, order, vp, theme);
    CHECK(drawnNotes(list, scene) == notesBefore);  // overlay never becomes a drawn (hit) note
    CHECK(list.batches.size() > batchesBefore);
    std::map<StableId, std::vector<std::pair<const DrawBatch*, RectCmd>>> rectsById;
    std::size_t badges = 0;
    for (const DrawBatch& b : list.batches) {
        if (b.kind == CmdKind::Texts && b.layer == DrawLayer::Label)
            for (const TextCmd& t : b.texts) badges += (t.text.find('+') != std::string::npos || t.text.find('x') != std::string::npos || t.text.find('~') != std::string::npos);
        if (b.layer != DrawLayer::Overlay) continue;
        CHECK(b.kind == CmdKind::Rects);
        for (const RectCmd& r : b.rects) rectsById[r.noteId].push_back({&b, r});
    }
    CHECK(badges >= 1);
    for (const ProposalEntry& e : d.entries) {
        const auto& rs = rectsById[e.noteId];
        const Rgba colour = theme.trackColor(e.shownTrack());
        if (e.kind == ChangeKind::Added) {
            CHECK(rs.size() == 1);
            const DrawStyle& s = list.styles[rs[0].first->style];
            CHECK(s.pattern == FillPattern::Diagonal && s.outline == Outline::Thick && s.stroke == colour);
            const PixelRect pr = vp.noteRect(e.after);
            CHECK(rs[0].second.x == pr.x && rs[0].second.y == pr.y && rs[0].second.w == pr.w);
            // Never a hit target: the added note is not in the base scene.
            const HitResult h = hitTest(scene, order, vp, pr.x + pr.w / 2, pr.y + pr.h / 2, HitPolicy::Inspect);
            for (const HitCandidate& c : h.candidates) CHECK(c.noteId != e.noteId);
        } else if (e.kind == ChangeKind::Removed) {
            CHECK(rs.size() == 1);
            const DrawStyle& s = list.styles[rs[0].first->style];
            CHECK(s.pattern == FillPattern::CrossHatch && s.outline == Outline::Dashed && s.stroke == colour);
        } else {
            const bool moved = e.before.start != e.after.start || e.before.duration != e.after.duration ||
                               e.before.pitch != e.after.pitch;
            CHECK(rs.size() == (moved ? 2u : 1u));
            bool sawNew = false;
            for (const auto& [b, r] : rs) {
                const DrawStyle& s = list.styles[b->style];
                if (s.pattern == FillPattern::Dots) {
                    sawNew = true;
                    CHECK(s.outline == Outline::Thick && s.stroke == colour);
                } else {
                    CHECK(s.outline == Outline::Dashed && s.fill.a == 0);
                }
            }
            CHECK(sawNew);
        }
    }
    // Hidden layer: no overlay rectangles for Bass changes (note 30 added on Bass).
    order.layers[1].visible = false;
    DrawList hiddenList = buildDrawList(scene, order, vp, theme, &base.timeMap);
    appendProposalOverlay(hiddenList, d, order, vp, theme);
    for (const DrawBatch& b : hiddenList.batches)
        if (b.layer == DrawLayer::Overlay)
            for (const RectCmd& r : b.rects) CHECK(r.noteId != 30);
    // Culling: scrolled far right, nothing of the overlay is emitted.
    order.layers[1].visible = true;
    Viewport far = vp;
    far.scrollX = 100000;
    DrawList farList = buildDrawList(scene, order, far, theme, &base.timeMap);
    const std::size_t farBefore = farList.commandCount();
    appendProposalOverlay(farList, d, order, far, theme);
    CHECK(farList.commandCount() == farBefore);
    return 0;
}

int timing() {
    Composition base;
    Lcg rng{0x100000u};
    for (int t = 0; t < 10; ++t) {
        Track tr;
        tr.id = base.allocateId();
        for (int i = 0; i < 10000; ++i) {
            Note n;
            n.id = base.allocateId();
            n.start = rng.range(0, 160 * 1920);
            n.duration = rng.range(60, 960);
            n.pitch = int(rng.range(24, 100));
            n.velocity = int(rng.range(1, 127));
            tr.notes.push_back(n);
        }
        base.tracks.push_back(tr);
    }
    Composition cand = base;
    for (Track& t : cand.tracks)
        for (std::size_t i = 0; i < t.notes.size(); i += 10) t.notes[i].pitch = (t.notes[i].pitch + 1) % 128;
    double best = 1e9, worst = 0;
    std::size_t changes = 0;
    for (int k = 0; k < 5; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        auto r = diffProposal(base, cand);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(r.ok());
        changes = r.value().entries.size();
        best = std::min(best, ms);
        worst = std::max(worst, ms);
    }
    CHECK(changes == 10000);
    std::printf("timing: diff of 100000 x 100000 notes (10000 changes), 5 runs: min %.1f ms, max %.1f ms (target < 1000 ms)\n",
                best, worst);
#if defined(NDEBUG)
    CHECK(worst < 1000.0);  // NFR-002 bound in optimized builds; Debug builds (core-only preset) only report the time
#endif
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_proposal_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: pianoroll_proposal_check <proposal_text.txt>\n");
        return 2;
    }
    if (diffOracle() != 0) return 1;
    if (invalidInputs() != 0) return 1;
    if (fingerprints() != 0) return 1;
    if (textFixture(argv[1]) != 0) return 1;
    if (overlay() != 0) return 1;
    if (timing() != 0) return 1;
    std::printf("pianoroll_proposal_check: OK\n");
    return 0;
}
