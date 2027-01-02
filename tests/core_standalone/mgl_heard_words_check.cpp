// Words of a song plan that are heard. Cases: voicing, announce (MG-1518), diatonic, out_of_key (MG-1409),
// upbeat, upbeat_sections, upbeat_without_room (MG-1478), velocity_curve (MG-1519),
// controller_curve (MG-1465), promises, bar_level, scale (MG-1404).
// Prints "mgl_heard_words_check <case>: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/motif.h"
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

// True when every chord of `other` is the chord of `close` with its second voice from the top an octave lower.
// Voices are listed from the highest down.
template <class Chords>
bool secondVoiceDropped(const Chords& close, const Chords& other) {
    if (close.size() != other.size()) return false;
    for (const auto& [start, voices] : close) {
        std::vector<int> expected = voices;
        if (expected.size() < 3 || !other.count(start)) return false;
        expected[1] -= 12;
        std::sort(expected.rbegin(), expected.rend());
        if (other.at(start) != expected) return false;
    }
    return !close.empty();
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
    }
    CHECK(secondVoiceDropped(closeVoices, dropVoices));
    CHECK(!secondVoiceDropped(closeVoices, closeVoices));  // planted failure: VOICING accepted, both songs the same notes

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

// MG-5068: the VOICING text of docs/mgl/grammar.md (it stands there twice) and the program name the same words and shapes.
int voicingPage(const std::string& root) {
    std::ifstream in(root + "/docs/mgl/grammar.md", std::ios::binary);
    std::string page, word;
    while (in >> word) page += word + " ";  // one line, so that a line break in a sentence does not matter
    const auto accepted = [](const std::string& name) {
        return mgl::parseText("MGL 1\nKEY C_MAJOR\nSECTION A 1 BARS\nHARMONY { C; VOICING " + name + " }\n").ok();
    };
    // The words, as the program lists them when it refuses one.
    const auto refused = mgl::parseText("MGL 1\nKEY C_MAJOR\nSECTION A 1 BARS\nHARMONY { C; VOICING WIDE }\n");
    CHECK(!refused.ok());
    CHECK(refused.diagnostics.front().hint == "use CLOSE, OPEN, DROP2, DROP3 or SPREAD");
    for (const char* name : {"CLOSE", "OPEN", "DROP2", "DROP3", "SPREAD"}) CHECK(accepted(name));
    // The sentences of the page, and what the program makes of C4 E4 G4 B4 and of C4 E4 G4.
    struct Row { const char* shape; const char* sentence; std::vector<int> four, three; };
    const Row rows[] = {
        {"close", "counted from the close position below the highest note: `CLOSE`;", {60, 64, 67, 71}, {60, 64, 67}},
        {"open", "`OPEN` puts the second voice from the bottom an octave up;", {60, 76, 67, 71}, {60, 76, 67}},
        {"drop2", "`DROP2` and `DROP3` put the second or third voice from the top an octave down", {60, 64, 55, 71}, {60, 52, 67}},
        {"drop3", "(on three voices `DROP3` puts both the second and the third voice from the top an octave down,", {60, 52, 67, 71}, {48, 52, 67}},
        {"spread", "`SPREAD` puts the lowest voice an octave down.", {48, 64, 67, 71}, {48, 64, 67}}};
    std::vector<std::string> twice = {
        "\"VOICING\" ( CLOSE | OPEN | DROP2 | DROP3 | SPREAD )",
        "Only a chord of three or more different notes that start together takes a shape (an octave is no new note).",
        "A chord without room in the track's `REGISTER`, or whose new notes would meet a note that still sounds, stays as the engine played it."};
    for (const Row& row : rows) {
        twice.push_back(row.sentence);
        for (const auto& want : {row.four, row.three}) {
            std::vector<Note> notes;
            for (const int pitch : {60, 64, 67, 71})
                if (notes.size() < want.size()) notes.push_back(noteAt(0, 480, pitch));
            CHECK(mgl::applyVoicing(notes, row.shape, 0, 127) == 1);
            for (std::size_t i = 0; i < notes.size(); ++i) CHECK(notes[i].pitch == want[i]);
        }
        std::vector<Note> octave = {noteAt(0, 480, 60), noteAt(0, 480, 64), noteAt(0, 480, 72)};
        CHECK(mgl::applyVoicing(octave, row.shape, 0, 127) == 0 && octave[1].pitch == 64);
    }
    for (const std::string& text : twice) {
        const std::size_t first = page.find(text);
        if (first == std::string::npos || page.find(text, first + 1) == std::string::npos) {
            std::fprintf(stderr, "docs/mgl/grammar.md lacks, in one of its two places: %s\n", text.c_str());
            return 1;
        }
    }
    std::printf("mgl_heard_words_check voicing_page: OK\n");
    return 0;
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

// The pitches of theme or phrase M of a plan (-1 = rest); empty when the plan is refused.
std::vector<int> motifOf(const std::string& plan) {
    const auto parsed = mgl::parseText("MGL 1\n" + plan);
    if (!parsed.ok()) return {};
    const auto r = mgl::resolveMotifs(*parsed.document);
    std::vector<int> out;
    if (!r.ok()) return out;
    for (const auto& n : r.phrases.count("M") ? r.phrases.at("M").notes : r.motifs.at("M").notes) out.push_back(n.pitch.value_or(-1));
    return out;
}

// DIATONIC moves a theme by scale steps.
int diatonic() {
    using P = std::vector<int>;
    const auto inKey = [](const std::string& key, const std::string& motif, const std::string& move) {
        return motifOf((key.empty() ? "" : "KEY " + key + "\n") + "THEME M { MOTIF " + motif + "; TRANSFORM " + move + " }\n");
    };
    CHECK(inKey("C_MAJOR", "C5 E5 G5", "DIATONIC 1") == (P{74, 77, 81}));   // D5 F5 A5
    CHECK(inKey("C_MAJOR", "C5 E5 G5", "DIATONIC -1") == (P{71, 74, 77}));  // B4 D5 F5
    CHECK(inKey("C_MAJOR", "C5 E5 G5", "DIATONIC 0") == (P{72, 76, 79}));
    CHECK(inKey("C_MAJOR", "C5 E5 G5", "DIATONIC 7") == (P{84, 88, 91}));
    CHECK(inKey("C_MAJOR", "C#5 R G5", "DIATONIC 1") == (P{75, -1, 81}));  // C#5 keeps its distance from the C below it
    CHECK(inKey("", "C5 E5 G5", "DIATONIC 1") == (P{74, 77, 81}));         // without KEY the song is in C major
    CHECK(inKey("G_MAJOR", "E5 D5", "DIATONIC 1") == (P{78, 76}));         // F#5 E5
    CHECK(inKey("A_MINOR_PENTATONIC", "C5 E5", "DIATONIC 1") == (P{74, 79}) && inKey("A_MINOR_PENTATONIC", "E5 E5", "DIATONIC 2") == (P{81, 81}));
    // In a phrase and in a theme made from another one.
    CHECK(motifOf("KEY C_MAJOR\nTHEME A { MOTIF C5 E5 }\nPHRASE M { A; A DIATONIC 2 }\n") == (P{72, 76, 76, 79}));
    CHECK(motifOf("KEY C_MAJOR\nTHEME A { MOTIF C5 E5 }\nTHEME M FROM A { TRANSFORM DIATONIC 1; TRANSFORM RETROGRADE }\n") == (P{77, 74}));

    // The lengths and rests stay.
    const std::string body = "KEY C_MAJOR\nTHEME M { MOTIF C5 R G5; RHYTHM 1/4 1/8 3/8; TRANSFORM DIATONIC 1 }\n";
    const auto parsed = mgl::parseText("MGL 1\n" + body);
    CHECK(parsed.ok());
    const auto found = mgl::resolveMotifs(*parsed.document);
    const auto& notes = found.motifs.at("M").notes;
    CHECK(notes.size() == 3 && notes[0].length == Rational(1, 4) && notes[1].length == Rational(1, 8) && !notes[1].pitch && notes[2].length == Rational(3, 8));

    // Refused: out of the MIDI range, more than 127 steps, no number, and a number the other moves do not know.
    const auto refusal = [](const std::string& move) {
        const auto p = mgl::parseText("MGL 1\nTHEME M { MOTIF G9; TRANSFORM " + move + " }\n");
        const auto ds = p.ok() ? mgl::resolveMotifs(*p.document).diagnostics : p.diagnostics;
        return ds.empty() ? std::string() : ds.front().code;
    };
    CHECK(refusal("DIATONIC 1") == "mgl.motif.range" && refusal("DIATONIC 128") == "mgl.motif.argument");
    CHECK(refusal("DIATONIC -128") == "mgl.motif.argument" && refusal("DIATONIC X").rfind("mgl.parse.", 0) == 0);

    // The text form and the JSON form both carry the move.
    const auto text = mgl::formatText(*parsed.document);
    CHECK(text.ok() && text.text->find("TRANSFORM DIATONIC 1") != std::string::npos);
    CHECK(mgl::sameAst(*mgl::parseText(*text.text).document, *parsed.document));
    const std::string json = mgl::toJson(*parsed.document).dump();
    CHECK(json.find("\"op\":\"diatonic\"") != std::string::npos && json.find("\"steps\":1") != std::string::npos);
    const auto loaded = mgl::loadJson(json);
    CHECK(loaded.ok() && mgl::sameAst(*loaded.document, *parsed.document));
    mgl::Document wrong = *parsed.document;
    wrong.themes[0].transforms[0].op = "transpose";
    CHECK(!mgl::resolveMotifs(wrong).ok() && !mgl::formatText(wrong).ok());

    // It sounds: the song has the moved notes, and a move by 0 gives the song without the word.
    const std::string head = "MGL 1\nKEY C_MAJOR\nMETER 3/4\nSECTION A 1 BARS\n", track = "TRACK L { ROLE LEAD; THEME M }\n";
    const auto song = [&](const std::string& move) { return play(head + "THEME M { MOTIF C5 E5 G5" + move + " }\n" + track); };
    const auto up = song("; TRANSFORM DIATONIC 1"), same = song("; TRANSFORM DIATONIC 0"), without = song("");
    CHECK(up.ok() && same.ok() && without.ok());
    P heard;
    for (const auto& n : up.composition->tracks[0].notes) heard.push_back(n.pitch);
    CHECK(heard == (P{74, 77, 81}));
    CHECK(songHash(*same.composition) == songHash(*without.composition));

    std::printf("mgl_heard_words_check diatonic: OK\n");
    return 0;
}

// TRANSPOSE out of the key is named once, and the song stays the same.
int outOfKey() {
    const std::string code = "mgl.motif.out_of_key";
    const auto texts = [&](const std::string& plan) {
        std::vector<std::string> out;
        const auto r = play("MGL 1\n" + plan + "SECTION S 1 BARS\n");
        if (!r.ok()) return std::vector<std::string>{"refused"};
        for (const auto& d : r.diagnostics)
            if (d.code == code && d.severity == mgl::Severity::Warning) out.push_back(d.path + " " + d.message);
        return out;
    };
    using S = std::vector<std::string>;
    const std::string c = "KEY C_MAJOR\n", m = "THEME M { MOTIF C5 E5 G5; TRANSFORM ";
    CHECK(texts(c + m + "TRANSPOSE 2 }\n") == (S{"/themes/0/transforms/0 TRANSPOSE moves 'M' out of the key: F#5"}));
    CHECK(texts(c + m + "TRANSPOSE 12 }\n").empty() && texts(c + m + "DIATONIC 1 }\n").empty());
    CHECK(texts(m + "TRANSPOSE 2 }\n").empty());  // no KEY, no warning
    // Moves directly after one another count as one; a move in between parts them.
    CHECK(texts(c + m + "TRANSPOSE 1; TRANSFORM TRANSPOSE -1 }\n").empty());
    CHECK(texts(c + m + "TRANSPOSE 1; TRANSFORM TRANSPOSE 1 }\n") == (S{"/themes/0/transforms/0 TRANSPOSE moves 'M' out of the key: F#5"}));
    CHECK(texts(c + m + "RETROGRADE; TRANSFORM TRANSPOSE 2 }\n") == (S{"/themes/0/transforms/1 TRANSPOSE moves 'M' out of the key: F#5"}));
    // A key the plan changes to counts, and a note that was outside before is not named.
    CHECK(texts(c + m + "TRANSPOSE 2 }\nHARMONY { C | C; MODULATE G_MAJOR AT BAR 2 }\n").empty());
    CHECK(texts(c + "THEME M { MOTIF F#5 C5; TRANSFORM TRANSPOSE 2 }\n").empty());
    // At most eight different notes, then how many more. One semitone up from two octaves of white keys gives ten black ones.
    const auto many = texts(c + "THEME M { MOTIF C4 D4 F4 G4 A4 C5 D5 F5 G5 A5 A5; TRANSFORM TRANSPOSE 1 }\n");
    CHECK(many == (S{"/themes/0/transforms/0 TRANSPOSE moves 'M' out of the key: C#4, D#4, F#4, G#4, A#4, C#5, D#5, F#5 and 2 more"}));
    // One warning for a theme that is used twice; a move in a phrase is named at the phrase.
    const std::string sections = "SECTION A 1 BARS\n", twice = "TRACK L { ROLE LEAD; THEME M }\nTRACK K { ROLE LEAD; THEME M }\n";
    CHECK(texts(c + sections + m + "TRANSPOSE 2 }\n" + twice).size() == 1);
    CHECK(texts(c + "THEME M { MOTIF C5 E5 }\nPHRASE P { M; M TRANSPOSE 2 }\n") == (S{"/phrases/0/items/1/transforms/0 TRANSPOSE moves 'M' out of the key: F#5"}));
    // The check of the plan says the same, the notes are the ones of the move, and other readers of a plan stay silent.
    const auto parsed = mgl::parseText("MGL 1\n" + c + m + "TRANSPOSE 2 }\n");
    CHECK(parsed.ok());
    const auto report = mgl::previewCompile(*parsed.document);
    CHECK(std::count_if(report.diagnostics.begin(), report.diagnostics.end(), [&](const mgl::Diagnostic& d) { return d.code == code; }) == 1);
    CHECK(motifOf(c + m + "TRANSPOSE 2 }\n") == (std::vector<int>{74, 78, 81}));
    CHECK(mgl::resolveMotifs(*parsed.document).diagnostics.empty());

    std::printf("mgl_heard_words_check out_of_key: OK\n");
    return 0;
}

// Each note of a track as (start tick, pitch).
using Placed = std::vector<std::pair<Tick, int>>;
Placed placedNotes(const mgl::CompileResult& r, std::size_t track = 0) {
    Placed out;
    for (const auto& n : r.composition->tracks.at(track).notes) out.emplace_back(n.start, n.pitch);
    return out;
}

std::size_t warned(const mgl::CompileResult& r, const std::string& code) {
    return static_cast<std::size_t>(
        std::count_if(r.diagnostics.begin(), r.diagnostics.end(), [&](const mgl::Diagnostic& d) { return d.code == code && d.severity == mgl::Severity::Warning; }));
}

constexpr const char* kPickupEmpty = "mgl.compile.pickup_empty";
constexpr const char* kUpbeatSilent = "mgl.compile.upbeat_silent";
const std::string kCall = "THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 }\n";  // four quarter notes, the first is the upbeat
const std::string kLead = "TRACK L { ROLE LEAD; THEME M }\n";

// The melody starts with its upbeat, without a PATCH.
int upbeat() {
    const std::string head = "MGL 1\nPPQ 480\nPICKUP 1/4\nKEY C_MAJOR\nSECTION A 2 BARS\n";
    const auto r = play(head + kCall + kLead);
    CHECK(r.ok() && warned(r, kPickupEmpty) == 0 && warned(r, kUpbeatSilent) == 0);
    // Bar 1 starts at tick 480. The second upbeat follows without a gap and leads into bar 2; the third one is cut by no section.
    CHECK(placedNotes(r) == (Placed{{0, 67}, {480, 72}, {960, 76}, {1440, 79}, {1920, 67}, {2400, 72}, {2880, 76}, {3360, 79}, {3840, 67}}));
    const auto& first = r.composition->tracks[0].notes.front();
    CHECK(first.start + first.duration == 480);

    // A longer pickup stays silent before the upbeat; an upbeat with a rest in it counts both.
    const auto longer = play("MGL 1\nPPQ 480\nPICKUP 1/2\nSECTION A 1 BARS\n" + kCall + kLead);
    CHECK(longer.ok() && placedNotes(longer) == (Placed{{480, 67}, {960, 72}, {1440, 76}, {1920, 79}, {2400, 67}}));
    const auto rest = play("MGL 1\nPPQ 480\nPICKUP 1/2\nSECTION A 1 BARS\nTHEME M { PICKUP 1/2; MOTIF G4 R C5 E5; RHYTHM 1/4 1/4 1/2 1/2 }\n" + kLead);
    CHECK(rest.ok() && placedNotes(rest) == (Placed{{0, 67}, {960, 72}, {1920, 76}}));
    // An upbeat of rests only is silence: the pickup bar is still empty.
    const auto silence = play("MGL 1\nPICKUP 1/4\nSECTION A 1 BARS\nTHEME M { PICKUP 1/4; MOTIF R C5 E5 G5 }\n" + kLead);
    CHECK(silence.ok() && warned(silence, kPickupEmpty) == 1 && warned(silence, kUpbeatSilent) == 0);

    // A theme that is developed: the first statement is the plain one, at the same place.
    const auto developed = play(head + "THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5; DEVELOPMENT SEQUENTIAL }\n" + kLead);
    CHECK(developed.ok());
    const Placed all = placedNotes(developed);
    CHECK(all.size() == 9 && std::equal(all.begin(), all.begin() + 4, placedNotes(r).begin()) && all[4].first == 1920 && all[5].first == 2400);

    // Plans without the word keep their notes, and the plan check still finds their silent pickup.
    const auto without = play(head + "THEME M { MOTIF G4 C5 E5 G5 }\n" + kLead);
    CHECK(without.ok() && placedNotes(without).front() == (std::pair<Tick, int>{480, 67}) && warned(without, kPickupEmpty) == 1);
    // A theme made from another has no upbeat unless it says so.
    const auto derived = play(head + kCall + "THEME N FROM M { TRANSFORM TRANSPOSE 12 }\nTRACK L { ROLE LEAD; THEME N }\n");
    CHECK(derived.ok() && placedNotes(derived).front() == (std::pair<Tick, int>{480, 79}));

    // Refused, each with its reason.
    const auto refusal = [](const std::string& theme) {
        const auto p = mgl::parseText("MGL 1\n" + theme + "\n");
        if (!p.ok()) return p.diagnostics.front().code;
        const auto m = mgl::resolveMotifs(*p.document);
        return m.ok() ? std::string() : m.diagnostics.front().code + " " + m.diagnostics.front().path + " " + m.diagnostics.front().message;
    };
    const std::string code = "mgl.motif.upbeat /themes/0/pickup theme 'M' cannot have the upbeat ";
    CHECK(refusal("THEME M { MOTIF G4 C5 E5 G5; PICKUP 1/8 }") == code + "1/8: no note or rest ends there");
    CHECK(refusal("THEME M { MOTIF G4 C5 E5 G5; PICKUP 1/1 }") == code + "1/1: the whole theme is that long");
    CHECK(refusal("THEME M { MOTIF G4 C5 E5 G5; PICKUP 2/1 }") == code + "2/1: no note or rest ends there");
    CHECK(refusal("THEME M { MOTIF G4 C5 E5; PICKUP 1/4; METER 3/4 }") == code + "1/4: it also has its own METER");
    CHECK(refusal("THEME M { MOTIF G4 C5; PICKUP 1/4; PICKUP 1/4 }") == "mgl.parse.duplicate_item");

    // The text form and the JSON form both carry the upbeat.
    const auto parsed = mgl::parseText(head + kCall + kLead);
    CHECK(parsed.ok() && parsed.document->themes[0].pickup && parsed.document->themes[0].pickup->toString() == "1/4");
    const auto text = mgl::formatText(*parsed.document);
    CHECK(text.ok() && mgl::sameAst(*mgl::parseText(*text.text).document, *parsed.document));
    const auto loaded = mgl::loadJson(mgl::toJson(*parsed.document).dump());
    CHECK(loaded.ok() && mgl::sameAst(*loaded.document, *parsed.document) && loaded.document->themes[0].pickup);

    std::printf("mgl_heard_words_check upbeat: OK\n");
    return 0;
}

// Beat 1 of the theme is on beat 1 of every section that starts with it.
int upbeatSections() {
    const std::string head = "MGL 1\nPPQ 480\nPICKUP 1/4\nSECTION A 1 BARS\nSECTION B 1 BARS\nSECTION C 1 BARS { ENERGY 0.9 }\n";
    const auto r = play(head + kCall + kLead);
    CHECK(r.ok());
    const Placed notes = placedNotes(r);
    for (const Tick bar : {480, 2400, 4320}) {
        CHECK(std::find(notes.begin(), notes.end(), std::pair<Tick, int>{bar, 72}) != notes.end());         // C5 on beat 1
        CHECK(std::find(notes.begin(), notes.end(), std::pair<Tick, int>{bar + 1440, 67}) != notes.end());  // the last beat leads on
    }
    CHECK(notes.size() == 13);  // one first upbeat, then four notes in each bar
    // A track that enters in B starts on beat 1 and leaves nothing in A. That is the rule, so nobody is warned.
    const auto late = play(head + kCall + "TRACK K { ROLE LEAD; THEME M }\nTRACK L { ROLE LEAD; THEME M; SECTIONS B }\n");
    CHECK(late.ok() && placedNotes(late, 1).front() == (std::pair<Tick, int>{2400, 72}) && warned(late, kUpbeatSilent) == 0);
    // A section may name the theme for itself.
    const auto own = play(head + kCall + "THEME N { MOTIF C4 }\nTRACK L { ROLE LEAD; THEME N; IN B { THEME M } }\n");
    CHECK(own.ok());
    const Placed mixed = placedNotes(own);
    CHECK(std::find(mixed.begin(), mixed.end(), std::pair<Tick, int>{2400, 72}) != mixed.end());

    std::printf("mgl_heard_words_check upbeat_sections: OK\n");
    return 0;
}

// An upbeat without room is named, and the theme starts on its beat 1.
int upbeatWithoutRoom() {
    const std::string body = "SECTION A 1 BARS\nSECTION B 1 BARS\n" + kCall;
    const Placed start = {{0, 72}, {480, 76}, {960, 79}, {1440, 67}};
    const auto none = play("MGL 1\nPPQ 480\n" + body + "TRACK L { ROLE LEAD; THEME M; SECTIONS A }\n");
    CHECK(none.ok() && placedNotes(none) == start && warned(none, kUpbeatSilent) == 1);
    const auto message = [](const mgl::CompileResult& r) {
        for (const auto& d : r.diagnostics)
            if (d.code == kUpbeatSilent) return d.path + " " + d.message;
        return std::string();
    };
    CHECK(message(none) == "/themes/0/pickup the first upbeat of THEME M is not heard: the song has no PICKUP for the upbeat 1/4");
    const auto small = play("MGL 1\nPPQ 480\nPICKUP 1/8\n" + body + kLead);
    CHECK(small.ok() && placedNotes(small).front() == (std::pair<Tick, int>{240, 72}) && warned(small, kPickupEmpty) == 1);
    CHECK(message(small) == "/themes/0/pickup the first upbeat of THEME M is not heard: PICKUP 1/8 is shorter than the upbeat 1/4");
    // Once per theme; not for a track that is silent in bar 1 or a theme that starts later.
    CHECK(warned(play("MGL 1\n" + body + kLead + "TRACK K { ROLE LEAD; THEME M }\n"), kUpbeatSilent) == 1);
    CHECK(warned(play("MGL 1\n" + body + "TRACK L { ROLE LEAD; THEME M; IN A { MUTE } }\n"), kUpbeatSilent) == 0);
    CHECK(warned(play("MGL 1\n" + body + "TRACK L { ROLE LEAD; THEME M; SECTIONS B }\n"), kUpbeatSilent) == 0);
    // With a pickup, a muted track leaves bar 0 empty, and the old warning says so.
    const auto muted = play("MGL 1\nPICKUP 1/4\n" + body + "TRACK L { ROLE LEAD; THEME M; IN A { MUTE } }\n");
    CHECK(muted.ok() && warned(muted, kPickupEmpty) == 1 && warned(muted, kUpbeatSilent) == 0);
    // The check of the plan says the same as making the song.
    const auto parsed = mgl::parseText("MGL 1\n" + body + kLead);
    CHECK(parsed.ok());
    const auto report = mgl::previewCompile(*parsed.document);
    CHECK(std::count_if(report.diagnostics.begin(), report.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == kUpbeatSilent; }) == 1);

    std::printf("mgl_heard_words_check upbeat_without_room: OK\n");
    return 0;
}

