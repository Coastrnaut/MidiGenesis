// MG-3812: ANCHOR in an IN block of a track. Arguments: the anchored plan, the manifest of the MGL version corpus.
// kept: every anchor is a note of the song at its time, length and pitch; the notes between follow the rules of the
// anchored melody; the other sections keep their notes. refused: a wrong anchor is named with its line. unchanged: the
// plans of the version corpus export the bytes that were recorded before ANCHOR existed.
// Prints "mgl_anchor_notes_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

using namespace mg;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
constexpr Tick kBar = 1920;  // 4/4 at PPQ 480

std::string readText(const std::string& path) {
    auto b = midi::readFileBytes(path);
    return b.ok() ? std::string(b->begin(), b->end()) : std::string();
}

mgl::CompileResult play(const std::string& plan, std::uint64_t seed = 1) {
    const auto parsed = mgl::parseText(plan);
    mgl::CompileResult r;
    if (!parsed.ok()) {
        r.diagnostics = parsed.diagnostics;
        return r;
    }
    mgl::CompileOptions options;
    options.seed = seed;
    return mgl::compile(*parsed.document, options);
}

void print(const std::vector<mgl::Diagnostic>& ds) {
    for (const auto& d : ds) std::fprintf(stderr, "  %s\n", formatDiagnostic(d).c_str());
}

std::string without(std::string text, const std::string& from, const std::string& to) {
    const auto a = text.find(from), b = text.find(to, a);
    return a == std::string::npos || b == std::string::npos ? text : text.erase(a, b + to.size() - a);
}

std::vector<Note> partOf(const Composition& c, const std::string& track, Tick from, Tick to) {
    std::vector<Note> out;
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) out.push_back(n);
    std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const Note& x, const Note& y) {
        return x.start == y.start && x.duration == y.duration && x.pitch == y.pitch && x.velocity == y.velocity;
    });
}

struct Fixed { Tick start, duration; int pitch; };

bool keeps(const std::vector<Note>& notes, const std::vector<Fixed>& anchors) {
    return std::all_of(anchors.begin(), anchors.end(), [&](const Fixed& a) {
        return std::count_if(notes.begin(), notes.end(), [&](const Note& n) { return n.start == a.start && n.duration == a.duration && n.pitch == a.pitch; }) == 1;
    });
}

// One line without a gap or an overlap over [from, to), in the range, no step larger than `leap`.
bool oneLine(const std::vector<Note>& notes, Tick from, Tick to, int low, int high, int leap) {
    Tick at = from;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const Note& n = notes[i];
        if (n.start != at || n.pitch < low || n.pitch > high || (i > 0 && std::abs(n.pitch - notes[i - 1].pitch) > leap)) return false;
        at = n.end();
    }
    return at == to;
}

