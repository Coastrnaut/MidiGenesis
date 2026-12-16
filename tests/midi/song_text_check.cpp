// MG-3545: song texts. The two MIDI files beside the texts were written by `build_song.py`, the program that made the format, from the
// same invented texts. Argument: the folder tests/midi/song_text.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/composer/song_text.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/opened_song.h"

using namespace mg;

#define ST_CHECK(x) do { if (!(x)) { std::printf("song_text_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string textOf(const std::string& path) {
    const auto bytes = midi::readFileBytes(path);
    return bytes.ok() ? std::string(bytes.value().begin(), bytes.value().end()) : std::string();
}

using NoteRow = std::tuple<Tick, int, Tick, int>;      // start, pitch, length, velocity
using ControlRow = std::tuple<Tick, int, int, int>;    // tick, kind, number, value

std::vector<NoteRow> notesOf(const Track& t) {
    std::vector<NoteRow> rows;
    for (const auto& n : t.notes) rows.push_back({n.start, n.pitch, n.duration, n.velocity});
    std::sort(rows.begin(), rows.end());
    return rows;
}

// The app writes volume and place of each track at the start of the song; the file has them only in its settings.
std::vector<ControlRow> movesOf(const Track& t) {
    std::vector<ControlRow> rows;
    for (const auto& c : t.controls) {
        if (c.type == ControlType::ProgramChange) continue;
        if (c.type == ControlType::ControlChange && c.tick == 0 && (c.a == 7 || c.a == 10)) continue;
        rows.push_back({c.tick, static_cast<int>(c.type), c.a, c.b});
    }
    std::sort(rows.begin(), rows.end());
    return rows;
}

