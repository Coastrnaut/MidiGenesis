// MG-164 MGL coverage: catalog invariants (unique ids and identities, semantics, >= 100 counted, aliases never counted),
// schema cross-check, one conformance case per catalog id, phrase tracks and DENSITY. Every conformance case is an original
// minimal plan written by hand with a hand-chosen alternative: compiled constructs must change the score against the
// alternative, recorded constructs must leave it unchanged and be reported as mgl.compile.unrealized at their path, validated
// constructs must leave it unchanged and produce their documented diagnostic when misused. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <sstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/coverage.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
struct Case {
    std::string with, alt, misuse, code, path;  // path: unrealized note path (recorded)
};

std::string joined(const std::vector<mgl::Diagnostic>& ds) {
    std::string out;
    for (const auto& d : ds) out += mgl::formatDiagnostic(d) + "\n";
    return out;
}

mgl::CompileResult compileText(const std::string& text, std::uint64_t seed = 1, const Composition* base = nullptr) {
    auto p = mgl::parseText(text);
    if (!p.ok()) {
        mgl::CompileResult r;
        r.diagnostics = p.diagnostics;
        return r;
    }
    mgl::CompileOptions o;
    o.seed = seed;
    o.base = base;
    return mgl::compile(*p.document, o);
}

auto exportOf(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3)); }

std::string scoreOf(const Composition& c) {
    Json j = toJson(c);
    j.mutObject().erase("metadata");  // source hash and compiler id differ by construction
    return j.dump();
}

bool matchIdentity(const Json& j, const std::vector<std::string>& segs, std::size_t i, const std::string& value) {
    if (i == segs.size()) return value.empty() || (j.isString() && j.asString() == value);
    const std::string& s = segs[i];
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject())
            if ((s == "*" || s == k) && matchIdentity(v, segs, i + 1, value)) return true;
    } else if (j.isArray()) {
        for (std::size_t k = 0; k < j.asArray().size(); ++k)
            if ((s == "*" || s == std::to_string(k)) && matchIdentity(j.asArray()[k], segs, i + 1, value)) return true;
    }
    return false;
}

bool hasIdentity(const Json& doc, const std::string& identity) {
    std::string path = identity, value;
    if (auto eq = identity.find('='); eq != std::string::npos) { path = identity.substr(0, eq); value = identity.substr(eq + 1); }
    std::vector<std::string> segs;
    std::size_t start = 1;
    while (start <= path.size()) {
        auto slash = path.find('/', start);
        if (slash == std::string::npos) slash = path.size();
        segs.push_back(path.substr(start, slash - start));
        start = slash + 1;
    }
    return matchIdentity(doc, segs, 0, value);
}

const std::string kEngineTrack = "TRACK T { ENGINE bass_octave; ROLE BASS }\n";
std::string P(const std::string& body) { return "MGL 1\n" + body; }
std::string sec(int bars = 1) { return "SECTION S " + std::to_string(bars) + " BARS\n"; }
std::string themeTrack(const std::string& theme) { return "THEME M { " + theme + " }\nTRACK T { ROLE LEAD; THEME M }\n"; }
std::string patchTrack(const std::string& ops) { return "TRACK T { ROLE LEAD }\nPATCH TRACK T BARS 1..1 { " + ops + " }\n"; }
std::string enginePatch(const std::string& ops) { return kEngineTrack + "PATCH TRACK T BARS 1..1 { " + ops + " }\n"; }
std::string up(std::string s) { for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); return s; }

