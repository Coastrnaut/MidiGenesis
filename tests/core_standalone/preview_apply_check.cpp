// MG-1608 backlog.cap_0223.ac01_apply_equals_preview: applying a previewed strategy candidate stores exactly the
// previewed notes (several strategies, seeds and regions), as one version prepared against the previewed version; a
// preview that would be cut or changed is refused (preview.differs) with nothing stored and the preview kept; stale and
// other-branch applies are refused; an empty preview and a region holding a locked note apply as previewed; dismiss writes
// no version, decision or event and apply after dismiss is refused (ws.preview.none). Qt-free, in-memory workspace.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/preview_apply.h"
#include "midigenesis/workspace/preview_slot.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::ws;

Composition song() {
    Composition c;
    c.title = "Preview";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.role = k == 0 ? TrackRole::Bass : TrackRole::Lead;
        t.channel = k;
        for (int i = 0; i < 32; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 480;
            n.pitch = (k == 0 ? 40 : 67) + i % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    for (int bar = 0; bar < 16; ++bar) {
        ChordEvent ch;
        ch.start = bar * 1920;
        ch.duration = 1920;
        ch.symbol = bar % 2 ? "G" : "C";
        ch.roman = bar % 2 ? "V" : "I";
        ch.root = bar % 2 ? 7 : 0;
        ch.pitchClasses = bar % 2 ? std::vector<int>{7, 11, 2} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}

std::size_t versions(WorkspaceService& s) { return s.graph().take().size(); }
std::size_t events(MemoryWorkspaceStore& st) { return st.read().take()->events(1000000).take().size(); }
std::size_t decisions(MemoryWorkspaceStore& st) { return st.read().take()->decisions(1000000).take().size(); }

auto key(const Note& n) { return std::make_tuple(n.start, n.pitch, n.duration, n.velocity); }
std::vector<std::tuple<Tick, int, Tick, int>> keys(const std::vector<Note>& v) {
    std::vector<std::tuple<Tick, int, Tick, int>> k;
    for (const auto& n : v) k.push_back(key(n));
    std::sort(k.begin(), k.end());
    return k;
}

Result<gen::StrategyPreview> preview(const Composition& c, const std::string& strategy, std::uint64_t seed, int startBar, int bars) {
    gen::PreviewRequest r;
    r.strategy = strategy;
    r.seed = seed;
    r.startBar = startBar;
    r.bars = bars;
    return gen::previewStrategy(r, gen::contextFromComposition(c, startBar));
}

// The unlocked notes of `track` starting in [startBar, startBar + bars).
std::vector<Note> regionNotes(const Composition& c, StableId track, int startBar, int bars, bool unlockedOnly = true) {
    const Tick s = c.timeMap.barToTick(startBar), e = c.timeMap.barToTick(startBar + bars);
    std::vector<Note> out;
    for (const auto& t : c.tracks)
        if (t.id == track)
            for (const auto& n : t.notes)
                if (n.start >= s && n.start < e && (!unlockedOnly || !n.locked)) out.push_back(n);
    return out;
}

int checkApplyEqualsPreview() {
    struct Case { const char* strategy; std::uint64_t seed; int startBar, bars; };
    const Case cases[] = {{"bass_root_fifth", 1, 0, 4}, {"bass_root_fifth", 9, 4, 8}, {"contour_arch", 3, 2, 4}, {"contour_wave", 77, 8, 8}};
    for (const auto& k : cases) {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "song").take();
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(song(), "seed").ok());
        auto p = preview(main.score(), k.strategy, k.seed, k.startBar, k.bars);
        CHECK(p.ok());
        CHECK(!p->notes.empty());
        const Composition before = main.score();
        PreviewSlot slot;
        slot.hold(p.value(), main.token(), main.branchId());
        const std::size_t v0 = versions(svc);
        auto done = slot.apply(main, 0, k.strategy);
        CHECK(done.ok());
        CHECK(!slot.held());
        CHECK(versions(svc) == v0 + 1);
        // The stored version holds exactly the previewed notes in the region of the written track.
        auto stored = svc.snapshot("main").take();
        CHECK(stored.revision.id == done->revision);
        const Composition& after = stored.envelope.score;
        const Track* written = after.findTrackByRole(p->role);
        CHECK(written != nullptr);
        CHECK(keys(regionNotes(after, written->id, k.startBar, k.bars)) == keys(p->notes));
        // Nothing outside the region or on the other track changed.
        for (std::size_t i = 0; i < before.tracks.size(); ++i) {
            const Track& b = before.tracks[i];
            const Track& a = after.tracks[i];
            if (a.id != written->id) { CHECK(a == b); continue; }
            const Tick s = before.timeMap.barToTick(k.startBar), e = before.timeMap.barToTick(k.startBar + k.bars);
            std::vector<Note> outB, outA;
            for (const auto& n : b.notes) if (n.start < s || n.start >= e) outB.push_back(n);
            for (const auto& n : a.notes) if (n.start < s || n.start >= e) outA.push_back(n);
            CHECK(outA == outB);
        }
    }
    return 0;
}

