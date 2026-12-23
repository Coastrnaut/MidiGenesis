// MG-2072 (AC-4) engines.drum_feel: each drum gets its own shift and loudness by its place in the bar, the same in every bar, from
// the seed. The planted part that moves all drums alike must be rejected. No Groove MIDI data is in the feel. Made-up notes; offline.
//   drum_feel_check SOURCE_ROOT
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/generators/drum_feel.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

#define DF_CHECK(x) do { if (!(x)) { std::printf("drum_feel_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kKick = 36, kSnare = 38, kHat = 42, kRide = 51;
constexpr int kBars = 4;

Note hit(int pitch, Tick start) {
    Note n;
    n.pitch = pitch;
    n.start = start;
    n.duration = 120;
    n.velocity = 90;
    return n;
}

// Four bars of 4/4: bass drum, snare and hi-hat on every beat, and hi-hats on the half beats.
std::vector<Note> part() {
    std::vector<Note> notes;
    for (int beat = 0; beat < 4 * kBars; ++beat) {
        for (int pitch : {kKick, kSnare, kHat}) notes.push_back(hit(pitch, beat * 480));
        notes.push_back(hit(kHat, beat * 480 + 240));
    }
    return notes;
}

// The criterion: on beat 2 the three drums have three different shifts.
bool eachDrumHasItsOwnShift(const std::vector<Note>& before, const std::vector<Note>& after) {
    std::vector<Tick> shifts;
    for (int pitch : {kKick, kSnare, kHat})
        for (std::size_t i = 0; i < before.size(); ++i)
            if (before[i].pitch == pitch && before[i].start == 480) shifts.push_back(after[i].start - before[i].start);
    return shifts.size() == 3 && shifts[0] != shifts[1] && shifts[0] != shifts[2] && shifts[1] != shifts[2];
}

std::vector<Note> notesOf(const Composition& song, const std::string& track) {
    for (const auto& t : song.tracks)
        if (t.name == track) return t.notes;
    return {};
}

// The table of the contract (convention, not measured): percent of the largest shift, and MIDI velocity.
struct DrumRow { int pitch; double lean, spread, velocitySpread; };
struct PlaceRow { Tick at; double share, velocity; };

// Every drum and every place has its own values. Over many seeds the shifts and velocities fill the whole range of the table and no
// more; with another row of the table the range would be another one.
int checkOwnValues() {
    const TimeMap fine(9600);  // fine ticks, so that rounding does not hide a difference
    const double largest = static_cast<double>(gen::drumFeelMaxShift(fine));
    DF_CHECK(largest == 480);
    const std::vector<DrumRow> drums{{36, 0, 30, 5}, {38, 25, 25, 6}, {42, -10, 40, 10}, {49, 0, 35, 8}, {45, 10, 35, 7}, {56, 0, 40, 8}};
    const std::vector<PlaceRow> places{{0, 0.25, 4}, {9600, 0.6, 1}, {4800, 1.0, -3}, {2400, 1.0, -6}};
    for (const DrumRow& drum : drums)
        for (const PlaceRow& place : places) {
            const Tick bar = fine.ticksPerBar(0);  // the second bar, so that the start of the song is not in the way
            Tick earliest = 480, latest = -480;
            int softest = 127, loudest = 0;
            for (std::uint64_t seed = 1; seed <= 2000; ++seed) {
                const Note felt = gen::applyDrumFeel({hit(drum.pitch, bar + place.at)}, fine, true, 100, seed)[0];
                earliest = std::min(earliest, felt.start - bar - place.at);
                latest = std::max(latest, felt.start - bar - place.at);
                softest = std::min(softest, felt.velocity);
                loudest = std::max(loudest, felt.velocity);
            }
            const double unit = largest * place.share / 100;
            const double wantEarliest = place.at == 0 ? 0 : (drum.lean - drum.spread) * unit;  // not before the bar line
            DF_CHECK(std::abs(static_cast<double>(earliest) - wantEarliest) <= 6);
            DF_CHECK(std::abs(static_cast<double>(latest) - (drum.lean + drum.spread) * unit) <= 6);
            DF_CHECK(std::abs(softest - (90 + place.velocity - drum.velocitySpread)) <= 1);
            DF_CHECK(std::abs(loudest - (90 + place.velocity + drum.velocitySpread)) <= 1);
        }
    return 0;
}