// The notes of a track that start in one bar of 4/4 at 480 ticks per quarter note, counted from 0, without locked ones.
std::vector<Note> barNotes(const mgl::CompileResult& r, std::size_t track, int bar) {
    std::vector<Note> out;
    for (const auto& n : r.composition->tracks.at(track).notes)
        if (!n.locked && n.start >= bar * 1920 && n.start < (bar + 1) * 1920) out.push_back(n);
    return out;
}

double meanVelocity(const std::vector<Note>& notes) {
    double sum = 0.0;
    for (const auto& n : notes) sum += n.velocity;
    return sum / static_cast<double>(notes.size());
}

// The same notes in the same order, velocities apart.
bool samePlaces(const std::vector<Note>& a, const std::vector<Note>& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const Note& x, const Note& y) {
        return x.start == y.start && x.duration == y.duration && x.pitch == y.pitch;
    });
}

// A section grows as its VELOCITY says.
int velocityCurve() {
    const auto song = [](const std::string& growItems, const std::string& more = {}, const Composition* base = nullptr) {
        return play("MGL 1\nPPQ 480\nKEY C_MAJOR\nSECTION CALM 2 BARS\nSECTION GROW 8 BARS" + (growItems.empty() ? "" : " { " + growItems + " }") +
                        "\nSECTION AFTER 2 BARS\nHARMONY { C | Am | F | G }\nTHEME M { MOTIF C5 E5 G5 E5 }\n"
                        "TRACK DR { ENGINE drums_rock; ROLE DRUMS }\nTRACK LOW { ENGINE bass_octave; ROLE BASS }\nTRACK L { ROLE LEAD; THEME M }\n" + more,
                    base);
    };
    const auto plain = song("");
    CHECK(plain.ok());
    for (const std::string items : {"", "ENERGY 0.2 TO 0.9; TENSION 0.8"}) {
        const auto r = song((items.empty() ? items : items + "; ") + "VELOCITY 50 TO 100"), flat = song(items);
        CHECK(r.ok() && flat.ok());
        for (std::size_t track = 0; track < 3; ++track) {
            for (int bar = 0; bar < 8; ++bar) {
                const auto notes = barNotes(r, track, 2 + bar);
                CHECK(!notes.empty() && std::abs(meanVelocity(notes) - (50.0 + 50.0 * bar / 7.0)) <= 1.0);
            }
            for (const int bar : {0, 1, 10, 11}) {  // the sections without the word
                const auto with = barNotes(r, track, bar), before = barNotes(flat, track, bar);
                CHECK(samePlaces(with, before));
                for (std::size_t i = 0; i < with.size(); ++i) CHECK(with[i].velocity == before[i].velocity);
            }
        }
    }
    // Only velocities differ, and a louder note of a bar is never softer afterwards.
    const auto grown = song("VELOCITY 50 TO 100");
    for (std::size_t track = 0; track < 3; ++track)
        for (int bar = 2; bar < 10; ++bar) {
            const auto before = barNotes(plain, track, bar), after = barNotes(grown, track, bar);
            CHECK(samePlaces(before, after));
            for (std::size_t i = 0; i < before.size(); ++i)
                for (std::size_t k = 0; k < before.size(); ++k)
                    if (before[i].velocity > before[k].velocity) CHECK(after[i].velocity >= after[k].velocity);
        }
    // One value is the same in every bar.
    const auto level = song("VELOCITY 64");
    CHECK(level.ok());
    for (int bar = 2; bar < 10; ++bar) CHECK(std::abs(meanVelocity(barNotes(level, 0, bar)) - 64.0) <= 1.0);
    CHECK(songHash(*grown.composition) != songHash(*plain.composition));

    // The function alone: accents that do not fit, one bar, an empty bar, notes before the section.
    const auto parsed = mgl::parseText("MGL 1\nPPQ 480\nPICKUP 1/4\nSECTION A 4 BARS\n");
    CHECK(parsed.ok());
    const auto timeline = mgl::buildTimeline(*parsed.document);
    CHECK(timeline.ok());
    const auto tone = [](Tick start, int velocity) {
        Note n;
        n.start = start;
        n.duration = 240;
        n.pitch = 60;
        n.velocity = velocity;
        return n;
    };
    std::vector<Note> few = {tone(0, 30), tone(480, 120), tone(960, 60), tone(1440, 60), tone(2400 + 1920, 10), tone(2400 + 3840, 99)};
    mgl::applyVelocityCurve(few, *timeline.timeline, 1, 4, 90, 120);
    CHECK(few[0].velocity == 90);                                              // the upbeat has the start value
    CHECK(few[1].velocity == 127 && few[2].velocity == few[3].velocity);       // bar 1: the mean is 90, the accent just fits
    CHECK(few[1].velocity + few[2].velocity + few[3].velocity >= 267 && few[1].velocity + few[2].velocity + few[3].velocity <= 273);
    CHECK(few[4].velocity == 110 && few[5].velocity == 120);                   // bar 2 is empty; bars 3 and 4
    std::vector<Note> one = {tone(480, 5), tone(960, 25)};
    mgl::applyVelocityCurve(one, *timeline.timeline, 1, 1, 3, 100);
    CHECK(one[0].velocity == 1 && one[1].velocity == 5);  // one bar: the start value, and nothing below 1

    // Exact notes of the person and locked notes keep their velocity and are not counted.
    const auto exact = song("VELOCITY 50 TO 100", "PATCH TRACK LOW BAR 3 { NOTE C6 AT BAR 3 BEAT 1 LENGTH 1/4 VELOCITY 127 }\n");
    CHECK(exact.ok());
    const auto third = barNotes(exact, 1, 2);
    CHECK(std::count_if(third.begin(), third.end(), [](const Note& n) { return n.pitch == 84 && n.velocity == 127; }) == 1);
    CHECK(third.size() == barNotes(grown, 1, 2).size() + 1);
    Composition base = *plain.composition;
    const std::size_t mine = 4 * 2 + 1;  // the second theme note of bar 3
    base.tracks[2].notes[mine].locked = true;
    base.tracks[2].notes[mine].velocity = 11;
    const auto locked = song("VELOCITY 50 TO 100", {}, &base);
    CHECK(locked.ok());
    const auto& theme = locked.composition->tracks[2].notes;
    CHECK(std::find(theme.begin(), theme.end(), base.tracks[2].notes[mine]) != theme.end());
    CHECK(barNotes(locked, 2, 2).size() == 3 && std::abs(meanVelocity(barNotes(locked, 2, 2)) - 50.0) <= 1.0);

    // Refused: a value outside 1..127, an end without a start.
    const auto refusal = [](const std::string& items) {
        const auto p = mgl::parseText("MGL 1\nSECTION A 4 BARS { " + items + " }\n");
        if (!p.ok()) return p.diagnostics.front().code;
        const auto r = mgl::compile(*p.document, {});
        return r.ok() ? std::string() : r.diagnostics.front().code + " " + r.diagnostics.front().path;
    };
    CHECK(refusal("VELOCITY 0") == "mgl.sem.range /sections/0/velocity" && refusal("VELOCITY 128 TO 3") == "mgl.sem.range /sections/0/velocity");
    CHECK(refusal("VELOCITY 3 TO 128") == "mgl.sem.range /sections/0/velocity_to" && refusal("VELOCITY 3; VELOCITY 4") == "mgl.parse.duplicate_item");
    const auto endOnly = mgl::loadJson("{\"mgl_version\":1,\"sections\":[{\"name\":\"A\",\"bars\":4,\"velocity_to\":90}]}");
    CHECK(endOnly.ok() && !mgl::formatText(*endOnly.document).ok());
    const auto refused = mgl::compile(*endOnly.document, {});
    CHECK(!refused.ok() && refused.diagnostics.front().code == "mgl.sem.contradiction");

    // The text form and the JSON form both carry the curve.
    const auto plan = mgl::parseText("MGL 1\nSECTION A 4 BARS { VELOCITY 50 TO 100 }\nSECTION B 4 BARS { VELOCITY 70 }\n");
    CHECK(plan.ok() && plan.document->sections[0].velocity == 50 && plan.document->sections[0].velocityTo == 100);
    const auto text = mgl::formatText(*plan.document);
    CHECK(text.ok() && text.text->find("VELOCITY 50 TO 100") != std::string::npos && mgl::sameAst(*mgl::parseText(*text.text).document, *plan.document));
    const auto loaded = mgl::loadJson(mgl::toJson(*plan.document).dump());
    CHECK(loaded.ok() && mgl::sameAst(*loaded.document, *plan.document) && loaded.document->sections[0].velocityTo == 100);

    std::printf("mgl_heard_words_check velocity_curve: OK\n");
    return 0;
}