std::map<std::string, Case> cases() {
    std::map<std::string, Case> m;
    const std::string S1 = sec(1), S2 = sec(2), S4 = sec(4);
    // document
    m["document.version"] = {P(S1), P(S1), "MGL 2\n" + S1, "mgl.parse.unsupported_version", ""};
    m["document.title"] = {P("COMPOSITION \"A\"\n" + S1), P("COMPOSITION \"B\"\n" + S1)};
    m["document.ppq"] = {P("PPQ 960\n" + S1), P(S1)};
    m["document.pickup"] = {P("PICKUP 1/4\n" + S1 + themeTrack("MOTIF C5")), P(S1 + themeTrack("MOTIF C5"))};
    m["document.scale"] = {P("KEY C_MAJOR\nSCALE BLUES\n" + S1 + themeTrack("MOTIF C5 E5; TRANSFORM DIATONIC 1")),
                           P("KEY C_MAJOR\n" + S1 + themeTrack("MOTIF C5 E5; TRANSFORM DIATONIC 1"))};
    const auto leads = [](int n) {
        std::string out;
        for (int i = 1; i <= n; ++i) out += "TRACK T" + std::to_string(i) + " { ROLE LEAD }\n";
        return out;
    };
    m["document.arrange"] = {P("ARRANGE ENERGY\nSECTION S 1 BARS { ENERGY 0.2 }\nTRACK T { ENGINE pad_voice_led; ROLE PAD }\n"),
                             P("SECTION S 1 BARS { ENERGY 0.2 }\nTRACK T { ENGINE pad_voice_led; ROLE PAD }\n")};  // MG-3756: the pad rests
    m["section.ending"] = {P("SECTION S 2 BARS { ENDING HIT }\n" + kEngineTrack), P(S2 + kEngineTrack)};  // MG-3759
    m["section.ending_beat"] = {P("SECTION S 2 BARS { ENDING HIT AT BEAT 3 }\n" + kEngineTrack), P("SECTION S 2 BARS { ENDING HIT }\n" + kEngineTrack)};
    m["section.ending_bars"] = {P("SECTION S 2 BARS { ENDING FADE 1 BARS }\n" + kEngineTrack), P("SECTION S 2 BARS { ENDING FADE 2 BARS }\n" + kEngineTrack)};
    m["track.key_change"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { C | D; MODULATE D_MAJOR AT BAR 2 }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M; KEY_CHANGE KEEP }\n"),
                             P("KEY C_MAJOR\n" + S2 + "HARMONY { C | D; MODULATE D_MAJOR AT BAR 2 }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M }\n")};  // MG-3760
    m["document.cue"] = {P("TEMPO 120\nCUE 4.3 SECONDS\n" + S2 + kEngineTrack), P("TEMPO 120\n" + S2 + kEngineTrack), P("CUE 0 SECONDS\n" + S1),
                         "mgl.sem.range", ""};  // MG-2339: one fit tempo, the notes keep their ticks
    m["document.channels"] = {P("CHANNELS REPEAT\n" + S1 + leads(16)), P(S1 + leads(15))};  // 16 without CHANNELS is refused
    m["document.tuning"] = {P("TUNING JUST 0 204 386 498 702 884 1088\n" + S1 + kEngineTrack), P(S1 + kEngineTrack), P("TUNING JUST 0 204\n" + S1), "mgl.sem.tuning_length", "/tuning"};  // MG-1424
    m["document.genre"] = {P("GENRE POP\n" + S1 + kEngineTrack), P(S1 + kEngineTrack)};  // MG-3763: the open BASS track takes the preset's instrument
    m["document.style"] = {P("STYLE LOFI\n" + S1 + kEngineTrack), P(S1 + kEngineTrack), "", "", "/style"};  // MG-1959: recorded (mgl.style), the score is unchanged
    m["document.key"] ={P("KEY D_MINOR\n" + S1), P("KEY C_MAJOR\n" + S1)};
    m["tempo.bpm"] = {P("TEMPO 128\n" + S1), P("TEMPO 100\n" + S1)};
    m["tempo.at"] = {P("TEMPO 100\nTEMPO 140 AT BAR 2\n" + S2), P("TEMPO 100\n" + S2)};
    m["position.beat"] = {P("TEMPO 100\nTEMPO 140 AT BAR 2 BEAT 3\n" + S2), P("TEMPO 100\nTEMPO 140 AT BAR 2\n" + S2)};
    m["meter.signature"] = {P("METER 3/4\n" + S1), P("METER 4/4\n" + S1)};
    m["meter.bar"] = {P("METER 4/4\nMETER 3/4 AT BAR 2\n" + S2), P("METER 4/4\n" + S2)};
    // sections
    m["section.declaration"] = {P(S1), P("")};
    m["section.bars"] = {P(S2), P(S1)};
    m["section.type"] = {P("SECTION S 1 BARS { TYPE CHORUS }\n"), P(S1)};
    m["section.energy"] = {P("SECTION S 1 BARS { ENERGY 0.9 }\n"), P(S1)};
    // MG-637: realized as a velocity ramp, so the case needs notes
    const auto level = [&](const std::string& items) { return P("SECTION S 3 BARS { " + items + " }\n" + kEngineTrack); };
    m["section.level_from"] = {level("BAR 1 INTENSITY 0.1"), level("BAR 2 INTENSITY 0.1")};
    m["section.level_to"] = {level("BARS 1..2 INTENSITY 0.1"), level("BAR 1 INTENSITY 0.1")};
    m["section.level_intensity"] = {level("BAR 1 INTENSITY 0.1"), level("BAR 1 INTENSITY 0.9")};
    const std::string pad = "TRACK T { ENGINE pad_voice_led; ROLE PAD }\n";
    m["section.level_polyphony"] = {P("SECTION S 2 BARS { BAR 1 POLYPHONY 1 }\n" + pad), P(S2 + pad)};
    m["section.velocity"] = {P("SECTION S 1 BARS { VELOCITY 40 }\n" + kEngineTrack), P(S1 + kEngineTrack)};
    m["section.velocity_to"] = {P("SECTION S 2 BARS { VELOCITY 40 TO 90 }\n" + kEngineTrack), P("SECTION S 2 BARS { VELOCITY 40 }\n" + kEngineTrack)};
    m["section.energy_to"] = {P("SECTION S 1 BARS { ENERGY 0.2 TO 0.8 }\n" + kEngineTrack), P("SECTION S 1 BARS { ENERGY 0.2 }\n" + kEngineTrack)};
    m["section.tension"] = {P("SECTION S 1 BARS { TENSION 0.9 }\n"), P(S1)};
    m["section.harmony"] = {P("SECTION S 1 BARS { HARMONY h }\nHARMONY h { F }\n"), P(S1 + "HARMONY h { F }\n")};
    // harmony
    m["harmony.declaration"] = {P(S2 + "HARMONY { C | F }\n"), P(S2)};
    m["harmony.bar"] = {P(S2 + "HARMONY { C | F }\n"), P(S2 + "HARMONY { C }\n")};
    m["harmony.split_bar"] = {P(S1 + "HARMONY { C F }\n"), P(S1 + "HARMONY { C }\n")};
    m["harmony.chord_symbol"] = {P(S1 + "HARMONY { C/E }\n"), P(S1 + "HARMONY { C }\n")};
    m["harmony.roman_numeral"] = {P("KEY C_MAJOR\n" + S1 + "HARMONY { V7/V }\n"), P("KEY C_MAJOR\n" + S1 + "HARMONY { I }\n")};
    m["harmony.repeat_group"] = {P(sec(5) + "HARMONY { [ C | F ] x2 | G }\n"), P(sec(5) + "HARMONY { C | F | G }\n")};
    m["cadence.bar"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { V | I; CADENCE AUTHENTIC AT BAR 2 }\n"), P("KEY C_MAJOR\n" + S2 + "HARMONY { V | I }\n"),
                        "MGL 1\nKEY C_MAJOR\n" + S2 + "HARMONY { I | V; CADENCE AUTHENTIC AT BAR 2 }\n", "mgl.harm.cadence_mismatch", ""};
    m["modulation.key"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { I | I; MODULATE G_MAJOR AT BAR 2 }\n"),
                           P("KEY C_MAJOR\n" + S2 + "HARMONY { I | I; MODULATE F_MAJOR AT BAR 2 }\n")};
    m["modulation.bar"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { I | I; MODULATE G_MAJOR AT BAR 2 }\n"),
                           P("KEY C_MAJOR\n" + S2 + "HARMONY { I | I; MODULATE G_MAJOR AT BAR 1 }\n")};
    m["harmony.lock"] = {P(S2 + "HARMONY { C | F; LOCK BAR 1 }\n"), P(S2 + "HARMONY { C | F }\n")};
    // themes
    m["theme.declaration"] = {P(S1 + themeTrack("MOTIF C5")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["theme.from"] = {P(S1 + "THEME A { MOTIF C5 }\nTHEME X { MOTIF E5 }\nTHEME B FROM A { TRANSFORM TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME B }\n"),
                       P(S1 + "THEME A { MOTIF C5 }\nTHEME X { MOTIF E5 }\nTHEME B FROM X { TRANSFORM TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME B }\n")};
    m["theme.motif"] = {P(S1 + themeTrack("MOTIF C5")), P(S1 + themeTrack("MOTIF D5"))};
    m["theme.motif_rest"] = {P(S1 + themeTrack("MOTIF C5 R")), P(S1 + themeTrack("MOTIF C5 C5"))};
    m["theme.rhythm"] = {P(S1 + themeTrack("MOTIF C5 D5; RHYTHM 1/8 1/8")), P(S1 + themeTrack("MOTIF C5 D5"))};
    m["theme.intervals"] = {P(S1 + themeTrack("INTERVALS C5 2")), P(S1 + themeTrack("INTERVALS D5 2"))};
    m["theme.interval_step"] = {P(S1 + themeTrack("INTERVALS C5 2")), P(S1 + themeTrack("INTERVALS C5 3"))};
    m["theme.interval_rest"] = {P(S1 + themeTrack("INTERVALS C5 R 2")), P(S1 + themeTrack("INTERVALS C5 0 2"))};
    m["transform.semitones"] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM TRANSPOSE 2")), P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM TRANSPOSE 5"))};
    m["theme.meter"] = {P("METER 3/4\n" + S2 + themeTrack("MOTIF C5 D5 E5 F5; METER 4/4")), P("METER 3/4\n" + S2 + themeTrack("MOTIF C5 D5 E5 F5"))};
    m["theme.pickup"] = {P("PICKUP 1/4\n" + S1 + themeTrack("MOTIF G4 C5 E5 G5; PICKUP 1/4")), P("PICKUP 1/4\n" + S1 + themeTrack("MOTIF G4 C5 E5 G5"))};
    m["transform.steps"] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM DIATONIC 1")), P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM DIATONIC 2"))};
    m["transform.axis"] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM INVERT C5")), P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM INVERT D5"))};
    m["transform.factor"] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM AUGMENT 2")), P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM AUGMENT 3/2"))};
    m["transform.range"] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM FRAGMENT 1..1")), P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM FRAGMENT 1..2"))};
    // phrases (played by engine-less tracks since MG-164)
    const std::string mn = "THEME M { MOTIF C5 E5 }\nTHEME N { MOTIF G4 }\n";
    m["phrase.declaration"] = {P(S2 + mn + "PHRASE P { M; M TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME P }\n"), P(S2 + mn + "TRACK T { ROLE LEAD; THEME M }\n")};
    m["phrase.ref"] = {P(S2 + mn + "PHRASE P { M; N }\nTRACK T { ROLE LEAD; THEME P }\n"), P(S2 + mn + "PHRASE P { M; M }\nTRACK T { ROLE LEAD; THEME P }\n")};
    m["phrase.item_transform"] = {P(S2 + mn + "PHRASE P { M TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME P }\n"), P(S2 + mn + "PHRASE P { M }\nTRACK T { ROLE LEAD; THEME P }\n")};
    m["phrase.rest"] = {P(S2 + mn + "PHRASE P { M; REST 1/4; M }\nTRACK T { ROLE LEAD; THEME P }\n"), P(S2 + mn + "PHRASE P { M; M }\nTRACK T { ROLE LEAD; THEME P }\n")};
    // tracks
    m["track.declaration"] = {P(S1 + "TRACK T { ROLE LEAD }\n"), P(S1)};
    m["track.engine"] = {P(S1 + kEngineTrack), P(S1 + "TRACK T { ROLE BASS }\n")};
    m["track.follow_target"] = {P(S1 + "HARMONY h { C }\nTRACK T { ENGINE bass_octave; ROLE BASS; FOLLOW HARMONY h }\n"), P(S1 + "HARMONY h { C }\n" + kEngineTrack),
                                "MGL 1\n" + S1 + "HARMONY h { C }\nTRACK T { ENGINE bass_octave; ROLE BASS; FOLLOW HARMONY nope }\n", "mgl.sem.unknown_reference", ""};
    m["track.register_low"] = {P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; REGISTER C3..C6 }\n"), P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; REGISTER C5..C6 }\n")};
    m["track.register_high"] = {P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; REGISTER C3..C4 }\n"), P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; REGISTER C3..C6 }\n")};
    m["track.theme"] = {P(S1 + "THEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M }\n"), P(S1 + "THEME M { MOTIF C5 }\nTRACK T { ROLE LEAD }\n")};
    m["track.variation"] = {P(S1 + "TRACK T { ENGINE bass_octave; ROLE BASS; VARIATION 1 }\n"), P(S1 + kEngineTrack)};  // MG-637 realized
    m["track.param"] = {P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; PARAM rest = 0.4 }\n"), P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD }\n")};
    m["track.sections"] = {P("SECTION A 1 BARS\nSECTION B 1 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; SECTIONS A }\n"),
                           P("SECTION A 1 BARS\nSECTION B 1 BARS\n" + kEngineTrack)};
    const auto hit = [&](const std::string& item, const std::string& note) {
        return P(S1 + "TRACK T { ROLE DRUMS" + item + " }\nPATCH TRACK T BAR 1 { NOTE " + note + " AT BAR 1 LENGTH 1/4 }\n");
    };
    m["track.drum_map"] = {hit("; DRUM_MAP 36 38", "C2"), hit("", "C2"), hit("; DRUM_MAP 36 38", "C#3"), "mgl.compile.drum_map"};
    const auto leap = [&](const std::string& item, const std::string& motif) {
        return P(S1 + "THEME M { MOTIF " + motif + "; RHYTHM 1/2 1/2 }\nTRACK T { ROLE LEAD; THEME M" + item + " }\n");
    };
    m["track.max_leap"] = {leap("; MAX_LEAP 5", "C5 E5"), leap("", "C5 E5"), leap("; MAX_LEAP 5", "C5 C6"), "mgl.compile.max_leap"};
    m["track.channel"] = {P(S1 + "TRACK T { ROLE LEAD; CHANNEL 3 }\n"), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["track.program"] = {P(S1 + "TRACK T { ROLE LEAD; PROGRAM 33 }\n"), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["track.instrument"] = {P(S1 + "TRACK T { ROLE LEAD; INSTRUMENT cello }\n"), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["track.density"] = {P(S2 + "TRACK T { ENGINE bass_octave; ROLE BASS; DENSITY 0.5 }\n"), P(S2 + kEngineTrack)};
    m["override.section"] = {P("SECTION A 1 BARS\nSECTION B 1 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; IN A { MUTE } }\n"),
                             P("SECTION A 1 BARS\nSECTION B 1 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; IN B { MUTE } }\n")};
    m["override.engine"] = {P(S2 + "TRACK T { ENGINE bass_octave; ROLE BASS; IN S { ENGINE bass_walking } }\n"), P(S2 + kEngineTrack)};
    m["override.theme"] = {P(S2 + "THEME H { MOTIF C5 E5; RHYTHM 1/2 1/2 }\nTRACK T { ENGINE bass_octave; ROLE BASS; IN S { THEME H } }\n"),
                           P(S2 + "THEME H { MOTIF C5 E5; RHYTHM 1/2 1/2 }\n" + kEngineTrack)};  // MG-617
    m["override.theme_transforms"] = {P(S2 + "THEME H { MOTIF C5 E5; RHYTHM 1/2 1/2 }\nTRACK T { ENGINE bass_octave; ROLE BASS; IN S { THEME H TRANSPOSE 5 } }\n"),
                                      P(S2 + "THEME H { MOTIF C5 E5; RHYTHM 1/2 1/2 }\nTRACK T { ENGINE bass_octave; ROLE BASS; IN S { THEME H } }\n")};  // MG-2370
    m["override.density"] = {P(S2 + "TRACK T { ENGINE bass_octave; ROLE BASS; IN S { DENSITY 0.5 } }\n"), P(S2 + kEngineTrack)};
    m["override.param"] = {P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD; IN S { PARAM rest = 0.4 } }\n"), P(S2 + "TRACK T { ENGINE contour_arch; ROLE LEAD }\n")};
    m["override.variation"] = {P(S1 + "TRACK T { ENGINE bass_octave; ROLE BASS; IN S { VARIATION 1 } }\n"), P(S1 + kEngineTrack)};  // MG-637 realized
    const auto sweep = [&](const std::string& cc) { return P(S1 + "TRACK T { ENGINE bass_octave; ROLE BASS; IN S { " + cc + " } }\n"); };
    m["override.controller"] = {sweep("CC 74 = 20"), sweep("CC 1 = 20")};
    m["override.controller_from"] = {sweep("CC 74 = 20"), sweep("CC 74 = 30")};
    m["override.controller_to"] = {sweep("CC 74 = 20 TO 110"), sweep("CC 74 = 20")};
    const auto anchored = [&](const std::string& anchor) { return P(S1 + "TRACK T { ENGINE bass_octave; ROLE LEAD; REGISTER C4..C6; IN S { ANCHOR " + anchor + " } }\n"); };  // MG-3812
    m["override.anchor"] = {anchored("G4 AT BAR 1 LENGTH 1/4"), anchored("A4 AT BAR 1 LENGTH 1/4")};
    m["override.anchor_at"] = {anchored("G4 AT BAR 1 BEAT 2 LENGTH 1/4"), anchored("G4 AT BAR 1 LENGTH 1/4")};
    m["override.anchor_length"] = {anchored("G4 AT BAR 1 LENGTH 1/8"), anchored("G4 AT BAR 1 LENGTH 1/4")};
    m["override.anchor_velocity"] = {anchored("G4 AT BAR 1 LENGTH 1/4 VELOCITY 110"), anchored("G4 AT BAR 1 LENGTH 1/4")};
    m["override.mute"] = {P(S1 + "TRACK T { ENGINE bass_octave; ROLE BASS; IN S { MUTE } }\n"), P(S1 + kEngineTrack)};
    // patches
    m["patch.region"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["patch.pitch"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + patchTrack("NOTE D5 AT BAR 1 LENGTH 1/4"))};
    m["patch.at"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + patchTrack("NOTE C5 AT BAR 1 BEAT 2 LENGTH 1/4"))};
    m["patch.length"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/8"))};
    m["patch.velocity_arg"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4 VELOCITY 96")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4"))};
    m["patch.controller"] = {P(S1 + patchTrack("CC 64 = 127 AT BAR 1")), P(S1 + patchTrack("CC 1 = 127 AT BAR 1"))};
    m["patch.value"] = {P(S1 + patchTrack("CC 64 = 127 AT BAR 1")), P(S1 + patchTrack("CC 64 = 0 AT BAR 1"))};
    // notations
    m["notation.duration"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/2"))};
    m["notation.dots"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4.")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4"))};
    m["notation.tuplet"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/8t3:2")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/8"))};
    m["notation.pitch"] = {P(S1 + patchTrack("NOTE C#5 AT BAR 1 LENGTH 1/4")), P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4"))};
    // enumerated values
    for (const char* d : {"none", "sequential", "inversion", "retrograde", "retrograde_inversion", "augmentation", "diminution", "fragmentation"})
        m[std::string("development.") + d] = {P(S1 + themeTrack("MOTIF C5 E5; DEVELOPMENT " + up(d))), P(S1 + themeTrack("MOTIF C5 E5")), "", "", "/themes/0/development"};
    for (const char* v : {"close", "open", "drop2", "drop3", "spread"}) {
        const std::string chords = "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C2..C7 }\n", other = std::string(v) == "close" ? "OPEN" : "CLOSE";
        m[std::string("voicing.") + v] = {P(S1 + "HARMONY { C; VOICING " + up(v) + " }\n" + chords), P(S1 + "HARMONY { C; VOICING " + other + " }\n" + chords), "", "",
                                          "/harmonies/0/voicing"};
    }
    const std::map<std::string, std::string> cadenceOk = {{"authentic", "V | I"}, {"half", "I | V"}, {"plagal", "IV | I"}, {"deceptive", "V | vi"}};
    for (const auto& [type, bars] : cadenceOk)
        m["cadence." + type] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { " + bars + "; CADENCE " + up(type) + " }\n"), P("KEY C_MAJOR\n" + S2 + "HARMONY { " + bars + " }\n"),
                                "MGL 1\nKEY C_MAJOR\n" + S2 + "HARMONY { I | I; CADENCE " + up(type) + " }\n", "mgl.harm.cadence_mismatch", ""};
    const std::map<std::string, std::string> transforms = {{"transpose", "TRANSPOSE 2"}, {"invert", "INVERT D5"}, {"retrograde", "RETROGRADE"},
                                                           {"augment", "AUGMENT 2"},      {"diminish", "DIMINISH 2"}, {"fragment", "FRAGMENT 1..1"}, {"diatonic", "DIATONIC 1"}};
    for (const auto& [op, t] : transforms)
        m["transform." + op] = {P(S1 + themeTrack("MOTIF C5 E5; TRANSFORM " + t)), P(S1 + themeTrack("MOTIF C5 E5"))};
    m["patch_op.clear"] = {P(S1 + enginePatch("CLEAR")), P(S1 + kEngineTrack)};
    m["patch_op.note"] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["patch_op.velocity"] = {P(S1 + enginePatch("VELOCITY 20")), P(S1 + kEngineTrack)};
    m["patch_op.articulation"] = {P(S1 + enginePatch("ARTICULATION STACCATO")), P(S1 + kEngineTrack)};
    m["patch_op.cc"] = {P(S1 + patchTrack("CC 1 = 10 AT BAR 1")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["patch_op.bend"] = {P(S1 + patchTrack("BEND 100 AT BAR 1")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["patch_op.pressure"] = {P(S1 + patchTrack("PRESSURE 80 AT BAR 1")), P(S1 + "TRACK T { ROLE LEAD }\n")};
    m["clear_target.notes"] = {P(S1 + enginePatch("CLEAR NOTES")), P(S1 + enginePatch("CLEAR CONTROLS"))};
    m["clear_target.controls"] = {P(S1 + enginePatch("CLEAR CONTROLS")), P(S1 + enginePatch("CLEAR NOTES"))};
    m["clear_target.all"] = {P(S1 + enginePatch("CLEAR ALL")), P(S1 + enginePatch("CLEAR CONTROLS"))};
    for (const char* a : {"normal", "staccato", "legato", "accent", "tenuto", "marcato"}) {
        const std::string other = std::string(a) == "normal" ? "STACCATO" : "NORMAL";
        m[std::string("articulation.") + a] = {P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4 ARTICULATION " + up(a))),
                                               P(S1 + patchTrack("NOTE C5 AT BAR 1 LENGTH 1/4 ARTICULATION " + other))};
    }
    m["follow.harmony"] = m["track.follow_target"];
    // MG-620: FOLLOW HARMONY realization modes on a THEME track (D5 over C snaps to C5; C5 moves to F5 over IV)
    m["follow_mode.snap"] = {P("KEY C_MAJOR\n" + S1 + "HARMONY { C }\nTHEME M { MOTIF D5 }\nTRACK T { ROLE LEAD; THEME M; FOLLOW HARMONY main SNAP }\n"),
                             P("KEY C_MAJOR\n" + S1 + "HARMONY { C }\nTHEME M { MOTIF D5 }\nTRACK T { ROLE LEAD; THEME M }\n")};
    m["follow_mode.transpose"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { C | F }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M; FOLLOW HARMONY main TRANSPOSE }\n"),
                                  P("KEY C_MAJOR\n" + S2 + "HARMONY { C | F }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M; FOLLOW HARMONY main SNAP }\n")};
    // MG-2592: RELATIVE moves the theme with the chord it sounds over (contrast: no FOLLOW).
    m["follow_mode.relative"] = {P("KEY C_MAJOR\n" + S2 + "HARMONY { C | E }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M; FOLLOW HARMONY main RELATIVE }\n"),
                                 P("KEY C_MAJOR\n" + S2 + "HARMONY { C | E }\nTHEME M { MOTIF C5 }\nTRACK T { ROLE LEAD; THEME M }\n")};
    m["follow.track"] = {P(S1 + "TRACK A { ENGINE bass_octave; ROLE BASS }\nTRACK B { ENGINE contour_arch; ROLE LEAD; FOLLOW TRACK A }\n"),
                         P(S1 + "TRACK A { ENGINE bass_octave; ROLE BASS }\nTRACK B { ENGINE contour_arch; ROLE LEAD }\n"),
                         "MGL 1\n" + S1 + "TRACK A { ENGINE bass_octave; ROLE BASS; FOLLOW TRACK B }\nTRACK B { ENGINE contour_arch; ROLE LEAD; FOLLOW TRACK A }\n",
                         "mgl.sem.cycle", ""};
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) {
        const std::string r = roleName(static_cast<TrackRole>(i));
        const std::string other = r == "lead" ? "BASS" : "LEAD";
        m["role." + r] = {P(S1 + "TRACK T { ROLE " + up(r) + " }\n"), P(S1 + "TRACK T { ROLE " + other + " }\n")};
    }
    return m;
}
}  // namespace