int checkProportion() {
    const TimeMap fine(9600);
    const Tick start = 4 * 9600 + 4800;
    bool moved = false;
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        const Note full = gen::applyDrumFeel({hit(kHat, start)}, fine, true, 100, seed)[0];
        for (const int percent : {1, 25, 50, 80}) {
            const Note less = gen::applyDrumFeel({hit(kHat, start)}, fine, true, percent, seed)[0];
            DF_CHECK(std::abs(static_cast<double>(less.start - start) - static_cast<double>(full.start - start) * percent / 100) <= 1);
            DF_CHECK(std::abs((less.velocity - 90) - (full.velocity - 90) * percent / 100.0) <= 1);
            moved = moved || less.start != start;
        }
    }
    DF_CHECK(moved);
    return 0;
}

// The last hit of a bar stays in it and does not ring into the next one, the first does not come before it, and loud and soft hits
// stay within 1 to 127.
int checkEndOfBar() {
    const TimeMap time;
    for (std::uint64_t seed = 1; seed <= 100; ++seed) {
        std::vector<Note> notes{hit(kSnare, 0), hit(kSnare, 1919), hit(kSnare, 1920), hit(kHat, 1915), hit(kKick, 3835)};
        notes[1].duration = 1;
        notes[3].duration = notes[4].duration = 5;
        notes[0].velocity = 127;
        notes[3].velocity = 1;
        const auto felt = gen::applyDrumFeel(notes, time, true, 100, seed);
        for (std::size_t i = 0; i < notes.size(); ++i) {
            const int bar = time.tickToBar(notes[i].start).bar;
            DF_CHECK(felt[i].start >= time.barToTick(bar) && felt[i].end() <= time.barToTick(bar + 1));
            DF_CHECK(felt[i].velocity >= 1 && felt[i].velocity <= 127 && felt[i].duration >= 1);
        }
    }
    return 0;
}

// 3/4, then 4/4, then 6/8: the places are those of the bar that the hit is in.
int checkChangingMetre() {
    TimeMap time;
    time.setMeter(0, 3, 4);
    time.setMeter(1, 4, 4);
    time.setMeter(2, 6, 8);
    DF_CHECK(gen::barPlaceOf(960, time) == gen::BarPlace::Beat);
    DF_CHECK(gen::barPlaceOf(1440, time) == gen::BarPlace::FirstBeat);  // beat 4 in 4/4, beat 1 of bar 2 here
    DF_CHECK(gen::barPlaceOf(1440 + 1440, time) == gen::BarPlace::Beat);
    DF_CHECK(gen::barPlaceOf(1440 + 1920, time) == gen::BarPlace::FirstBeat);
    DF_CHECK(gen::barPlaceOf(1440 + 1920 + 240, time) == gen::BarPlace::Beat);  // the eighth is the beat of 6/8
    DF_CHECK(gen::barPlaceOf(1440 + 1920 + 120, time) == gen::BarPlace::HalfBeat);
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        // The same place, beat 2, in three bars of three metres: 480 ticks after the bar line in the first two.
        const auto felt = gen::applyDrumFeel({hit(kSnare, 480), hit(kSnare, 1440 + 480)}, time, true, 100, seed);
        DF_CHECK(felt[1].start - felt[0].start == 1440 && felt[0].velocity == felt[1].velocity);
    }
    return 0;
}

// Hits of one drum that are closer together than the largest shift, some of them locked: what did not touch does not touch.
int checkCloseHits() {
    const TimeMap time;
    std::mt19937 rng(2072);
    const auto touch = [](const Note& a, const Note& b) { return a.start < b.end() && b.start < a.end(); };
    for (int round = 0; round < 2000; ++round) {
        std::vector<Note> notes;
        Tick at = static_cast<Tick>(rng() % 400);
        for (int k = 0; k < 12; ++k) {
            Note n = hit(kHat, at);
            n.duration = 1 + static_cast<Tick>(rng() % 12);
            n.locked = rng() % 4 == 0;
            notes.push_back(n);
            at += n.duration + static_cast<Tick>(rng() % 20);
        }
        const auto felt = gen::applyDrumFeel(notes, time, true, 100, rng());
        for (std::size_t i = 0; i < notes.size(); ++i) {
            DF_CHECK(!notes[i].locked || felt[i] == notes[i]);
            DF_CHECK(felt[i].duration >= 1);
            for (std::size_t k = i + 1; k < notes.size(); ++k) DF_CHECK(!touch(felt[i], felt[k]));
        }
    }
    return 0;
}