int checkRefusals() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    auto p = preview(main.score(), "bass_root_fifth", 5, 0, 4);
    CHECK(p.ok() && !p->notes.empty());
    const std::size_t v0 = versions(svc), e0 = events(store), d0 = decisions(store);
    const std::string token = main.token();

    // A note that would be shortened at the region end: refused, nothing stored, preview kept.
    {
        gen::StrategyPreview cut = p.value();
        const Tick end = main.score().timeMap.barToTick(4);
        for (auto* notes : {&cut.notes, &cut.result.layers.back().notes}) notes->back().duration = end - notes->back().start + 240;
        PreviewSlot slot;
        slot.hold(cut, token, main.branchId());
        CHECK(CODE(slot.apply(main, 0, "cut"), "preview.differs"));
        CHECK(slot.held());
        Composition c = main.score();
        CHECK(CODE(gen::applyPreviewExact(c, cut), "preview.differs"));
        CHECK(toJson(c).dump() == toJson(main.score()).dump());  // the song is unchanged on a refusal
    }
    // Notes that differ from the stored result (a changed pitch): refused.
    {
        gen::StrategyPreview other = p.value();
        other.notes.front().pitch += 1;
        PreviewSlot slot;
        slot.hold(other, token, main.branchId());
        CHECK(CODE(slot.apply(main, 0, "other"), "preview.differs"));
    }
    CHECK(versions(svc) == v0 && events(store) == e0 && decisions(store) == d0);

    // Another branch with the same head: refused (MG-382), nothing stored.
    CHECK(svc.createBranch("twin", BranchKind::Alternative, "main", Actor::user()).ok());
    auto twin = DocumentBridge::attach(svc, "twin").take();
    const std::size_t v1 = versions(svc), e1 = events(store);
    {
        PreviewSlot slot;
        slot.hold(p.value(), token, main.branchId());
        CHECK(CODE(slot.apply(twin, 0, "twin"), "ws.bridge.branch"));
        CHECK(slot.held());
    }
    CHECK(versions(svc) == v1 && events(store) == e1);

    // The song changed after the preview: refused as stale, preview kept.
    {
        PreviewSlot slot;
        slot.hold(p.value(), token, main.branchId());
        Composition moved = main.score();
        moved.tracks[1].notes[0].pitch += 2;
        CHECK(main.edit(moved, "later edit").ok());
        const std::size_t v2 = versions(svc), e2 = events(store);
        CHECK(CODE(slot.apply(main, 0, "stale"), "ws.service.stale"));
        CHECK(slot.held());
        CHECK(versions(svc) == v2 && events(store) == e2);
    }
    return 0;
}

int checkEmptyAndLocked() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    Composition c = song();
    c.tracks[0].notes[2].locked = true;  // bar 1 of the bass, inside the region below
    CHECK(main.edit(c, "seed").ok());
    auto p = preview(main.score(), "bass_root_fifth", 2, 0, 4);
    CHECK(p.ok());
    {
        PreviewSlot slot;
        slot.hold(p.value(), main.token(), main.branchId());
        CHECK(slot.apply(main, c.tracks[0].id, "with lock").ok());
        const Composition& after = main.score();
        CHECK(keys(regionNotes(after, c.tracks[0].id, 0, 4)) == keys(p->notes));
        bool lockedKept = false;
        for (const auto& n : after.tracks[0].notes) if (n.locked && n == c.tracks[0].notes[2]) lockedKept = true;
        CHECK(lockedKept);
    }
    // An empty preview clears the region's unlocked notes of the target track, as previewed.
    {
        gen::StrategyPreview empty = p.value();
        empty.notes.clear();
        for (auto& layer : empty.result.layers) layer.notes.clear();
        PreviewSlot slot;
        slot.hold(empty, main.token(), main.branchId());
        CHECK(slot.apply(main, c.tracks[1].id, "empty").ok());
        CHECK(regionNotes(main.score(), c.tracks[1].id, 0, 4).empty());
    }
    return 0;
}

int checkDismiss() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    auto p = preview(main.score(), "contour_arch", 4, 0, 8);
    CHECK(p.ok());
    const std::size_t v0 = versions(svc), e0 = events(store), d0 = decisions(store);
    const std::string hash = svc.snapshot("main").take().revision.envelopeHash;
    PreviewSlot slot;
    slot.hold(p.value(), main.token(), main.branchId());
    slot.dismiss();
    CHECK(!slot.held());
    CHECK(versions(svc) == v0 && events(store) == e0 && decisions(store) == d0);
    CHECK(svc.snapshot("main").take().revision.envelopeHash == hash);
    CHECK(CODE(slot.apply(main, 0, "after dismiss"), "ws.preview.none"));
    CHECK(versions(svc) == v0 && events(store) == e0 && decisions(store) == d0);
    return 0;
}

}  // namespace

MG_TEST_MAIN(preview_apply_check) {
    if (int r = checkApplyEqualsPreview()) return r;
    if (int r = checkRefusals()) return r;
    if (int r = checkEmptyAndLocked()) return r;
    if (int r = checkDismiss()) return r;
    std::printf("preview_apply_check: OK\n");
    return 0;
}