class TestMglCoverage : public QObject {
    Q_OBJECT
private slots:
    void catalogInvariants();
    void catalogCoversSchema();
    void everyConstructHasAPassingConformanceCase();
    void phraseTracksTile();
    void densityThinsEngineNotesOnly();
    void densityKeepsLockedNotes();
    void transactionRetilesPhraseTracks();
    void matrixIsDeterministic();
};

void TestMglCoverage::catalogInvariants() {
    const auto& cat = mgl::constructCatalog();
    std::set<std::string> ids, identities, aliasSet;
    std::size_t counted = 0;
    for (const auto& e : cat) {
        QVERIFY2(ids.insert(e.id).second, ("duplicate id " + e.id).c_str());
        QVERIFY2(identities.insert(e.json).second, ("duplicate identity (an alias counted twice?) " + e.json).c_str());
        QVERIFY2(!e.semantics.empty() && !e.text.empty() && !e.since.empty(), e.id.c_str());
        for (const auto& a : e.aliases) aliasSet.insert(a);
        counted += e.realization != mgl::Realization::Recorded;
    }
    for (const auto& e : cat) QVERIFY2(!aliasSet.count(e.text) || e.text.empty(), ("an alias is also a canonical form: " + e.text).c_str());
    QCOMPARE(counted, mgl::countedConstructs());
    QVERIFY2(counted >= mgl::kMinCoveredConstructs, std::to_string(counted).c_str());
    QVERIFY(mgl::findConstruct("track.engine") != nullptr);
    QVERIFY(mgl::findConstruct("no.such") == nullptr);
    // enumerated fields contribute values, not themselves
    QVERIFY(mgl::findConstruct("track.role") == nullptr);
    QVERIFY(mgl::findConstruct("role.drums") != nullptr);
}

