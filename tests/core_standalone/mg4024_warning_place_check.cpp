// MG-4024: every warning of a plan check says where in the song it is: bar and tick beside the source line, or the reason why
// there is none.
//   mg4024_warning_place_check codes     mgl.validate.warning_bar_tick_line: one row for each warning code that a plan check gives
//   mg4024_warning_place_check named     core.mg4024.named_bar_is_the_place: a bar in the message is the bar of the place
//   mg4024_warning_place_check reasons   core.mg4024.reason_when_no_place: whole song, never played, plan has errors, list was cut
//   mg4024_warning_place_check texts     core.mg4024.texts_unchanged: message, format and order stay (repair texts go to an AI)
// All plans are synthetic. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/warning_place.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

const std::string kHead = "MGL 1\nTEMPO 120\nMETER 4/4\nKEY C_MAJOR\n";
const std::string kSections = "SECTION A 4 BARS { HARMONY h }\nSECTION B 4 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n";
const std::string kSong = kHead + kSections;
const std::string kLead = "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6 }\n";
const std::string kLeadB = "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6; SECTIONS B";
const std::string kThemeB = "TRACK LEAD { ROLE LEAD; THEME T; SECTIONS B }\n";

// A pad whose register holds no G on top of the last chord: no track realises a cadence there (MG-4837).
std::string narrowPad(const std::string& chordsAndCadences) {
    return "MGL 1\nTEMPO 120\nMETER 4/4\nKEY G_MAJOR\nSECTION A 8 BARS { HARMONY walk }\nHARMONY walk { " + chordsAndCadences +
           " }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..F4 }\n";
}

// One message of a run: a validation diagnostic or a lint finding.
struct Message {
    std::string code, text, formatted;
    mgl::Severity severity = mgl::Severity::Error;
    int line = 0;
    std::optional<mgl::WarningPlace> place;
    std::string shown() const { return place && place->complete() ? mgl::placeText(*place) : std::string("(no place at all)"); }
};

// What `mgl validate --lint` says about a plan, with `--brief` when a length is given.
std::vector<Message> run(const std::string& plan, std::optional<double> briefSeconds = {}) {
    std::vector<Message> out;
    auto c = mgl::checkPlan(plan);
    if (c.document && briefSeconds) {
        for (auto& d : mgl::checkPlanDurationAgainstBrief(*c.document, briefSeconds)) c.diagnostics.push_back(std::move(d));
        mgl::PlanPlaces(&*c.document, plan).apply(c.diagnostics);
    }
    for (const auto& d : c.diagnostics) out.push_back({d.code, d.message, mgl::formatDiagnostic(d), d.severity, d.location.line, d.place});
    if (!c.document) return out;
    mgl::LintOptions options;
    options.engineCells = true;
    auto lint = mgl::lintPlan(*c.document, options);
    mgl::PlanPlaces(&*c.document, plan).apply(lint.findings);
    for (const auto& f : lint.findings) out.push_back({f.rule, f.message, mgl::formatLintFinding(f), f.severity, f.location.line, f.place});
    return out;
}

const Message* find(const std::vector<Message>& all, const std::string& code, const std::string& part = {}) {
    for (const auto& m : all)
        if (m.code == code && m.text.find(part) != std::string::npos) return &m;
    return nullptr;
}

std::string manyTracks() {
    std::string s = kSong;
    for (int i = 0; i < 110; ++i) s += "TRACK P" + std::to_string(i) + " { ENGINE pad_voice_led; ROLE PAD; PARAM density_mode = 1 }\n";
    return s;
}

struct Row {
    const char* code;
    std::string plan;
    std::string place;
    std::optional<double> brief = {};
};

