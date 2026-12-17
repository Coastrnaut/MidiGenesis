// MG-3671: the factory's extra checks on planted inputs. Cases: bend (late reset, left bent, on purpose, none),
// unisons (a bass delayed by late= against the written grid), answers (marked and unmarked pattern names).
#include "mg_test_main.h"

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/factory_extra.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
namespace fx = mg::analysis::factory;

#define FX_CHECK(x) do { if (!(x)) { std::printf("factory_extra_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

midi::RawEvent ev(long long tick, std::uint8_t status, std::vector<std::uint8_t> data, std::uint8_t meta = 0) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = status;
    e.metaType = meta;
    e.data = std::move(data);
    return e;
}
midi::RawEvent bend(long long tick, int semis4096) {
    const int v = semis4096 + 8192;
    return ev(tick, 0xE0, {static_cast<std::uint8_t>(v & 127), static_cast<std::uint8_t>(v >> 7)});
}
std::vector<std::uint8_t> smf(std::vector<midi::RawEvent> events) {
    midi::SmfFile f;
    midi::RawTrack t;
    t.events.push_back(ev(0, 0xFF, std::vector<std::uint8_t>{'L', 'e', 'a', 'd'}, 3));
    for (auto& e : events) t.events.push_back(std::move(e));
    f.tracks.push_back(t);
    return midi::writeSmf(f);
}

int bends() {
    auto check = [](std::vector<midi::RawEvent> events) { return fx::bendResetOf(smf(std::move(events))); };
    // none
    auto none = check({ev(0, 0x90, {60, 100}), ev(100, 0x80, {60, 0})});
    FX_CHECK(none.ok() && !none.value().holds() && none.value().notes == 1 && none.value().bends == 0);
    // late reset: bend set 30 ticks before the note, reset 20 ticks after its start
    auto late = check({bend(0, 4096), ev(30, 0x90, {60, 100}), bend(50, 0), ev(200, 0x80, {60, 0})});
    FX_CHECK(late.ok() && late.value().lateReset == 1 && late.value().holds());
    FX_CHECK(late.value().examples.size() == 1 && late.value().examples[0].kind == "late_reset" && late.value().examples[0].track == "Lead" &&
             late.value().examples[0].setBefore == 30 && late.value().examples[0].resetAfter == 20 && late.value().examples[0].semitones == 1.0);
    // reset before the note: clean
    auto early = check({bend(0, 4096), bend(20, 0), ev(30, 0x90, {60, 100}), ev(200, 0x80, {60, 0})});
    FX_CHECK(early.ok() && !early.value().holds() && early.value().onPurpose == 0);
    // left bent: no later reset
    auto left = check({bend(0, -2048), ev(100, 0x90, {60, 100}), ev(300, 0x80, {60, 0})});
    FX_CHECK(left.ok() && left.value().leftBent == 1 && left.value().holds() && left.value().examples[0].resetAfter == -1);
    // left bent: reset far later, bend set long before
    auto far = check({bend(0, 2048), ev(100, 0x90, {60, 100}), bend(400, 0), ev(500, 0x80, {60, 0})});
    FX_CHECK(far.ok() && far.value().leftBent == 1);
    // on purpose: a gesture moving on (next bend not a reset)
    auto gesture = check({bend(0, 2048), ev(30, 0x90, {60, 100}), bend(60, 4096), bend(200, 0), ev(220, 0x80, {60, 0})});
    FX_CHECK(gesture.ok() && gesture.value().onPurpose == 1 && !gesture.value().holds());
    const Json j = fx::bendJson(late.value());
    FX_CHECK(j["verdict"].asString() == "hold" && j["late_reset"].asInt() == 1 && j["examples"].size() == 1);
    FX_CHECK(!fx::bendResetOf({1, 2, 3}).ok() && fx::bendResetOf({1, 2, 3}).error().code == "factory.midi.unreadable");
    return 0;
}