int kept(const std::string& fixture) {
    const std::string plan = readText(fixture);
    // Worked out by hand from the plan: CHORUS starts at bar 5 of the song; a beat has 480 ticks.
    // F#5 is outside the key, so no melody holds it by chance.
    const std::vector<Fixed> anchors = {{4 * kBar, 960, 69}, {5 * kBar + 720, 240, 74}, {7 * kBar + 480, 480, 78}};
    const std::string bare = without(plan, "  IN CHORUS {", "  } }").insert(plan.find("  IN CHORUS {"), "}");
    const auto before = play(bare);
    if (!before.ok()) print(before.diagnostics);
    CHECK(before.ok() && !keeps(partOf(*before.composition, "LEAD", 4 * kBar, 8 * kBar), anchors));
    for (const std::uint64_t seed : {1u, 2u, 77u}) {
        const auto r = play(plan, seed);
        if (!r.ok()) print(r.diagnostics);
        CHECK(r.ok());
        const auto chorus = partOf(*r.composition, "LEAD", 4 * kBar, 8 * kBar);
        CHECK(keeps(chorus, anchors));
        CHECK(oneLine(chorus, 4 * kBar, 8 * kBar, 60, 84, 7));
        CHECK(chorus.size() > anchors.size() + 4);  // there is a melody around the anchors
        // Everything outside the anchored section is as without anchors.
        const auto plain = play(bare, seed);
        CHECK(plain.ok() && sameNotes(partOf(*r.composition, "LEAD", 0, 4 * kBar), partOf(*plain.composition, "LEAD", 0, 4 * kBar)));
        CHECK(sameNotes(partOf(*r.composition, "LOW", 0, 8 * kBar), partOf(*plain.composition, "LOW", 0, 8 * kBar)));
        CHECK(!sameNotes(chorus, partOf(*plain.composition, "LEAD", 4 * kBar, 8 * kBar)));
        CHECK(sameNotes(chorus, partOf(*play(plan, seed).composition, "LEAD", 4 * kBar, 8 * kBar)));
    }
    // This test notices a moved, a shortened, a transposed and a dropped anchor.
    const auto song = partOf(*play(plan).composition, "LEAD", 4 * kBar, 8 * kBar);
    for (std::size_t i = 0; i < anchors.size(); ++i) {
        const auto place = static_cast<std::size_t>(std::find_if(song.begin(), song.end(), [&](const Note& n) { return n.start == anchors[i].start; }) - song.begin());
        for (int fault = 0; fault < 4; ++fault) {
            auto wrong = song;
            if (fault == 0) wrong[place].start += 120;
            else if (fault == 1) wrong[place].duration -= 1;
            else if (fault == 2) wrong[place].pitch += 12;
            else wrong.erase(wrong.begin() + static_cast<std::ptrdiff_t>(place));
            CHECK(!keeps(wrong, anchors));
        }
    }
    // Velocity as written in a section of neutral loudness; MAX_LEAP is the leap limit; the instrument gives the range without REGISTER.
    const auto quiet = play("MGL 1\nSECTION A 2 BARS\nHARMONY main { C | F }\nTRACK LEAD { ROLE LEAD; INSTRUMENT violin; MAX_LEAP 3;\n"
                            "  IN A { ANCHOR C5 AT BAR 1 LENGTH 1/4 VELOCITY 111; ANCHOR A5 AT BAR 2 BEAT 4 LENGTH 1/4 } }\n");
    if (!quiet.ok()) print(quiet.diagnostics);
    CHECK(quiet.ok());
    const auto line = partOf(*quiet.composition, "LEAD", 0, 2 * kBar);
    CHECK(keeps(line, {{0, 480, 72}, {kBar + 1440, 480, 81}}) && oneLine(line, 0, 2 * kBar, 55, 103, 3));
    CHECK(line.front().velocity == 111 && line.back().velocity == 96);
    // Anchors that fill the section, the first longer than a bar: the melody is the anchors.
    const auto full = play("MGL 1\nSECTION A 2 BARS\nHARMONY main { C | F }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6;\n"
                           "  IN A { ANCHOR G4 AT BAR 1 LENGTH 5/4; ANCHOR A4 AT BAR 2 BEAT 2 LENGTH 3/4 } }\n");
    CHECK(full.ok());
    const auto whole = partOf(*full.composition, "LEAD", 0, 2 * kBar);
    CHECK(whole.size() == 2 && keeps(whole, {{0, 2400, 67}, {2400, 1440, 69}}));
    // An anchor over the change from 4/4 to 3/4 (bars start at 0, 1920 and 3360).
    const auto metre = play("MGL 1\nMETER 4/4\nMETER 3/4 AT BAR 2\nSECTION A 3 BARS\nHARMONY main { C | F }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6;\n"
                            "  IN A { ANCHOR F#5 AT BAR 1 BEAT 4 LENGTH 1/2; ANCHOR G4 AT BAR 3 LENGTH 1/4 } }\n");
    CHECK(metre.ok());
    const auto across = partOf(*metre.composition, "LEAD", 0, 4800);
    CHECK(keeps(across, {{1440, 960, 78}, {3360, 480, 67}}) && oneLine(across, 0, 4800, 60, 84, 7));
    // Text and JSON carry the same anchors.
    const auto parsed = mgl::parseText(plan);
    const auto json = mgl::fromJson(mgl::toJson(*parsed.document));
    const auto text = mgl::parseText(*mgl::formatText(*parsed.document).text);
    CHECK(json.ok() && text.ok());
    CHECK(mgl::toJson(*text.document) == mgl::toJson(*parsed.document) && mgl::toJson(*json.document) == mgl::toJson(*parsed.document));
    const auto fromJson = mgl::compile(*json.document, {});
    CHECK(fromJson.ok() && sameNotes(partOf(*fromJson.composition, "LEAD", 0, 8 * kBar), partOf(*play(plan).composition, "LEAD", 0, 8 * kBar)));
    // ANCHOR is no reserved word.
    CHECK(play("MGL 1\nSECTION ANCHOR 1 BARS\nHARMONY main { C }\nTHEME ANCHOR { MOTIF C5 }\nTRACK ANCHOR { ROLE LEAD; IN ANCHOR { THEME ANCHOR } }\n").ok());
    return 0;
}

