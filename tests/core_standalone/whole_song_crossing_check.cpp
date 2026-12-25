// MG-1327 (backlog.cap_0041.ac01): the whole-song bench with the proposal hatching present and notes that start off
// screen. The 100,000-note stress song plus 16 planted eight-bar notes, under a planted proposal of 1,000 added, 1,000
// removed and 1,000 changed notes, is timed with and without the overlay (cold plus 20 warm frames each). Then the
// whole-song view and 16 scrolled windows are compared with a reference built by plain geometry over the song and the
// proposal: every note and mark that overlaps a view must be drawn, including those whose onset lies before its left
// edge. Plant: a renderer whose culling keeps only notes and marks that start inside the view must fail with
// bench.missing_crossing. Missing the 33 ms target is printed, not asserted. Qt-free; nothing is sent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/pianoroll/whole_song_bench.h"

using namespace mg;
using namespace mg::roll;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

bool has(const std::vector<std::string>& v, const char* s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

std::string windowName(std::size_t k) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "window-%02zu", k);
    return buf;
}

// Plant: the product's frame, then a start-window culling shortcut over a copy of its list: every note rectangle
// (Ghost, GhostEdge, Active) and every proposal mark (Overlay) whose note starts before the view's first tick is
// dropped. Frames get quicker, and sustained notes that cross the left edge disappear.
class StartCullPlant : public ProductFrameRenderer {
public:
    StartCullPlant(const Scene& s, const ProposalDiff* proposal) : ProductFrameRenderer(s, proposal) {
        if (proposal)
            for (const ProposalEntry& e : proposal->entries) entries_.emplace(e.noteId, &e);
    }
    void prepare(const Viewport& vp) override {
        ProductFrameRenderer::prepare(vp);
        cut_ = ProductFrameRenderer::drawList();
        const Tick first = vp.firstTickAtX(0);
        for (DrawBatch& b : cut_.batches) {
            if (b.kind != CmdKind::Rects) continue;
            const bool note = b.layer == DrawLayer::Ghost || b.layer == DrawLayer::GhostEdge || b.layer == DrawLayer::Active;
            const bool mark = b.layer == DrawLayer::Overlay;
            if (!note && !mark) continue;
            std::erase_if(b.rects, [&](const RectCmd& r) { return r.noteId != 0 && startOf(r, mark, vp, first) < first; });
        }
    }
    void draw(RenderBackend& backend) override { execute(cut_, backend); }
    const DrawList& drawList() const override { return cut_; }

private:
    // The start of the note a rectangle belongs to (the proposal place for a mark); `fallback` keeps an unknown one.
    Tick startOf(const RectCmd& r, bool mark, const Viewport& vp, Tick fallback) const {
        if (!mark) {
            const NoteItem* n = scene().findNote(r.noteId);
            return n ? n->start : fallback;
        }
        const auto it = entries_.find(r.noteId);
        if (it == entries_.end()) return fallback;
        const ProposalEntry& e = *it->second;
        if (e.kind == ChangeKind::Removed) return e.before.start;
        if (e.kind == ChangeKind::Added) return e.after.start;
        const PixelRect old = vp.noteRect(e.before);
        const bool oldPlace = std::int64_t(r.y) == old.y && std::int64_t(r.x) == std::max<std::int64_t>(old.x, -kClipGuardPx);
        return oldPlace ? e.before.start : e.after.start;
    }
    std::unordered_map<StableId, const ProposalEntry*> entries_;
    DrawList cut_;
};
}  // namespace

