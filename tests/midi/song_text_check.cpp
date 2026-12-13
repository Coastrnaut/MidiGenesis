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

}  // namespace

MG_TEST_MAIN_ARGS(song_text_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: song_text_check FOLDER\n");
        return 2;
    }
    const std::string folder = argv[1];
    if (sameAsTheFile(folder, "cold_press") != 0 || sameAsTheFile(folder, "night_shift") != 0) return 1;
    if (mistakesAreNamed(folder) != 0 || refusals(folder) != 0) return 1;
    std::printf("song_text_check: OK\n");
    return 0;
}
