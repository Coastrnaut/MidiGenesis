// MG-296 visual feed and projectM driver check (Qt-free, every preset including core-only). Written before the
// implementation. The driver is exercised with an in-process stub of the libprojectM C entry points; this is a
// stub, never a claim of real projectM integration.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/export/visual_feed.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

namespace {
Composition fixtureComposition() {
    Composition c;
    c.title = "Feed fixture";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(3840, 90);
    c.timeMap.setMeter(0, 4, 4);
    c.sections = {{"intro", "intro", 0, 2, 0.3, 0.2}, {"theme", "chorus", 2, 2, 0.8, 0.6}};
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = kPercussionChannel;
    for (Tick t = 0; t < 4 * 1920; t += 480) drums.notes.push_back({c.allocateId(), t, 120, (t % 1920 == 0) ? 36 : 42, (t % 1920 == 0) ? 110 : 70});
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 80;
    lead.notes = {{c.allocateId(), 0, 960, 72, 100}, {c.allocateId(), 3840, 480, 76, 120}, {c.allocateId(), 5760, 1920, 84, 127}};
    c.tracks = {drums, lead};
    return c;
}

// ---- in-process stub of the libprojectM entry points ----
struct StubState {
    int created = 0, destroyed = 0, renders = 0, locked = 0;
    std::size_t w = 0, h = 0;
    std::vector<std::size_t> pcmCounts;       // per call, per-channel count
    std::vector<float> pcmFirst;              // first left sample of each call
    std::vector<std::pair<int, std::string>> presets;  // (render index at load time, path)
    bool failCreate = false;
};
StubState g;
int g_handle = 0;
void* stCreate() { if (g.failCreate) return nullptr; ++g.created; return &g_handle; }
void stDestroy(void*) { ++g.destroyed; }
void stSize(void*, std::size_t w, std::size_t h) { g.w = w; g.h = h; }
void stPcm(void*, const float* s, unsigned int n, int ch) { g.pcmCounts.push_back(n); g.pcmFirst.push_back(n ? s[0] : 0.0f); (void)ch; }
void stPreset(void*, const char* p, bool) { g.presets.push_back({g.renders, p}); }
void stLock(void*, bool l) { if (l) ++g.locked; }
void stRender(void*) { ++g.renders; }
void stVersion(int* a, int* b, int* c) { *a = 4; *b = 1; *c = 8; }
unsigned int stMax() { return 576; }
ProjectMApi stubApi() {
    ProjectMApi a;
    a.create = stCreate; a.destroy = stDestroy; a.setWindowSize = stSize; a.pcmAddFloat = stPcm; a.loadPresetFile = stPreset;
    a.setPresetLocked = stLock; a.renderFrame = stRender; a.getVersionComponents = stVersion; a.pcmGetMaxSamples = stMax;
    return a;
}

Json readJson(const fs::path& p) {
    auto t = readText(pathToUtf8(p));
    if (!t) return Json();
    auto j = Json::parse(t.value());
    return j ? j.value() : Json();
}

Json minimalEvents(double duration, std::vector<double> sectionStarts) {
    Json e = Json::object();
    e["schema"] = kVisualSchema;
    e["version"] = kVisualSchemaVersion;
    e["ppq"] = 480;
    e["durationSeconds"] = duration;
    for (const char* k : {"tempoMap", "meters", "beats", "tracks"}) e[k] = Json::array();
    Json secs = Json::array();
    for (std::size_t i = 0; i < sectionStarts.size(); ++i) {
        Json s = Json::object();
        s["label"] = "s" + std::to_string(i);
        s["type"] = "verse";
        s["startTick"] = static_cast<std::int64_t>(i * 1920);
        s["startSeconds"] = sectionStarts[i];
        s["endSeconds"] = i + 1 < sectionStarts.size() ? sectionStarts[i + 1] : duration;
        secs.push(std::move(s));
    }
    e["sections"] = std::move(secs);
    return e;
}
}  // namespace

