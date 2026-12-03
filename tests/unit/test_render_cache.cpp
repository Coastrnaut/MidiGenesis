// MG-518 render cache (core): keys cover every input that changes the sound, scopes never mix, invalidation drops
// edits/proposals/instrument changes, memory is bounded by bytes with LRU eviction, and the cache is thread-safe.
#include "mg_test_main.h"
#include <QtTest>

#include <random>
#include <thread>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/render_cache.h"

using namespace mg;
using namespace mg::exporter;

namespace {
Composition song() {
    Composition c;
    c.title = "fixture";
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.program = 0;
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + i, 90});
    c.tracks.push_back(t);
    return c;
}
AudioPtr buffer(std::size_t samples, float v = 0.1f) {
    audio::Buffer b;
    b.samples.assign(samples, v);
    return std::make_shared<const audio::Buffer>(std::move(b));
}
RenderKey key(const std::string& scope, const std::string& rev) {
    RenderKey k;
    k.scope = scope;
    k.revision = rev;
    k.instrument = "osc";
    k.settings = "s";
    return k;
}
class NamedBackend : public SynthBackend {
public:
    explicit NamedBackend(std::string n) : n_(std::move(n)) {}
    std::string name() const override { return n_; }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& o) const override { return audio::render(c, o); }

private:
    std::string n_;
};
}  // namespace

class TestRenderCache : public QObject {
    Q_OBJECT
private slots:
    void keyCoversEverySoundInput() {  // FR-001, FR-002, SC-002
        const Composition base = song();
        const audio::RenderOptions opt;
        const std::string k0 = makeRenderKey("song", base, nullptr, opt).text();
        QCOMPARE(makeRenderKey("song", base, nullptr, opt).text(), k0);  // deterministic
        auto differs = [&](const char* what, const RenderKey& k) { QVERIFY2(k.text() != k0, what); };
        Composition c = base; c.tracks[0].notes[1].pitch += 1; differs("note", makeRenderKey("song", c, nullptr, opt));
        c = base; c.tracks[0].program = 40; differs("program", makeRenderKey("song", c, nullptr, opt));
        c = base; c.timeMap.setTempo(0, 90); differs("tempo", makeRenderKey("song", c, nullptr, opt));
        c = base; c.tracks[0].muted = true; differs("mute", makeRenderKey("song", c, nullptr, opt));
        c = base; c.title = "edited"; differs("title", makeRenderKey("song", c, nullptr, opt));
        PreviewMix mix; mix.strips[base.tracks[0].id].trimDb = -6.0; differs("preview trim", makeRenderKey("song", base, nullptr, opt, mix));
        NamedBackend fluid("fluidsynth-2.4/sf.sf2#abc"); differs("instrument", makeRenderKey("song", base, &fluid, opt));
        audio::RenderOptions o2 = opt; o2.sampleRate = 48000; differs("sample rate", makeRenderKey("song", base, nullptr, o2));
        o2 = opt; o2.masterGain = 0.5; differs("gain", makeRenderKey("song", base, nullptr, o2));
        differs("region", makeRenderKey("song", base, nullptr, opt, {}, RenderRegion{0, 44100}));
        differs("scope", makeRenderKey("candidate:p1", base, nullptr, opt));
        QCOMPARE(revisionHash(base).size(), std::size_t(64));
        QCOMPARE(instrumentId(nullptr), std::string(audio::kInstrumentSetId));
    }

    void hitReturnsSameImmutableBuffer() {  // FR-003
        RenderCache cache(1 << 20);
        auto b = buffer(100);
        QVERIFY(cache.insert(key("song", "r1"), b));
        auto hit = cache.find(key("song", "r1"));
        QVERIFY(hit && hit.get() == b.get());
        QVERIFY(!cache.find(key("song", "r2")));
        QVERIFY(!cache.find(key("candidate:p1", "r1")));  // same revision, other scope: never interchangeable
        const auto s = cache.stats();
        QCOMPARE(s.hits, std::size_t(1));
        QCOMPARE(s.misses, std::size_t(2));
        QCOMPARE(s.bytes, std::size_t(400));
    }

    void invalidOrUnnamedNeverCached() {  // analysis C1, FR-006
        RenderCache cache(1000);
        RenderKey k = key("song", "r1");
        k.instrument.clear();  // a backend without a stable name
        QVERIFY(!cache.insert(k, buffer(10)));
        QVERIFY(!cache.insert(key("song", "r1"), buffer(0)));       // empty
        QVERIFY(!cache.insert(key("song", "r1"), nullptr));
        QVERIFY(!cache.insert(key("song", "r1"), buffer(251)));     // 1004 bytes > 1000
        QCOMPARE(cache.stats().refused, std::size_t(4));
        QCOMPARE(cache.stats().entries, std::size_t(0));
        NamedBackend unnamed("");
        QVERIFY(!makeRenderKey("song", song(), &unnamed, {}).valid());
    }

