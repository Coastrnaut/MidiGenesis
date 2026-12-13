// MG-1387: loudness matching of an A/B pair (part of CTest cli.render.ab_loudness_match). Side A is a steady tone, side B
// a short loud tone followed by near silence: the average level of B lies far below its integrated loudness, so a gain
// taken from the average level would miss. Checked: within 0.5 LU when measured again, gain on the louder side only,
// matching off changes nothing, a silent side refused, both files written or none. Links only mg_core.
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/ab_loudness.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
namespace fs = std::filesystem;
using mg::audio::Buffer;

constexpr int kRate = 44100;

void addTone(Buffer& b, double seconds, double amplitude) {
    const auto frames = static_cast<std::size_t>(seconds * kRate);
    for (std::size_t i = 0; i < frames; ++i) {
        const auto s = static_cast<float>(amplitude * std::sin(6.283185307179586 * 1000.0 * double(i) / kRate));
        b.samples.push_back(s);
        b.samples.push_back(s);
    }
}
Buffer steady() {
    Buffer b;
    addTone(b, 6.0, 0.1);
    return b;
}
Buffer burst() {
    Buffer b;
    addTone(b, 1.5, 0.4);
    addTone(b, 6.0, 0.002);
    return b;
}
double averageLevelDb(const Buffer& b) {
    double sum = 0;
    for (float s : b.samples) sum += double(s) * double(s);
    return 10.0 * std::log10(sum / double(b.samples.size()));
}
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
std::size_t filesIn(const fs::path& dir) {
    std::size_t n = 0;
    for ([[maybe_unused]] const auto& e : fs::directory_iterator(dir)) ++n;
    return n;
}
mg::Composition song(int velocity) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 460;
        n.pitch = 60 + i;
        n.velocity = velocity;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
}  // namespace