void TestMglCoverage::catalogCoversSchema() {
    // every property the MG-163 schema describes is a segment of some catalog identity, except the documented parts of compound
    // constructs (KEY tonic/mode, METER denominator, LOCK/PATCH range end, TUNING cents)
    std::set<std::string> segments;
    for (const auto& e : mgl::constructCatalog()) {
        std::string p = e.json.substr(0, e.json.find('='));
        std::size_t s = 0;
        while (s < p.size()) {
            auto slash = p.find('/', s);
            if (slash == std::string::npos) slash = p.size();
            if (slash > s) segments.insert(p.substr(s, slash - s));
            s = slash + 1;
        }
    }
    const std::set<std::string> compoundParts = {"tonic", "mode", "denominator", "to", "cents"};
    std::set<std::string> props;
    std::function<void(const Json&)> walk = [&](const Json& j) {
        if (j.isObject()) {
            for (const auto& [k, v] : j.asObject()) {
                if (k == "properties" && v.isObject()) for (const auto& [p, sub] : v.asObject()) { props.insert(p); walk(sub); }
                else walk(v);
            }
        } else if (j.isArray()) for (const auto& v : j.asArray()) walk(v);
    };
    walk(mgl::mglJsonSchema());
    for (const auto& p : props) QVERIFY2(segments.count(p) || compoundParts.count(p), ("schema field without a catalog entry: " + p).c_str());
}