struct Wrong {
    std::string anchors;     // from line 7 of the plan
    std::string code;
    int index = 0;           // of the anchor that is named
    int line = 7;
    bool compileOnly = false;
    std::string track = "ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6";
    std::string section = "";
};

int refused() {
    const std::string good = "ANCHOR G4 AT BAR 1 LENGTH 1/4";
    std::vector<Wrong> cases = {
        {"ANCHOR G4 AT BAR 3 LENGTH 1/4", "mgl.sem.range"},
        {"ANCHOR G4 AT BAR 0 LENGTH 1/4", "mgl.sem.range"},
        {good + ";\nANCHOR G4 AT BAR 2 BEAT 4 LENGTH 1/2", "mgl.sem.range", 1, 8},
        {good + ";\nANCHOR G6 AT BAR 2 LENGTH 1/4", "mgl.sem.range", 1, 8},
        {"ANCHOR B3 AT BAR 2 LENGTH 1/4", "mgl.sem.range"},
        {"ANCHOR C2 AT BAR 2 LENGTH 1/4", "mgl.sem.range", 0, 7, false, "ROLE LEAD; INSTRUMENT violin"},
        {"ANCHOR G4 AT BAR 1 LENGTH 1/4 VELOCITY 0", "mgl.sem.range"},
        {"ANCHOR G4 AT BAR 1 LENGTH 1/4 VELOCITY 128", "mgl.sem.range"},
        {"ANCHOR G4 AT BAR 1 BEAT 8/7 LENGTH 1/4", "mgl.time.inexact"},
        {"ANCHOR G4 AT BAR 1 LENGTH 1/256", "mgl.time.inexact"},
        {"ANCHOR G4 AT BAR 1 BEAT 5 LENGTH 1/4", "mgl.time.beat_out_of_bar"},
        {good + ";\nANCHOR A4 AT BAR 1 BEAT 3/2 LENGTH 1/4", "mgl.sem.contradiction", 1, 8},
        {good, "mgl.sem.contradiction", 0, 7, false, "ENGINE drums_rock; ROLE DRUMS"},
        {good, "mgl.sem.contradiction", 0, 7, false, "ENGINE contour_arch; ROLE LEAD", " { ENDING HIT }"},
        {good + ";\nANCHOR C6 AT BAR 1 BEAT 2 LENGTH 1/4", "mgl.compile.engine_failed", 0, 7, true},
    };
    for (const char* other : {"ENGINE arp_up", "THEME M", "PARAM rest = 0.2", "DENSITY 0.5", "VARIATION 0.5", "MUTE"})
        cases.push_back({good + ";\n" + other, "mgl.sem.contradiction"});
    std::string many;
    for (int i = 0; i < 65; ++i) many += "ANCHOR G4 AT BAR " + std::to_string(1 + i / 32 % 2) + " BEAT " + std::to_string(8 + i % 32) + "/8 LENGTH 1/32;\n";
    cases.push_back({many, "mgl.sem.range", 64, 71});
    for (const auto& c : cases) {
        const std::string plan = "MGL 1\nKEY C_MAJOR\nSECTION A 2 BARS" + c.section + "\nHARMONY main { C | F }\nTHEME M { MOTIF C5 }\nTRACK LEAD { " + c.track + "; IN A {\n" +
                                 c.anchors + "\n} }\n";
        const auto parsed = mgl::parseText(plan);
        if (!parsed.ok()) print(parsed.diagnostics);
        CHECK(parsed.ok());
        const std::string place = "/tracks/0/overrides/0/anchors/" + std::to_string(c.index);
        const auto named = [&](const std::vector<mgl::Diagnostic>& ds, bool withLine) {
            return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) {
                return d.severity == mgl::Severity::Error && d.code == c.code && d.path == place && (!withLine || (d.location.line == c.line && d.location.column == 1));
            });
        };
        const auto checked = mgl::validateSemantics(*parsed.document).diagnostics;
        const auto compiled = mgl::compile(*parsed.document, {});
        const auto json = mgl::fromJson(mgl::toJson(*parsed.document));
        CHECK(json.ok());
        const auto fromJson = mgl::compile(*json.document, {});
        const bool right = named(compiled.diagnostics, true) && !compiled.composition && named(fromJson.diagnostics, false) && !fromJson.composition &&
                           (c.compileOnly ? std::none_of(checked.begin(), checked.end(), [](const mgl::Diagnostic& d) { return d.severity == mgl::Severity::Error; })
                                          : named(checked, true));
        if (!right) {
            std::fprintf(stderr, "expected %s at %s, line %d:\n%s", c.code.c_str(), place.c_str(), c.line, plan.c_str());
            print(checked);
            print(compiled.diagnostics);
            return 1;
        }
    }
    return 0;
}

