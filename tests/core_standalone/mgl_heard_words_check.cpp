// Words of a song plan that are heard. Cases: voicing, announce (MG-1518).
// Prints "mgl_heard_words_check <case>: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

mgl::CompileResult play(const std::string& plan, const Composition* base = nullptr) {
    const auto parsed = mgl::parseText(plan);
    if (!parsed.ok()) {
        for (const auto& d : parsed.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return {};
    }
    mgl::CompileOptions options;
    options.base = base;
    auto r = mgl::compile(*parsed.document, options);
    if (!r.ok())
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
    return r;
}

std::string songHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

std::size_t warnings(const mgl::CompileResult& r, const std::string& code, const std::string& path) {
    return static_cast<std::size_t>(std::count_if(r.diagnostics.begin(), r.diagnostics.end(), [&](const mgl::Diagnostic& d) {
        return d.code == code && d.path == path && d.severity == mgl::Severity::Warning;
    }));
}

// The different pitch classes of the chords of a track, each at its highest pitch, from the top down.
std::map<Tick, std::vector<int>> voicesOf(const Track& t) {
    std::map<Tick, std::vector<int>> all;
    for (const auto& n : t.notes) all[n.start].push_back(n.pitch);
    for (auto& [start, pitches] : all) {
        std::sort(pitches.rbegin(), pitches.rend());
        std::vector<int> voices;
        for (const int p : pitches)
            if (std::none_of(voices.begin(), voices.end(), [&](int v) { return (v - p) % 12 == 0; })) voices.push_back(p);
        pitches = voices;
    }
    return all;
}

Note noteAt(Tick start, Tick length, int pitch) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    return n;
}

int voicing() {
    // The shapes, on one seventh chord written as B4 G4 E4 C4 with a doubled C3.
    const std::vector<Note> chord = {noteAt(0, 480, 48), noteAt(0, 480, 60), noteAt(0, 480, 64), noteAt(0, 480, 67), noteAt(0, 480, 71)};
    const std::map<std::string, std::vector<int>> want = {{"close", {48, 60, 64, 67, 71}},
                                                          {"open", {48, 60, 76, 67, 71}},
                                                          {"drop2", {48, 60, 64, 55, 71}},
                                                          {"drop3", {48, 60, 52, 67, 71}},
                                                          {"spread", {48, 48, 64, 67, 71}}};
    for (const auto& [shape, pitches] : want) {
        std::vector<Note> notes = chord;
        if (shape == "spread") notes.erase(notes.begin());  // the doubled C3 is where the lowest voice goes
        CHECK(mgl::applyVoicing(notes, shape, 0, 127) == 1);
        const std::size_t skip = chord.size() - notes.size();
        for (std::size_t i = 0; i < notes.size(); ++i) {
            CHECK(notes[i].pitch == pitches[i + skip]);
            CHECK(notes[i].start == 0 && notes[i].duration == 480 && notes[i].velocity == chord[i + skip].velocity);
        }
    }
    // No room: the range, a note that still sounds (G3), and fewer than three different notes.
    std::vector<Note> narrow = chord;
    CHECK(mgl::applyVoicing(narrow, "drop2", 60, 72) == 0 && narrow == chord);
    std::vector<Note> busy = {noteAt(0, 960, 55), noteAt(480, 480, 62), noteAt(480, 480, 67), noteAt(480, 480, 71)};
    const std::vector<Note> busyBefore = busy;
    CHECK(mgl::applyVoicing(busy, "drop2", 52, 71) == 0 && busy == busyBefore);
    std::vector<Note> two = {noteAt(0, 480, 60), noteAt(0, 480, 64), noteAt(0, 480, 72)};
    CHECK(mgl::applyVoicing(two, "drop2", 0, 127) == 0);

    // A song: every chord has the second voice from the top an octave lower than with CLOSE, and another hash.
    const std::string head = "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\n";
    const std::string pad = "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }\n";
    const auto plain = play(head + "HARMONY { C | Am | F | G }\n" + pad);
    const auto close = play(head + "HARMONY { C | Am | F | G; VOICING CLOSE }\n" + pad);
    const auto drop2 = play(head + "HARMONY { C | Am | F | G; VOICING DROP2 }\n" + pad);
    CHECK(plain.ok() && close.ok() && drop2.ok());
    CHECK(songHash(*close.composition) != songHash(*drop2.composition));
    CHECK(plain.composition->tracks[0].notes.size() == drop2.composition->tracks[0].notes.size());
    CHECK(warnings(drop2, mgl::kNoEffectCode, "/harmonies/0/voicing") == 0);
    const auto closeVoices = voicesOf(close.composition->tracks[0]), dropVoices = voicesOf(drop2.composition->tracks[0]);
    CHECK(closeVoices.size() == dropVoices.size() && closeVoices.size() >= 4);
    for (const auto& [start, voices] : closeVoices) {
        CHECK(voices.size() >= 3 && voices.front() - voices.back() < 12);
        std::vector<int> expected = voices;
        expected[1] -= 12;
        std::sort(expected.rbegin(), expected.rend());
        CHECK(dropVoices.at(start) == expected);
    }

    // Locked notes win: the first chord is locked in its close position and stays when the song is made again with DROP2.
    Composition base = *close.composition;
    std::vector<Note> locked;
    for (auto& n : base.tracks[0].notes)
        if (n.start == base.tracks[0].notes.front().start) {
            n.locked = true;
            locked.push_back(n);
        }
    const auto again = play(head + "HARMONY { C | Am | F | G; VOICING DROP2 }\n" + pad, &base);
    CHECK(again.ok() && locked.size() >= 3);
    for (const Note& n : locked) {
        const auto& notes = again.composition->tracks[0].notes;
        CHECK(std::find(notes.begin(), notes.end(), n) != notes.end());
    }
    // The goal of a cadence wins: it is met with the voicing as without it.
    for (const std::string voicingWord : {"", "VOICING DROP2; "}) {
        const auto r = play(head + "HARMONY { C | F | G | C; " + voicingWord + "CADENCE AUTHENTIC }\n" + pad);
        CHECK(r.ok());
        for (const auto& x : r.diagnostics) CHECK(x.severity != mgl::Severity::Warning || x.path.find("/cadences") == std::string::npos);
    }

    // The word does nothing: no chord track, and a range without room.
    const auto alone = play(head + "HARMONY { C | Am | F | G; VOICING DROP2 }\nTRACK B { ENGINE bass_octave; ROLE BASS }\n");
    CHECK(alone.ok() && warnings(alone, mgl::kNoEffectCode, "/harmonies/0/voicing") == 1);
    const auto tight = play(head + "HARMONY { C | Am | F | G; VOICING SPREAD }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C4..E5 }\n");
    CHECK(tight.ok() && warnings(tight, mgl::kNoEffectCode, "/harmonies/0/voicing") == 1);

    std::printf("mgl_heard_words_check voicing: OK\n");
    return 0;
}