MG_TEST_MAIN(render_ab_loudness_check) {
    using namespace mg::exporter;
    // Matching: B is louder and alone is turned down.
    Buffer a = steady(), b = burst();
    const Buffer a0 = a, b0 = b;
    auto r = matchAbLoudness(a, b, true);
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok() && r->matched);
    CHECK(r->a.lufsBefore && r->b.lufsBefore && *r->b.lufsBefore > *r->a.lufsBefore + 3.0);
    CHECK(r->a.gainDb == 0.0 && r->b.gainDb < -3.0);
    CHECK(a.samples == a0.samples && b.samples != b0.samples && b.samples.size() == b0.samples.size());
    const auto la = loudnessAsWritten(a), lb = loudnessAsWritten(b);  // measured again here, not read from the result
    CHECK(la && lb && std::abs(*la - *lb) <= kAbLoudnessToleranceLu);
    CHECK(r->differenceLu && std::abs(*r->differenceLu - std::abs(*la - *lb)) < 1e-9);
    // The gain is the one applied: one sample of the loud part, at the 0.0001 level.
    CHECK(std::abs(double(b.samples[2 * 11]) - double(b0.samples[2 * 11]) * std::pow(10.0, r->b.gainDb / 20.0)) < 1e-4);
    // Equal integrated loudness is not equal average level here: a gain from the average level would miss by this much.
    CHECK(std::abs(averageLevelDb(a) - averageLevelDb(b)) > 2.0);

    // The same pair the other way round, and an already equal pair.
    Buffer c = burst(), d = steady();
    auto swapped = matchAbLoudness(c, d, true);
    CHECK(swapped.ok() && swapped->a.gainDb < -3.0 && swapped->b.gainDb == 0.0 && d.samples == a0.samples);
    Buffer e = steady(), f = steady();
    auto equal = matchAbLoudness(e, f, true);
    CHECK(equal.ok() && equal->matched && equal->a.gainDb == 0.0 && equal->b.gainDb == 0.0 && e.samples == a0.samples);

    // Off: measured, unchanged.
    Buffer g = steady(), h = burst();
    auto off = matchAbLoudness(g, h, false);
    CHECK(off.ok() && !off->matched && off->a.gainDb == 0.0 && off->b.gainDb == 0.0);
    CHECK(g.samples == a0.samples && h.samples == b0.samples);
    CHECK(off->differenceLu && *off->differenceLu > 3.0);

    // A silent side: refused by name; without matching it is reported as not measurable.
    Buffer silent;
    silent.samples.assign(static_cast<std::size_t>(kRate) * 4, 0.0f);
    Buffer loud = steady();
    auto none = matchAbLoudness(loud, silent, true);
    CHECK(CODE(none, "audio.ab_loudness_unmeasurable") && none.error().message.find("side B") != std::string::npos);
    CHECK(loud.samples == a0.samples);
    auto noneOff = matchAbLoudness(silent, loud, false);
    CHECK(noneOff.ok() && !noneOff->a.lufsBefore && !noneOff->differenceLu);

    // Files: without matching they equal a plain render; with it only the louder one differs.
    const mgtest::ScopedTempDir temp("mg-ab-");
    CHECK(temp.ok());
    const auto at = [&](const char* name) { return mg::pathToUtf8(temp.path() / name); };
    const auto quietSong = song(40), loudSong = song(120);
    CHECK(renderWav(quietSong, at("plain-a.wav")).ok() && renderWav(loudSong, at("plain-b.wav")).ok());
    CHECK(renderAbPair(quietSong, loudSong, at("a.wav"), at("b.wav"), false).ok());
    CHECK(readAll(temp.path() / "a.wav") == readAll(temp.path() / "plain-a.wav"));
    CHECK(readAll(temp.path() / "b.wav") == readAll(temp.path() / "plain-b.wav"));
    auto files = renderAbPair(quietSong, loudSong, at("a.wav"), at("b.wav"), true);  // replaces both
    CHECK(files.ok() && files->matched && files->a.gainDb == 0.0 && files->b.gainDb < 0.0);
    CHECK(readAll(temp.path() / "a.wav") == readAll(temp.path() / "plain-a.wav"));
    CHECK(readAll(temp.path() / "b.wav") != readAll(temp.path() / "plain-b.wav"));
    CHECK(filesIn(temp.path()) == 4);  // no working file is left

    // Nothing is written when a side is refused or the second file cannot be written; an earlier file stays.
    mg::Composition empty;
    CHECK(CODE(renderAbPair(empty, loudSong, at("x.wav"), at("y.wav"), true), "audio.ab_loudness_unmeasurable"));
    CHECK(filesIn(temp.path()) == 4);
    const std::string before = readAll(temp.path() / "a.wav");
    CHECK(!renderAbPair(loudSong, quietSong, at("a.wav"), at("missing/folder/b.wav"), false).ok());
    CHECK(readAll(temp.path() / "a.wav") == before && filesIn(temp.path()) == 4);

    // One file under two names: refused before rendering (an empty song would otherwise be refused as not measurable).
    CHECK(CODE(renderAbPair(empty, empty, at("new.wav"), at("new.wav"), true), "audio.ab_same_file"));
    CHECK(CODE(renderAbPair(empty, empty, at("new.wav"), at("./new.wav"), true), "audio.ab_same_file"));
    CHECK(CODE(renderAbPair(empty, empty, at("a.wav"), at("./a.wav"), true), "audio.ab_same_file"));
    CHECK(readAll(temp.path() / "a.wav") == before && filesIn(temp.path()) == 4);
    // Names that differ in letter case only, also outside ASCII: one file or two, as the file system says.
    const std::string upper = at("\xC3\x84.wav"), lower = at("\xC3\xA4.wav");
    const auto letterCase = renderAbPair(quietSong, loudSong, upper, lower, false);
    if (letterCase.ok()) CHECK(readAll(mg::pathFromUtf8(upper)) != readAll(mg::pathFromUtf8(lower)));
    else CHECK(CODE(letterCase, "audio.ab_same_file") && filesIn(temp.path()) == 4);
    std::error_code ec;
    fs::remove(mg::pathFromUtf8(upper), ec);
    fs::remove(mg::pathFromUtf8(lower), ec);
    // A second name of the same file, and a link. Where the system allows neither, there is nothing to check.
    fs::create_hard_link(temp.path() / "a.wav", temp.path() / "hard.wav", ec);
    if (!ec) {
        CHECK(CODE(renderAbPair(quietSong, loudSong, at("a.wav"), at("hard.wav"), false), "audio.ab_same_file"));
        fs::remove(temp.path() / "hard.wav", ec);
    }
    fs::create_symlink(temp.path() / "plain-a.wav", temp.path() / "link.wav", ec);
    if (!ec) {
        CHECK(CODE(renderAbPair(quietSong, loudSong, at("plain-a.wav"), at("link.wav"), false), "audio.ab_same_file"));
        CHECK(CODE(renderAbPair(quietSong, loudSong, at("a.wav"), at("link.wav"), false), "audio.ab_target"));
        fs::remove(temp.path() / "link.wav", ec);
    }
    CHECK(readAll(temp.path() / "a.wav") == before && filesIn(temp.path()) == 4);

    // A folder is never moved away, and a taken working name is never overwritten.
    const std::string earlierB = readAll(temp.path() / "b.wav");
    fs::create_directory(temp.path() / "folder");
    std::ofstream(temp.path() / "folder" / "keep.txt") << "keep";
    CHECK(CODE(renderAbPair(quietSong, loudSong, at("folder"), at("b.wav"), false), "audio.ab_target"));
    CHECK(CODE(renderAbPair(quietSong, loudSong, at("a.wav"), at("folder"), false), "audio.ab_target"));
    CHECK(readAll(temp.path() / "folder" / "keep.txt") == "keep" && filesIn(temp.path()) == 5);
    for (const char* working : {"x.wav.OLD-part", "x.wav.old-part.", "x.wav.new-part . "})
        CHECK(CODE(renderAbPair(quietSong, loudSong, at("x.wav"), at(working), false), "audio.ab_target"));
    for (const char* taken : {"b.wav.old-part", "b.wav.new-part"}) {
        std::ofstream(temp.path() / taken) << "only copy";
        const auto refused = renderAbPair(quietSong, loudSong, at("a.wav"), at("b.wav"), false);
        CHECK(CODE(refused, "audio.ab_leftover") && refused.error().message.find(taken) != std::string::npos);
        CHECK(readAll(temp.path() / taken) == "only copy");
        fs::remove(temp.path() / taken);
    }
    CHECK(readAll(temp.path() / "a.wav") == before && readAll(temp.path() / "b.wav") == earlierB && filesIn(temp.path()) == 5);

    // The second file cannot be put in place after the first one is: the first earlier file comes back.
    const auto blockSecond = [&] { fs::create_directory(temp.path() / "late.wav"); };
    const auto late = renderAbPair(loudSong, quietSong, at("a.wav"), at("late.wav"), false, blockSecond);
    CHECK(CODE(late, "audio.ab_target") && late.error().message.find("nothing was changed") != std::string::npos);
    CHECK(readAll(temp.path() / "a.wav") == before);
    const auto lateNew = renderAbPair(loudSong, quietSong, at("first.wav"), at("second.wav"), false,
                                      [&] { fs::create_directory(temp.path() / "second.wav"); });
    CHECK(!lateNew.ok() && !fs::exists(temp.path() / "first.wav"));  // no earlier file: the new one is taken away
    fs::remove(temp.path() / "late.wav");
    fs::remove(temp.path() / "second.wav");
    CHECK(filesIn(temp.path()) == 5);

    // It cannot come back either (a folder took its place): the message says where the earlier file is, and it is there.
    const auto stuck = renderAbPair(loudSong, quietSong, at("a.wav"), at("late.wav"), false, [&] {
        fs::remove(temp.path() / "a.wav");
        fs::create_directory(temp.path() / "a.wav");
        std::ofstream(temp.path() / "a.wav" / "other.txt") << "other";
        fs::create_directory(temp.path() / "late.wav");
    });
    CHECK(!stuck.ok() && stuck.error().message.find("is now " + at("a.wav.old-part")) != std::string::npos);
    CHECK(stuck.error().message.find("nothing was changed") == std::string::npos);
    CHECK(readAll(temp.path() / "a.wav.old-part") == before);
    std::printf("render_ab_loudness_check: OK\n");
    return 0;
}