// The events of one controller of a track, read from the MIDI file that the song is written to.
std::vector<ControlEvent> exported(const mgl::CompileResult& r, const std::string& track, int controller) {
    std::vector<ControlEvent> out;
    const auto file = midi::readSmf(midi::writeSmf(midi::compositionToSmf(*r.composition)));
    midi::ImportReport report;
    const auto back = file ? midi::smfToComposition(file.value(), report) : Result<Composition>::fail("test", "unreadable");
    if (!back) return out;
    for (const auto& t : back->tracks)
        if (t.name == track)
            for (const auto& e : t.controls)
                if (e.type == ControlType::ControlChange && e.a == controller) out.push_back(e);
    return out;
}

// A controller moves over a section in one line of the plan.
int controllerCurveCase() {
    const auto song = [](const std::string& blocks, const std::string& more = {}, const Composition* base = nullptr) {
        return play("MGL 1\nPPQ 480\nKEY C_MAJOR\nSECTION INTRO 1 BARS\nSECTION BUILD 2 BARS\nSECTION DROP 1 BARS\nHARMONY { C | Am | F | G }\n"
                    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; CHANNEL 4" + blocks + " }\n" + more,
                    base);
    };
    using Events = std::vector<ControlEvent>;
    const auto cc = [](Tick tick, int controller, int value) { return ControlEvent{tick, ControlType::ControlChange, controller, value}; };
    const auto plain = song("");
    const auto up = song("; IN BUILD { CC 74 = 20 TO 110 }");
    CHECK(plain.ok() && up.ok() && exported(plain, "PAD", 74).empty());

    // BUILD is bars 2 and 3: ticks 1920 to 5760.
    const Events rise = exported(up, "PAD", 74);
    CHECK(rise.size() > 2 && rise.front() == cc(1920, 74, 20) && rise.back().b == 110 && rise.back().tick < 5760);
    for (std::size_t i = 1; i < rise.size(); ++i) {
        CHECK(rise[i].tick >= rise[i - 1].tick + 60 && rise[i].b > rise[i - 1].b);  // only rises, at most eight per quarter note
        const double line = 20.0 + 90.0 * static_cast<double>(rise[i].tick - 1920) / (3840 - 60);
        CHECK(std::abs(rise[i].b - line) <= 0.5001);
    }
    CHECK(up.composition->tracks[0].channel == 3);
    CHECK(up.composition->tracks[0].notes == plain.composition->tracks[0].notes);  // no note changes
    const Events fall = exported(song("; IN BUILD { CC 11 = 100 TO 0 }"), "PAD", 11);
    CHECK(fall.front() == cc(1920, 11, 100) && fall.back().b == 0);
    for (std::size_t i = 1; i < fall.size(); ++i) CHECK(fall[i].b < fall[i - 1].b);

    // One value is one event; two sections have their own events, also when the value is the same.
    CHECK(exported(song("; IN BUILD { CC 1 = 64 }"), "PAD", 1) == (Events{cc(1920, 1, 64)}));
    CHECK(exported(song("; IN BUILD { CC 1 = 64 TO 64 }"), "PAD", 1) == (Events{cc(1920, 1, 64)}));
    CHECK(exported(song("; IN BUILD { CC 1 = 64 }; IN DROP { CC 1 = 64 }"), "PAD", 1) == (Events{cc(1920, 1, 64), cc(5760, 1, 64)}));
    const auto two = song("; IN BUILD { CC 1 = 0 TO 5; CC 74 = 9 }");
    CHECK(exported(two, "PAD", 1).size() == 6 && exported(two, "PAD", 74).size() == 1);

    // The function alone: a section without room for two events has the end value at its start.
    CHECK(mgl::controllerCurve({74, 20, 110}, 100, 130, 480) == (Events{cc(100, 74, 110)}));
    CHECK(mgl::controllerCurve({74, 20, 110}, 100, 161, 480) == (Events{cc(100, 74, 20), cc(160, 74, 110)}));

    // A section has one name, so a curve belongs to one place of the song: the same name twice is refused as before.
    const auto twice = mgl::parseText("MGL 1\nSECTION A 1 BARS\nSECTION A 1 BARS\n");
    CHECK(twice.ok());
    const auto twiceMade = mgl::compile(*twice.document, {});
    CHECK(!twiceMade.ok() && twiceMade.diagnostics.front().code == "mgl.sem.duplicate_name");

    // A muted track still moves the controller. A locked track stays as it is.
    const auto muted = song("; IN BUILD { MUTE; CC 74 = 20 TO 110 }");
    CHECK(muted.ok() && exported(muted, "PAD", 74) == rise);
    Composition base = *plain.composition;
    base.tracks[0].locked = true;
    const auto locked = song("; IN BUILD { CC 74 = 20 TO 110 }", {}, &base);
    CHECK(locked.ok() && locked.composition->tracks[0] == base.tracks[0]);

    // Exact events of the person win; clearing the controls of a bar clears the curve there.
    const auto exact = exported(song("; IN BUILD { CC 74 = 20 TO 110 }", "PATCH TRACK PAD BARS 2..3 { CC 74 = 99 AT BAR 2; CC 74 = 5 AT BAR 3 }\n"), "PAD", 74);
    CHECK(exact.front() == cc(1920, 74, 99) && std::count(exact.begin(), exact.end(), cc(3840, 74, 5)) == 1);
    CHECK(std::count_if(exact.begin(), exact.end(), [](const ControlEvent& e) { return e.tick == 1920 || e.tick == 3840; }) == 2);
    CHECK(exact.size() >= rise.size());
    const auto cleared = exported(song("; IN BUILD { CC 74 = 20 TO 110 }", "PATCH TRACK PAD BAR 3 { CLEAR CONTROLS }\n"), "PAD", 74);
    CHECK(!cleared.empty() && cleared.front() == rise.front() && cleared.back().tick < 3840);

    // Refused: numbers and values that a controller does not have, and the same controller twice.
    const auto refusal = [](const std::string& items) {
        const auto p = mgl::parseText("MGL 1\nSECTION A 1 BARS\nTRACK T { IN A { " + items + " } }\n");
        if (!p.ok()) return p.diagnostics.front().code;
        const auto r = mgl::compile(*p.document, {});
        return r.ok() ? std::string() : r.diagnostics.front().code + " " + r.diagnostics.front().path;
    };
    const std::string at = " /tracks/0/overrides/0/controllers/";
    CHECK(refusal("CC 120 = 1") == "mgl.sem.range" + at + "0/controller" && refusal("CC -1 = 1") == "mgl.sem.range" + at + "0/controller");
    CHECK(refusal("CC 7 = 128") == "mgl.sem.range" + at + "0/from" && refusal("CC 7 = 1 TO 128") == "mgl.sem.range" + at + "0/to");
    CHECK(refusal("CC 7 = 1; CC 7 = 2") == "mgl.arr.duplicate_override" + at + "1");

    // The text form and the JSON form both carry the curves.
    const auto plan = mgl::parseText("MGL 1\nSECTION A 1 BARS\nTRACK T { IN A { CC 74 = 20 TO 110; CC 1 = 3 } }\n");
    CHECK(plan.ok() && plan.document->tracks[0].overrides[0].controllers.size() == 2);
    const auto text = mgl::formatText(*plan.document);
    CHECK(text.ok() && text.text->find("CC 74 = 20 TO 110") != std::string::npos && mgl::sameAst(*mgl::parseText(*text.text).document, *plan.document));
    const auto loaded = mgl::loadJson(mgl::toJson(*plan.document).dump());
    CHECK(loaded.ok() && mgl::sameAst(*loaded.document, *plan.document) && loaded.document->tracks[0].overrides[0].controllers[0].to == 110);

    std::printf("mgl_heard_words_check controller_curve: OK\n");
    return 0;
}

