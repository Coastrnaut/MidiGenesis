// MG-1600 Qt-free check backlog.cap_0220.ac01_abc_json_import_via_mgl: ABC tunes and JSON note lists become an MGL plan
// and the song that plan compiles to. Notes are compared with hand-written tables; values MGL refuses are refused with
// the MGL code; the song follows the plan, so an importer that writes raw notes past MGL fails.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/note_import.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgl::ImportFormat;

struct Expected {
    Tick start, length;
    int pitch;
    bool operator==(const Expected&) const = default;
};

std::vector<Expected> notesOf(const Composition& song, std::size_t track) {
    std::vector<Expected> out;
    for (const Note& n : song.tracks[track].notes) out.push_back({n.start, n.duration, n.pitch});
    std::sort(out.begin(), out.end(), [](const Expected& a, const Expected& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void print(const mgl::ImportResult& r) {
    for (const auto& d : r.diagnostics) std::fprintf(stderr, "  %s: %s\n", d.code.c_str(), d.message.c_str());
}

bool reports(const mgl::ImportResult& r, const std::string& code, const std::string& place) {
    return std::any_of(r.diagnostics.begin(), r.diagnostics.end(),
                       [&](const mgl::Diagnostic& d) { return d.code == code && d.message.find(place) != std::string::npos; });
}

// A pickup, a key signature, an accidental that lasts to the bar line, broken rhythm and a triplet.
const char* const kTune = "X:1\nT:Small tune\nM:3/4\nL:1/8\nQ:1/4=90\nK:G\nD2 | G2 B2 F2 | \"A7\"^c>c (3efg =f2 |]\n";
// Two voices, a chord, a repeat with two endings, a tie over the bar line and whole-bar rests.
const char* const kVoices =
    "X:2\nT:Two voices\nM:4/4\nL:1/4\nK:C\nV:1 name=\"Upper\"\n|: C D E F |1 G4 :|2 [CEG]4 |]\nV:2 name=\"Lower\"\nc4- | c4 | Z2 |]\n";

// The pitches of a one-voice tune in play order; every letter is one whole-note bar.
std::vector<int> playOrder(const std::string& music) {
    const auto r = mgl::importSong("X:3\nM:4/4\nL:1/1\nK:C\n" + music + "\n", ImportFormat::Abc);
    if (!r.ok()) {
        print(r);
        return {};
    }
    std::vector<int> out;
    for (const Expected& n : notesOf(*r.song, 0)) out.push_back(n.pitch);
    return out;
}

std::string noteList(const std::string& note) {
    return R"({"schema":"mg.theory.notes/1","title":"List","ppq":480,"meter":[4,4],"tempo":100,"key":{"tonic_pc":7,"mode":"major"},"voices":[)"
           R"({"name":"soprano","role":"lead","program":73,"channel":2,"notes":[{"tick":0,"dur":480,"pitch":67,"velocity":80},)" +
           note + R"(]},{"name":"bass","notes":[{"tick":0,"dur":1920,"pitch":43}]}]})";
}

int checkSongs() {
    const auto tune = mgl::importSong(kTune, ImportFormat::Abc);
    if (!tune.ok()) print(tune);
    CHECK(tune.ok() && tune.plan && tune.song->tracks.size() == 1);
    const std::vector<Expected> tuneNotes = {{0, 480, 62},     {480, 480, 67},  {960, 480, 71},  {1440, 480, 66}, {1920, 360, 73},
                                             {2280, 120, 73},  {2400, 160, 76}, {2560, 160, 78}, {2720, 160, 79}, {2880, 480, 77}};
    CHECK(notesOf(*tune.song, 0) == tuneNotes);
    CHECK(tune.plan->pickup.has_value() && tune.plan->patches.size() == 1);
    CHECK(reports(tune, "mgl.import.left_out", "chord name"));

    const auto voices = mgl::importSong(kVoices, ImportFormat::Abc);
    if (!voices.ok()) print(voices);
    CHECK(voices.ok() && voices.song->tracks.size() == 2);
    const std::vector<Expected> upper = {{0, 480, 60},    {480, 480, 62},  {960, 480, 64},  {1440, 480, 65},  {1920, 1920, 67}, {3840, 480, 60},
                                         {4320, 480, 62}, {4800, 480, 64}, {5280, 480, 65}, {5760, 1920, 60}, {5760, 1920, 64}, {5760, 1920, 67}};
    CHECK(notesOf(*voices.song, 0) == upper);
    CHECK(notesOf(*voices.song, 1) == (std::vector<Expected>{{0, 3840, 72}}));

    // Repeats as they are often written. C = 60, D = 62, E = 64, F = 65, G = 67, A = 69, B = 71.
    using Pitches = std::vector<int>;
    // ":|" without "|:" (ABC 2.1, section 4.8): from the start of the tune, the last double bar or the last repeated part.
    CHECK(playOrder("C | D :| E |]") == (Pitches{60, 62, 60, 62, 64}));
    CHECK(playOrder("C || y20 D :| E |]") == (Pitches{60, 62, 62, 64}));
    CHECK(playOrder("|: C :| D :| E |]") == (Pitches{60, 60, 62, 62, 64}));
    // A ":|" that closes the second ending repeats nothing.
    CHECK(playOrder("|: E |1 F :|2 G :| A |]") == (Pitches{64, 65, 64, 67, 69}));
    CHECK(playOrder("|: E |1 F :|2 G :: A :|") == (Pitches{64, 65, 64, 67, 69, 69}));
    // An ending may have several bars: a plain "|" does not end it (section 4.10), a double bar does.
    CHECK(playOrder("|: A |1 B :|2 C | D | E :|") == (Pitches{69, 71, 69, 60, 62, 64}));
    CHECK(playOrder("|: A |1 B | C :|2 D | E :|") == (Pitches{69, 71, 60, 69, 62, 64}));
    CHECK(playOrder("|: A |1 B :|2 C || D :|") == (Pitches{69, 71, 69, 60, 62, 62}));
    // A new first ending ends it too, with and without a bar line of its own: its ":|" goes back to the note after "2".
    CHECK(playOrder("|: A |1 B :|2 C | D |1 E :|2 F |]") == (Pitches{69, 71, 69, 60, 62, 64, 60, 62, 65}));
    CHECK(playOrder("|: A |1 B :|2 C [1 E :|2 F |]") == (Pitches{69, 71, 69, 60, 64, 60, 65}));
    // A line that starts with a note or a rest and a repeat sign is music, not a field.
    const auto lineStart = mgl::importSong("X:4\nM:4/4\nL:1/1\nK:C\n|: C |\nG:|\n", ImportFormat::Abc);
    CHECK(lineStart.ok() && notesOf(*lineStart.song, 0).size() == 4);
    for (const char* rest : {"z", "x", "Z"}) {
        const auto restStart = mgl::importSong(std::string("X:4\nM:4/4\nL:1/1\nK:C\n|: C |\n") + rest + ":|\n", ImportFormat::Abc);
        CHECK(restStart.ok() && notesOf(*restStart.song, 0) == (std::vector<Expected>{{0, 1920, 60}, {3840, 1920, 60}}));
    }
    CHECK(playOrder("|: C |\ny:|") == (Pitches{60, 60}));  // a printing gap takes no time

    const auto list = mgl::importSong(noteList(R"({"tick":480,"dur":240,"pitch":69})"), ImportFormat::NoteList);
    if (!list.ok()) print(list);
    CHECK(list.ok() && list.song->tracks.size() == 2);
    CHECK(notesOf(*list.song, 0) == (std::vector<Expected>{{0, 480, 67}, {480, 240, 69}}));
    CHECK(notesOf(*list.song, 1) == (std::vector<Expected>{{0, 1920, 43}}));
    CHECK(list.song->tracks[0].program == 73 && list.song->tracks[0].channel == 1 && list.song->tracks[0].notes[0].velocity == 80);
    return 0;
}

// The song is the compiled plan: the plan text gives the same notes, and one changed plan note changes one song note.
int checkPlanIsTheSong() {
    const auto r = mgl::importSong(kTune, ImportFormat::Abc);
    CHECK(r.ok());
    const auto text = mgl::formatText(*r.plan);
    CHECK(text.ok());
    auto parsed = mgl::parseText(*text.text);
    CHECK(parsed.ok());
    const auto again = mgl::compile(*parsed.document);
    CHECK(again.ok() && notesOf(*again.composition, 0) == notesOf(*r.song, 0));

    parsed.document->patches[0].ops[1].pitch = "A4";  // the second note, G4
    const auto changed = mgl::compile(*parsed.document);
    CHECK(changed.ok());
    auto expected = notesOf(*r.song, 0);
    CHECK(expected[1].pitch == 67);
    expected[1].pitch = 69;
    CHECK(notesOf(*changed.composition, 0) == expected);
    return 0;
}

// The rows of the ABC table in contracts/import.md that the tunes above don't use, and the optional fields of a note list.
int checkNotation() {
    struct Notation { std::string text; std::vector<Expected> notes; };
    const std::string head = "X:1\nM:4/4\nL:1/4\nK:C\n";
    const std::vector<Notation> read = {
        // The unit length without L: depends on the metre.
        {"X:1\nM:4/4\nK:C\nC8 |]\n", {{0, 1920, 60}}},
        {"X:1\nM:2/4\nK:C\nC8 |]\n", {{0, 960, 60}}},
        // Keys: major, minor, a church mode, none.
        {"X:1\nM:4/4\nL:1/4\nK:D\nF4 |]\n", {{0, 1920, 66}}},
        {"X:1\nM:4/4\nL:1/4\nK:Dm\nB4 |]\n", {{0, 1920, 70}}},
        {"X:1\nM:4/4\nL:1/4\nK:A dorian\nF4 |]\n", {{0, 1920, 66}}},
        {"X:1\nM:4/4\nL:1/4\nK:none\nF4 |]\n", {{0, 1920, 65}}},
        // An accidental lasts to the bar line, for its octave only; "=" takes one of the key away.
        {head + "^C C c C | C4 |]\n", {{0, 480, 61}, {480, 480, 61}, {960, 480, 72}, {1440, 480, 61}, {1920, 1920, 60}}},
        {"X:1\nM:4/4\nL:1/4\nK:G\n=F2 _B,2 |]\n", {{0, 960, 65}, {960, 960, 58}}},
        // Lengths, broken rhythm both ways, a tuplet with its numbers.
        {head + "C/ D/4 E5/4 F2 |]\n", {{0, 240, 60}, {240, 120, 62}, {360, 600, 64}, {960, 960, 65}}},
        {head + "C<D E>>F |]\n", {{0, 240, 60}, {240, 720, 62}, {960, 840, 64}, {1800, 120, 65}}},
        {head + "(3:2:3CDE F2 |]\n", {{0, 320, 60}, {320, 320, 62}, {640, 320, 64}, {960, 960, 65}}},
        // Key and unit length may change in the tune.
        {head + "F4 |\nK:G\nF4 |\nL:1/8\nF8 |]\n", {{0, 1920, 65}, {1920, 1920, 66}, {3840, 1920, 66}}},
        // Left out, each with its count; the notes stay.
        {head + "%%staffwidth 10\n!trill!C {d}D (E F) |]\nw: one two\nw: three\n", {{0, 480, 60}, {480, 480, 62}, {960, 480, 64}, {1440, 480, 65}}},
    };
    for (const Notation& x : read) {
        const auto r = mgl::importSong(x.text, ImportFormat::Abc);
        if (!r.ok() || notesOf(*r.song, 0) != x.notes) {
            std::fprintf(stderr, "input %s\nis not read as its table\n", x.text.c_str());
            if (r.ok())
                for (const Expected& n : notesOf(*r.song, 0)) std::fprintf(stderr, "  %lld %lld %d\n", static_cast<long long>(n.start), static_cast<long long>(n.length), n.pitch);
            print(r);
            return 1;
        }
    }
    const auto less = mgl::importSong(read.back().text, ImportFormat::Abc);
    for (const char* what : {"1 decoration(s)", "1 group(s) of grace notes", "1 slur(s)", "2 line(s) of words"}) {
        if (reports(less, "mgl.import.left_out", what)) continue;
        std::fprintf(stderr, "not reported as left out: %s\n", what);
        print(less);
        return 1;
    }
    // Two voices by an inline field; metre signs; tempos by a note value and by the unit length.
    const auto inlineVoice = mgl::importSong(head + "[V:1] C4 |]\n[V:2] E4 |]\n", ImportFormat::Abc);
    CHECK(inlineVoice.ok() && inlineVoice.song->tracks.size() == 2 && notesOf(*inlineVoice.song, 1) == (std::vector<Expected>{{0, 1920, 64}}));
    const auto cut = mgl::importSong("X:1\nM:C|\nL:1/4\nK:C\nC4 |]\n", ImportFormat::Abc);
    CHECK(cut.ok() && cut.plan->meters.size() == 1 && cut.plan->meters[0].numerator == 2 && cut.plan->meters[0].denominator == 2);
    for (const auto& [field, bpm] : std::vector<std::pair<std::string, double>>{{"Q:1/4=90", 90.0}, {"Q:\"Slow\" 1/2=45", 90.0}, {"Q:180", 90.0}}) {
        const auto r = mgl::importSong("X:1\nM:4/4\nL:1/8\n" + field + "\nK:C\nC8 |]\n", ImportFormat::Abc);
        CHECK(r.ok() && r.plan->tempos.size() == 1 && std::abs(r.plan->tempos[0].bpm - bpm) < 1e-9);
    }
    // The optional fields of a note list: title, tempo, key and role; without them the defaults of the contract.
    const auto full = mgl::importSong(noteList(R"({"tick":480,"dur":240,"pitch":69})"), ImportFormat::NoteList);
    CHECK(full.ok() && full.plan->title == std::optional<std::string>("List") && full.plan->key && full.plan->key->tonic == "G");
    CHECK(full.song->key.tonic == 7 && full.song->key.scale == "major" && std::abs(full.song->timeMap.bpmAt(0) - 100.0) < 1e-9);
    CHECK(full.song->tracks[0].role == TrackRole::Lead && full.song->tracks[0].notes[1].velocity == 90);
    const auto bare = mgl::importSong(
        R"({"schema":"mg.theory.notes/1","passage_id":"p7","ppq":480,"meter":[3,4],"chords":[{"tick":0}],"phrase_ends":[480,960],"voices":[{"name":"a","notes":[{"tick":0,"dur":480,"pitch":60}]}]})",
        ImportFormat::NoteList);
    if (!bare.ok()) print(bare);
    CHECK(bare.ok() && bare.plan->title == std::optional<std::string>("p7") && std::abs(bare.song->timeMap.bpmAt(0) - 120.0) < 1e-9);
    CHECK(reports(bare, "mgl.import.left_out", "1 chord label(s)") && reports(bare, "mgl.import.left_out", "2 phrase end(s)"));
    return 0;
}

std::string repeated(const std::string& text, int times) {
    std::string out;
    for (int i = 0; i < times; ++i) out += text;
    return out;
}

// A note list of `count` voices that all have the same name and MIDI channel.
std::string manyVoices(int count) {
    std::string voices;
    for (int i = 0; i < count; ++i) voices += std::string(i ? "," : "") + R"({"name":"same","channel":1,"notes":[{"tick":0,"dur":480,"pitch":60}]})";
    return R"({"schema":"mg.theory.notes/1","ppq":480,"meter":[4,4],"voices":[)" + voices + "]}";
}

std::string manyAbcVoices(int count) {
    std::string out = "X:1\nM:4/4\nL:1/4\nK:C\n";
    for (int i = 0; i < count; ++i) out += "V:" + std::to_string(i + 1) + "\nC4 |]\n";
    return out;
}

// One input above each limit of contracts/import.md, each refused with the limit in the text.
int checkLimits() {
    struct Limit { std::string text; ImportFormat format; std::string code, says; };
    const std::string head = "X:1\nM:4/4\nL:1/4\nK:C\n";
    const std::string bar = "[CEGc]4 |\n";  // 4 notes and a bar line
    const std::vector<Limit> limits = {
        {manyAbcVoices(65), ImportFormat::Abc, "mgl.import.abc", "more than 64 voices"},
        {manyVoices(65), ImportFormat::NoteList, "mgl.import.notes", "65 voices; an import reads at most 64"},
        {head + repeated("z", 100001), ImportFormat::Abc, "mgl.import.abc", "more than 100000 notes, rests and bar lines"},
        {head + repeated("[CEGc]", 25001), ImportFormat::Abc, "mgl.import.abc", "more than 100000 notes, rests and bar lines"},
        {head + "|: " + repeated(bar, 13000) + ":|\n", ImportFormat::Abc, "mgl.import.abc", "more than 100000 notes and rests when the repeats are written out"},
        {head + "[" + repeated("C", 129) + "]4 |]\n", ImportFormat::Abc, "mgl.import.abc", "a chord of more than 128 notes"},
        // The three factors together are above 64 bits; each step alone is refused before it is computed.
        {"X:1\nM:4/4\nL:10000/1\nK:C\n(3:10000:1[C10000]10000 |]\n", ImportFormat::Abc, "mgl.import.abc", "the music is too long"},
        {head + "(3:10000:1C10000 |]\n", ImportFormat::Abc, "mgl.import.abc", "the music is too long"},
        {"X:1\nM:4/4\nL:10000/1\nK:C\n" + repeated("C100 ", 2) + "|]\n", ImportFormat::Abc, "mgl.import.abc", "the music is too long"},
        {noteList(R"({"tick":9223372036854775807,"dur":2,"pitch":69})"), ImportFormat::NoteList, "mgl.import.notes",
         "/voices/0/notes/1/tick: needs a whole number from -2147483648 to 2147483647"},
    };
    for (const Limit& x : limits) {
        const auto r = mgl::importSong(x.text, x.format);
        if (r.ok() || r.plan || r.song || !reports(r, x.code, x.says)) {
            std::fprintf(stderr, "input %.60s...\nexpected '%s' saying '%s', got:\n", x.text.c_str(), x.code.c_str(), x.says.c_str());
            print(r);
            return 1;
        }
    }
    // 64 voices are read. A list can let them share a channel; ABC states no channels, so there the plan's own rule on the
    // number of melodic tracks decides. Equal names become different track names.
    CHECK(!reports(mgl::importSong(manyAbcVoices(64), ImportFormat::Abc), "mgl.import.abc", ""));
    const auto same = mgl::importSong(manyVoices(64), ImportFormat::NoteList);
    if (!same.ok()) print(same);
    CHECK(same.ok() && same.song->tracks.size() == 64 && same.plan->tracks[0].name == "same" && same.plan->tracks[1].name == "same_2" && same.plan->tracks[2].name == "same_3");
    return 0;
}

int checkRefusals() {
    struct Refusal { std::string text; ImportFormat format; std::string code, place; };
    const std::string head = "X:1\nM:4/4\nL:1/4\nK:C\n";
    const std::vector<Refusal> refusals = {
        // Planted values that a raw-note importer would write; MGL refuses each with its own code.
        {noteList(R"({"tick":480,"dur":240,"pitch":140})"), ImportFormat::NoteList, "mgl.schema.pitch", "/voices/0/notes/1"},
        {noteList(R"({"tick":480,"dur":240,"pitch":128})"), ImportFormat::NoteList, "mgl.sem.range", "/voices/0/notes/1"},
        {noteList(R"({"tick":480,"dur":240,"pitch":69,"velocity":200})"), ImportFormat::NoteList, "mgl.sem.range", "/voices/0/notes/1"},
        {noteList(R"({"tick":480,"dur":0,"pitch":69})"), ImportFormat::NoteList, "mgl.schema.duration", "/voices/0/notes/1"},
        {noteList(R"({"tick":240,"dur":480,"pitch":67})"), ImportFormat::NoteList, "mgl.patch.overlap", "/voices/0/notes/1"},
        {noteList(R"({"tick":-1,"dur":240,"pitch":69})"), ImportFormat::NoteList, "mgl.time.negative_tick", "/voices/0/notes/1"},
        {head + "C'''''''' z3 |]\n", ImportFormat::Abc, "mgl.schema.pitch", "line 5, column 1"},
        // Text that cannot be read.
        {"not json", ImportFormat::NoteList, "mgl.import.notes", ""},
        {R"({"schema":"other"})", ImportFormat::NoteList, "mgl.import.notes", "/schema"},
        {noteList(R"({"tick":480,"dur":240})"), ImportFormat::NoteList, "mgl.import.notes", "/voices/0/notes/1/pitch"},
        {head + "C D E | F4 |]\n", ImportFormat::Abc, "", ""},  // a short first bar is a pickup, not an error
        {head + "C D E F | C D E | F4 |]\n", ImportFormat::Abc, "mgl.import.abc", "line 5, column 17"},
        {head + "C D [M:3/4] E F |]\n", ImportFormat::Abc, "mgl.import.abc", "line 5, column 5"},
        {head + "C D & E F |]\n", ImportFormat::Abc, "mgl.import.abc", "line 5, column 5"},
        {head + "C D ? F |]\n", ImportFormat::Abc, "mgl.import.abc", "line 5, column 5"},
        {"X:1\nM:4/4\nC D E F |]\n", ImportFormat::Abc, "mgl.import.abc", "line 3, column 1"},
        {"X:1\nM:4/4\nL:1/4\nK:C transpose=2\nC4 |]\n", ImportFormat::Abc, "mgl.import.abc", "line 4"},
        {head + "C4 |\nX:2\nC4 |]\n", ImportFormat::Abc, "mgl.import.abc", "a second tune"},
        {head + "C4 |\nQ:1/4=90\nC4 |]\n", ImportFormat::Abc, "mgl.import.abc", "a tempo change inside the tune"},
        {"X:1\nM:none\nL:1/4\nK:C\nC4 |]\n", ImportFormat::Abc, "mgl.import.abc", "line 2"},
        {"X:1\nM:4/4\nL:1/4\nK:C ^f\nC4 |]\n", ImportFormat::Abc, "mgl.import.abc", "line 4"},
        {head + "|: C4 |1 D4 :|2 E4 :|3 F4 |]\n", ImportFormat::Abc, "mgl.import.abc", "only the endings 1 and 2"},
        {std::string((1u << 20) + 1, ' '), ImportFormat::Abc, "mgl.schema.too_large", ""},
    };
    for (const Refusal& x : refusals) {
        const auto r = mgl::importSong(x.text, x.format);
        const bool good = x.code.empty() ? r.ok() : !r.ok() && !r.plan && !r.song && reports(r, x.code, x.place);
        if (!good) {
            std::fprintf(stderr, "input %.120s\nexpected '%s' at '%s', got:\n", x.text.c_str(), x.code.c_str(), x.place.c_str());
            print(r);
            return 1;
        }
    }
    return 0;
}
// MG-4063: the first empty line after K: ends the tune (ABC 2.1 section 2.2). Text after it is left out and named, never
// read as notes; a second X: is refused. kEnd is the tune of the spec's User Story 1 (five notes on line 6).
const char* const kEnd = "X:1\nT:T\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n";

std::size_t noteCount(const mgl::ImportResult& r) { return r.ok() && !r.song->tracks.empty() ? r.song->tracks[0].notes.size() : 0; }
std::string planOf(const mgl::ImportResult& r) { return r.ok() ? mgl::formatText(*r.plan).text.value_or(std::string()) : std::string(); }
// The verdict both the real result and the planted fault go through: five notes and the one named left-out note.
bool endsTune(std::size_t notes, bool named) { return notes == 5 && named; }

int checkTextAfterTune() {
    const std::string named = "1 line(s) of text after the tune left out, first in line 8";
    const auto plain = mgl::importSong(kEnd, ImportFormat::Abc);
    CHECK(noteCount(plain) == 5);
    // (a) the tune, an empty line, a line of text.
    const auto text = mgl::importSong(std::string(kEnd) + "\nLearned at the old band\n", ImportFormat::Abc);
    if (!text.ok()) print(text);
    CHECK(endsTune(noteCount(text), reports(text, "mgl.import.left_out", named)));
    CHECK(planOf(text) == planOf(plain));
    // (b) the same with Windows line ends: the empty line holds a carriage return.
    std::string crlf;
    for (char c : std::string(kEnd) + "\nLearned at the old band\n") crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
    const auto windows = mgl::importSong(crlf, ImportFormat::Abc);
    if (!windows.ok()) print(windows);
    CHECK(endsTune(noteCount(windows), reports(windows, "mgl.import.left_out", named)));
    // (c) a comment line inside the tune is not empty and does not end it.
    const auto remark = mgl::importSong("X:1\nT:T\nM:4/4\nL:1/4\nK:C\nC D E F |\n% a remark\nG4 |]\n", ImportFormat::Abc);
    CHECK(noteCount(remark) == 5);
    CHECK(!reports(remark, "mgl.import.left_out", "after the tune"));
    // (d) several lines after the end: a field-like T: line counts as text, %% is a formatting line, the title stays.
    const auto many = mgl::importSong(std::string(kEnd) + "\nsome text\n\nT:Another title\n%%MIDI program 1\nmore text\n\n", ImportFormat::Abc);
    if (!many.ok()) print(many);
    CHECK(noteCount(many) == 5);
    CHECK(reports(many, "mgl.import.left_out", "3 line(s) of text after the tune left out, first in line 8"));
    CHECK(many.song->title == "T");
    // (d2) an empty line inside the header (before K:) is read as today.
    const auto header = mgl::importSong("X:1\nT:T\n\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n", ImportFormat::Abc);
    CHECK(noteCount(header) == 5);
    // (e) an empty line straight after K: ends the tune before any music; the refusal names that line, not the last one.
    const auto early = mgl::importSong("X:1\nT:T\nM:4/4\nL:1/4\nK:C\n\nC D E F | G4 |]\n", ImportFormat::Abc);
    if (!reports(early, "mgl.import.abc", "line 6, column 1: the tune has no notes")) print(early);
    CHECK(!early.ok() && reports(early, "mgl.import.abc", "line 6, column 1: the tune has no notes"));
    // (e2) a line of only spaces and tabs after the tune is an empty line: it ends the tune too.
    const auto blank = mgl::importSong(std::string(kEnd) + " \t \nLearned at the old band\n", ImportFormat::Abc);
    if (!blank.ok()) print(blank);
    CHECK(endsTune(noteCount(blank), reports(blank, "mgl.import.left_out", named)));
    CHECK(planOf(blank) == planOf(plain));
    // (e3) only empty lines after the tune: the same plan and no note about text.
    const auto nothing = mgl::importSong(std::string(kEnd) + "\n \t\n\n", ImportFormat::Abc);
    CHECK(noteCount(nothing) == 5 && planOf(nothing) == planOf(plain));
    CHECK(!reports(nothing, "mgl.import.left_out", "after the tune"));
    // (e4) a % comment line after the end is not text: alone it gives no note, before a line of text it is not counted.
    const auto comment = mgl::importSong(std::string(kEnd) + "\n% a remark\n", ImportFormat::Abc);
    CHECK(noteCount(comment) == 5);
    CHECK(!reports(comment, "mgl.import.left_out", "after the tune"));
    const auto commentText = mgl::importSong(std::string(kEnd) + "\n% a remark\nsome text\n", ImportFormat::Abc);
    CHECK(noteCount(commentText) == 5);
    CHECK(reports(commentText, "mgl.import.left_out", "1 line(s) of text after the tune left out, first in line 9"));
    // A second tune after the end is refused at its X: line, with or without text before it.
    const auto second = mgl::importSong(std::string(kEnd) + "\nX:2\nK:C\nC4 |]\n", ImportFormat::Abc);
    CHECK(!second.ok() && reports(second, "mgl.import.abc", "line 8") && reports(second, "mgl.import.abc", "a second tune starts here"));
    const auto secondText = mgl::importSong(std::string(kEnd) + "\nsome text\nX:2\nK:C\nC4 |]\n", ImportFormat::Abc);
    CHECK(!secondText.ok() && reports(secondText, "mgl.import.abc", "line 9"));
    // (f) planted text-as-notes: the result the old rule gave for (a), the ten notes of the text read as music
    // (e a e d a e d b a d) beside the tune's five and no note, is refused by the same verdict.
    CHECK(!endsTune(15, false));
    return 0;
}
// MG-4064: a V: word ending in +8 or -8 is refused in both spellings, with its line; plain clefs import as before.
bool refusesOctave(const mgl::ImportResult& r, const std::string& line) {
    return !r.ok() && reports(r, "mgl.import.abc", "changes the octave the voice sounds in") && reports(r, "mgl.import.abc", line);
}
// A refusal of the plan's header checks starts with the place of its input field.
bool namesPlace(const mgl::ImportResult& r, const std::string& code, const std::string& place) {
    return !r.ok() && std::any_of(r.diagnostics.begin(), r.diagnostics.end(),
                                  [&](const mgl::Diagnostic& d) { return d.code == code && d.message.rfind(place, 0) == 0; });
}

int checkOctaveClefAndHeaderPlace() {
    const std::string head = "X:1\nT:T\nM:4/4\nL:1/4\nK:C\n";
    const std::string music = "C D E F | G4 |]\n";
    // (a) the five octave spellings of SC-001 and an upper-case one, the V: field on line 6.
    for (const char* word : {"treble-8", "clef=treble-8", "bass+8", "treble+8", "bass-8", "Treble-8"}) {
        const auto r = mgl::importSong(head + "V:1 " + word + "\n" + music, ImportFormat::Abc);
        if (!refusesOctave(r, "line 6")) {
            std::fprintf(stderr, "V:1 %s was not refused at line 6\n", word);
            print(r);
            return 1;
        }
        CHECK(!r.song);
    }
    // (b) plain clefs import with the plan of the same voice without a clef word.
    const auto bare = mgl::importSong(head + "V:1\n" + music, ImportFormat::Abc);
    CHECK(bare.ok());
    for (const char* word : {"treble", "clef=bass", "bass", "alto", "tenor", "perc", "none", "middle=c", "stafflines=5", "stem=up"}) {
        const auto r = mgl::importSong(head + "V:1 " + word + "\n" + music, ImportFormat::Abc);
        if (!r.ok()) print(r);
        CHECK(r.ok() && planOf(r) == planOf(bare));
    }
    // (c) planted bare-octave-ignored: an accepted import (what the old rule gave for V:1 treble-8) fails the verdict.
    CHECK(!refusesOctave(bare, "line 6"));
    // (d) ABC M:4/3 on line 3 (the reader takes it; the plan's metre check refuses it): the refusal names line 3.
    const auto abcMeter = mgl::importSong("X:1\nT:T\nM:4/3\nL:1/4\nK:C\nC D |]\n", ImportFormat::Abc);
    if (!namesPlace(abcMeter, "mgl.time.meter_range", "line 3,")) print(abcMeter);
    CHECK(namesPlace(abcMeter, "mgl.time.meter_range", "line 3,"));
    // (d2) ABC Q:1/4=2 on line 4 (2 BPM: the reader takes it; the plan's tempo check, under 4 BPM, refuses it): line 4.
    const auto abcTempo = mgl::importSong("X:1\nT:T\nM:4/4\nQ:1/4=2\nL:1/4\nK:C\nC D E F |]\n", ImportFormat::Abc);
    if (!namesPlace(abcTempo, "mgl.time.tempo_range", "line 4,")) print(abcTempo);
    CHECK(namesPlace(abcTempo, "mgl.time.tempo_range", "line 4,"));
    // (d3) ABC K: on line 5. The reader refuses every key it cannot read, so no K: value reaches the plan's own check; its
    // refusal names line 5 and nothing is imported. An octave word in K: is refused too, a plain clef is not.
    for (const char* key : {"H", "Cwrong", "G#lyd", "C treble-8"}) {
        const auto r = mgl::importSong("X:1\nT:T\nM:4/4\nL:1/4\nK:" + std::string(key) + "\n" + music, ImportFormat::Abc);
        if (!namesPlace(r, "mgl.import.abc", "line 5,") || r.song) {
            std::fprintf(stderr, "K:%s was not refused at line 5\n", key);
            print(r);
            return 1;
        }
    }
    CHECK(planOf(mgl::importSong("X:1\nT:T\nM:4/4\nL:1/4\nK:C clef=bass\n" + music, ImportFormat::Abc)) ==
          planOf(mgl::importSong(head + music, ImportFormat::Abc)));
    // (e) a note list with "meter":[4,3]: the refusal names /meter.
    const std::string note = R"({"tick":0,"dur":480,"pitch":67})";
    auto list = [&](const std::string& extra) {
        return R"({"schema":"mg.theory.notes/1","ppq":480,"meter":)" + extra + R"(,"voices":[{"name":"soprano","notes":[)" + note + "]}]}";
    };
    const auto listMeter = mgl::importSong(list("[4,3]"), ImportFormat::NoteList);
    if (!namesPlace(listMeter, "mgl.time.meter_range", "/meter: ")) print(listMeter);
    CHECK(namesPlace(listMeter, "mgl.time.meter_range", "/meter: "));
    // (e2) a note list with "tempo": 0, refused by the plan's tempo check (mgl.time.tempo_range, under 4 BPM): /tempo.
    const auto listTempo = mgl::importSong(list(R"([4,4],"tempo":0)"), ImportFormat::NoteList);
    if (!namesPlace(listTempo, "mgl.time.tempo_range", "/tempo: ")) print(listTempo);
    CHECK(namesPlace(listTempo, "mgl.time.tempo_range", "/tempo: "));
    // (e3) "ppq" outside 24..9600: /ppq. A key mode that is no plan word: /key; a well-formed mode that names no scale is
    // refused at the path /key/mode.
    auto withHead = [&](const std::string& ppq, const std::string& key) {
        return R"({"schema":"mg.theory.notes/1","ppq":)" + ppq + R"(,"meter":[4,4])" + key + R"(,"voices":[{"name":"soprano","notes":[)" + note + "]}]}";
    };
    const auto listPpq = mgl::importSong(withHead("12", ""), ImportFormat::NoteList);
    if (!namesPlace(listPpq, "mgl.time.ppq", "/ppq: ")) print(listPpq);
    CHECK(namesPlace(listPpq, "mgl.time.ppq", "/ppq: "));
    const auto listKey = mgl::importSong(withHead("480", R"(,"key":{"tonic_pc":2,"mode":"Not a mode"})"), ImportFormat::NoteList);
    if (!namesPlace(listKey, "mgl.schema.enum", "/key: ")) print(listKey);
    CHECK(namesPlace(listKey, "mgl.schema.enum", "/key: "));
    const auto listScale = mgl::importSong(withHead("480", R"(,"key":{"tonic_pc":2,"mode":"no_such_scale"})"), ImportFormat::NoteList);
    const bool atMode = std::any_of(listScale.diagnostics.begin(), listScale.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.path == "/key/mode"; });
    if (listScale.ok() || !atMode) print(listScale);
    CHECK(!listScale.ok() && atMode);
    CHECK(mgl::importSong(withHead("480", R"(,"key":{"tonic_pc":2,"mode":"dorian"})"), ImportFormat::NoteList).ok());
    // (f) planted header-without-place: the old refusal, the message with no place, fails the verdict.
    mgl::ImportResult old;
    mgl::Diagnostic d;
    d.code = "mgl.time.meter_range";
    d.message = "meter denominator 3 is not a power of two <= 64";
    old.diagnostics.push_back(d);
    CHECK(!namesPlace(old, "mgl.time.meter_range", "line 3,"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(note_import_check) {
    if (checkSongs() || checkNotation() || checkPlanIsTheSong() || checkRefusals() || checkLimits() || checkTextAfterTune() ||
        checkOctaveClefAndHeaderPlace())
        return 1;
    std::printf("note_import_check: OK\n");
    return 0;
}
