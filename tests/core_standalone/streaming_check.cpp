// Qt-free streaming check (MG-519): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <thread>

#include "midigenesis/export/streaming.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(streaming_core_check) {
    using namespace mg;
    using namespace mg::exporter;
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + i % 7, 90});
    c.tracks.push_back(t);
    StreamOptions so;
    so.chunkSeconds = 0.5;
    auto s = makeSongStream(c, {}, so);
    CHECK(s.ok());
    s.value()->start(0);
    std::vector<float> got, buf(2048 * 2);
    for (int i = 0; i < 100000; ++i) {
        auto r = s.value()->read(buf.data(), 2048);
        got.insert(got.end(), buf.begin(), buf.begin() + std::ptrdiff_t(r.audioFrames * 2));
        if (r.ended) break;
        if (r.audioFrames == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    auto whole = audio::render(c, {});
    CHECK(whole.ok() && got == whole.value().samples);
    s.value()->cancel();
    CHECK(!s.value()->running());
    std::printf("streaming_check: OK\n");
    return 0;
}