void TestMglCoverage::everyConstructHasAPassingConformanceCase() {
    const auto all = cases();
    for (const auto& [id, c] : all) QVERIFY2(mgl::findConstruct(id) != nullptr, ("conformance case without a catalog entry: " + id).c_str());
    for (const auto& e : mgl::constructCatalog()) {
        auto it = all.find(e.id);
        QVERIFY2(it != all.end(), ("catalog entry without a conformance case: " + e.id).c_str());
        const Case& k = it->second;
        auto with = compileText(k.with), alt = compileText(k.alt);
        QVERIFY2(with.ok(), (e.id + " (with)\n" + k.with + joined(with.diagnostics)).c_str());
        QVERIFY2(alt.ok(), (e.id + " (alternative)\n" + k.alt + joined(alt.diagnostics)).c_str());
        auto parsed = mgl::parseText(k.with);
        auto f = mgl::formatText(*parsed.document);
        QVERIFY2(f.ok() && mgl::sameAst(*mgl::parseText(*f.text).document, *parsed.document), e.id.c_str());
        if (e.kind != mgl::ConstructKind::Notation)
            QVERIFY2(hasIdentity(mgl::toJson(*parsed.document), e.json), (e.id + " identity " + e.json + " not in its plan").c_str());
        // TUNING (MG-1424) moves no note of the score: it is heard in the exported MIDI, so its files are compared instead.
        const bool differs = e.id == "document.tuning" ? exportOf(*with.composition) != exportOf(*alt.composition)
                                                       : scoreOf(*with.composition) != scoreOf(*alt.composition);
        bool unrealized = false;
        for (const auto& d : with.diagnostics)  // MG-637: or the no-effect warning (DEVELOPMENT NONE)
            unrealized = unrealized || ((d.code == "mgl.compile.unrealized" || (d.code == "mgl.compile.no_effect" && d.severity == mgl::Severity::Warning)) &&
                                        !k.path.empty() && d.path.rfind(k.path, 0) == 0);
        switch (e.realization) {
            case mgl::Realization::Compiled:
                QVERIFY2(differs, (e.id + ": a compiled construct must change the score").c_str());
                break;
            case mgl::Realization::Recorded:
                QVERIFY2(!differs, (e.id + ": a recorded construct must not change the score").c_str());
                QVERIFY2(unrealized, (e.id + ": missing mgl.compile.unrealized at " + k.path + "\n" + joined(with.diagnostics)).c_str());
                break;
            case mgl::Realization::Validated: {
                QVERIFY2(!differs, (e.id + ": a validated construct must not change the score").c_str());
                QVERIFY2(!k.code.empty(), e.id.c_str());
                auto bad = compileText(k.misuse);
                QVERIFY2(mgl::countCode(bad.diagnostics, k.code) >= 1, (e.id + ": misuse did not report " + k.code + "\n" + joined(bad.diagnostics)).c_str());
                break;
            }
        }
    }
}