// Table 1: each code that a plan check gives as a warning, with a plan and the awaited place. In 4/4 at 480 ticks per quarter
// a bar has 1920 ticks; section B starts in bar 5, tick 7680.
const std::vector<Row>& firstTable() {
    static const std::vector<Row> rows = [] {
        const std::string whole = "(whole track, from bar 5, tick 7680)", five = "(bar 5, tick 7680)";
        const std::string threeBars = "THEME T { MOTIF C5 E5 G5; RHYTHM 1/1 1/1 1/1 }\n";
        std::string sixteen = kSong;
        for (int i = 0; i < 16; ++i) sixteen += "TRACK M" + std::to_string(i) + " { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6 }\n";
        return std::vector<Row>{
            {"mgl.arr.channel_conflict",
             kSong + "TRACK P1 { ROLE PAD; ENGINE pad_voice_led; REGISTER C3..G4; CHANNEL 1; PROGRAM 89 }\n"
                     "TRACK P2 { ROLE LEAD; ENGINE contour_arch; REGISTER C5..C6; CHANNEL 1; PROGRAM 5; SECTIONS B }\n", whole},
            {"mgl.arr.instrument_role", kSong + "TRACK BS { ROLE BASS; INSTRUMENT flute; SECTIONS B; ENGINE bass_octave }\n", whole},
            // Given twice: as a warning, and as the error that stops the layout.
            {"mgl.arr.too_many_tracks", sixteen, "(bar not known: the plan has errors)"},
            {"mgl.compile.no_effect", kSong + "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6; IN B { VARIATION 0 } }\n", five},
            {"mgl.compile.pickup_empty", kHead + "PICKUP 1/4\n" + kSections + kLead, "(bar 0, tick 0)"},
            {"mgl.compile.theme_loop", kSong + threeBars + "TRACK LEAD { ROLE LEAD; THEME T; FOLLOW HARMONY h; SECTIONS B }\n", five},
            {"mgl.compile.upbeat_silent",
             kSong + "THEME T { MOTIF G4 C5 E5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4 1/4; PICKUP 1/4 }\nTRACK LEAD { ROLE LEAD; THEME T }\n", "(bar 1, tick 0)"},
            {"mgl.motif.out_of_key", kSong + "THEME T { MOTIF C5 E5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4; TRANSFORM TRANSPOSE 2 }\n" + kThemeB, five},
            {"mgl.harm.cadence_mismatch",
             kHead + "SECTION A 4 BARS { HARMONY g }\nSECTION B 4 BARS { HARMONY h }\nHARMONY g { C | F | G | C }\n"
                     "HARMONY h { C | Am | Dm | F; CADENCE AUTHENTIC }\n" + kLead,
             "(song bar 8, tick 13440; the message means bar 4 of harmony h)"},
            {"mgl.harm.flat_on_lowered",
             "MGL 1\nTEMPO 120\nMETER 4/4\nKEY D_MINOR\nSECTION A 4 BARS { HARMONY g }\nSECTION B 4 BARS { HARMONY h }\nHARMONY g { Dm | Gm | A | Dm }\n"
                     "HARMONY h { i | bVI | iv | i }\n" + kLead,
             "(bar 6, tick 9600)"},
            {"mgl.name.invisible_code_point", "MGL 1\nCOMPOSITION \"Ab\xE2\x80\x8B" "c\"\n" + kHead.substr(6) + kSections + kLead, "(whole song, no bar)"},
            // A reserved name can only come from a JSON plan.
            {"mgl.name.reserved",
             R"({"mgl_version":1,"sections":[{"name":"A","bars":4},{"name":"B","bars":4}],"tracks":[{"name":"SECTION","role":"lead","engine":"contour_arch","sections":["B"]}]})",
             "(whole track, from bar 5, tick 7680; no MGL line: the plan is JSON)"},
            {"mgl.sem.brief_duration_mismatch", kSong + kLead, "(whole song, no bar)", 180.0},
            {"mgl.sem.density_mode_unused", kSong + kLeadB + "; PARAM density_mode = 1 }\n", five},
            {"mgl.sem.param_truncated", kSong + "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6; IN B { PARAM density = 1.5 } }\n", five},
            {"mgl.sem.register_engine_fit", kSong + "TRACK LEAD { ROLE LEAD; ENGINE phrase_sentence; REGISTER C5..E5; SECTIONS B }\n", five},
            {"mgl.sem.role_mismatch", kSong + "TRACK LEAD { ROLE LEAD; ENGINE bass_octave; REGISTER C3..C5; SECTIONS B }\n", whole},
            {"lint.band.sustained_overlap",
             kSong + "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }\n"
                     "TRACK KEYS { ENGINE comp_comping; ROLE PIANO; REGISTER C3..G4; PROGRAM 0; SECTIONS B }\n", five},
            {"lint.directive.no_effect", kSong + "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; REGISTER C4..C6; IN B { VARIATION 0 } }\n", five},
            {"lint.harmony.cadence_not_realised", narrowPad("I | vi | ii | V7 | I | IV | V7 | I; CADENCE AUTHENTIC"), "(bar 8, tick 13440)"},
            {"lint.register.missing", kSong + "TRACK LEAD { ROLE LEAD; ENGINE contour_arch; SECTIONS B }\n", whole},
            {"lint.theme.bar_sum", kSong + "THEME T { MOTIF C5 E5 G5; RHYTHM 1/2 1/2 1/4 }\n" + kThemeB, five},
            {"lint.theme.barline_crossing", kSong + "THEME T { MOTIF C5 E5 G5 A5 C5 E5; RHYTHM 1/1 1/1 1/2 3/4 1/4 1/2 }\n" + kThemeB,
             "(song bar 7, tick 12480; the message means bar 3 of theme T)"},
            {"lint.theme.key_mismatch",
             "MGL 1\nKEY E_DORIAN\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS { HARMONY lift }\nHARMONY main { i }\n"
             "HARMONY lift { i; MODULATE F#_DORIAN AT BAR 1 }\nTHEME T { MOTIF E5 G5 B5 E6; RHYTHM 1/4 1/4 1/4 1/4 }\n"
             "TRACK LEAD { ROLE LEAD; THEME T; KEY_CHANGE KEEP }\n", five},
            {"lint.theme.loop_length", kSong + threeBars + "TRACK LEAD { ROLE LEAD; THEME T; FOLLOW HARMONY h; SECTIONS B }\n", five},
            {"lint.theme.section_length",
             kHead + "SECTION A 4 BARS { HARMONY h }\nSECTION B 6 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n"
                     "THEME T { MOTIF C5 A4 A4 B4; RHYTHM 1/1 1/1 1/1 1/1 }\nTRACK LEAD { ROLE LEAD; THEME T }\n", five},
            // The same theme note clashes in bars 3 and 7; there is one message.
            {"lint.theme.strong_beat_chord", kSong + "THEME T { MOTIF C5 E5 D5 B4; RHYTHM 1/1 1/1 1/1 1/1 }\nTRACK LEAD { ROLE LEAD; THEME T }\n",
             "(first at bar 3, tick 3840; 2 places)"},
            {"lint.too_many_findings", manyTracks(), "(no bar and no line: the list was cut)"},
        };
    }();
    return rows;
}

