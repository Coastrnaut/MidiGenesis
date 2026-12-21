// MG-2796 (extends MG-621) backlog.r8_523.ac01: a theme does not loop blindly against the harmony.
//   1. a three-bar theme over a four-bar loop, twelve bars: the first statement is as written, every strong-beat note of
//      the later statements is in the sounding chord (under sound rules 1 some are not), only pitches changed, the song
//      carries the mark and one note, the motif use says so, and the lint finds no strong-beat clash;
//   2. controls that must be byte-identical under both rules: a theme that fits, FOLLOW HARMONY, a drum track, no
//      harmony, a section with one statement;
//   3. replayPlan under sound rules 1 gives the file of the earlier build.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

#define TR_CHECK(x) do { if (!(x)) { std::printf("theme_repeat_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
constexpr const char* kLoop = "HARMONY main { C | Am | F | G }\n";
// Three bars of half notes: chord notes over C, Am and F; over any other chord some of them clash.
constexpr const char* kThreeBars = "THEME T { MOTIF E4 G4 E4 A4 F4 A4; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 }\n";
constexpr const char* kFourBars = "THEME T { MOTIF E4 G4 E4 A4 F4 A4 D4 G4; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/2 }\n";

std::string plan(int bars, const std::string& harmony, const std::string& theme, const std::string& track) {
    return "MGL 1\nKEY C_MAJOR\nMETER 4/4\nSECTION A " + std::to_string(bars) + " BARS\n" + harmony + theme + track + "\n";
}

mgl::CompileResult build(const std::string& text, int rules) {
    const auto loaded = mgl::loadPlanSource(text);
    if (!loaded.document) return {};
    mgl::CompileOptions o;
    o.soundRules = rules;
    return mgl::compile(*loaded.document, o);
}

bool inChord(const Composition& c, const Note& n) {
    for (const auto& ch : c.chords)
        if (ch.start <= n.start && n.start < ch.start + ch.duration)
            for (int pc : ch.pitchClasses)
                if (pc == n.pitch % 12) return true;
    return false;
}

int count(const mgl::CompileResult& r, const std::string& code) {
    int n = 0;
    for (const auto& d : r.diagnostics) n += d.code == code;
    return n;
}
}  // namespace

MG_TEST_MAIN(theme_repeat_check) {
    // 1
    const std::string text = plan(12, kLoop, kThreeBars, "TRACK LEAD { ROLE LEAD; THEME T }");
    const auto now = build(text, 2), before = build(text, 1);
    TR_CHECK(now.ok() && before.ok());
    const Composition &a = *now.composition, &b = *before.composition;
    const auto &notes = a.tracks[0].notes, &old = b.tracks[0].notes;
    TR_CHECK(notes.size() == 24 && old.size() == notes.size());
    const std::vector<int> written = {64, 67, 64, 69, 65, 69};
    int clashesBefore = 0;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (i < written.size()) TR_CHECK(notes[i].pitch == written[i]);
        TR_CHECK(old[i].pitch == written[i % written.size()]);
        TR_CHECK(inChord(a, notes[i]));  // every half note sits on beat 1 or 3
        clashesBefore += !inChord(b, old[i]);
        Note same = notes[i];
        same.pitch = old[i].pitch;
        TR_CHECK(same == old[i]);
        if (inChord(b, old[i])) TR_CHECK(notes[i].pitch == old[i].pitch);  // a chord note never moves
    }
    TR_CHECK(clashesBefore > 0);
    TR_CHECK(a.metadata.count(mgl::kSoundRulesMetadata) && !b.metadata.count(mgl::kSoundRulesMetadata));
    TR_CHECK(count(now, "mgl.compile.sound_rules") == 1 && count(before, "mgl.compile.sound_rules") == 0);
    TR_CHECK(count(now, "mgl.compile.theme_loop") == 1 && count(before, "mgl.compile.theme_loop") == 1);
    TR_CHECK(now.motifOccurrences.size() == 4 && now.motifOccurrences[0].operation == "as written");
    TR_CHECK(now.motifOccurrences[1].operation == "as written, repeats fitted to the harmony");
    TR_CHECK(before.motifOccurrences[1].operation == "as written");
    for (const auto& f : mgl::lintPlan(*mgl::loadPlanSource(text).document).findings) TR_CHECK(f.rule != "lint.theme.strong_beat_chord");
    // 2
    const std::vector<std::string> controls = {
        plan(12, kLoop, kFourBars, "TRACK LEAD { ROLE LEAD; THEME T }"),
        plan(12, kLoop, kThreeBars, "TRACK LEAD { ROLE LEAD; THEME T; FOLLOW HARMONY }"),
        plan(12, kLoop, kThreeBars, "TRACK KIT { ROLE DRUMS; THEME T }"),
        plan(12, "", kThreeBars, "TRACK LEAD { ROLE LEAD; THEME T }"),
        plan(3, kLoop, kThreeBars, "TRACK LEAD { ROLE LEAD; THEME T }"),
    };
    for (std::size_t i = 0; i < controls.size(); ++i) {
        const auto x = build(controls[i], 2), y = build(controls[i], 1);
        if (!x.ok() || !y.ok() || x.composition->tracks[0].notes.empty() || toJson(*x.composition).dump() != toJson(*y.composition).dump() ||
            x.composition->metadata.count(mgl::kSoundRulesMetadata)) {
            std::printf("theme_repeat_check: FAIL control %d\n", static_cast<int>(i));
            for (const auto& d : x.diagnostics) std::printf("  %s %s\n", d.code.c_str(), d.message.c_str());
            return 1;
        }
    }
    // 3
    const auto earlier = mgl::replayPlan(text, 1, gen::EngineMode::Default, gen::EngineFamily::Declared, false, 0, false, 1);
    TR_CHECK(earlier.ok() && earlier.smfSha256 == sha256Hex(midi::writeSmf(midi::compositionToSmf(b, midi::SmfExportVersion::V3))));
    TR_CHECK(mgl::replayPlan(text, 1).soundRules2);
    std::printf("theme_repeat_check: OK (%d clashes before, 0 now)\n", clashesBefore);
    return 0;
}