// What makes a drum feel source more than a few values set by hand: a header it does not need, a file it reads, a data set it
// names, or more numbers in lists than the table by hand has. Empty when there is nothing of the kind.
std::string foreignDataIn(const std::string& source) {
    const std::vector<std::string> allowed{"<algorithm>", "<cmath>", "<cstdint>", "<map>", "<string>", "<vector>",
                                           "\"midigenesis/core/random.h\"", "\"midigenesis/core/score.h\"", "\"midigenesis/core/time.h\"",
                                           "\"midigenesis/generators/drum_feel.h\""};
    const std::string word = "#include ";
    for (std::size_t at = source.find(word); at != std::string::npos; at = source.find(word, at + 1)) {
        std::string header = source.substr(at + word.size(), source.find('\n', at) - at - word.size());
        while (!header.empty() && (header.back() == '\r' || header.back() == ' ')) header.pop_back();
        if (std::find(allowed.begin(), allowed.end(), header) == allowed.end()) return "header " + header;
    }
    std::string lower = source;
    for (char& c : lower)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    for (const char* name : {"groove", "gmd", "data set", "dataset", "resources/", "fstream", "fopen", "#embed"})
        if (lower.find(name) != std::string::npos) return std::string("word ") + name;
    // The table by hand: six drums with three values and four places with two.
    const std::size_t byHand = 6 * 3 + 4 * 2;
    std::size_t numbers = 0;
    for (std::size_t open = source.find('{'); open != std::string::npos; open = source.find('{', open + 1)) {
        const std::size_t end = source.find_first_not_of("0123456789.,+- \t\r\n", open + 1);
        if (end == std::string::npos || source[end] != '}' || end == open + 1) continue;  // no list of plain numbers
        numbers += 1 + static_cast<std::size_t>(std::count(source.begin() + static_cast<std::ptrdiff_t>(open),
                                                           source.begin() + static_cast<std::ptrdiff_t>(end), ','));
    }
    if (numbers > byHand) return std::to_string(numbers) + " numbers in lists";
    return "";
}