MG_TEST_MAIN(whole_song_crossing_check) {
    auto base = makeStressCase("notes100k");
    if (!base) {
        std::printf("FAIL stress case notes100k refused: %s\n", base.error().code.c_str());
        std::printf("whole_song_crossing_check: FAIL 1\n");
        return 1;
    }
    const std::string fingerprint = stressFingerprint(base.value());
    const Composition song = withSustainedNotes(base.value());
    EXPECT(stressFingerprint(base.value()) == fingerprint);  // the shared fixture is a copy source only
    auto diff = diffProposal(song, benchProposalCandidate(song, 1327, 1000, 1000, 1000));
    auto built = Scene::build(song);
    if (!diff || !built) {
        std::printf("FAIL song or proposal refused: %s\n",
                    !diff ? diff.error().code.c_str() : built.error().code.c_str());
        std::printf("whole_song_crossing_check: FAIL 1\n");
        return 1;
    }
    const ProposalDiff& d = diff.value();
    const Scene& scene = built.value();
    std::printf("song notes=%zu proposal added=%zu removed=%zu changed=%zu\n", scene.noteCount(), d.added, d.removed,
                d.changed);
    EXPECT(scene.noteCount() == 100016);
    EXPECT(d.added == 1000 && d.removed == 1000 && d.changed == 1000);

    // US1: the frame timed with the proposal hatching present, beside the same frame without it.
    const Viewport whole = wholeSongViewport(scene);
    ProductFrameRenderer hatched(scene, &d);
    ProductFrameRenderer plain(scene);
    const HatchedFrameTimes withOverlay = measureHatchedFrames(hatched, whole, "notes100k+sustained overlay", 20, &d);
    const HatchedFrameTimes without = measureHatchedFrames(plain, whole, "notes100k+sustained plain", 20, &d);
    std::printf("%s\n%s\n", hatchedFramesLine(withOverlay).c_str(), hatchedFramesLine(without).c_str());
    EXPECT(withOverlay.frames == 20);
    EXPECT(without.frames == withOverlay.frames);
    EXPECT(withOverlay.marksByKind.added > 0);
    EXPECT(withOverlay.marksByKind.removed > 0);
    EXPECT(withOverlay.marksByKind.changed > 0);
    EXPECT(without.overlayMarks == 0);

    // US2: every note and mark that overlaps a view is drawn by the product renderer, crossing ones included.
    const LayerOrder order = LayerOrder::fromScene(scene);
    const std::vector<Viewport> windows = crossingWindows(scene, 16, 16);
    EXPECT(windows.size() == 16);
    PixelBackend px;
    {
        hatched.prepare(whole);
        hatched.draw(px);
        const CrossingPresenceReport r = checkCrossingPresence(hatched.drawList(), scene, order, &d, whole, "whole", false);
        std::printf("%s\n", crossingPresenceLine(r).c_str());
        EXPECT(r.pass());
        EXPECT(r.expectedMarks > 0);
    }
    for (std::size_t k = 0; k < windows.size(); ++k) {
        hatched.prepare(windows[k]);
        hatched.draw(px);
        const CrossingPresenceReport r =
            checkCrossingPresence(hatched.drawList(), scene, order, &d, windows[k], windowName(k), true);
        std::printf("%s\n", crossingPresenceLine(r).c_str());
        EXPECT(r.pass());
        EXPECT(r.crossingNotes >= 1);
    }

    // Plant: start-only culling must be caught as missing crossing notes, with a named example.
    StartCullPlant plant(scene, &d);
    std::size_t caught = 0, named = 0;
    for (std::size_t k = 0; k < windows.size(); ++k) {
        plant.prepare(windows[k]);
        plant.draw(px);
        const CrossingPresenceReport r =
            checkCrossingPresence(plant.drawList(), scene, order, &d, windows[k], windowName(k) + " start-cull-plant", true);
        std::printf("%s\n", crossingPresenceLine(r).c_str());
        if (!has(r.failures, "bench.missing_crossing")) continue;
        ++caught;
        if (!r.examples.empty()) ++named;
    }
    std::printf("start-cull plant caught in %zu of %zu windows\n", caught, windows.size());
    EXPECT(caught >= 1);
    EXPECT(named >= 1);

    if (g_fail) {
        std::printf("whole_song_crossing_check: FAIL %d\n", g_fail);
        return 1;
    }
    std::printf("whole_song_crossing_check: OK\n");
    return 0;
}