// Table 2: the other warning codes and lint rules, each with the reason why a plan check cannot give it as a warning.
const std::map<std::string, std::string>& secondTable() {
    static const std::string midi = "only when a MIDI file is turned into a plan", full = "only a full build", base = "only with a base song",
                             option = "only with an option", error = "given as an error";
    static const std::map<std::string, std::string> rows = {
        {"mgl.decompile.chord", midi},
        {"mgl.decompile.duplicate_control", midi},
        {"mgl.decompile.import", midi},
        {"mgl.decompile.overlap_merged", midi},
        {"mgl.decompile.overlap_trimmed", midi},
        {"mgl.decompile.pressure", midi},
        {"mgl.decompile.program_change", midi},
        {"mgl.decompile.sections", midi},
        {"mgl.decompile.unrepresentable", midi},
        {"mgl.compile.clipped", full},
        {"mgl.compile.drum_map", full},
        {"mgl.compile.engine_fallback", full},
        {"mgl.compile.max_leap", full},
        {"mgl.compile.tuning_between", full},
        {"mgl.patch.boundary_note", full},
        {"mgl.compile.base_controllers_dropped", base},
        {"mgl.compile.development_fold", option},
        {"lint.names.duplicate", error},
        {"lint.channels.budget", error},
        {"lint.range.role_gate", error},
        {"lint.register.engine_minimum", error},
        // Codes of MG-4560 and MG-4569: their lines wait here. mgl.compile.harmony_unheard, which a plan check gives, needs a row in
        // the first table when it comes.
        {"mgl.compile.follow_register", full},
        {"mgl.compile.variation_chord_tone", full},
        {"mgl.compile.anchor_left_out", base},
    };
    return rows;
}