std::string unisonChart(int late) {
    return "SONG \"Unison test\"\nTEMPO 120\nMETRE 4/4\nSWING 50\n\n"
           "PAT k KIT\nkick  x... .... x... ....\n\n"
           "PAT b BASS late=" + std::to_string(late) + "\nG x... .... x... .... : A1 A1\n\n"
           "PAT b2 BASS\nG .x.. .... .... .... : C2\n\n"
           "SECTION \"A\" bars=2\n1-2 k, b\n\nSECTION \"B\" bars=1\n1 k, b2\n\nEND OF SONG\n";
}

Result<fx::Unisons> unisons(int late) {
    const std::string text = unisonChart(late);
    auto d = chart::compileChart(text, chart::Dialect::Funk, {});
    chart::ExpandOptions g;
    g.writtenGrid = true;
    auto w = chart::compileChart(text, chart::Dialect::Funk, g);
    if (!d.ok()) return d.error();
    if (!w.ok()) return w.error();
    return fx::unisonsOf(d.value().song, w.value().song);
}

int unisonCase() {
    auto u0 = unisons(0);
    auto u30 = unisons(30);
    FX_CHECK(u0.ok() && u30.ok());
    // Section A: two meetings (steps 1 and 9 of bar 1); section B: none (the bass plays step 2).
    FX_CHECK(u0.value().expected == 2 && u0.value().rows.size() == 2 && !u0.value().pairedByNearest);
    FX_CHECK(u0.value().rows[0].section == "A" && u0.value().rows[0].at == "1:1" && u0.value().rows[1].at == "1:9" && u0.value().rows[0].lane == "BASS");
    // late=30 delays the bass by 30% of a sixteenth (36 ticks = 37.5 ms at 120 bpm); the same seed keeps the looseness.
    for (std::size_t i = 0; i < 2; ++i)
        FX_CHECK(std::fabs(u30.value().rows[i].offsetMs - u0.value().rows[i].offsetMs - 37.5) < 1.0);
    FX_CHECK(u30.value().matched == 0 && u30.value().rows[0].matched == false);
    const Json j = fx::unisonsJson(u30.value());
    FX_CHECK(j["summary"].asString() == "matched 0 of 2 expected" && j["rows"].size() == 2);
    return 0;
}

int answers() {
    const std::string text = "SONG \"Answers\"\nTEMPO 100\nMETRE 4/4\n\n"
                             "PAT callA GTL\nG x... .... .... .... : E3\n\n"
                             "PAT horn_answer TPT\nG .... x... .... .... : C5\n\n"
                             "PAT bassAns BASS\nG x... .... .... .... : A1\n\n"
                             "PAT plain CLAV\nG x... .... .... .... : A3\n\n"
                             "PAT dance GTR\nG x... .... .... .... : E4\n\n"
                             "PAT echoKit KIT\nkick  x... .... .... ....\n\n"
                             "SECTION \"Intro\" bars=2\n1-2 plain\n\n"
                             "SECTION \"Call\" bars=4\n1-2 callA\n3-4 horn_answer, bassAns, dance, echoKit\n\nEND OF SONG\n";
    const auto doc = chart::readChart(text, chart::Dialect::Funk);
    const auto rows = fx::answersOf(doc);
    FX_CHECK(rows.size() == 3);
    FX_CHECK(rows[0].startBar == 3 && rows[0].endBar == 4 && rows[0].source.rfind("line ", 0) == 0 && rows[0].source.find("callA") != std::string::npos);
    FX_CHECK(rows[1].startBar == 5 && rows[1].endBar == 6);
    const Json j = fx::answersJson(rows);
    FX_CHECK(j["code"].asString() == "factory.answers" && j["rows"].size() == 3);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_extra_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "bend") failed = bends();
    if (wanted == "unisons") failed = unisonCase();
    if (wanted == "answers") failed = answers();
    if (failed == 0) std::printf("factory_extra_check %s: OK\n", wanted.c_str());
    return failed;
}
