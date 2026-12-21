// MG-620 Qt-free harmony-aware themes check: theme/loop warning, FOLLOW HARMONY realization (snap, transpose), lint
// alignment and byte identity. Links only mg_core and runs in every preset including the core-only one.
// Usage: mgl_theme_follow_check <tests/fixtures> ; prints "mgl_theme_follow_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/theme_follow.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::mgl;

namespace {

// Pins of tests/fixtures/round5/pre-repair/pre_repair.json (MG-616), pop_bright_window.mgl, seed 1.
const char* kPopTextSha = "31a074eafc6a83d78b2493c3feb43ae8c9b281264e214fdf77439fe8d7141d9b";
const char* kPopMidiSha = "3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e";
// Version 2 (MG-894): the section ENERGY velocity factor changed this plan's velocities only (version 1 kept above).
const char* kPopMidiShaMg894 = "84bda9f423d57abe944cd58cdb4f1a5e768630a2f09f68d17d025002a989d63c";
// Sound rules 2 (MG-2796): the later statements of HOOK no longer clash with the chorus chords.
const char* kPopMidiShaMg2796 = "27c798b70bfdd99f7e7c9131bfa73bfc9a9a17097756ed143f789c161f318fa4";
const char* kHookLine = "TRACK HOOK_LINE { ROLE LEAD; THEME HOOK; SECTIONS CHORUS_A, CHORUS_B, CHORUS_C }";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    std::erase(s, '\r');  // CRLF checkouts compare equal (as test_mgl_corpus)
    return s;
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    if (at == std::string::npos) return {};
    return text.replace(at, from.size(), to);
}

std::optional<Document> parse(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return *r.document;
}

std::optional<Composition> build(const std::string& text, std::vector<Diagnostic>* ds = nullptr, int soundRules = 2) {
    auto d = parse(text);
    if (!d) return std::nullopt;
    CompileOptions o;
    o.soundRules = soundRules;
    auto r = compile(*d, o);
    if (ds) *ds = r.diagnostics;
    if (!r.ok())
        for (const auto& x : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return r.composition;
}

std::string midiSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) cur = &ch;
    return cur;
}

// docs/lab/songs/fit.py strong_beat_chord_tones for one track (single 4/4 meter, no pickup).
double strongBeatFit(const Composition& c, const Track& t) {
    const Tick ppq = c.timeMap.ppq();
    const Tick bar = ppq * 4;
    int strong = 0, on = 0;
    for (const auto& n : t.notes) {
        const Tick pos = n.start % bar;
        if (pos != 0 && pos != 2 * ppq) continue;
        ++strong;
        const auto* ch = chordAt(c, n.start);
        on += ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), n.pitch % 12) != ch->pitchClasses.end() ? 1 : 0;
    }
    return strong ? double(on) / double(strong) : 0.0;
}

std::size_t count(const std::vector<Diagnostic>& ds, const std::string& code, const std::string& part = {}) {
    std::size_t k = 0;
    for (const auto& d : ds) k += d.code == code && (part.empty() || d.message.find(part) != std::string::npos) ? 1 : 0;
    return k;
}

std::vector<int> pitches(const Track& t) {
    std::vector<int> v;
    for (const auto& n : t.notes) v.push_back(n.pitch);
    return v;
}