void caseCodes() {
    std::set<std::string> first;
    for (const Row& row : firstTable()) {
        first.insert(row.code);
        const auto all = run(row.plan, row.brief);
        const Message* found = nullptr;
        for (const auto& m : all)
            if (!found && m.code == row.code && m.severity == mgl::Severity::Warning) found = &m;
        check(found != nullptr, std::string(row.code) + ": its plan gives it as a warning");
        if (!found) continue;
        check(found->shown() == row.place, std::string(row.code) + ": " + found->shown() + ", expected " + row.place);
    }
    // Whatever these plans give as a warning has a place or a reason, a line in a text plan, and a row of its own.
    for (const Row& row : firstTable())
        for (const auto& m : run(row.plan, row.brief)) {
            if (m.severity != mgl::Severity::Warning) continue;
            const std::string who = m.code + " (in the plan of " + row.code + ")";
            check(first.count(m.code) == 1, who + ": a warning of a plan check without a row in the first table");
            check(m.place && m.place->complete(), who + ": no place and no reason");
            if (!m.place) continue;
            const bool lineMissing = m.line == 0;
            check(lineMissing == !m.place->lineReason.empty(), who + ": either a line or a reason for the line");
        }
    // Every warning code of the program and every lint rule is in exactly one table.
    std::set<std::string> known;
    const Json registry = mgl::diagnosticRegistryJson();
    for (const auto& e : registry["codes"].asArray())
        if (e["severity"].asString() == "warning") known.insert(e["code"].asString());
    check(known.size() > 30, "the registry lists its warning codes");
    for (const auto& rule : mgl::lintRules()) known.insert(rule);
    for (const auto& code : known) {
        const bool one = first.count(code) == 1, two = secondTable().count(code) == 1;
        check(one || two, code + ": in neither table; give it a plan and a place, or the reason why a plan check cannot give it");
        check(!(one && two), code + ": in both tables");
    }
    for (const auto& [code, why] : secondTable())
        if (!known.count(code)) std::printf("not in this build: %s (%s)\n", code.c_str(), why.c_str());
}

// The first "bar N" that a message names.
std::optional<int> namedBar(const std::string& text) {
    static const std::regex bar("\\bbar ([0-9]+)");
    std::smatch m;
    if (!std::regex_search(text, m, bar)) return std::nullopt;
    return std::stoi(m[1].str());
}