// The code and path of the first message of a plan that is refused; empty when the plan is fine.
std::string refusalOf(const std::string& plan) {
    const auto p = mgl::parseText("MGL 1\n" + plan);
    if (!p.ok()) return p.diagnostics.front().code;
    const auto r = mgl::compile(*p.document, {});
    return r.ok() ? std::string() : r.diagnostics.front().code + " " + r.diagnostics.front().path;
}

// The text form and the JSON form both give the same plan again, and the text has these words.
bool keptInBothForms(const std::string& plan, const std::vector<std::string>& words) {
    const auto parsed = mgl::parseText("MGL 1\n" + plan);
    if (!parsed.ok()) return false;
    const auto text = mgl::formatText(*parsed.document);
    const auto json = mgl::loadJson(mgl::toJson(*parsed.document).dump());
    if (!text.ok() || !json.ok() || !mgl::sameAst(*json.document, *parsed.document)) return false;
    const auto again = mgl::parseText(*text.text);
    return again.ok() && mgl::sameAst(*again.document, *parsed.document) &&
           std::all_of(words.begin(), words.end(), [&](const std::string& w) { return text.text->find(w) != std::string::npos; });
}

// A track promises its drum notes and its largest leap. Each break is named with its bar.
int promises() {
    const auto song = [](const std::string& map, const std::string& leap, const std::string& hits, const std::string& line, const Composition* base = nullptr) {
        return play("MGL 1\nPPQ 480\nSECTION A 4 BARS\nTRACK KIT { ROLE DRUMS" + map + " }\nTRACK TOP { ROLE LEAD" + leap + " }\n" +
                        (hits.empty() ? "" : "PATCH TRACK KIT BARS 1..4 { " + hits + " }\n") + (line.empty() ? "" : "PATCH TRACK TOP BARS 1..4 { " + line + " }\n"),
                    base);
    };
    const std::string map = "; DRUM_MAP 36 38 42", leap = "; MAX_LEAP 7", mapPath = "/tracks/0/drum_map", leapPath = "/tracks/1/max_leap";
    const std::string goodHits = "NOTE C2 AT BAR 1 LENGTH 1/4; NOTE D2 AT BAR 2 LENGTH 1/4", badHits = goodHits + "; NOTE C#3 AT BAR 2 BEAT 3 LENGTH 1/4";
    const std::string goodLine = "NOTE C5 AT BAR 1 LENGTH 1/4; NOTE G5 AT BAR 2 LENGTH 1/4", badLine = goodLine + "; NOTE G4 AT BAR 3 LENGTH 1/4";
    const auto only = [](const mgl::CompileResult& r, const std::string& code) {
        for (const auto& d : r.diagnostics)
            if (d.code == code) return d.message;
        return std::string();
    };

    const auto bad = song(map, leap, badHits, badLine);
    CHECK(bad.ok() && warnings(bad, "mgl.compile.drum_map", mapPath) == 1 && warnings(bad, "mgl.compile.max_leap", leapPath) == 1);
    const std::string hit = only(bad, "mgl.compile.drum_map"), step = only(bad, "mgl.compile.max_leap");
    CHECK(hit.find("KIT") != std::string::npos && hit.find("note 49 in bar 2 ") != std::string::npos);
    CHECK(step.find("TOP") != std::string::npos && step.find("from G5 to G4 in bar 3 is 12 semitones") != std::string::npos);
    const auto silent = song("", "", badHits, badLine);  // no promise: no warning, and the same notes
    CHECK(silent.ok() && only(silent, "mgl.compile.drum_map").empty() && only(silent, "mgl.compile.max_leap").empty());
    CHECK(silent.composition->tracks == bad.composition->tracks);

    // Kept promises: every note of the kit, a leap of exactly 7, the highest note of a chord counts.
    const auto kept = song(map, leap, goodHits, goodLine + "; NOTE C3 AT BAR 3 LENGTH 1/4; NOTE A5 AT BAR 3 LENGTH 1/4; NOTE F#5 AT BAR 4 LENGTH 1/4");
    CHECK(kept.ok() && only(kept, "mgl.compile.drum_map").empty() && only(kept, "mgl.compile.max_leap").empty());
    // A rest does not hide a leap.
    const auto rest = song(map, leap, goodHits, "NOTE C5 AT BAR 1 LENGTH 1/4; NOTE C6 AT BAR 4 LENGTH 1/4");
    CHECK(rest.ok() && warnings(rest, "mgl.compile.max_leap", leapPath) == 1 && only(rest, "mgl.compile.max_leap").find("bar 4") != std::string::npos);

    // Locked notes are checked as well.
    Composition base = *silent.composition;
    base.tracks[0].locked = true;
    const auto locked = song(map, "", "", "", &base);
    CHECK(locked.ok() && locked.composition->tracks[0].notes == base.tracks[0].notes && warnings(locked, "mgl.compile.drum_map", mapPath) == 1);

    // More than 20 breaks: 20 are named, then their total.
    const auto many = play("MGL 1\nPPQ 480\nSECTION A 4 BARS\nTHEME HATS { MOTIF C#3 D3 D#3 E3 F3 F#3 G3 G#3; RHYTHM 1/8 1/8 1/8 1/8 1/8 1/8 1/8 1/8 }\nTRACK KIT { ROLE DRUMS; THEME HATS; DRUM_MAP 36 }\n");
    CHECK(many.ok() && many.composition->tracks[0].notes.size() == 32 && warnings(many, "mgl.compile.drum_map", mapPath) == 21);
    CHECK(std::count_if(many.diagnostics.begin(), many.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.message.find("32 breaks in all") != std::string::npos; }) == 1);

    // The same drum note several times in a bar is one warning with the number of times.
    const auto again = song(map, "", "NOTE C#3 AT BAR 1 LENGTH 1/8; NOTE C#3 AT BAR 1 BEAT 2 LENGTH 1/8; NOTE C#3 AT BAR 2 LENGTH 1/8", "");
    CHECK(again.ok() && warnings(again, "mgl.compile.drum_map", mapPath) == 2);
    CHECK(only(again, "mgl.compile.drum_map") == "track KIT: note 49 in bar 1 is not in the DRUM_MAP (2 times)");

    // Refused: numbers outside the range, no number, and a kit on a track that has no drums.
    const auto refusal = [](const std::string& items) { return refusalOf("SECTION A 1 BARS\nTRACK T { " + items + " }\n"); };
    CHECK(refusal("ROLE DRUMS; DRUM_MAP 36 128") == "mgl.sem.range /tracks/0/drum_map/1" && refusal("ROLE DRUMS; DRUM_MAP") == "mgl.parse.expected");
    CHECK(refusal("ROLE LEAD; DRUM_MAP 36") == "mgl.sem.contradiction /tracks/0/drum_map" && refusal("ROLE PERCUSSION; DRUM_MAP 0 127").empty());
    CHECK(refusal("MAX_LEAP 0") == "mgl.sem.range /tracks/0/max_leap" && refusal("MAX_LEAP 128") == "mgl.sem.range /tracks/0/max_leap");
    CHECK(refusal("MAX_LEAP 1").empty() && refusal("MAX_LEAP 127").empty());

    CHECK(keptInBothForms("SECTION A 1 BARS\nTRACK T { ROLE DRUMS; DRUM_MAP 36 38 42; MAX_LEAP 12 }\n", {"DRUM_MAP 36 38 42", "MAX_LEAP 12"}));
    std::printf("mgl_heard_words_check promises: OK\n");
    return 0;
}