std::string textOf(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

// No Groove MIDI data is copied or shipped in the feel: its two files hold only the values set by hand, which checkOwnValues pins one
// by one, and say so. This reads the text of the files; it cannot tell where a person took a single number from.
int checkNoGrooveData(const std::string& root) {
    const std::string code = textOf(root + "/src/generators/textures/drum_feel.cpp");
    const std::string header = textOf(root + "/include/midigenesis/generators/drum_feel.h");
    DF_CHECK(code.find("applyDrumFeel(") != std::string::npos && header.find("applyDrumFeel(") != std::string::npos);
    for (const std::string& text : {code, header}) {
        const std::string found = foreignDataIn(text);
        if (!found.empty()) std::printf("drum_feel_check: found %s\n", found.c_str());
        DF_CHECK(found.empty());
    }
    DF_CHECK(std::string(gen::kDrumFeelValuesLabel) == "convention, not measured");

    // Planted: each way to bring the data in must be found.
    DF_CHECK(foreignDataIn(code + "#include <fstream>\n") == "header <fstream>");
    DF_CHECK(foreignDataIn(code + "const char* kFrom = \"analysis/statistics/Groove-drum-reference-v1.json\";\n") == "word groove");
    DF_CHECK(foreignDataIn(code + "const double kShifts[] = {1.5, -2.25};\n") == "28 numbers in lists");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(drum_feel_check, int argc, char** argv) {
    DF_CHECK(argc == 2);
    if (checkNoGrooveData(argv[1])) return 1;
    if (checkOwnValues() || checkProportion() || checkEndOfBar() || checkChangingMetre() || checkCloseHits()) return 1;
    const TimeMap time;  // 4/4, 480 ticks per quarter
    const Tick largest = gen::drumFeelMaxShift(time);
    DF_CHECK(largest == 24);
    const auto plain = part();
    DF_CHECK(gen::applyDrumFeel(plain, time, true, 0, 1) == plain);

    int seedsWithThreeShifts = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto felt = gen::applyDrumFeel(plain, time, true, 100, seed);
        DF_CHECK(felt == gen::applyDrumFeel(plain, time, true, 100, seed));
        DF_CHECK(felt.size() == plain.size());
        if (eachDrumHasItsOwnShift(plain, felt)) ++seedsWithThreeShifts;
        for (std::size_t i = 0; i < plain.size(); ++i) {
            DF_CHECK(felt[i].pitch == plain[i].pitch && felt[i].velocity >= 1 && felt[i].velocity <= 127 && felt[i].duration >= 1);
            DF_CHECK(std::llabs(felt[i].start - plain[i].start) <= largest);
            DF_CHECK(time.tickToBar(felt[i].start).bar == time.tickToBar(plain[i].start).bar);
            // The same drum at the same place has the same feel one bar later.
            for (std::size_t k = i + 1; k < plain.size(); ++k)
                if (plain[k].pitch == plain[i].pitch && plain[k].start == plain[i].start + 4 * 480)
                    DF_CHECK(felt[k].start - felt[i].start == 4 * 480 && felt[k].velocity == felt[i].velocity);
        }
    }
    // Two drums may by chance land on the same tick; most seeds must tell all three apart.
    DF_CHECK(seedsWithThreeShifts > 10);
    DF_CHECK(gen::applyDrumFeel(plain, time, true, 100, 1) != gen::applyDrumFeel(plain, time, true, 100, 2));

    // Planted: one shift for all drums is what a groove does, and it must not pass as this feature.
    auto alike = plain;
    for (auto& n : alike) n.start += 10;
    DF_CHECK(!eachDrumHasItsOwnShift(plain, alike));

    // One more drum does not change the others.
    auto withRide = plain;
    for (int beat = 0; beat < 4 * kBars; ++beat) withRide.push_back(hit(kRide, beat * 480));
    const auto a = gen::applyDrumFeel(plain, time, true, 100, 7), b = gen::applyDrumFeel(withRide, time, true, 100, 7);
    for (std::size_t i = 0; i < plain.size(); ++i) DF_CHECK(a[i] == b[i]);

    // A locked hit stays, and its neighbours of the same drum do not run into it.
    std::vector<Note> tight;
    for (int k = 0; k < 16; ++k) tight.push_back(hit(kHat, k * 120));
    tight[5].locked = true;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto felt = gen::applyDrumFeel(tight, time, true, 100, seed);
        DF_CHECK(felt[5] == tight[5]);
        for (std::size_t k = 1; k < felt.size(); ++k) DF_CHECK(felt[k].start >= felt[k - 1].end());
    }
    // On a track that is not on the drum channel every note is "other".
    DF_CHECK(gen::drumVoiceOf(kKick, true) == gen::DrumVoice::Kick && gen::drumVoiceOf(kKick, false) == gen::DrumVoice::Other);

    // A compiled song: only the drums change, and the setting is stored only when it is used.
    const auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n");
    DF_CHECK(parsed.ok());
    mgl::CompileOptions options;
    const auto straight = mgl::compile(*parsed.document, options);
    options.drumFeelPercent = 60;
    const auto felt = mgl::compile(*parsed.document, options);
    DF_CHECK(straight.ok() && felt.ok());
    DF_CHECK(!notesOf(*straight.composition, "DRUMS").empty());
    DF_CHECK(notesOf(*straight.composition, "DRUMS") != notesOf(*felt.composition, "DRUMS"));
    DF_CHECK(notesOf(*straight.composition, "DRUMS").size() == notesOf(*felt.composition, "DRUMS").size());
    DF_CHECK(notesOf(*straight.composition, "BASS") == notesOf(*felt.composition, "BASS"));
    DF_CHECK(straight.composition->metadata.count("mgl.drum_feel") == 0 && felt.composition->metadata.at("mgl.drum_feel") == "60");
    std::printf("drum_feel_check: OK\n");
    return 0;
}