MG_TEST_MAIN(visual_feed_check) {
    // ---- frame clock and cue rules (exact integer arithmetic) ----
    CHECK(feedFrameStart(0, 44100, 30) == 0);
    CHECK(feedFrameStart(1, 44100, 30) == 1470);
    CHECK(feedFrameStart(7, 48000, 24) == 14000);
    CHECK(feedFrameStart(1, 44100, 7) == 6300);
    CHECK(feedFrameStart(3, 44100, 7) == 18900);
    CHECK(feedFrameStart(1, 8000, 3) == 2666);  // floor
    CHECK(feedFrameCount(44100, 44100, 30) == 30);
    CHECK(feedFrameCount(44101, 44100, 30) == 31);
    CHECK(feedFrameCount(1, 44100, 30) == 1);
    CHECK(feedFrameCount(2667, 8000, 3) == 2);  // start(1)=2666 < 2667 -> needs frame 1; start(2)=5333 >= 2667
    CHECK(feedCueSample(0.5, 44100, 100000) == 22050);
    CHECK(feedCueSample(1.0 / 88200.0, 44100, 100000) == 1);  // 0.5 rounds away from zero
    CHECK(feedCueSample(10.0, 44100, 1000) == 999);          // clamped
    CHECK(feedCueSample(-1.0, 44100, 1000) == 0);
    CHECK(feedCueFrame(1469, 44100, 30) == 0);
    CHECK(feedCueFrame(1470, 44100, 30) == 1);
    // Non-integer samples per frame: sample 2666 == start(1) at 8000 Hz / 3 fps belongs to frame 1, not frame 0.
    CHECK(feedCueFrame(2665, 8000, 3) == 0);
    CHECK(feedCueFrame(2666, 8000, 3) == 1);
    for (int rate : {44100, 8000, 48000}) {
        for (int fps : {7, 3, 30, 24, 240}) {
            for (std::size_t f = 0; f < 400; ++f) {  // first and last sample of every frame map back to that frame
                CHECK(feedCueFrame(feedFrameStart(f, rate, fps), rate, fps) == f);
                CHECK(feedCueFrame(feedFrameStart(f + 1, rate, fps) - 1, rate, fps) == f);
            }
        }
    }

    // ---- feed from a real package (MG-131 export unchanged) ----
    const fs::path root = fs::temp_directory_path() / ("mg_visual_feed_check_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    const Composition c = fixtureComposition();
    auto av = exportAudiovisual(c, pathToUtf8(root), "pkg");
    CHECK(av.ok());
    const fs::path pkg = root / "pkg";
    const Json manifest = readJson(pkg / "av_manifest.json");
    const Json events = readJson(pkg / "visual_events.json");
    CHECK(validateVisualEvents(events).ok());

    auto written = exportVisualFeed(pathToUtf8(pkg), 30);
    if (!written) std::fprintf(stderr, "%s\n", written.error().message.c_str());
    CHECK(written.ok());
    CHECK(fs::exists(pkg / kVisualFeedFile));
    const Json feed = readJson(pkg / kVisualFeedFile);
    auto sum = validateVisualFeed(feed);
    CHECK(sum.ok());
    CHECK(feed["schema"].asString() == kVisualFeedSchema);
    CHECK(feed["version"].asInt() == kVisualFeedVersion);
    const int rate = static_cast<int>(manifest["audio"]["sampleRate"].asInt());
    const std::size_t samples = static_cast<std::size_t>(manifest["audio"]["frames"].asInt());
    CHECK(sum.value().sampleRate == rate);
    CHECK(sum.value().samples == samples);
    CHECK(sum.value().fps == 30);
    CHECK(sum.value().frames == feedFrameCount(samples, rate, 30));
    CHECK(feedFrameStart(sum.value().frames - 1, rate, 30) < samples);
    CHECK(feedFrameStart(sum.value().frames, rate, 30) >= samples);
    CHECK(feed["audio"]["sha256"].asString() == manifest["files"]["preview.wav"].asString());
    CHECK(feed["events"]["sha256"].asString() == manifest["files"]["visual_events.json"].asString());
    CHECK(verifyVisualFeedFiles(feed, pathToUtf8(pkg)).ok());

    // Section cues equal the manifest alignment points (same sample rule as MG-131).
    CHECK(sum.value().sectionCues == c.sections.size());
    std::vector<std::int64_t> manifestSections;
    for (const auto& p : manifest["alignment"]["points"].asArray())
        if (p["kind"].asString() == "section_start") manifestSections.push_back(p["sample"].asInt());
    CHECK(manifestSections.size() == c.sections.size());
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Json& cue = feed["sectionCues"].asArray()[i];
        CHECK(cue["sample"].asInt() == manifestSections[i]);
        CHECK(cue["label"].asString() == c.sections[i].label);
        CHECK(cue["presetSlot"].asInt() == static_cast<std::int64_t>(i));
        const auto s = static_cast<std::size_t>(cue["sample"].asInt());
        const auto f = static_cast<std::size_t>(cue["frame"].asInt());
        CHECK(feedFrameStart(f, rate, 30) <= s && s < feedFrameStart(f + 1, rate, 30));
    }
    // Beat cues mirror the events beats.
    CHECK(sum.value().beatCues == events["beats"].size());
    for (std::size_t i = 0; i < events["beats"].size(); ++i) {
        const Json& b = events["beats"].asArray()[i];
        const Json& cue = feed["beatCues"].asArray()[i];
        CHECK(cue["tick"].asInt() == b["tick"].asInt());
        CHECK(cue["energy"].asDouble() == b["energy"].asDouble());
        CHECK(cue["downbeat"].asBool() == b["downbeat"].asBool());
        CHECK(cue["sample"].asInt() == static_cast<std::int64_t>(feedCueSample(b["seconds"].asDouble(), rate, samples)));
    }
    // Determinism: the same inputs give the same bytes.
    {
        FeedAudio fa;
        fa.sha256 = manifest["files"]["preview.wav"].asString();
        fa.sampleRate = rate;
        fa.channels = 2;
        fa.samples = samples;
        auto again = visualFeed(events, fa, manifest["files"]["visual_events.json"].asString(), 30);
        CHECK(again.ok());
        CHECK(again.value().dump(2) + "\n" == readText(pathToUtf8(pkg / kVisualFeedFile)).value());
    }

    // ---- negatives ----
    CHECK(!exportVisualFeed(pathToUtf8(pkg), 30).ok());  // exists
    CHECK(exportVisualFeed(pathToUtf8(pkg), 30).error().code == "feed.exists");
    {
        FeedAudio fa; fa.sha256 = "x"; fa.samples = 1000;
        CHECK(visualFeed(events, fa, "y", 0).error().code == "feed.bad_fps");
        CHECK(visualFeed(events, fa, "y", 241).error().code == "feed.bad_fps");
        fa.sampleRate = 7999;
        CHECK(visualFeed(events, fa, "y", 30).error().code == "feed.bad_audio");
        fa.sampleRate = 44100; fa.samples = 0;
        CHECK(visualFeed(events, fa, "y", 30).error().code == "feed.bad_audio");
        fa.samples = 100;  // shorter than one frame: exactly one frame
        auto one = visualFeed(minimalEvents(0.001, {0.0}), fa, "y", 30);
        CHECK(one.ok());
        CHECK(one.value()["frames"].asInt() == 1);
        CHECK(validateVisualFeed(one.value()).ok());
        Json bad = events;
        bad["version"] = 2;
        CHECK(!visualFeed(bad, fa, "y", 30).ok());
    }
    {
        Json f2 = feed;
        f2["version"] = 2;
        CHECK(validateVisualFeed(f2).error().code == "feed.unsupported_version");
        Json f3 = feed;
        f3["schema"] = "other";
        CHECK(!validateVisualFeed(f3).ok());
        Json f4 = feed;
        f4["sectionCues"].mutArray()[0]["frame"] = feed["sectionCues"].asArray()[0]["frame"].asInt() + 1;
        CHECK(validateVisualFeed(f4).error().code == "feed.cue_frame");
        Json f5 = feed;
        f5["frames"] = feed["frames"].asInt() + 1;
        CHECK(!validateVisualFeed(f5).ok());
    }
    {
        // Tampered audio is detected.
        auto bytes = midi::readFileBytes(pathToUtf8(pkg / "preview.wav")).value();
        bytes.back() ^= 0x01;
        CHECK(midi::writeFileAtomic(pathToUtf8(root / "pkg_copy.wav"), bytes).ok());
        fs::copy_file(root / "pkg_copy.wav", pkg / "preview.wav", fs::copy_options::overwrite_existing, ec);
        CHECK(verifyVisualFeedFiles(feed, pathToUtf8(pkg)).error().code == "feed.hash_mismatch");
    }
    CHECK(exportVisualFeed(pathToUtf8(root / "missing"), 30).error().code == "feed.package");

    // ---- WAV decoding ----
    {
        audio::Buffer b;
        b.sampleRate = 22050;
        b.channels = 2;
        b.samples = {0.0f, 0.5f, -0.5f, 0.25f, -1.0f, 0.999f};
        auto dec = decodeWav16(audio::encodeWav16(b));
        CHECK(dec.ok());
        CHECK(dec.value().sampleRate == 22050 && dec.value().channels == 2 && dec.value().samples.size() == 6);
        for (std::size_t i = 0; i < 6; ++i) CHECK(std::abs(dec.value().samples[i] - b.samples[i]) < 1.0f / 16384.0f);
        CHECK(!decodeWav16({1, 2, 3}).ok());
    }

    // ---- driver over the in-process stub ----
    {
        const Json evs = minimalEvents(2.0, {0.0, 0.5, 0.51, 1.5});  // cues 1 and 2 share frame 15 at 30 fps
        FeedAudio fa; fa.sha256 = "a"; fa.sampleRate = 44100; fa.channels = 2; fa.samples = 88200;
        const Json f = visualFeed(evs, fa, "b", 30).value();
        CHECK(f["frames"].asInt() == 60);
        std::vector<float> pcm(88200 * 2);
        for (std::size_t i = 0; i < 88200; ++i) pcm[i * 2] = float(i) / 88200.0f;

        g = StubState{};
        DriveOptions o;
        o.presets = {"A.milk", "B.milk", "C.milk"};
        std::vector<std::size_t> after;
        o.afterFrame = [&](std::size_t fr) { after.push_back(fr); return okStatus(); };
        auto rep = driveProjectM(stubApi(), f, pcm, o);
        CHECK(rep.ok());
        CHECK(rep.value().version == "4.1.8");
        CHECK(rep.value().framesRendered == 60 && g.renders == 60);
        CHECK(rep.value().samplesSubmitted == 88200);
        CHECK(g.created == 1 && g.destroyed == 1 && g.locked >= 1);
        CHECK(g.w == 640 && g.h == 360);
        CHECK(after.size() == 60 && after.front() == 0 && after.back() == 59);
        CHECK(g.pcmCounts.size() == 60);
        for (std::size_t fr = 0; fr < 60; ++fr) {
            CHECK(g.pcmCounts[fr] == feedFrameStart(fr + 1, 44100, 30) - feedFrameStart(fr, 44100, 30));
            CHECK(g.pcmFirst[fr] == pcm[feedFrameStart(fr, 44100, 30) * 2]);
        }
        // Section 0 at frame 0 (A), sections 1 and 2 in frame 15 -> only section 2 (C), section 3 at frame 45 (A).
        CHECK(rep.value().presetLoads.size() == 3);
        CHECK(g.presets.size() == 3);
        CHECK(g.presets[0] == std::make_pair(0, std::string("A.milk")));
        CHECK(g.presets[1] == std::make_pair(15, std::string("C.milk")));
        CHECK(g.presets[2] == std::make_pair(45, std::string("A.milk")));
        CHECK(rep.value().presetLoads[1].section == 2 && rep.value().presetLoads[1].frame == 15);

        // Frame limit, no presets.
        g = StubState{};
        DriveOptions lim;
        lim.maxFrames = 10;
        auto r2 = driveProjectM(stubApi(), f, pcm, lim);
        CHECK(r2.ok() && r2.value().framesRendered == 10 && g.renders == 10 && g.presets.empty() && g.destroyed == 1);
        lim.maxFrames = 1000;  // more than the feed has: stops at the feed
        g = StubState{};
        CHECK(driveProjectM(stubApi(), f, pcm, lim).value().framesRendered == 60);

        // afterFrame error aborts and still destroys.
        g = StubState{};
        DriveOptions ab;
        ab.afterFrame = [](std::size_t fr) { return fr == 3 ? Status::fail("test.abort", "stop") : okStatus(); };
        auto r3 = driveProjectM(stubApi(), f, pcm, ab);
        CHECK(!r3.ok() && r3.error().code == "test.abort" && g.renders == 4 && g.destroyed == 1);

        // Missing entry point: refused before any call.
        g = StubState{};
        ProjectMApi miss = stubApi();
        miss.renderFrame = nullptr;
        auto names = missingProjectMEntryPoints(miss);
        CHECK(names.size() == 1 && names[0] == "projectm_opengl_render_frame");
        CHECK(projectMEntryPointNames().size() == 9);
        auto r4 = driveProjectM(miss, f, pcm, {});
        CHECK(!r4.ok() && r4.error().code == "projectm.missing_entry_point" && g.created == 0);

        // Create failure, bad size, PCM length mismatch, invalid feed.
        g = StubState{};
        g.failCreate = true;
        CHECK(driveProjectM(stubApi(), f, pcm, {}).error().code == "projectm.create_failed");
        g = StubState{};
        DriveOptions bs;
        bs.width = 8;
        CHECK(driveProjectM(stubApi(), f, pcm, bs).error().code == "projectm.bad_size" && g.created == 0);
        std::vector<float> shortPcm(100);
        CHECK(driveProjectM(stubApi(), f, shortPcm, {}).error().code == "projectm.pcm_mismatch" && g.created == 0);
        Json badFeed = f;
        badFeed["version"] = 9;
        CHECK(!driveProjectM(stubApi(), badFeed, pcm, {}).ok() && g.created == 0);
    }

    fs::remove_all(root, ec);
    std::printf("visual_feed_check: OK\n");
    return 0;
}
