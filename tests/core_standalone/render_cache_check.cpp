// Qt-free render cache check (MG-518): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/export/render_cache.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(render_cache_core_check) {
    using namespace mg;
    using namespace mg::exporter;
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.notes.push_back({c.allocateId(), 0, 240, 60, 100});
    c.tracks.push_back(t);
    RenderCache cache(16u * 1024u * 1024u);
    const RenderKey k = makeRenderKey("song", c, nullptr, {});
    int renders = 0;
    auto render = [&] { ++renders; return audio::render(c); };
    CHECK(cache.getOrRender(k, render).ok());
    CHECK(cache.getOrRender(k, render).ok());
    CHECK(renders == 1);
    Composition edited = c;
    edited.tracks[0].notes[0].pitch = 62;
    CHECK(!cache.find(makeRenderKey("song", edited, nullptr, {})));
    CHECK(cache.invalidateScope("song", revisionHash(edited)) == 1);
    CHECK(cache.stats().entries == 0);
    std::printf("render_cache_check: OK\n");
    return 0;
}
