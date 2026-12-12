// MG-1600 Qt-free check backlog.cap_0220.ac01_abc_json_import_via_mgl: ABC tunes and JSON note lists become an MGL plan
// and the song that plan compiles to. Notes are compared with hand-written tables; values MGL refuses are refused with
// the MGL code; the song follows the plan, so an importer that writes raw notes past MGL fails.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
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
}  // namespace

MG_TEST_MAIN(note_import_check) {
    if (checkSongs() || checkPlanIsTheSong() || checkRefusals()) return 1;
    std::printf("note_import_check: OK\n");
    return 0;
}