void caseNamed() {
    int named = 0;
    for (const Row& row : firstTable())
        for (const auto& m : run(row.plan, row.brief)) {
            const auto bar = namedBar(m.text);
            if (m.severity != mgl::Severity::Warning || !bar || !m.place || !m.place->songBar) continue;
            ++named;
            const bool own = !m.place->namesKind.empty() && m.place->namesBar == *bar;
            check(own || (m.place->namesKind.empty() && *m.place->songBar == *bar),
                  m.code + ": the message names bar " + std::to_string(*bar) + ", the place says " + m.shown());
        }
    check(named >= 6, "the plans give at least six messages that name a bar");

    // A track that starts in bar 1 and a message about bar 7.
    const std::string late = kSong + "THEME T { MOTIF C5 E5 C5 B4 C5 E5 D5 B4; RHYTHM 1/1 1/1 1/1 1/1 1/1 1/1 1/1 1/1 }\n"
                                     "TRACK LEAD { ROLE LEAD; THEME T }\nTRACK TWO { ROLE LEAD; THEME T; CHANNEL 3; SECTIONS B }\n";
    const std::string eight = kHead + "SECTION A 8 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n"
                                      "THEME T { MOTIF C5 E5 C5 B4 C5 E5 D5 B4; RHYTHM 1/1 1/1 1/1 1/1 1/1 1/1 1/1 1/1 }\nTRACK LEAD { ROLE LEAD; THEME T }\n";
    const auto far = run(eight);
    const Message* clash = find(far, "lint.theme.strong_beat_chord", "(bar 7, beat 1)");
    check(clash && clash->shown() == "(bar 7, tick 11520)", "a message on bar 7 has bar 7: " + (clash ? clash->shown() : std::string("none")));
    check(clash && clash->place && clash->place->section == "A" && clash->place->sectionBar == 7 && clash->place->lane == "LEAD", "section bar and lane of bar 7");
    for (const auto& m : run(late)) check(m.severity != mgl::Severity::Warning || (m.place && m.place->complete()), m.code + ": a place in the plan with two tracks");

    // A harmony that repeats: its bar 2 sounds in bars 2, 4, 6 and 8. A cadence that no section reaches is never played.
    const std::string twice = kHead + "SECTION A 4 BARS { HARMONY h }\nSECTION B 4 BARS { HARMONY h }\nHARMONY h { Dm | F; CADENCE AUTHENTIC }\n" + kLead;
    const auto loops = run(twice);
    const Message* cadence = find(loops, "mgl.harm.cadence_mismatch");
    check(cadence && cadence->shown() == "(first at song bar 2, tick 1920; 4 places; the message means bar 2 of harmony h)",
          "bar 2 of a harmony of two bars: " + (cadence ? cadence->shown() : std::string("none")));
    const auto cut = run(kHead + "SECTION A 2 BARS { HARMONY h }\nHARMONY h { C | Am | Dm | F; CADENCE AUTHENTIC }\n" + kLead);
    cadence = find(cut, "mgl.harm.cadence_mismatch");
    check(cadence && cadence->shown() == "(never played, no bar; the message means bar 4 of harmony h)",
          "a cadence bar that no section reaches: " + (cadence ? cadence->shown() : std::string("none")));

    // Two cadences of one harmony that no track realises: each message has the bar of its own cadence.
    const auto pair = run(narrowPad("I | IV | V7 | I | vi | IV | V7 | I; CADENCE AUTHENTIC AT BAR 4; CADENCE AUTHENTIC AT BAR 8"));
    const std::vector<std::pair<std::string, std::string>> bars = {{"at score bar 4 ", "(bar 4, tick 5760)"}, {"at score bar 8 ", "(bar 8, tick 13440)"}};
    for (const auto& [about, place] : bars) {
        const Message* own = find(pair, "lint.harmony.cadence_not_realised", about);
        check(own && own->shown() == place, "a cadence not realised " + about + ": " + (own ? own->shown() : std::string("none")));
    }

    // SC-002: with a pickup and a change of metre, the place is where the song that is written has the note.
    const std::string metre = "MGL 1\nTEMPO 120\nMETER 4/4\nMETER 3/4 AT BAR 3\nPICKUP 1/4\nKEY C_MAJOR\nSECTION A 2 BARS { HARMONY h }\n"
                              "SECTION B 4 BARS { HARMONY h }\nHARMONY h { C | Am }\nTHEME T { MOTIF C5 E5 A5 D5; RHYTHM 1/4 1/4 1/2 1/2 }\n" + kThemeB;
    const auto changed = run(metre);
    const Message* crossing = find(changed, "lint.theme.barline_crossing");
    check(crossing && crossing->shown() == "(first at song bar 3, tick 5280; 2 places; the message means bar 1 of theme T)",
          "after a pickup and a change of metre: " + (crossing ? crossing->shown() : std::string("none")));
    const auto parsed = mgl::parseText(metre);
    check(parsed.document.has_value(), "the plan with a change of metre loads");
    if (parsed.document && crossing && crossing->place && crossing->place->tick) {
        const auto song = mgl::compile(*parsed.document);
        check(song.composition.has_value(), "the plan with a change of metre compiles");
        if (song.composition) {
            const auto& notes = song.composition->tracks.front().notes;
            const Tick at = *crossing->place->tick;
            check(std::any_of(notes.begin(), notes.end(), [&](const Note& n) { return n.start == at && n.pitch == 81; }), "the written song has the A5 at that tick");
            check(song.composition->timeMap.tickToBar(at).bar == *crossing->place->songBar, "and in that bar (the pickup is the song's first bar)");
        }
    }
}

