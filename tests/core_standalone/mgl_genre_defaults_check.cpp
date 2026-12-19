// MG-3763 Qt-free check: GENRE in an MGL plan fills what the plan leaves open. A track with no ENGINE, THEME, IN
// material or PATCH takes the preset's engine for its role; a track with no INSTRUMENT and no PROGRAM takes the preset's
// instrument. Each fill is a mgl.compile.genre_default note (plan order, ENGINE before INSTRUMENT); nothing stated
// changes; the unrealized GENRE note stays only when nothing was filled; an unknown genre is refused with did-you-mean.
// The no-GENRE byte identity is pinned in tests/cli/mgl_genre.cmake against hashes recorded before the change.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

const std::string kHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n";

mgl::CompileResult compileText(const std::string& text) {
    auto parsed = mgl::parseAny(text);
    check(parsed.ok(), "parses: " + text);
    if (!parsed.ok()) return {};
    return mgl::compile(*parsed.document);
}

std::vector<std::string> genreNotes(const mgl::CompileResult& r) {
    std::vector<std::string> out;
    for (const auto& d : r.diagnostics)
        if (d.code == "mgl.compile.genre_default") {
            check(d.severity == mgl::Severity::Note, "genre_default is a note");
            out.push_back(d.message);
        }
    return out;
}

bool hasUnrealizedGenre(const mgl::CompileResult& r) {
    for (const auto& d : r.diagnostics)
        if (d.code == "mgl.compile.unrealized" && d.path == "/genre") return true;
    return false;
}

const Track* track(const mgl::CompileResult& r, const std::string& name) {
    if (!r.ok()) return nullptr;
    for (const auto& t : r.composition->tracks)
        if (t.name == name) return &t;
    return nullptr;
}

void expectNotes(const mgl::CompileResult& r, const std::vector<std::string>& want, const std::string& what) {
    const auto got = genreNotes(r);
    check(got == want, what + ": genre notes");
    if (got != want)
        for (const auto& g : got) std::printf("  got: %s\n", g.c_str());
}
}  // namespace

MG_TEST_MAIN(mgl_genre_defaults_check) {
    // ---- US1 / SC-001: the funk plan fills both open tracks ----
    {
        const auto r = compileText("MGL 1\nGENRE FUNK\n" + kHead.substr(6) + "TRACK BASS { ROLE BASS }\nTRACK GTR { ROLE GUITAR }\n");
        check(r.ok(), "funk plan compiles");
        expectNotes(r, {"track BASS: ENGINE bass_syncopated from GENRE funk", "track BASS: INSTRUMENT electric_bass (program 33) from GENRE funk",
                        "track GTR: ENGINE gv_ghost_variation from GENRE funk", "track GTR: INSTRUMENT clean_guitar (program 27) from GENRE funk"},
                    "funk");
        const Track* b = track(r, "BASS");
        const Track* g = track(r, "GTR");
        check(b && b->program == 33 && !b->notes.empty(), "BASS plays on program 33");
        check(g && g->program == 27 && !g->notes.empty(), "GTR plays on program 27");
        check(!hasUnrealizedGenre(r), "funk: no unrealized GENRE note once something is filled");
    }
    // ---- a stated PROGRAM is kept; only the engine is filled ----
    {
        const auto r = compileText("MGL 1\nGENRE FUNK\n" + kHead.substr(6) + "TRACK BASS { ROLE BASS; PROGRAM 38 }\nTRACK GTR { ROLE GUITAR }\n");
        expectNotes(r, {"track BASS: ENGINE bass_syncopated from GENRE funk", "track GTR: ENGINE gv_ghost_variation from GENRE funk",
                        "track GTR: INSTRUMENT clean_guitar (program 27) from GENRE funk"},
                    "PROGRAM 38");
        const Track* b = track(r, "BASS");
        check(b && b->program == 38, "PROGRAM 38 kept");
    }
    // ---- a stated ENGINE is kept; only the instrument is filled ----
    {
        const auto r = compileText("MGL 1\nGENRE FUNK\n" + kHead.substr(6) + "TRACK BASS { ROLE BASS; ENGINE bass_octave }\n");
        expectNotes(r, {"track BASS: INSTRUMENT electric_bass (program 33) from GENRE funk"}, "ENGINE kept");
    }
    // ---- a role the preset lacks is untouched; drums take the engine only ----
    {
        const auto r = compileText("MGL 1\nGENRE FUNK\n" + kHead.substr(6) + "TRACK KEYS { ROLE PIANO }\nTRACK D { ROLE DRUMS }\n");
        expectNotes(r, {"track D: ENGINE drums_breakbeat from GENRE funk"}, "KEYS untouched, drums engine only");
        const Track* d = track(r, "D");
        check(d && !d->notes.empty(), "drums play");
        const Track* k = track(r, "KEYS");
        check(k && k->notes.empty(), "KEYS stays empty");
    }
    // ---- the MG-3743 industrial_metal preset gives the distortion guitar ----
    {
        const auto r = compileText("MGL 1\nGENRE INDUSTRIAL_METAL\n" + kHead.substr(6) + "TRACK GTR { ROLE GUITAR }\n");
        expectNotes(r, {"track GTR: ENGINE comp_ostinato from GENRE industrial_metal",
                        "track GTR: INSTRUMENT distortion_guitar (program 30) from GENRE industrial_metal"},
                    "industrial_metal");
        const Track* g = track(r, "GTR");
        check(g && g->program == 30, "distortion guitar program 30");
    }
    // ---- US2: nothing filled keeps the unrealized note ----
    {
        const auto r = compileText("MGL 1\nGENRE FUNK\n" + kHead.substr(6) + "TRACK BASS { ROLE BASS; ENGINE bass_octave; INSTRUMENT synth_bass }\n");
        check(r.ok() && genreNotes(r).empty(), "nothing filled: no genre_default note");
        check(hasUnrealizedGenre(r), "nothing filled: the unrealized GENRE note stays");
    }
    // ---- US2 / AC-2: an unknown genre is refused with did you mean ----
    {
        auto parsed = mgl::parseAny("MGL 1\nGENRE FUNKK\n" + kHead.substr(6) + "TRACK BASS { ROLE BASS }\n");
        bool refused = false;
        if (parsed.ok()) {
            const auto r = mgl::compile(*parsed.document);
            for (const auto& d : r.diagnostics)
                if (d.code == "mgl.sem.unknown_genre" && d.severity == mgl::Severity::Error &&
                    (d.message.find("funk") != std::string::npos || d.hint.find("funk") != std::string::npos))
                    refused = !r.ok();
        } else {
            for (const auto& d : parsed.diagnostics)
                if (d.code == "mgl.sem.unknown_genre") refused = true;
        }
        check(refused, "GENRE FUNKK refused with mgl.sem.unknown_genre naming funk");
    }
    // ---- US3: without GENRE nothing is filled and no genre note appears ----
    {
        const auto r = compileText(kHead + "TRACK BASS { ROLE BASS }\nTRACK GTR { ROLE GUITAR }\n");
        check(r.ok() && genreNotes(r).empty() && !hasUnrealizedGenre(r), "no GENRE: no genre notes");
        const Track* b = track(r, "BASS");
        check(b && b->notes.empty(), "no GENRE: the open BASS stays empty");
    }

    if (failures) {
        std::printf("mgl_genre_defaults_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mgl_genre_defaults_check: OK\n");
    return 0;
}