void TestMglCoverage::phraseTracksTile() {
    const std::string plan = "MGL 1\nSECTION S 2 BARS\nTHEME M { MOTIF C5 E5; RHYTHM 1/4 1/4 }\nPHRASE P { M; REST 1/2; M TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME P }\n";
    auto r = compileText(plan);
    QVERIFY2(r.ok(), joined(r.diagnostics).c_str());
    const auto& notes = r.composition->tracks.at(0).notes;
    // phrase = 1.5 whole notes (2880 ticks at PPQ 480), tiled from the section start and cut at its end (3840)
    const std::vector<std::pair<Tick, int>> expected = {{0, 72}, {480, 76}, {1920, 74}, {2400, 78}, {2880, 72}, {3360, 76}};
    QCOMPARE(notes.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        QCOMPARE(notes[i].start, expected[i].first);
        QCOMPARE(notes[i].pitch, expected[i].second);
        QCOMPARE(notes[i].velocity, 90);
    }
    QCOMPARE(mgl::countCode(r.diagnostics, "mgl.compile.unrealized"), std::size_t(0));  // a placed phrase is realized
    bool origin = false;
    for (const auto& e : r.sourceMap.entries) origin = origin || e.origin == "phrase:P";
    QVERIFY(origin);
    auto pv = mgl::previewCompile(*mgl::parseText(plan).document);
    QVERIFY(pv.ok && pv.estimate.themeNotes == expected.size());
    // a rest-only phrase plays silence; an unknown name is still an error
    auto rest = compileText("MGL 1\nSECTION S 1 BARS\nPHRASE R { REST 1/4 }\nTRACK T { ROLE LEAD; THEME R }\n");
    QVERIFY2(rest.ok() && rest.composition->tracks.at(0).notes.empty(), joined(rest.diagnostics).c_str());
    // themes and phrases share one namespace, so a track's THEME is never ambiguous
    auto clash = compileText("MGL 1\nSECTION S 1 BARS\nTHEME X { MOTIF C5 }\nPHRASE X { REST 1/4 }\nTRACK T { ROLE LEAD; THEME X }\n");
    QVERIFY2(!clash.ok() && mgl::countCode(clash.diagnostics, "mgl.motif.duplicate_name") >= 1, joined(clash.diagnostics).c_str());
    auto unknown = compileText("MGL 1\nSECTION S 1 BARS\nTRACK T { ROLE LEAD; THEME NOPE }\n");
    QVERIFY(!unknown.ok() && mgl::countCode(unknown.diagnostics, "mgl.sem.unknown_reference") == 1);
}