void caseReasons() {
    const std::string unplayed = "THEME T { MOTIF C5 E5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT INVERSION }\n";
    const auto silent = run(kSong + unplayed + kLead);
    const Message* theme = find(silent, "mgl.compile.no_effect", "theme T");
    check(theme && theme->shown() == "(never played, no bar)" && theme->line == 8, "a theme that no track plays: " + (theme ? theme->shown() : std::string("none")));
    check(theme && theme->place && !theme->place->songBar && !theme->place->tick && theme->place->places == 0, "a theme that no track plays has no bar in the fields");

    const auto title = run("MGL 1\nCOMPOSITION \"Ab\xE2\x80\x8B" "c\"\n" + kHead.substr(6) + kSections + kLead);
    const Message* name = find(title, "mgl.name.invisible_code_point");
    check(name && name->shown() == "(whole song, no bar)" && name->line == 2, "a title: whole song, with its line");
    const auto json = run(R"({"mgl_version":1,"title":"Ab\u200bc","sections":[{"name":"A","bars":4}],"tracks":[{"name":"L","role":"lead","engine":"contour_arch"}]})");
    name = find(json, "mgl.name.invisible_code_point");
    check(name && name->shown() == "(whole song, no bar; no MGL line: the plan is JSON)", "the title of a JSON plan has two reasons: " + (name ? name->shown() : std::string("none")));

    // A plan that cannot be laid out: the warning keeps its line.
    const auto broken = run(kSong + "TRACK LEAD { ROLE LEAD; ENGINE no_such_engine; REGISTER C4..C6 }\nTRACK TWO { ROLE LEAD; ENGINE bass_octave; REGISTER C3..C5 }\n");
    const Message* role = find(broken, "mgl.sem.role_mismatch");
    check(role && role->shown() == "(bar not known: the plan has errors)" && role->line == 9, "a plan with errors: " + (role ? role->shown() : std::string("none")));
    const auto unread = run(kHead + "SECTION\n");
    check(!unread.empty() && unread.front().place && unread.front().place->barReason == "plan_has_errors", "a plan that cannot be read");

    // More than 100 messages, as text and as JSON.
    const std::string many = manyTracks();
    const auto cut = run(many);
    const Message* closing = find(cut, "mgl.too_many_diagnostics");
    check(closing && closing->line == 0 && closing->shown() == "(no bar and no line: the list was cut)", "the closing line of a cut text plan");
    check(closing && closing->place && closing->place->lineReason == "list_cut" && closing->place->barReason == "list_cut", "both reasons in the fields");
    const auto parsed = mgl::parseText(many);
    check(parsed.document.has_value(), "the plan with 110 tracks loads");
    if (parsed.document) {
        const auto cutJson = run(mgl::dumpCanonical(*parsed.document));
        closing = find(cutJson, "mgl.too_many_diagnostics");
        check(closing && closing->place && closing->place->lineReason == "list_cut", "the closing line of a cut JSON plan");
    }

    // The length against a brief: about the whole song, on the line of the first section, as before.
    const auto brief = run(kSong + kLead, 180.0);
    const Message* length = find(brief, "mgl.sem.brief_duration_mismatch");
    check(length && length->line == 5 && length->shown() == "(whole song, no bar)", "the length against a brief keeps the line of the first section");

    // A harmony that two sections play; a theme inside a phrase.
    const auto voicing = run(kHead + "SECTION A 4 BARS { HARMONY h }\nSECTION B 4 BARS { HARMONY h }\nHARMONY h { C | Am | F | G; VOICING DROP2 }\n" + kLead);
    const Message* harmony = find(voicing, "mgl.compile.no_effect", "VOICING");
    check(harmony && harmony->shown() == "(first at bar 1, tick 0; 2 places)", "a harmony that two sections play: " + (harmony ? harmony->shown() : std::string("none")));
    const auto inside = run(kSong + "THEME S { MOTIF C5 E5; RHYTHM 1/1 1/1 }\nTHEME T { MOTIF C5 E5; RHYTHM 1/1 1/1; TRANSFORM TRANSPOSE 2 }\nPHRASE P { S; T }\n"
                                    "TRACK LEAD { ROLE LEAD; THEME P; SECTIONS B }\n");
    const Message* moved = find(inside, "mgl.motif.out_of_key");
    check(moved && moved->shown() == "(bar 7, tick 11520)", "a theme that stands second in a phrase: " + (moved ? moved->shown() : std::string("none")));
}

