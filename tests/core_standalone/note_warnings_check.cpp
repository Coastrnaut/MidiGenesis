// MG-4262 Qt-free check: the warnings that depend on the notes, worked out from a song, are those that its compile gave; and they follow
// the notes when some bars are changed. Prints "note_warnings_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

// The compile's own warnings of the three kinds, in its order.
std::vector<std::string> compileWarnings(const mgl::CompileResult& made) {
    std::vector<std::string> out;
    for (const auto& d : made.diagnostics) {
        const bool ofNotes = d.code == "mgl.compile.tuning_between" ||
                             (d.code == mgl::kNoEffectCode && (d.path.find("/cadences") != std::string::npos || d.path.find("/voicing") != std::string::npos));
        if (d.severity == mgl::Severity::Warning && ofNotes) out.push_back(d.message);
    }
    return out;
}
std::vector<std::string> songWarnings(const mgl::Document& plan, const Composition& song) {
    std::vector<std::string> out;
    for (const auto& w : mgl::noteWarnings(plan, song))
        if (!w.message.empty()) out.push_back(w.message);
    return out;
}
std::string joined(const std::vector<std::string>& all) {
    std::string out;
    for (const auto& w : all) out += w + "\n";
    return out;
}
}  // namespace

MG_TEST_MAIN(note_warnings_check) {
    const std::string head = "MGL 1\nKEY C_MAJOR\n", four = head + "SECTION A 4 BARS\n", goal = four + "HARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n";
    const std::string pad = "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER ";
    const std::string tuned = "SECTION A 1 BARS\nTHEME T { MOTIF C5 C#5 D5; RHYTHM 1/4 1/4 1/2 }\nTRACK L { ROLE LEAD; THEME T }\n";
    // plan, number of warnings
    const std::vector<std::pair<std::string, std::size_t>> cases = {
        {goal + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\n", 0},
        {goal + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C#4..A#4 }\n", 1},
        {goal + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; IN A { DENSITY 0 } }\n", 1},
        {four + "HARMONY { C | Am | F | G; VOICING DROP2 }\n" + pad + "C2..C7 }\n", 0},
        {four + "HARMONY { C | Am | F | G; VOICING SPREAD }\n" + pad + "C4..E5 }\n", 1},
        {head + "TUNING X 0 180 400 500 700 900 1100\n" + tuned, 1},
        {head + "TUNING X 0 90 180 300 400 500 600 700 800 900 1000 1100\n" + tuned, 0},
    };
    for (const auto& [text, number] : cases) {
        const auto read = mgl::parseAny(text);
        CHECK_MSG(read.ok(), text);
        const auto made = mgl::compile(*read.document, mgl::CompileOptions{});
        CHECK_MSG(made.ok(), text);
        const auto told = songWarnings(*read.document, *made.composition);
        CHECK_MSG(told.size() == number, text + joined(told));
        CHECK_MSG(told == compileWarnings(made), text + joined(told) + joined(compileWarnings(made)));
        // Each entry begins as it says, so that a later wording of the same warning can take its place.
        for (const auto& w : mgl::noteWarnings(*read.document, *made.composition)) CHECK_MSG(w.message.empty() || w.message.rfind(w.about, 0) == 0, w.message);
    }

    // No track plays the goal or the chords: that is a warning of the plan alone, which no edit of the notes changes.
    for (const std::string& text : {goal + "TRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n", four + "HARMONY { C | F | G | C; VOICING DROP2 }\nTRACK B { ENGINE bass_octave; ROLE BASS }\n"}) {
        const auto read = mgl::parseAny(text);
        const auto made = mgl::compile(*read.document, mgl::CompileOptions{});
        CHECK_MSG(made.ok() && songWarnings(*read.document, *made.composition).empty(), text);
    }

    // The notes change, the warnings follow: an octave is a chord without room for a voicing, a lead a half tone higher misses its end,
    // and a second note between two degrees is counted.
    const auto changed = [](const std::string& text, auto&& edit) {
        const auto read = mgl::parseAny(text);
        const auto made = mgl::compile(*read.document, mgl::CompileOptions{});
        Composition song = *made.composition;
        for (Track& t : song.tracks) edit(t.notes);
        return songWarnings(*read.document, song);
    };
    const auto flat = changed(cases[3].first, [](std::vector<Note>& notes) {
        for (Note& n : notes) n.pitch = 60;
    });
    CHECK_MSG(flat == std::vector<std::string>{"harmony main: VOICING has no effect (no chord of three notes that start together has room for it)"}, joined(flat));
    const auto off = changed(cases[0].first, [](std::vector<Note>& notes) {
        for (Note& n : notes) n.pitch = 61;
    });
    CHECK_MSG(off == std::vector<std::string>{"CADENCE AUTHENTIC at score bar 4 is declared but not realised: track LEAD misses the cadence target"}, joined(off));
    const auto two = changed(cases[5].first, [](std::vector<Note>& notes) { notes.front().pitch = 73; });
    CHECK_MSG(two.size() == 1 && two[0].rfind("2 note(s) lie between two degrees of TUNING X", 0) == 0, joined(two));

    std::printf("note_warnings_check: OK\n");
    return 0;
}