void TestMglCoverage::densityThinsEngineNotesOnly() {
    auto noteCount = [](const mgl::CompileResult& r, const std::string& track) {
        for (const auto& t : r.composition->tracks) if (t.name == track) return t.notes.size();
        return std::size_t(0);
    };
    const std::string head = "MGL 1\nSECTION S 4 BARS\nTHEME M { MOTIF C5 E5 }\n";
    auto full = compileText(head + "TRACK T { ENGINE contour_arch; ROLE LEAD }\nTRACK H { ROLE LEAD; THEME M }\n", 3);
    QVERIFY(full.ok());
    const std::size_t n = noteCount(full, "T");
    QVERIFY(n >= 4);
    for (const double d : {0.0, 0.25, 0.5, 0.75, 1.0}) {
        std::ostringstream ds;
        ds << d;
        const std::string plan = head + "TRACK T { ENGINE contour_arch; ROLE LEAD; DENSITY " + ds.str() + " }\nTRACK H { ROLE LEAD; THEME M; DENSITY 0 }\n";
        auto a = compileText(plan, 3), b = compileText(plan, 3);
        QVERIFY2(a.ok(), joined(a.diagnostics).c_str());
        QCOMPARE(scoreOf(*a.composition), scoreOf(*b.composition));  // deterministic
        std::size_t expected = 0;
        for (std::size_t i = 0; i < n; ++i) expected += std::floor(double(i + 1) * d) > std::floor(double(i) * d);
        QCOMPARE(noteCount(a, "T"), expected);
        QCOMPARE(noteCount(a, "H"), noteCount(full, "H"));  // theme tiling is never thinned
        // kept notes are a subset of the full cell (same timing, pitch, length and velocity)
        for (const auto& kept : a.composition->tracks[0].notes) {
            bool found = false;
            for (const auto& orig : full.composition->tracks[0].notes)
                found = found || (orig.start == kept.start && orig.pitch == kept.pitch && orig.duration == kept.duration && orig.velocity == kept.velocity);
            QVERIFY(found);
        }
    }
    // patches add notes after thinning
    auto patched = compileText("MGL 1\nSECTION S 1 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; DENSITY 0 }\nPATCH TRACK T BARS 1..1 { NOTE C3 AT BAR 1 LENGTH 1/4 }\n");
    QVERIFY2(patched.ok() && noteCount(patched, "T") == 1, joined(patched.diagnostics).c_str());
    QCOMPARE(mgl::countCode(patched.diagnostics, "mgl.compile.unrealized"), std::size_t(0));
}

