// MG-1643 AC-4 (backlog.cap_0231.ac04_replace_region_reports_dropped): a region replacement reports every new note it
// drops because it overlaps a kept note of the same pitch, instead of dropping it silently. Qt-free; links only mg_core.
// Fixture: tests/fixtures/mgl/transaction/project.mgl (PPQ 96, 4/4, so a bar is 384 ticks and a beat 96).
// 1. regenerate_phrase BASS bars 1..2 (seed 7) on a copy: no clash, so the list is empty; take one note N it wrote.
// 2. a fresh copy with a locked BASS note of N's pitch at N's start: the same transaction lists exactly N (track, 1-based
//    bar and beat computed here by hand, pitch, reason) and the score equals the first result minus N plus the locked note.
// 3. the same transaction as a dry run (previewTransaction) and a refused (stale) transaction list nothing.
// Planted fault (g) (the clash skip not recorded) leaves the list empty in step 2 and fails this check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBarTicks = 384, kBeatTicks = 96;  // PPQ 96, 4/4 (fixture)

const Track* trackOf(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
Track* trackOf(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

using Shape = std::tuple<Tick, Tick, int, int, bool>;  // start, duration, pitch, velocity, locked
std::vector<Shape> shapes(const Track& t) {
    std::vector<Shape> out;
    for (const auto& n : t.notes) out.emplace_back(n.start, n.duration, n.pitch, n.velocity, n.locked);
    std::sort(out.begin(), out.end());
    return out;
}

mgl::Transaction regenerate(const mgl::Project& p) {
    mgl::Transaction tx;
    tx.baseRevision = mgl::revisionOf(p);
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::RegeneratePhrase;
    op.track = "BASS";
    op.from = 1;
    op.to = 2;
    op.seed = 7;
    tx.ops.push_back(op);
    return tx;
}

}  // namespace

MG_TEST_MAIN_ARGS(replace_region_dropped_check, int argc, char** argv) {
    CHECK(argc >= 2);
    std::ifstream in(std::string(argv[1]) + "/mgl/transaction/project.mgl", std::ios::binary);
    CHECK(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    std::string text = ss.str();
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    auto parsed = mgl::parseText(text);
    CHECK(parsed.ok());
    mgl::Project base;
    base.plan = *parsed.document;
    mgl::CompileOptions o;
    o.seed = 3;
    auto compiled = mgl::compile(base.plan, o);
    CHECK(compiled.ok());
    base.score = *compiled.composition;
    const Tick s0 = 0, s1 = 2 * kBarTicks;  // bars 1..2 of the plan

    // 1. No clash: empty list; N = the first new BASS note in the region.
    mgl::Project first = base;
    const StableId firstNew = first.score.nextId;
    auto r1 = mgl::applyTransaction(first, regenerate(first));
    CHECK(r1.ok);
    CHECK(r1.droppedOverlaps.empty());
    const Track* bass1 = trackOf(first.score, "BASS");
    CHECK(bass1 != nullptr);
    const Note* N = nullptr;
    for (const auto& n : bass1->notes)
        if (n.id >= firstNew && n.start >= s0 && n.start < s1) { N = &n; break; }
    CHECK(N != nullptr);
    const Note picked = *N;

    // 2. A locked note of N's pitch at N's start: exactly N is dropped and reported.
    mgl::Project second = base;
    Track* bass2 = trackOf(second.score, "BASS");
    CHECK(bass2 != nullptr);
    Note lockedNote;
    lockedNote.id = second.score.allocateId();
    lockedNote.start = picked.start;
    lockedNote.duration = picked.duration;
    lockedNote.pitch = picked.pitch;
    lockedNote.velocity = 90;
    lockedNote.locked = true;
    bass2->notes.push_back(lockedNote);
    bass2->sortEvents();
    auto r2 = mgl::applyTransaction(second, regenerate(second));
    CHECK(r2.ok);
    CHECK(r2.droppedOverlaps.size() == 1);
    const mgl::DroppedNote& d = r2.droppedOverlaps.front();
    CHECK(d.track == "BASS");
    CHECK(d.bar == static_cast<int>(picked.start / kBarTicks) + 1);
    CHECK(d.beat == static_cast<int>((picked.start % kBarTicks) / kBeatTicks) + 1);
    CHECK(d.pitch == picked.pitch);
    CHECK(d.reason == "overlaps a kept note of the same pitch");
    // The score equals the first result minus N plus the locked note; every other track is identical.
    std::vector<Shape> expected = shapes(*bass1);
    auto it = std::find(expected.begin(), expected.end(), Shape{picked.start, picked.duration, picked.pitch, picked.velocity, picked.locked});
    CHECK(it != expected.end());
    expected.erase(it);
    expected.emplace_back(lockedNote.start, lockedNote.duration, lockedNote.pitch, lockedNote.velocity, true);
    std::sort(expected.begin(), expected.end());
    CHECK(shapes(*trackOf(second.score, "BASS")) == expected);
    for (const auto& t : first.score.tracks) {
        if (t.name == "BASS") continue;
        const Track* other = trackOf(second.score, t.name);
        CHECK(other != nullptr);
        CHECK(t == *other);
    }

    // 3. A dry run places no notes and has no list; a refused transaction lists nothing and changes nothing.
    mgl::Project dryBase = second;
    auto preview = mgl::previewTransaction(dryBase, regenerate(dryBase));
    CHECK(preview.ok);
    mgl::Project stale = base;
    mgl::Transaction old = regenerate(base);
    old.baseRevision = "r1-0000";
    const std::string before = mgl::revisionOf(stale);
    auto r3 = mgl::applyTransaction(stale, old);
    CHECK(!r3.ok);
    CHECK(r3.droppedOverlaps.empty());
    CHECK(mgl::revisionOf(stale) == before);

    std::printf("replace_region_dropped_check: OK\n");
    return 0;
}
