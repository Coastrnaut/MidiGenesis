// MG-1287 backlog.cap_0001.ac01_audition_section_local_render_within (mg_core only; every preset). The A/B player's
// passage audition (specs/1287-mg-1287-privacy-provider-a-b-player-musician-interact): bars 3-4 of side B (its own,
// slower tempo map) are rendered locally and equal the same frames of a whole render of B; the report names the
// passage bytes, peak and steady memory and the kept bytes; a repeat is reused from the cache; a passage above the
// memory limit is refused before rendering; bad bars are refused; and a planted A/B player that skips the audition
// step fails the acceptance predicate.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/export/ab_audition.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

Composition song(int firstPitch) {
    Composition c;
    c.title = "Passage";
    Track t;
    t.id = 1;
    t.name = "Lead";
    t.program = 80;
    for (int i = 0; i < 16; ++i) {  // 16 quarter notes = 4 bars of 4/4
        Note n;
        n.id = 100 + StableId(i);
        n.start = Tick(i) * 480;
        n.duration = 480;
        n.pitch = firstPitch + i % 5;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks = {t};
    return c;
}

// The acceptance: a passage was auditioned (audio present, frames > 0, the audio holds exactly the frames) and the peak
// and steady memory were reported (as figures or stated as not known) with the passage bytes.
bool meetsAcceptance(const PassageAudition& p) {
    if (!p.audio || p.frames == 0 || p.audio->frames() != p.frames || p.passageBytes != std::uint64_t(p.frames) * 8u) return false;
    if (p.text.find("bars " + std::to_string(p.fromBar) + "-" + std::to_string(p.toBar)) == std::string::npos) return false;
    if (p.memoryKnown) return p.peakMemoryBytes >= p.steadyMemoryBytes && p.steadyMemoryBytes > 0 &&
                              p.text.find("peak memory") != std::string::npos && p.text.find("steady memory") != std::string::npos;
    return p.text.find("peak and steady memory use not known") != std::string::npos;
}

}  // namespace

MG_TEST_MAIN(ab_passage_audition_check) {
    Composition b = song(72);
    b.timeMap.setTempo(0, 60.0);  // B at 60 BPM: a bar lasts 4 s
    const AbPair pair = prepareAbPair(song(60), b, PreviewMix{}, "rev-a", "cand-b");
    audio::RenderOptions opt;
    opt.sampleRate = 8000;
    const std::uint64_t limit = 256ull * 1024 * 1024;

    RenderCache cache;
    auto r = auditionPassage(pair, AbSide::B, 3, 4, limit, opt, &cache);
    CHECK(r.ok());
    const PassageAudition& p = r.value();
    CHECK(meetsAcceptance(p));
    // Bars 3-4 of B through B's own tempo map: 8 s to 16 s.
    CHECK(p.firstFrame == 8u * 8000 && p.frames == 8u * 8000 && p.startSeconds == 8.0 && p.endSeconds == 16.0);
    CHECK(!p.reused && p.keptBytes == p.passageBytes && p.limitBytes == limit);
    // Sample for sample the same frames as a whole render of B.
    auto whole = audio::render(pair.b, opt);
    CHECK(whole.ok());
    for (std::size_t i = 0; i < p.audio->samples.size(); ++i)
        CHECK(p.audio->samples[i] == whole.value().samples[p.firstFrame * 2 + i]);
    std::printf("%s\n", p.text.c_str());

    // A repeat of exactly this passage is reused; side A's same bars are another key (A's tempo: 4 s to 8 s).
    auto again = auditionPassage(pair, AbSide::B, 3, 4, limit, opt, &cache);
    CHECK(again.ok() && again.value().reused && again.value().audio == p.audio && meetsAcceptance(again.value()));
    auto sideA = auditionPassage(pair, AbSide::A, 3, 4, limit, opt, &cache);
    CHECK(sideA.ok() && !sideA.value().reused && sideA.value().startSeconds == 4.0 && sideA.value().endSeconds == 8.0);
    // No cache: rendered, nothing kept.
    auto plain = auditionPassage(pair, AbSide::B, 3, 4, limit, opt);
    CHECK(plain.ok() && !plain.value().reused && plain.value().keptBytes == 0 && meetsAcceptance(plain.value()));
    // A last bar past the end stops at the end of B's render (16 s of notes + 1 s tail).
    auto tail = auditionPassage(pair, AbSide::B, 4, 40, limit, opt);
    CHECK(tail.ok() && tail.value().endSeconds == 17.0);

    // Above the limit: refused before rendering, both sizes named.
    const auto before = cache.stats();
    auto over = auditionPassage(pair, AbSide::B, 1, 4, 100000, opt, &cache);
    CHECK(!over.ok() && over.error().code == "ab.audition.budget");
    CHECK(over.error().message.find("limit") != std::string::npos && over.error().message.find("nothing was rendered") != std::string::npos);
    CHECK(cache.stats().inserts == before.inserts && cache.stats().misses == before.misses);
    // Exactly at the limit: allowed.
    auto exact = auditionPassage(pair, AbSide::B, 3, 4, p.passageBytes, opt);
    CHECK(exact.ok());

    // Bad bars.
    for (auto [f, t] : {std::pair{0, 2}, std::pair{3, 2}, std::pair{6, 7}}) {
        auto bad = auditionPassage(pair, AbSide::B, f, t, limit, opt);
        CHECK(!bad.ok() && bad.error().code == "ab.audition.bars");
    }

    // Planted: an A/B player that skips the audition step reports nothing auditioned and no memory.
    PassageAudition skipped;
    skipped.side = AbSide::B;
    skipped.fromBar = 3;
    skipped.toBar = 4;
    CHECK(!meetsAcceptance(skipped));
    // Planted: audio but no memory report.
    PassageAudition noMemory = p;
    noMemory.text = "Auditioned bars 3-4 of B.";
    CHECK(!meetsAcceptance(noMemory));

    std::printf("ab_passage_audition_check: OK\n");
    return 0;
}