// Single bars of a section have their own intensity and polyphony.
int barLevel() {
    const auto song = [](const std::string& items, const std::string& more = {}, const Composition* base = nullptr) {
        return play("MGL 1\nPPQ 480\nKEY C_MAJOR\nSECTION A 2 BARS\nSECTION B 4 BARS" + (items.empty() ? "" : " { " + items + " }") +
                        "\nHARMONY { C | Am | F | G }\nTHEME M { MOTIF C5 E5 G5 E5 }\nTRACK DR { ENGINE drums_rock; ROLE DRUMS }\n"
                        "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\nTRACK L { ROLE LEAD; THEME M }\n" + more,
                    base);
    };
    const auto same = [](const std::vector<Note>& a, const std::vector<Note>& b) {
        return samePlaces(a, b) && std::equal(a.begin(), a.end(), b.begin(), [](const Note& x, const Note& y) { return x.velocity == y.velocity; });
    };
    const auto softer = [](const std::vector<Note>& after, const std::vector<Note>& before) {  // INTENSITY 0.2: 0.68 / 0.8
        return samePlaces(after, before) && std::equal(after.begin(), after.end(), before.begin(), [](const Note& x, const Note& y) {
            return x.velocity == static_cast<int>(std::lround(y.velocity * (0.6 + 0.4 * 0.2) / 0.8));
        });
    };
    const auto plain = song("");
    CHECK(plain.ok());

    // Intensity: only the velocities of bar 3 of section B, which is bar 5 of the song, also after ENERGY and VELOCITY.
    for (const std::string items : {"", "ENERGY 0.2 TO 0.9; VELOCITY 50 TO 100"}) {
        const auto before = song(items), after = song((items.empty() ? items : items + "; ") + "BAR 3 INTENSITY 0.2");
        CHECK(before.ok() && after.ok());
        for (std::size_t track = 0; track < 3; ++track)
            for (int bar = 0; bar < 6; ++bar) {
                const auto was = barNotes(before, track, bar), is = barNotes(after, track, bar);
                CHECK(!was.empty() && (bar == 4 ? softer(is, was) : same(is, was)));
            }
    }
    const auto neutral = song("BAR 3 INTENSITY 0.5");
    CHECK(neutral.ok() && neutral.composition->tracks == plain.composition->tracks);

    // Polyphony: at most that many notes of the bar together; the outer notes stay; the drums and all other bars stay.
    const auto together = [](const std::vector<Note>& notes) {
        std::size_t most = 0;
        for (const auto& n : notes)
            most = std::max(most, static_cast<std::size_t>(std::count_if(notes.begin(), notes.end(), [&](const Note& o) { return o.start <= n.start && n.start < o.end(); })));
        return most;
    };
    const auto pitchesAt = [](const std::vector<Note>& notes, Tick start) {
        std::set<int> out;
        for (const auto& n : notes)
            if (n.start == start) out.insert(n.pitch);
        return out;
    };
    const auto chord = pitchesAt(barNotes(plain, 1, 4), barNotes(plain, 1, 4).front().start);
    CHECK(chord.size() >= 3);
    for (const int voices : {1, 2}) {
        const auto thin = song("BAR 3 POLYPHONY " + std::to_string(voices));
        CHECK(thin.ok());
        for (std::size_t track = 0; track < 3; ++track)
            for (int bar = 0; bar < 6; ++bar)
                if (track == 0 || bar != 4) CHECK(same(barNotes(thin, track, bar), barNotes(plain, track, bar)));
        const auto left = barNotes(thin, 1, 4);
        CHECK(!left.empty() && together(left) == static_cast<std::size_t>(voices));
        CHECK(pitchesAt(left, left.front().start) == (voices == 1 ? std::set<int>{*chord.rbegin()} : std::set<int>{*chord.begin(), *chord.rbegin()}));
    }
    // A range of bars, and both words together.
    const auto two = song("BARS 2..3 INTENSITY 0.2 POLYPHONY 1; BAR 4 POLYPHONY 2");
    CHECK(two.ok() && softer(barNotes(two, 0, 3), barNotes(plain, 0, 3)) && softer(barNotes(two, 0, 4), barNotes(plain, 0, 4)));
    CHECK(together(barNotes(two, 1, 3)) == 1 && together(barNotes(two, 1, 4)) == 1 && together(barNotes(two, 1, 5)) == 2);
    CHECK(same(barNotes(two, 1, 2), barNotes(plain, 1, 2)) && same(barNotes(two, 0, 5), barNotes(plain, 0, 5)));

    // The function alone, on the bar from 1920 to 3840.
    const std::vector<Note> held = {noteAt(0, 3840, 40), noteAt(1920, 1920, 48), noteAt(2400, 480, 64), noteAt(2880, 480, 67)};
    auto one = held;
    mgl::applyBarLevel(one, 1920, 3840, {1, 1, {}, 1}, false);
    CHECK(one.size() == 4 && one[0] == held[0] && one[1].end() == 2400 && one[2] == held[2] && one[3] == held[3]);  // the note from the bar before stays
    auto enough = held;
    mgl::applyBarLevel(enough, 1920, 3840, {1, 1, {}, 2}, false);
    CHECK(enough == held);
    const std::vector<Note> four = {noteAt(1920, 480, 48), noteAt(1920, 480, 52), noteAt(1920, 480, 55), noteAt(1920, 480, 59)};
    const auto leftOf = [&](int voices, bool drums) {
        auto notes = four;
        mgl::applyBarLevel(notes, 1920, 3840, {1, 1, {}, voices}, drums);
        return pitchesAt(notes, 1920);
    };
    CHECK(leftOf(3, false) == (std::set<int>{48, 55, 59}) && leftOf(2, false) == (std::set<int>{48, 59}) && leftOf(1, false) == (std::set<int>{59}));
    CHECK(leftOf(4, false).size() == 4 && leftOf(1, true).size() == 4);

    // Exact and locked notes of the person stay as they are.
    const auto exact = song("BAR 3 INTENSITY 0.2 POLYPHONY 1", "PATCH TRACK PAD BAR 5 { NOTE C7 AT BAR 5 LENGTH 1/1 VELOCITY 127 }\n");
    CHECK(exact.ok());
    const auto fifth = barNotes(exact, 1, 4);
    CHECK(std::count_if(fifth.begin(), fifth.end(), [](const Note& n) { return n.pitch == 96 && n.velocity == 127 && n.duration == 1920; }) == 1);
    CHECK(fifth.size() == barNotes(song("BAR 3 INTENSITY 0.2 POLYPHONY 1"), 1, 4).size() + 1);
    Composition base = *plain.composition;
    base.tracks[1].locked = true;
    const auto locked = song("BAR 3 INTENSITY 0.2 POLYPHONY 1", {}, &base);
    CHECK(locked.ok() && locked.composition->tracks[1] == base.tracks[1]);

    // Refused: bars that the section does not have, a bar with two levels, values outside the range, and a level that says nothing.
    const auto refusal = [](const std::string& items) { return refusalOf("SECTION A 2 BARS\nSECTION B 4 BARS { " + items + " }\n"); };
    const std::string at = " /sections/1/levels/";
    CHECK(refusal("BAR 5 POLYPHONY 1") == "mgl.sem.range" + at + "0/from" && refusal("BAR 0 POLYPHONY 1") == "mgl.sem.range" + at + "0/from");
    CHECK(refusal("BARS 3..2 POLYPHONY 1") == "mgl.sem.range" + at + "0/to" && refusal("BARS 3..9 POLYPHONY 1") == "mgl.sem.range" + at + "0/to");
    CHECK(refusal("BAR 2 INTENSITY 0.1; BARS 1..2 POLYPHONY 1") == "mgl.sem.contradiction" + at + "1");
    CHECK(refusal("BAR 1 INTENSITY 1.5") == "mgl.sem.range" + at + "0/intensity" && refusal("BAR 1 INTENSITY -0.1") == "mgl.sem.range" + at + "0/intensity");
    CHECK(refusal("BAR 1 POLYPHONY 0") == "mgl.sem.range" + at + "0/polyphony" && refusal("BAR 1 POLYPHONY 17") == "mgl.sem.range" + at + "0/polyphony");
    CHECK(refusal("BAR 1") == "mgl.parse.expected" && refusal("BARS 1..4 INTENSITY 1 POLYPHONY 16").empty());
    const auto nothing = mgl::loadJson(R"({"mgl_version":1,"sections":[{"bars":4,"levels":[{"from":1,"to":1}],"name":"A"}]})");
    CHECK(nothing.ok() && mgl::compile(*nothing.document, {}).diagnostics.front().code == "mgl.sem.contradiction");

    CHECK(keptInBothForms("SECTION B 4 BARS { BARS 1..2 INTENSITY 0.2 POLYPHONY 1; BAR 3 POLYPHONY 2; BAR 4 INTENSITY 0.9 }\n",
                          {"BARS 1..2 INTENSITY 0.2 POLYPHONY 1", "BAR 3 POLYPHONY 2", "BAR 4 INTENSITY 0.9"}));
    std::printf("mgl_heard_words_check bar_level: OK\n");
    return 0;
}