void TestMglCoverage::densityKeepsLockedNotes() {
    const std::string plan = "MGL 1\nSECTION S 2 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS }\n";
    auto first = compileText(plan, 4);
    QVERIFY(first.ok());
    Composition base = *first.composition;
    QVERIFY(!base.tracks[0].notes.empty());
    base.tracks[0].notes[0].locked = true;
    const Note locked = base.tracks[0].notes[0];
    auto thinned = compileText("MGL 1\nSECTION S 2 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; DENSITY 0 }\n", 4, &base);
    QVERIFY2(thinned.ok(), joined(thinned.diagnostics).c_str());
    QCOMPARE(thinned.composition->tracks[0].notes.size(), std::size_t(1));
    QVERIFY(thinned.composition->tracks[0].notes[0] == locked);
}

void TestMglCoverage::transactionRetilesPhraseTracks() {
    const std::string plan = "MGL 1\nSECTION S 2 BARS\nTHEME M { MOTIF C5 E5 }\nPHRASE P { M; M TRANSPOSE 2 }\nTRACK T { ROLE LEAD; THEME P }\n";
    auto parsed = mgl::parseText(plan);
    auto compiled = compileText(plan);
    QVERIFY(compiled.ok());
    mgl::Project project{*parsed.document, *compiled.composition};
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::ReplaceMotif;
    op.theme = "M";
    op.motif = {"G4", "A4"};
    auto receipt = mgl::applyTransaction(project, mgl::Transaction{mgl::revisionOf(project), {op}});
    QVERIFY2(receipt.ok, joined(receipt.diagnostics).c_str());
    QCOMPARE(project.score.tracks[0].notes.front().pitch, 67);  // G4: the phrase track was re-tiled
    auto fresh = compileText(mgl::formatText(project.plan).text.value());
    QVERIFY(fresh.ok());
    QCOMPARE(project.score.tracks[0].notes.size(), fresh.composition->tracks[0].notes.size());
}

void TestMglCoverage::matrixIsDeterministic() {
    const std::string m = mgl::coverageMatrix();
    QCOMPARE(m, mgl::coverageMatrix());
    QVERIFY(m.find("Counted (compiled + validated): " + std::to_string(mgl::countedConstructs())) != std::string::npos);
    for (const auto& e : mgl::constructCatalog()) QVERIFY2(m.find("| " + e.id + " |") != std::string::npos, e.id.c_str());
}

MG_QTEST_APPLESS_MAIN(test_mgl_coverage, TestMglCoverage)
#include "test_mgl_coverage.moc"