std::string plan(const std::string& harmony, const std::string& theme, const std::string& track, int bars = 4, const std::string& key = "C_MAJOR") {
    return "MGL 1\nCOMPOSITION \"T\"\nKEY " + key + "\nTEMPO 100\nMETER 4/4\nSECTION A " + std::to_string(bars) + " BARS { TYPE VERSE }\nHARMONY { " + harmony +
           " }\nTHEME T { " + theme + " }\n" + track + "\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_theme_follow_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mgl_theme_follow_check <tests/fixtures>\n"); return 2; }
    const fs::path root = argv[1];
    const std::string pop = readFile(root / "round5" / "pre-repair" / "pop_bright_window.mgl");
    CHECK_MSG(sha256Hex(pop) == kPopTextSha, "the pinned pre-repair pop copy changed");

    // ---- FR-001 fit predicate ----
    CHECK(themeFitsLoop(Rational(2, 1), Rational(4, 1)));
    CHECK(themeFitsLoop(Rational(8, 1), Rational(4, 1)));
    CHECK(themeFitsLoop(Rational(1, 2), Rational(4, 1)));
    CHECK(!themeFitsLoop(Rational(3, 2), Rational(4, 1)));
    CHECK(!themeFitsLoop(Rational(3, 1), Rational(4, 1)));
    CHECK(!themeFitsLoop(Rational(6, 1), Rational(4, 1)));

    // ---- FR-008 / SC-003: the unfollowed pinned song is byte-identical; baseline fit ----
    const auto before = build(pop, nullptr, 1);  // sound rules 1: the pins are from before MG-2796
    CHECK(before.has_value());
    CHECK_MSG(midiSha(*before) == kPopMidiShaMg894, midiSha(*before));
    CHECK(midiSha(*before) != kPopMidiSha);  // version 1 (before MG-894)
    CHECK_MSG(midiSha(*build(pop)) == kPopMidiShaMg2796, midiSha(*build(pop)));
    const Track* hook0 = track(*before, "HOOK_LINE");
    CHECK(hook0 != nullptr);
    const double fit0 = strongBeatFit(*before, *hook0);
    std::printf("pinned pop HOOK_LINE strong-beat chord fit before: %.3f (%zu notes)\n", fit0, hook0->notes.size());
    CHECK(fit0 < 0.6);

    // ---- FR-001 / SC-001: the validator warns once on the pinned song ----
    {
        auto d = parse(pop);
        CHECK(d.has_value());
        const auto rep = previewCompile(*d);
        CHECK(rep.ok);
        CHECK_MSG(count(rep.diagnostics, "mgl.compile.theme_loop") == 1, std::to_string(count(rep.diagnostics, "mgl.compile.theme_loop")));
        for (const auto& x : rep.diagnostics)
            if (x.code == "mgl.compile.theme_loop") {
                std::printf("validator: %s\n", formatDiagnostic(x).c_str());
                CHECK(x.severity == Severity::Warning);
                CHECK(x.message.find("HOOK") != std::string::npos && x.message.find("chorus") != std::string::npos);
                CHECK(x.message.find("3/2") != std::string::npos && x.message.find("HOOK_LINE") != std::string::npos);
                CHECK(x.hint.find("FOLLOW HARMONY") != std::string::npos);
            }
        std::vector<Diagnostic> cds;
        CHECK(build(pop, &cds).has_value());
        CHECK(count(cds, "mgl.compile.theme_loop") == 1);  // compile and validate agree
    }
    // negatives: fitting themes, engine tracks, muted cells
    {
        const std::string two = plan("C | F | G | C", "MOTIF C5 E5; RHYTHM 1/1 1/1", "TRACK L { ROLE LEAD; THEME T }");
        const std::string eight = plan("C | F | G | C", "MOTIF C5 E5 G5 C6 E5 G5 C5 E5; RHYTHM 1/1 1/1 1/1 1/1 1/1 1/1 1/1 1/1", "TRACK L { ROLE LEAD; THEME T }", 8);
        const std::string eng = plan("C | F | G | C", "MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1", "TRACK L { ENGINE contour_arch; ROLE LEAD; THEME T }");
        const std::string muted = plan("C | F | G | C", "MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1", "TRACK L { ROLE LEAD; THEME T; IN A { MUTE } }");
        const std::string three = plan("C | F | G | C", "MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1", "TRACK L { ROLE LEAD; THEME T }");
        for (const auto* t : {&two, &eight, &eng, &muted}) {
            auto d = parse(*t);
            CHECK(d.has_value());
            CHECK_MSG(count(previewCompile(*d).diagnostics, "mgl.compile.theme_loop") == 0, *t);
        }
        auto d = parse(three);
        CHECK(d.has_value());
        CHECK(count(previewCompile(*d).diagnostics, "mgl.compile.theme_loop") == 1);
    }

    // ---- FR-004 / SC-002: FOLLOW HARMONY snaps strong beats on the pinned hook ----
    const std::string popFollow = replaced(pop, kHookLine, "TRACK HOOK_LINE { ROLE LEAD; THEME HOOK; FOLLOW HARMONY chorus; SECTIONS CHORUS_A, CHORUS_B, CHORUS_C }");
    CHECK(!popFollow.empty());
    {
        std::vector<Diagnostic> ds;
        const auto after = build(popFollow, &ds);
        CHECK(after.has_value());
        const Track* hook1 = track(*after, "HOOK_LINE");
        CHECK(hook1 != nullptr && hook1->notes.size() == hook0->notes.size());
        const double fit1 = strongBeatFit(*after, *hook1);
        std::printf("pinned pop HOOK_LINE strong-beat chord fit with FOLLOW HARMONY: %.3f\n", fit1);
        CHECK(fit1 >= 0.9);
        const Tick ppq = after->timeMap.ppq();
        for (std::size_t i = 0; i < hook1->notes.size(); ++i) {
            const auto& a = hook0->notes[i];
            const auto& b = hook1->notes[i];
            CHECK(a.start == b.start && a.duration == b.duration && a.velocity == b.velocity && a.motifId == b.motifId);
            const Tick pos = a.start % (4 * ppq);
            if (pos != 0 && pos != 2 * ppq) CHECK(a.pitch == b.pitch);  // only strong beats move
            CHECK(std::abs(a.pitch - b.pitch) <= 6);
        }
        for (const auto& t : before->tracks)
            if (t.name != "HOOK_LINE") CHECK_MSG(track(*after, t.name)->notes == t.notes, t.name);  // other tracks untouched
        CHECK(count(ds, "mgl.compile.unrealized", "HOOK_LINE: FOLLOW") == 0);  // FR-006
        CHECK(count(ds, "mgl.compile.no_effect", "HOOK_LINE: FOLLOW") == 0);  // MG-1401: a realised FOLLOW warns nothing
        // FR-007: lint sees the realized pitches
        auto d = parse(popFollow);
        CHECK(d.has_value());
        const auto lint = lintPlan(*d);
        for (const auto& f : lint.findings) CHECK_MSG(!(f.rule == "lint.theme.strong_beat_chord" && f.theme == "HOOK"), formatLintFinding(f));
        auto d0 = parse(pop);
        const auto lint0 = lintPlan(*d0);
        std::size_t strong0 = 0, loop0 = 0;
        for (const auto& f : lint0.findings) {
            strong0 += f.rule == "lint.theme.strong_beat_chord" && f.theme == "HOOK";
            loop0 += f.rule == "lint.theme.loop_length" && f.theme == "HOOK";
        }
        CHECK(strong0 > 0);
        CHECK(loop0 == 1);  // FR-002: the 1.5-bar hook is checked against the loop too
    }
    // locked material is kept: recompiling with FOLLOW HARMONY over a base whose HOOK_LINE is locked keeps its notes exactly
    {
        Composition base = *before;
        for (auto& t : base.tracks)
            if (t.name == "HOOK_LINE") t.locked = true;
        auto d = parse(popFollow);
        CHECK(d.has_value());
        CompileOptions o;
        o.base = &base;
        const auto r = compile(*d, o);
        CHECK(r.ok());
        const Track* kept = track(*r.composition, "HOOK_LINE");
        CHECK(kept != nullptr && kept->notes == track(base, "HOOK_LINE")->notes);
    }
    // the explicit SNAP word gives the same notes as the default
    {
        const auto a = build(popFollow);
        const auto b = build(replaced(popFollow, "FOLLOW HARMONY chorus;", "FOLLOW HARMONY chorus SNAP;"));
        CHECK(a && b && midiSha(*a) == midiSha(*b));
    }
    // transpose mode on the pinned song (reported, not a threshold: the hook is not written over the tonic chord only)
    {
        const auto t = build(replaced(popFollow, "FOLLOW HARMONY chorus;", "FOLLOW HARMONY chorus TRANSPOSE;"));
        CHECK(t.has_value());
        std::printf("pinned pop HOOK_LINE strong-beat chord fit with FOLLOW HARMONY TRANSPOSE: %.3f\n", strongBeatFit(*t, *track(*t, "HOOK_LINE")));
    }

    // ---- FR-004 tie rule ----
    {
        // D4 over C: C4 and E4 are both 2 away. First note: lower (C4). After E4: nearer the previous note (E4).
        const auto a = build(plan("C", "MOTIF D4; RHYTHM 1/1", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY }", 1));
        CHECK(a && pitches(*track(*a, "L")) == std::vector<int>({60}));
        const auto b = build(plan("C", "MOTIF E4 D4; RHYTHM 1/2 1/2", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY }", 1));
        CHECK(b && pitches(*track(*b, "L")) == std::vector<int>({64, 64}));
        // off-beat notes stay: D4 on beat 2
        const auto c = build(plan("C", "MOTIF C4 D4 R; RHYTHM 1/4 1/4 1/2", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY }", 1));
        CHECK(c && pitches(*track(*c, "L")) == std::vector<int>({60, 62}));
    }

    // ---- MG-617 section themes: `IN <SECTION> { THEME ... }` cells follow the harmony and are checked against the loop ----
    {
        const std::string two = "MGL 1\nCOMPOSITION \"T\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 1 BARS { TYPE VERSE }\nSECTION B 1 BARS { TYPE CHORUS }\n"
                                "HARMONY { C }\nTHEME V { MOTIF C4; RHYTHM 1/1 }\nTHEME H { MOTIF D4; RHYTHM 1/1 }\n";
        const auto a = build(two + "TRACK L { ROLE LEAD; FOLLOW HARMONY; IN B { THEME H } }\n");
        CHECK(a && pitches(*track(*a, "L")) == std::vector<int>({60}));  // override-only theme track: D4 snapped to C4
        const auto b = build(two + "TRACK L { ROLE LEAD; THEME V; IN B { THEME H } }\n");
        CHECK(b && pitches(*track(*b, "L")) == std::vector<int>({60, 62}));  // without FOLLOW: unchanged
        auto d = parse("MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | F | G | C }\nTHEME V { MOTIF C5; RHYTHM 1/1 }\n"
                       "THEME H { MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1 }\nTRACK L { ROLE LEAD; THEME V; IN B { THEME H } }\n");
        CHECK(d.has_value());
        const auto rep = previewCompile(*d);
        CHECK(count(rep.diagnostics, "mgl.compile.theme_loop", "THEME H") == 1 && count(rep.diagnostics, "mgl.compile.theme_loop", "THEME V") == 0);
    }

    // ---- FR-005 transpose ----
    {
        const auto t = build(plan("I | IV | V | vi", "MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY main TRANSPOSE }"));
        CHECK(t.has_value());
        const std::vector<int> want = {72, 76, 79, 76, 77, 81, 84, 81, 67, 71, 74, 71, 69, 72, 76, 72};
        CHECK_MSG(pitches(*track(*t, "L")) == want, "transpose I-IV-V-vi");
        CHECK(strongBeatFit(*t, *track(*t, "L")) == 1.0);
        // chromatic root: Bb in C major moves by -2 semitones
        const auto r = build(plan("C | Bb", "MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY main TRANSPOSE }", 2));
        CHECK(r && pitches(*track(*r, "L")) == std::vector<int>({72, 76, 79, 76, 70, 74, 77, 74}));
        // non-scale theme pitch moves with the scale tone below it: C#5 over IV -> F#5
        const auto s = build(plan("C | F", "MOTIF C#5; RHYTHM 1/1", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY main TRANSPOSE }", 2));
        CHECK(s && pitches(*track(*s, "L")) == std::vector<int>({73, 78}));
        // MIDI range: G9 (127) over IV would be C10 (132): folded down an octave
        const auto f = build(plan("C | F", "MOTIF G9; RHYTHM 1/1", "TRACK L { ROLE LEAD; THEME T; FOLLOW HARMONY main TRANSPOSE }", 2));
        CHECK(f && pitches(*track(*f, "L")) == std::vector<int>({127, 120}));
    }

    // ---- edge cases: engine tracks and FOLLOW TRACK are unchanged ----
    {
        const std::string base = plan("C | F | G | C", "MOTIF D5 F5 A5; RHYTHM 1/2 1/4 1/4", "TRACK B { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }");
        const auto a = build(base);
        std::vector<Diagnostic> ds;
        const auto b = build(replaced(base, "REGISTER C2..C3 }", "REGISTER C2..C3; FOLLOW HARMONY main TRANSPOSE }"), &ds);
        CHECK(a && b && midiSha(*a) == midiSha(*b));
        CHECK(count(ds, "mgl.compile.no_effect", "B: FOLLOW") == 1);  // MG-1401: a warning, no longer a compile note
        CHECK(count(ds, "mgl.compile.unrealized", "B: FOLLOW") == 0);
        const std::string themed = plan("C | F | G | C", "MOTIF D5 F5 A5; RHYTHM 1/2 1/4 1/4", "TRACK B { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\nTRACK L { ROLE LEAD; THEME T }");
        const auto c = build(themed);
        std::vector<Diagnostic> ds2;
        const auto e = build(replaced(themed, "THEME T }", "THEME T; FOLLOW TRACK B }"), &ds2);
        CHECK(c && e && midiSha(*c) == midiSha(*e));
        CHECK(count(ds2, "mgl.compile.no_effect", "L: FOLLOW") == 1);  // MG-1401: a warning, no longer a compile note
        CHECK(count(ds2, "mgl.compile.unrealized", "L: FOLLOW") == 0);
    }

    // ---- FR-003 grammar, canonical text and JSON ----
    {
        auto d = parse(replaced(popFollow, "FOLLOW HARMONY chorus;", "FOLLOW HARMONY chorus transpose;"));
        CHECK(d.has_value());
        const TrackStmt* hl = nullptr;
        for (const auto& t : d->tracks)
            if (t.name == "HOOK_LINE") hl = &t;
        CHECK(hl && hl->follow && hl->follow->mode && *hl->follow->mode == FollowMode::Transpose);
        const auto text = formatText(*d);
        CHECK(text.ok() && text.text->find("FOLLOW HARMONY chorus TRANSPOSE") != std::string::npos);
        const auto json = formatSource(*text.text, OutputForm::Json);
        CHECK(json.ok() && json.text->find("\"mode\": \"transpose\"") != std::string::npos);
        auto back = parse(*json.text);
        CHECK(back.has_value());
        const auto text2 = formatText(*back);
        CHECK(text2.ok() && *text2.text == *text.text);
        // no mode word: canonical text unchanged from before this feature
        auto plain = parse(popFollow);
        CHECK(plain.has_value());
        const auto pt = formatText(*plain);
        CHECK(pt.ok() && pt.text->find("FOLLOW HARMONY chorus\n") == std::string::npos && pt.text->find("FOLLOW HARMONY chorus SNAP") == std::string::npos);
        CHECK(pt.text->find("FOLLOW HARMONY chorus") != std::string::npos);
        const auto pj = formatSource(*pt.text, OutputForm::Json);
        CHECK(pj.ok() && pj.text->find("\"mode\": \"snap\"") == std::string::npos && pj.text->find("\"mode\": \"transpose\"") == std::string::npos);
        // a harmony named SNAP keeps its meaning
        auto snapNamed = parseAny("MGL 1\nKEY C_MAJOR\nSECTION A 1 BARS { HARMONY SNAP }\nHARMONY SNAP { C }\nTHEME T { MOTIF C5 }\nTRACK L { THEME T; FOLLOW HARMONY SNAP }\n");
        CHECK(snapNamed.ok() && snapNamed.document->tracks[0].follow->target == "SNAP" && !snapNamed.document->tracks[0].follow->mode);
        // unknown mode word
        auto bad = parseAny("MGL 1\nKEY C_MAJOR\nSECTION A 1 BARS\nHARMONY { C }\nTHEME T { MOTIF C5 }\nTRACK L { THEME T; FOLLOW HARMONY main WIGGLE }\n");
        CHECK(!bad.ok() && count(bad.diagnostics, "mgl.parse.expected") >= 1);
        // JSON: a mode on a track follow is refused
        const std::string jt = *pj.text;
        const auto at = jt.find("\"kind\": \"harmony\"");
        CHECK(at != std::string::npos);
        std::string badJson = jt;
        badJson.replace(at, std::string("\"kind\": \"harmony\"").size(), "\"kind\": \"track\", \"mode\": \"snap\"");
        CHECK(!parseAny(badJson).ok());
        std::string badMode = jt;
        badMode.replace(at, std::string("\"kind\": \"harmony\"").size(), "\"kind\": \"harmony\", \"mode\": \"wiggle\"");
        CHECK(!parseAny(badMode).ok());
    }

    std::puts("mgl_theme_follow_check: OK");
    return 0;
}