// SCALE names the notes of the engines; the chords and key changes stay with KEY.
int scaleBesideKey() {
    const auto song = [](const std::string& scale, const std::string& modulate = {}) {
        return play("MGL 1\nPPQ 480\nKEY A_MINOR\n" + scale + "SECTION A 4 BARS\nHARMONY { i | iv | V | i" + modulate + " }\nTHEME M { MOTIF A4 C5 E5 }\n"
                    "THEME UP FROM M { TRANSFORM DIATONIC 1 }\nTRACK E { ENGINE contour_arch; ROLE LEAD }\nTRACK T { ROLE PIANO; THEME UP }\n");
    };
    const auto chords = [](const mgl::CompileResult& r) {
        std::vector<std::tuple<Tick, std::string, std::vector<int>>> out;
        for (const auto& c : r.composition->chords) out.push_back({c.start, c.symbol, c.pitchClasses});
        return out;
    };
    const auto plain = song(""), blues = song("SCALE BLUES\n"), minor = song("SCALE MINOR\n");
    CHECK(plain.ok() && blues.ok() && minor.ok());
    CHECK(plain.composition->key == (KeySignature{9, "minor"}) && blues.composition->key == plain.composition->key);  // the song is in KEY
    CHECK(blues.composition->keyChanges.empty());
    CHECK(chords(blues) == chords(plain) && !chords(blues).empty());                           // the numerals use the key
    CHECK(blues.composition->tracks[0].notes != plain.composition->tracks[0].notes);           // the engine uses the scale
    CHECK(minor.composition->tracks == plain.composition->tracks && minor.composition->key == plain.composition->key);  // the mode of the key, said twice
    const auto first = [](const mgl::CompileResult& r) {
        std::vector<int> out;
        for (std::size_t i = 0; i < 3; ++i) out.push_back(r.composition->tracks[1].notes.at(i).pitch);
        return out;
    };
    CHECK(first(plain) == (std::vector<int>{71, 74, 77}) && first(blues) == (std::vector<int>{72, 74, 79}));  // one step up: B D F, and C D G in A blues

    // DEVELOPMENT moves the theme by steps of the scale.
    const auto develop = [](const std::string& scale) {
        return play("MGL 1\nKEY A_MINOR\n" + scale + "SECTION A 4 BARS\nTHEME M { MOTIF A4 C5 E5; DEVELOPMENT SEQUENTIAL }\nTRACK T { ROLE LEAD; THEME M }\n");
    };
    const auto inMinor = develop(""), inBlues = develop("SCALE BLUES\n");
    CHECK(inMinor.ok() && inBlues.ok() && inMinor.composition->tracks[0].notes != inBlues.composition->tracks[0].notes);
    const std::set<int> bluesNotes = {9, 0, 2, 3, 4, 7};
    for (const auto& n : inBlues.composition->tracks[0].notes) CHECK(bluesNotes.count(n.pitch % 12) == 1);

    // A scale of five notes: every part is made, and a step up goes to its next note (A C E to C D G).
    const auto five = song("SCALE MINOR_PENTATONIC\n");
    CHECK(five.ok() && !five.composition->tracks[0].notes.empty() && first(five) == (std::vector<int>{72, 74, 79}));

    // Key changes are those of the plan without the scale.
    const auto changed = song("SCALE BLUES\n", "; MODULATE C_MAJOR AT BAR 3; MODULATE A_MINOR AT BAR 4");
    CHECK(changed.ok() && changed.composition->key == (KeySignature{9, "minor"}));
    CHECK(changed.composition->keyChanges == (std::vector<KeyChange>{{2, {0, "major"}}, {3, {9, "minor"}}}));  // score bars count from 0
    CHECK(chords(changed) == chords(song("", "; MODULATE C_MAJOR AT BAR 3; MODULATE A_MINOR AT BAR 4")));

    // Without KEY the tonic is C. An unknown scale and a second SCALE are refused.
    const auto alone = play("MGL 1\nSCALE DORIAN\nSECTION A 1 BARS\n");
    CHECK(alone.ok() && alone.composition->key == KeySignature{});
    const auto up = play("MGL 1\nSCALE DORIAN\nSECTION A 1 BARS\nTHEME M { MOTIF D4 D4 D4 D4 }\nTHEME UP FROM M { TRANSFORM DIATONIC 1 }\n"
                         "TRACK T { ROLE LEAD; THEME UP }\n");
    CHECK(up.ok() && up.composition->tracks[0].notes.at(0).pitch == 63);  // D to E flat: C dorian
    CHECK(refusalOf("KEY A_MINOR\nSCALE BLUE\nSECTION A 1 BARS\n") == "mgl.sem.unknown_scale /scale");
    CHECK(refusalOf("SCALE BLUES\nSCALE MINOR\nSECTION A 1 BARS\n") == "mgl.parse.duplicate_statement" && refusalOf("SCALE\n") == "mgl.parse.expected");

    CHECK(keptInBothForms("KEY A_MINOR\nSCALE BLUES\nSECTION A 1 BARS\n", {"KEY A_MINOR\nSCALE BLUES\n"}));
    std::printf("mgl_heard_words_check scale: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_heard_words_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "voicing") return voicing();
    if (which == "voicing_page" && argc > 2) return voicingPage(argv[2]);
    if (which == "announce") return announce();
    if (which == "diatonic") return diatonic();
    if (which == "out_of_key") return outOfKey();
    if (which == "upbeat") return upbeat();
    if (which == "upbeat_sections") return upbeatSections();
    if (which == "upbeat_without_room") return upbeatWithoutRoom();
    if (which == "velocity_curve") return velocityCurve();
    if (which == "controller_curve") return controllerCurveCase();
    if (which == "promises") return promises();
    if (which == "bar_level") return barLevel();
    if (which == "scale") return scaleBesideKey();
    std::fprintf(stderr, "unknown case '%s'\n", which.c_str());
    return 2;
}