const Track* named(const Composition& song, const std::string& name) {
    for (const auto& t : song.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::vector<std::pair<Tick, std::uint32_t>> temposOf(const Composition& song) {
    std::vector<std::pair<Tick, std::uint32_t>> rows;
    for (const auto& t : song.timeMap.tempos()) rows.push_back({t.tick, t.microsPerQuarter});
    return rows;
}

std::vector<std::tuple<int, int, int>> metresOf(const Composition& song) {
    std::vector<std::tuple<int, int, int>> rows;
    for (const auto& m : song.timeMap.meters()) rows.push_back({m.bar, m.numerator, m.denominator});
    return rows;
}

using BendRow = std::pair<Tick, int>;  // tick, value; 4096 is a half step

std::vector<BendRow> bendsOf(const Track& t) {
    std::vector<BendRow> rows;
    for (const auto& c : t.controls)
        if (c.type == ControlType::PitchBend) rows.push_back({c.tick, c.b});
    std::sort(rows.begin(), rows.end());
    return rows;
}

// The first difference between the song and the file; "" when there is none.
std::string difference(const Composition& song, const Composition& file) {
    for (const auto& t : file.tracks)
        if (!t.notes.empty() && !named(song, t.name)) return "track " + t.name + " is missing";
    for (const auto& t : song.tracks) {
        const Track* other = named(file, t.name);
        if (!other && !t.notes.empty()) return "track " + t.name + " is new";
        if (!other) continue;
        if (notesOf(t) != notesOf(*other)) return "notes of " + t.name;
        if (movesOf(t) != movesOf(*other)) return "controllers and bends of " + t.name;
    }
    if (temposOf(song) != temposOf(file)) return "tempo";
    if (metresOf(song) != metresOf(file)) return "metre";
    if (song.sections.size() != file.sections.size()) return "number of sections";
    for (std::size_t i = 0; i < song.sections.size(); ++i)
        if (song.sections[i].startBar != file.sections[i].startBar || song.sections[i].label != file.sections[i].label) return "section " + song.sections[i].label;
    return {};
}

int sameAsTheFile(const std::string& folder, const std::string& name) {
    const auto text = songtext::readFile(folder + "/" + name + ".txt");
    if (!text.ok()) std::printf("%s\n", text.error().message.c_str());
    ST_CHECK(text.ok());
    const auto bytes = midi::readFileBytes(folder + "/" + name + ".mid");
    ST_CHECK(bytes.ok());
    const auto smf = midi::readSmf(bytes.value());
    ST_CHECK(smf.ok());
    midi::ImportReport report;
    const auto file = midi::smfToComposition(smf.value(), report);
    ST_CHECK(file.ok());
    Composition song = text.value().song;
    ST_CHECK(song.tracks.size() == 26);
    if (const std::string d = difference(song, file.value()); !d.empty()) std::printf("%s: different: %s\n", name.c_str(), d.c_str());
    ST_CHECK(difference(song, file.value()).empty());
    for (const auto& n : text.value().notes) ST_CHECK(!n.leftOut);

    // One note one tick later is found.
    const auto some = std::find_if(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
    ST_CHECK(some != song.tracks.end());
    some->notes.front().start += 1;
    ST_CHECK(difference(song, file.value()) == "notes of " + some->name);

    // Line ends of Windows and a mark at the start of the file change nothing.
    std::string other = "\xEF\xBB\xBF";
    for (char c : textOf(folder + "/" + name + ".txt")) {
        if (c == '\r') continue;
        if (c == '\n') other += '\r';
        other += c;
    }
    const auto again = songtext::read(other);
    ST_CHECK(again.ok() && again.value().song.tracks == text.value().song.tracks && again.value().notes.size() == text.value().notes.size());
    return 0;
}

int mistakesAreNamed(const std::string& folder) {
    const auto read = songtext::readFile(folder + "/planted_mistakes.txt");
    ST_CHECK(read.ok());  // the good lines still give a song
    std::vector<int> leftOut;
    for (const auto& n : read.value().notes)
        if (n.leftOut && (leftOut.empty() || leftOut.back() != n.line)) leftOut.push_back(n.line);
    std::sort(leftOut.begin(), leftOut.end());
    leftOut.erase(std::unique(leftOut.begin(), leftOut.end()), leftOut.end());
    for (int line : leftOut) std::printf("left out: line %d\n", line);
    ST_CHECK(leftOut == (std::vector<int>{2, 3, 4, 5, 8, 11, 12, 14, 15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26}));
    const std::string described = songtext::describe(read.value().notes.front());
    ST_CHECK(described.rfind("line 2: ", 0) == 0 && described.find("TEMPO 9000") != std::string::npos);
    return 0;
}

std::string codeOf(const std::string& text, const songtext::Limits& limits = {}) {
    const auto read = songtext::read(text, limits);
    return read.ok() ? "ok" : read.error().code;
}

int refusals(const std::string& folder) {
    ST_CHECK(codeOf("") == "songtext.not_a_song" && codeOf("Dear diary,\ntoday it rained.\n") == "songtext.not_a_song");
    ST_CHECK(codeOf("SONG \"Quiet\"\nTEMPO 100\nEND OF SONG\n") == "songtext.no_notes");
    const std::string good = textOf(folder + "/cold_press.txt");
    ST_CHECK(codeOf(good) == "ok");

    songtext::Limits small;
    small.maxBytes = 100;
    ST_CHECK(codeOf(good, small) == "songtext.too_large");
    small = {};
    small.maxLines = 10;
    ST_CHECK(codeOf(good, small) == "songtext.too_many_lines");
    small = {};
    small.maxEvents = 50;
    ST_CHECK(codeOf(good, small) == "songtext.too_long");
    small = {};
    small.maxBars = 8;
    ST_CHECK(codeOf(good, small) == "songtext.too_long");

    // Repetitions inside repetitions would write out 10 to the power of 9 steps; the reader stops long before.
    std::string nested = "x.";
    for (int i = 0; i < 9; ++i) nested = "(" + nested + ")x10";
    const auto start = std::chrono::steady_clock::now();
    const std::string code = codeOf("SONG \"Deep\"\nTEMPO 100\nMETRE 4/4\nPAT deep KIT\nkick " + nested + "\nSECTION \"A\" bars=1\n1 deep\nEND OF SONG\n");
    ST_CHECK(code != "ok");
    ST_CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(5));

    // Short lines that ask for much work, each in its own way: the whole text is refused soon.
    const std::string head = "SONG \"Much\"\nTEMPO 100\nMETRE 4/4\nKEY D Eb F G A Bb C\nPAT p KIT\n";
    const std::string end = "SECTION \"A\" bars=1\n1 p\nEND OF SONG\n";
    const auto lines = [](const std::string& line, int times) {
        std::string all;
        for (int i = 0; i < times; ++i) all += line + "\n";
        return all;
    };
    const std::string manyHits = lines("kick (X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64(X)x64", 900);
    const std::vector<std::string> heavy = {head + manyHits + lines("DROP snare", 90'000) + end, head + manyHits + lines("CLEAR 1:1-1", 90'000) + end,
                                            head + "PAT q SEQ\n" + lines("S D2*60000", 5'000) + end,
                                            head + lines("kick " + std::string(100, '(') + "X" + std::string(100, ')') + " ((((x)x64)x64)x9)x9", 12'000) + end};
    for (const auto& text : heavy) {
        const auto began = std::chrono::steady_clock::now();
        ST_CHECK(codeOf(text) == "songtext.too_long");
        ST_CHECK(std::chrono::steady_clock::now() - began < std::chrono::seconds(20));  // a wide limit: the machine may be busy
    }

    // Lengths beyond every song are named with their line, and the rest is read.
    const std::string long9 = "99999999999999999999999999999999999999";
    const auto lengths = songtext::read("SONG \"Long\"\nTEMPO 100\nMETRE 4/4\nPAT a LEAD\nN 1:" + long9 + ":D4~:100 1:2:D4:100\nBEND 1 0 > 2 " + long9 +
                                        "\nCC 11 1 0 > 2 " + long9 + "\nM D4\\ " + long9 + "\nPAT b LEAD unit=" + long9 + "\nPAT c LEAD len=" + long9 +
                                        "\nSECTION \"A\" bars=1\n1 a\nEND OF SONG\n");
    ST_CHECK(lengths.ok());
    std::vector<int> named;
    for (const auto& n : lengths.value().notes)
        if (n.leftOut) named.push_back(n.line);
    ST_CHECK(named == (std::vector<int>{5, 6, 7, 8, 9, 10}));
    for (const auto& t : lengths.value().song.tracks)
        for (const auto& n : t.notes) ST_CHECK(n.start >= 0 && n.duration > 0 && n.end() < 10'000);

    // A note that starts again at once is a remark: its line was read.
    const auto twice = songtext::read("SONG \"Twice\"\nTEMPO 100\nMETRE 4/4\nPAT a SEQ\nN 1:2:D4:100 1:2:D4:90 5:2:D4:90\nSECTION \"A\" bars=1\n1 a\nEND OF SONG\n");
    // MG-3552 FR-005: the lane has no SOUND program, so a second remark says that MIDI files of this song name no sound for it.
    ST_CHECK(twice.ok() && twice.value().notes.size() == 2 && !twice.value().notes[0].leftOut && twice.value().notes[0].what.rfind("1 notes were left out", 0) == 0);
    ST_CHECK(twice.ok() && twice.value().notes.size() == 2 && !twice.value().notes[1].leftOut &&
             twice.value().notes[1].what.rfind("MIDI files of this song name no sound for 1 tracks", 0) == 0);

    // MG-3552: a MIDI file without programs gets the sounds and roles that the lanes of a song text have.
    for (const auto& t : twice.value().song.tracks) {
        const auto sound = theory::soundOfName(t.name, t.channel == kPercussionChannel);
        if (!sound || sound->program != t.program || sound->role != t.role) std::printf("other sound: %s\n", t.name.c_str());
        ST_CHECK(sound && sound->program == t.program && sound->role == t.role);
    }
    // The exported file names only the program of a SOUND line.
    const auto sounds = songtext::read("SONG \"One\"\nTEMPO 100\nMETRE 4/4\nSOUND LEAD 80\nPAT a SEQ\nN 1:2:D4:100\nSECTION \"A\" bars=1\n1 a\nEND OF SONG\n");
    ST_CHECK(sounds.ok());
    int programs = 0;
    for (const auto& track : midi::compositionToSmf(sounds.value().song).tracks)
        for (const auto& e : track.events) programs += !e.isMeta() && e.kind() == 0xC0 ? 1 : 0;
    ST_CHECK(programs == 1);

    // A text that was cut off before its last line is still read.
    const std::string cut = good.substr(0, good.find("END OF SONG"));
    ST_CHECK(codeOf(cut) == "ok");

    ST_CHECK(songtext::isSongTextPath("a/Source.TXT") && !songtext::isSongTextPath(".txt") && !songtext::isSongTextPath("a.mid"));
    std::ostringstream report;
    ST_CHECK(!songtext::loadScore(folder + "/no_such_file.txt", report).ok() && report.str().empty());
    ST_CHECK(songtext::loadScore(folder + "/planted_mistakes.txt", report).ok());
    ST_CHECK(report.str().find("not read: line 2: ") == 0);  // the command line names every line it left out
    return 0;
}

// The numbers below come from the rules of the format, not from the app: a sixteenth has 120 ticks, a bar 1920, a half step 4096.
int bendsGoByTheRealStarts() {
    const auto song = [](const std::string& patterns, const std::string& section) {
        return songtext::read("SONG \"Bends\"\nTEMPO 100\nMETRE 4/4\n" + patterns + section + "END OF SONG\n");
    };
    // Notes of this lane start exactly where they are written.
    const auto exact = song("PAT fall SEQ\nN 1:4:A2\\:100 5:4:C3:100\nPAT two SEQ\nN 1:16:A2:100\nBEND 1 0 > 2 8\nBEND 5 1 > 1 4\n"
                            "PAT bent SEQ\nN 1:8:A2:100 5:4:C3:100\nBEND 1 0 > -2 8\n",
                            "SECTION \"A\" bars=3\n1 fall\n2 two\n3 bent\n");
    ST_CHECK(exact.ok());
    std::vector<BendRow> expected;
    // Bar 1: the fall takes the last two sixteenths of its note, down two half steps in eight moves. The next note starts at 480, unbent.
    for (int k = 0; k < 8; ++k) expected.push_back({240 + 30 * k, -1024 * k});
    expected.push_back({480, 0});
    // Bar 2: the first bend rises by two half steps in 16 moves of 60 ticks; the second one begins at 480, holds one half step and counts from
    // there. Both last until 960 and go back 30 ticks later.
    for (int k = 0; k < 8; ++k) expected.push_back({1920 + 60 * k, 512 * k});
    for (int k = 0; k <= 16; ++k) expected.push_back({1920 + 480 + 30 * k, 4096});
    expected.push_back({1920 + 990, 0});
    // Bar 3: the second note is written to start at 480, inside the bend, so the bend goes on.
    for (int k = 0; k <= 16; ++k) expected.push_back({3840 + 60 * k, -512 * k});
    expected.push_back({3840 + 990, 0});
    ST_CHECK(bendsOf(*named(exact.value().song, "11 Sequenced synth bass")) == expected);

    // A lane whose notes start up to a few ticks early or late: in bars 1 to 16 a plain note follows the fall, in bars 17 to 32 one with a slide.
    const auto loose = song("PAT plain LEAD\nN 1:4:A4\\:100 5:4:C5:100\nPAT slide LEAD\nN 1:4:A4\\:100 5:4:C5/:100\n", "SECTION \"A\" bars=32\n1-16 plain\n17-32 slide\n");
    ST_CHECK(loose.ok());
    const auto lead = std::find_if(loose.value().song.tracks.begin(), loose.value().song.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
    ST_CHECK(lead != loose.value().song.tracks.end());
    std::vector<Tick> second;  // the real starts of the notes that follow a fall
    for (const auto& n : lead->notes)
        if (n.pitch == 72) second.push_back(n.start);
    std::sort(second.begin(), second.end());
    ST_CHECK(second.size() == 32);
    expected.clear();
    int early = 0, earlySlides = 0;
    for (int bar = 0; bar < 32; ++bar) {
        const Tick from = bar * Tick{1920}, real = second[static_cast<std::size_t>(bar)], written = from + 480;
        const bool slides = bar >= 16;
        early += real < written ? 1 : 0;
        earlySlides += slides && real < written ? 1 : 0;
        const Tick next = slides ? std::min(real, written) : real;  // the fall ends here
        for (int k = 0; k <= 8; ++k)
            if (from + 240 + 30 * k < next) expected.push_back({from + 240 + 30 * k, -1024 * k});
        if (!slides) {
            expected.push_back({real, 0});
            continue;
        }
        expected.push_back({next, -8192});  // the slide starts with its note, two half steps down, and is up after one sixteenth
        for (int k = 1; k <= 8; ++k) expected.push_back({written + 15 * k, -8192 + 1024 * k});
    }
    ST_CHECK(early > 0 && earlySlides > 0);
    ST_CHECK(bendsOf(*lead) == expected);
    return 0;
}

// Brackets without a number count once.
int bracketsWithoutNumber() {
    const auto song = [](const std::string& notes, const std::string& hits) {
        return songtext::read("SONG \"Groups\"\nTEMPO 100\nMETRE 4/4\nPAT a SEQ\nS " + notes + "\nPAT b KIT\nkick " + hits + "\nSECTION \"A\" bars=1\n1 a, b\nEND OF SONG\n");
    };
    const auto brackets = song("(D2 D3) ((E2 .) E3)x2", "(X..)(x.)x2"), plain = song("D2 D3 E2 . E3 E2 . E3", "X..x.x.");
    ST_CHECK(brackets.ok() && plain.ok());
    for (const auto& n : brackets.value().notes) ST_CHECK(!n.leftOut);
    ST_CHECK(difference(brackets.value().song, plain.value().song).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_text_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: song_text_check FOLDER\n");
        return 2;
    }
    const std::string folder = argv[1];
    if (sameAsTheFile(folder, "cold_press") != 0 || sameAsTheFile(folder, "night_shift") != 0) return 1;
    if (mistakesAreNamed(folder) != 0 || refusals(folder) != 0) return 1;
    if (bendsGoByTheRealStarts() != 0 || bracketsWithoutNumber() != 0) return 1;
    std::printf("song_text_check: OK\n");
    return 0;
}