void caseTexts() {
    // FR-006, FR-007: the bytes that a repair text quotes. Written out, so that a place inside the message is seen.
    const std::string plan = kSong + kLeadB + "; PARAM density_mode = 1; VARIATION 0 }\n";
    const auto c = mgl::checkPlan(plan);
    std::vector<std::string> lines;
    for (const auto& d : c.diagnostics) lines.push_back(mgl::formatDiagnostic(d));
    const std::vector<std::string> expected = {
        "8:96: warning mgl.sem.density_mode_unused: track LEAD: density_mode has no effect without DENSITY below 1 (hint: add DENSITY 0..1 to the track "
        "or an IN block, or remove the parameter)",
        "8:109: warning mgl.compile.no_effect: track LEAD: VARIATION 0 has no effect (hint: raise VARIATION (0..1) or remove it)"};
    check(lines == expected, "number, order and bytes of the messages");
    if (lines != expected)
        for (const auto& l : lines) std::printf("  got: %s\n", l.c_str());
    for (const Row& row : firstTable())
        for (const auto& m : run(row.plan, row.brief)) {
            check(m.text.find("tick ") == std::string::npos, m.code + ": no place in the message");
            check(!m.place || !m.place->complete() || m.formatted.find(mgl::placeText(*m.place)) == std::string::npos, m.code + ": no place in the formatted text");
        }
    // A command that is no plan check shows no half-made place.
    const auto parsed = mgl::parseText(firstTable()[8].plan);
    if (parsed.document)
        for (const auto& d : mgl::compile(*parsed.document).diagnostics) check(!d.place || !d.place->complete(), d.code + ": mgl compile gives no place");
    check(std::string(firstTable()[8].code) == "mgl.harm.cadence_mismatch" && parsed.document.has_value(), "the plan with a cadence was compiled");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4024_warning_place_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "codes") caseCodes();
    else if (mode == "named") caseNamed();
    else if (mode == "reasons") caseReasons();
    else if (mode == "texts") caseTexts();
    else check(false, "usage: codes | named | reasons | texts");
    if (failures) {
        std::printf("mg4024_warning_place_check %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("mg4024_warning_place_check %s: OK\n", mode.c_str());
    return 0;
}