int unchanged(const std::string& manifest) {
    const auto m = Json::parse(readText(manifest));
    CHECK(m.ok());
    const auto dir = std::filesystem::path(pathFromUtf8(manifest)).parent_path();
    int compared = 0;
    for (const Json& e : m.value()["entries"].asArray()) {
        const Json& sha = e["expect"]["smf_sha256"];
        if (!sha.isString() || e["revision"].asString() == "9" || e["revision"].asString() == "10") continue;  // 9: tuned export (mgl.tuning_table), 10: ANCHOR
        const std::string text = readText(pathToUtf8(dir / pathFromUtf8(e["file"].asString())));
        std::optional<mgl::Document> document;
        if (e["form"].asString() == "json") {
            const auto current = mgl::migrateJson(Json::parse(text).value());
            CHECK(current.ok());
            document = mgl::fromJson(*current.json).document;
        } else {
            document = mgl::parseText(text).document;
        }
        CHECK(document);
        mgl::CompileOptions options;
        options.seed = static_cast<std::uint64_t>(e["seed"].asInt(1));
        options.soundRules = 1;  // as the recorder of the corpus (tests/r6/mgl/versions/version_checks.h)
        const auto r = mgl::compile(*document, options);
        CHECK(r.ok());
        const std::string got = sha256Hex(midi::writeSmf(midi::compositionToSmf(*r.composition, midi::SmfExportVersion::V3, nullptr)));
        if (got != sha.asString()) std::fprintf(stderr, "%s: other bytes than recorded\n", e["id"].asString().c_str());
        CHECK(got == sha.asString());
        ++compared;
    }
    CHECK(compared >= 20);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_anchor_notes_check, int argc, char** argv) {
    CHECK(argc == 3);
    if (kept(argv[1]) != 0 || refused() != 0 || unchanged(argv[2]) != 0) return 1;
    std::printf("mgl_anchor_notes_check: OK\n");
    return 0;
}