    void renderErrorsAreNotCached() {  // FR-007
        RenderCache cache;
        int renders = 0;
        auto fail = [&] { ++renders; return Result<audio::Buffer>::fail("audio.too_long", "x"); };
        QVERIFY(!cache.getOrRender(key("song", "r"), fail).ok());
        QVERIFY(!cache.getOrRender(key("song", "r"), fail).ok());
        QCOMPARE(renders, 2);
        QCOMPARE(cache.stats().entries, std::size_t(0));
        auto ok = [&] { ++renders; return audio::render(song()); };
        QVERIFY(cache.getOrRender(key("song", "r"), ok).ok());
        QVERIFY(cache.getOrRender(key("song", "r"), ok).ok());
        QCOMPARE(renders, 3);
    }

    void invalidationByScopePrefixAndInstrument() {  // FR-004, FR-005, SC-003
        RenderCache cache(1 << 20);
        cache.insert(key("song", "r1"), buffer(10));
        cache.insert(key("song", "r2"), buffer(10));
        cache.insert(key("candidate:p1", "r9"), buffer(10));
        cache.insert(key("candidate:p2", "r9"), buffer(10));
        cache.insert(key("stem:5", "r1"), buffer(10));
        QCOMPARE(cache.invalidateScope("song", "r2"), std::size_t(1));  // edit: older song revisions dropped
        QVERIFY(cache.find(key("song", "r2")));
        QCOMPARE(cache.invalidatePrefix("candidate:"), std::size_t(2));  // a new proposal set
        QVERIFY(!cache.find(key("candidate:p1", "r9")));
        QVERIFY(cache.find(key("stem:5", "r1")));
        RenderKey other = key("song", "r3");
        other.instrument = "fluid";
        cache.insert(other, buffer(10));
        QCOMPARE(cache.invalidateInstrument("fluid"), std::size_t(2));  // keep only the current instrument
        QCOMPARE(cache.stats().entries, std::size_t(1));
        cache.clear();
        QCOMPARE(cache.stats().entries, std::size_t(0));
        QCOMPARE(cache.stats().bytes, std::size_t(0));
    }

    void boundedByBytesWithLru() {  // FR-006, SC-004
        RenderCache cache(1000);  // 250 floats
        cache.insert(key("song", "a"), buffer(100));
        cache.insert(key("song", "b"), buffer(100));
        QVERIFY(cache.find(key("song", "a")));  // a is now most recently used
        cache.insert(key("song", "c"), buffer(100));  // 1200 bytes: evicts b (least recently used)
        QVERIFY(cache.find(key("song", "a")));
        QVERIFY(!cache.find(key("song", "b")));
        QVERIFY(cache.find(key("song", "c")));
        QCOMPARE(cache.stats().evictions, std::size_t(1));
        cache.setMaxBytes(400);  // shrink: keeps the most recent entry only
        QVERIFY(cache.stats().bytes <= 400);
        QVERIFY(cache.find(key("song", "c")));
        // Randomized 1,000-operation sequence never exceeds the bound.
        RenderCache r(10000);
        std::mt19937 rng(7);
        for (int i = 0; i < 1000; ++i) {
            const std::string rev = std::to_string(rng() % 50);
            if (rng() % 3) r.insert(key("song", rev), buffer(1 + rng() % 1500));
            else r.find(key("song", rev));
            if (i % 97 == 0) r.invalidatePrefix("so");
            QVERIFY(r.stats().bytes <= 10000);
        }
    }

    void concurrentAccessIsConsistent() {  // FR-008
        RenderCache cache(64 * 1024);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&cache, t] {
                for (int i = 0; i < 500; ++i) {
                    const auto k = key("song", std::to_string((i * 7 + t) % 40));
                    if (i % 2) cache.insert(k, buffer(64 + std::size_t(i % 128)));
                    else cache.find(k);
                }
            });
        for (auto& th : threads) th.join();
        const auto s = cache.stats();
        QVERIFY(s.bytes <= 64 * 1024);
        QCOMPARE(s.hits + s.misses, std::size_t(4 * 250));
        QCOMPARE(s.inserts, std::size_t(4 * 250));
    }
};

MG_QTEST_GUILESS_MAIN(test_render_cache, TestRenderCache)
#include "test_render_cache.moc"