std::size_t notesWith(const std::vector<mgl::Diagnostic>& found, const std::string& code) {
    return static_cast<std::size_t>(
        std::count_if(found.begin(), found.end(), [&](const mgl::Diagnostic& d) { return d.code == code && d.severity == mgl::Severity::Note; }));
}

// The person is told that a plan with VOICING now sounds different.
int announce() {
    const std::string head = "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\n", chords = "HARMONY { C | Am | F | G";
    const std::string pad = "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }\n", bass = "TRACK LOW { ENGINE bass_octave; ROLE BASS }\n";
    const std::string with = head + chords + "; VOICING DROP2 }\n" + pad + bass, without = head + chords + " }\n" + pad + bass;
    const std::string unheard = head + chords + "; VOICING DROP2 }\n" + bass;

    // Making the song: one note, and the mark in the song. Without a heard voicing neither.
    const auto made = play(with), plain = play(without), silent = play(unheard);
    CHECK(made.ok() && plain.ok() && silent.ok());
    CHECK(notesWith(made.diagnostics, mgl::kVoicingHeardCode) == 1);
    for (const auto& d : made.diagnostics)
        if (d.code == mgl::kVoicingHeardCode) CHECK(d.message == "VOICING now shapes the chords; songs made before this version sound different");
    CHECK(made.composition->metadata.at(mgl::kVoicingMetadataKey) == "heard");
    for (const auto* r : {&plain, &silent}) {
        CHECK(notesWith(r->diagnostics, mgl::kVoicingHeardCode) == 0);
        CHECK(r->composition->metadata.count(mgl::kVoicingMetadataKey) == 0);
    }

    // Making one region again. `older` is the song as an earlier version saved it: without the mark.
    const char* regionCode = "mgl.tx.voicing_region";
    const auto regenerate = [](const mgl::Project& p, const std::string& track) {
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::RegeneratePhrase;
        op.track = track;
        op.section = "A";
        op.seed = 7;
        return mgl::Transaction{mgl::revisionOf(p), {op}};
    };
    const mgl::Project now{*mgl::parseText(with).document, *made.composition};
    mgl::Project older = now;
    older.score.metadata.erase(mgl::kVoicingMetadataKey);
    const mgl::Project noWord{*mgl::parseText(without).document, *plain.composition};
    const std::vector<std::tuple<mgl::Project, std::string, std::size_t>> cases = {{now, "PAD", 0}, {older, "PAD", 1}, {older, "LOW", 0}, {noWord, "PAD", 0}};
    for (const auto& [project, track, expected] : cases) {
        const auto tx = regenerate(project, track);
        const auto planned = mgl::previewTransaction(project, tx);
        CHECK(planned.ok && notesWith(planned.diagnostics, regionCode) == expected);
        mgl::Project copy = project;
        const auto receipt = mgl::applyTransaction(copy, tx);
        CHECK(receipt.ok && notesWith(receipt.diagnostics, regionCode) == expected);
        CHECK(copy.score.metadata == project.score.metadata);  // an older song stays recognisable
    }

    // Replaying: the same build is not called the same for an older song.
    CHECK(mgl::replayPlan(with, 1).voicingHeard && !mgl::replayPlan(without, 1).voicingHeard);
    const BuildProvenance build{.compiler = "C", .fpMode = "precise", .buildType = "Release", .engineVersion = "midigenesis 1"};
    CHECK(mgl::buildMatch("C", "precise", "Release", "midigenesis 1", build) == "same");
    CHECK(mgl::buildMatch("C", "precise", "Release", "midigenesis 1", build, true) == "different");
    CHECK(mgl::buildMatch("unknown", "precise", "Release", "midigenesis 1", build, true) == "unknown");

    std::printf("mgl_heard_words_check announce: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_heard_words_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "voicing") return voicing();
    if (which == "announce") return announce();
    std::fprintf(stderr, "unknown case '%s'\n", which.c_str());
    return 2;
}
