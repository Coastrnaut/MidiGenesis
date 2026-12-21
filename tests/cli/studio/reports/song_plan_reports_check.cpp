// The song reports about plan and form, through the studio commands and against planted false reports:
// completeness, completeness_false (MG-3039), sections, sections_false (MG-2992).
#include "mg_test_main.h"

#include <algorithm>

#include "midigenesis/analysis/plan_completeness.h"
#include "midigenesis/analysis/section_boundaries.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

// ---------------- MG-3039 ----------------
// Three parts, two sections; the lead rests in the first by plan.
constexpr const char* kPlan = R"(MGL 1
COMPOSITION "Reports"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION VERSE 4 BARS { TYPE VERSE; ENERGY 0.5 }
SECTION CHORUS 4 BARS { TYPE CHORUS; ENERGY 0.8 }
HARMONY main { C | G | Am | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER A3..C6; SECTIONS CHORUS }
)";

mgl::Project planned() {
    const auto parsed = mgl::parseText(kPlan);
    for (const auto& d : parsed.diagnostics) std::printf("  plan: %s %s\n", d.code.c_str(), d.message.c_str());
    EXPECT(parsed.ok(), "the plan of the test is valid");
    mgl::Project p;
    if (!parsed.ok()) return p;
    p.plan = *parsed.document;
    const auto compiled = mgl::compile(p.plan);
    for (const auto& d : compiled.diagnostics) std::printf("  compile: %s %s\n", d.code.c_str(), d.message.c_str());
    EXPECT(compiled.ok(), "the plan of the test compiles");
    if (compiled.ok()) p.score = *compiled.composition;
    return p;
}

void removeNotes(Composition& c, const std::string& part, int fromBar, int toBar) {
    for (Track& t : c.tracks)
        if (t.name == part)
            std::erase_if(t.notes, [&](const Note& n) { return n.end() > c.timeMap.barToTick(fromBar - 1) && n.start < c.timeMap.barToTick(toBar); });
}

std::string placeOf(const Json& report, const std::string& part, int section) {
    for (const Json& p : report["places"].asArray())
        if (p["part"].asString() == part && p["section_index"].asInt() == section) return p["state"].asString() + ":" + p["reason"].asString();
    return "not listed";
}

void completeness() {
    const mgl::Project p = planned();
    if (failures) return;
    Composition start;
    addTrack(start, "Start", TrackRole::Bass);
    Song song(start);
    song.save(ws::envelopeFromProject(p).value(), "compiled", "main", ws::ChangeKind::MglCompile);
    const std::size_t versions = song.versions(), events = song.events();
    Answer r = song.studio({"song", "completeness"});
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "complete" && r.result()["plan"].asString() == "attached", "the unedited song is complete: " + r.text());
    EXPECT(r.result()["places"].size() == 3 * 2, "one line per part and section");
    EXPECT(placeOf(r.result(), "LEAD", 0) == "planned_rest:" && placeOf(r.result(), "LEAD", 1) == "sounding:", "a planned rest is no gap: " + r.text());
    EXPECT(song.studio({"song", "completeness"}).out == r.out, "the same song gives the same report");
    EXPECT(song.versions() == versions && song.events() == events, "the check stores nothing");

    // Bass notes of the chorus gone, the keys muted, the lead renamed: three reasons, the rest unchanged.
    Composition edited = song.notes();
    removeNotes(edited, "BASS", 5, 8);
    for (Track& t : edited.tracks) {
        if (t.name == "KEYS") t.muted = true;
        if (t.name == "LEAD") t.name = "Solo";
    }
    const auto detached = ws::applyManualEdit(song.head().envelope, edited, "edited by hand");  // an edit keeps the plan for reference only
    EXPECT(detached.ok(), "the edited song keeps its plan for reference");
    if (detached.ok()) song.save(detached.value(), "edited");
    r = song.studio({"song", "completeness"});
    const Json& e = r.result();
    EXPECT(e["outcome"].asString() == "gaps" && e["plan"].asString() == "detached", "gaps, and the plan is a reference: " + r.text());
    EXPECT(e["places"].size() == 6, "still one line per part and section");
    EXPECT(placeOf(e, "BASS", 0) == "sounding:" && placeOf(e, "BASS", 1) == "gap:no_notes", "no notes: " + r.text());
    EXPECT(placeOf(e, "KEYS", 0) == "gap:part_muted" && placeOf(e, "KEYS", 1) == "gap:part_muted", "part muted");
    EXPECT(placeOf(e, "LEAD", 0) == "planned_rest:" && placeOf(e, "LEAD", 1) == "gap:part_missing", "part missing");
    EXPECT(e["extra_parts"].size() == 1 && e["extra_parts"].asArray()[0].asString() == "Solo", "the renamed part is not in the plan");
    EXPECT(e["counts"]["gaps"].asInt() == 4 && e["counts"]["planned_rests"].asInt() == 1 && e["counts"]["sounding"].asInt() == 1, "the counts: " + e["counts"].dump());

    // A planned section that the song does not have comes before every other reason.
    Composition cut = p.score;
    cut.sections.pop_back();
    const auto noChorus = analysis::checkCompleteness(p.plan, cut);
    EXPECT(noChorus.ok() && noChorus->places[1].reason == "section_missing" && !noChorus->sections[1].present, "section missing");
    // A note held over from the verse sounds in the chorus.
    Composition held = p.score;
    removeNotes(held, "BASS", 5, 8);
    for (Track& t : held.tracks)
        if (t.name == "BASS") t.notes.back().duration = held.timeMap.barToTick(5) - t.notes.back().start;
    const auto heldReport = analysis::checkCompleteness(p.plan, held);
    EXPECT(heldReport.ok() && heldReport->places[1].state == "sounding" && heldReport->places[1].notes == 1, "a held note counts");

    Composition plain;
    addTrack(plain, "Bass", TrackRole::Bass);
    play(plain, 0, 1, 2, 4, 40);
    r = Song(plain).studio({"song", "completeness"});
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "no_plan" && r.result()["places"].size() == 0, "without a plan nothing is invented: " + r.text());
}

void completenessFalse() {
    const mgl::Project p = planned();
    Composition c = p.score;
    removeNotes(c, "BASS", 5, 8);
    const auto good = analysis::checkCompleteness(p.plan, c);
    EXPECT(good.ok() && analysis::verifyCompleteness(good.value(), p.plan, c).ok(), "the true report is accepted");
    if (failures) return;
    const auto rejected = [&](const char* what, const char* code, const char* names, const std::function<void(analysis::CompletenessReport&)>& plant) {
        analysis::CompletenessReport bad = good.value();
        plant(bad);
        const Status s = analysis::verifyCompleteness(bad, p.plan, c);
        EXPECT(!s.ok() && s.error().code == code && s.error().message.find(names) != std::string::npos,
               std::string(what) + (s.ok() ? " was accepted" : ": " + s.error().code + " " + s.error().message));
    };
    // Places: Bass verse, Bass chorus (gap), Keys verse, Keys chorus, Lead verse (rest), Lead chorus.
    rejected("a missing line", "completeness.places", "KEYS", [](auto& r) { r.places.erase(r.places.begin() + 3); });
    rejected("an extra line", "completeness.places", "Strings", [](auto& r) {
        r.places.push_back(r.places[0]);
        r.places.back().part = "Strings";
    });
    rejected("a false sounding", "completeness.state", "BASS", [](auto& r) {
        r.places[1].state = "sounding";
        r.places[1].reason.clear();
    });
    rejected("a false gap", "completeness.state", "BASS", [](auto& r) {
        r.places[0].state = "gap";
        r.places[0].reason = "no_notes";
    });
    rejected("a wrong count", "completeness.count", "KEYS", [](auto& r) { ++r.places[2].notes; });
    rejected("a wrong reason", "completeness.reason", "BASS", [](auto& r) { r.places[1].reason = "part_muted"; });
    rejected("a false outcome", "completeness.outcome", "gaps", [](auto& r) { r.outcome = "complete"; });
}

// ---------------- MG-2992 ----------------
// Intro (bass), Verse (bass, keys), Chorus (all, denser), 4 bars each.
Composition threeSections() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Keys", TrackRole::Chords);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 12, 4, 36);
    play(c, 1, 5, 12, 4, 55);
    play(c, 2, 9, 12, 8, 72);
    c.sections = {{"Intro", "intro", 0, 4}, {"Verse", "verse", 4, 4}, {"Chorus", "chorus", 8, 4}};
    return c;
}

std::string boundaries(const Json& report) {
    std::string out;
    for (const Json& s : report["sections"].asArray())
        out += s["label"].asString() + "=" + (s["boundary"].isString() ? s["boundary"].asString() + "(" + s["reason"].asString() + ")" : std::to_string(s["boundary"].asInt())) + " ";
    return out;
}

void sections() {
    Song song(threeSections());
    const std::size_t versions = song.versions(), events = song.events();
    Answer r = song.studio({"song", "sections"});
    EXPECT(r.code == 0 && boundaries(r.result()) == "Intro=1 Verse=5 Chorus=9 ", "three boundaries at the exact bar: " + r.text());
    EXPECT(r.result()["outcome"].asString() == "all_found" && r.result()["labels_from"].asString() == "song", "outcome and where the labels come from");
    EXPECT(song.versions() == versions && song.events() == events, "the report stores nothing");
    const std::string changes = r.result()["changes"].dump();

    // Other labels, the same notes: the changes stay. A label one bar late is still near; the other place is unknown.
    song.edit("labels", [](Composition& c) { c.sections = {{"A", "", 0, 5}, {"B", "", 5, 1}, {"C", "", 6, 6}}; });
    r = song.studio({"song", "sections"});
    EXPECT(r.result()["changes"].dump() == changes, "labels do not change what the notes show");
    EXPECT(boundaries(r.result()) == "A=1 B=5 C=unknown(no_change_near) " && r.result()["outcome"].asString() == "some_unknown", "near and unknown: " + boundaries(r.result()));
    EXPECT(r.result()["sections"].size() == 3 && r.result()["sections"].asArray()[1]["offset_bars"].asInt() == -1, "the distance is shown: " + r.text());
    EXPECT(r.result()["unnamed_changes"].dump() == "[9]", "a change without a section is listed: " + r.result()["unnamed_changes"].dump());

    // One bar repeated under two labels: the second boundary is not claimed.
    Composition same;
    addTrack(same, "Bass", TrackRole::Bass);
    play(same, 0, 1, 1, 4, 36);
    const std::vector<Note> bar = same.tracks[0].notes;
    for (int b = 1; b < 8; ++b)
        for (Note n : bar) {
            n.id = same.allocateId();
            n.start += b * same.timeMap.ticksPerBar(0);
            same.tracks[0].notes.push_back(n);
        }
    same.sections = {{"Verse", "", 0, 4}, {"Chorus", "", 4, 4}};
    r = Song(same).studio({"song", "sections"});
    EXPECT(boundaries(r.result()) == "Verse=1 Chorus=unknown(no_change_near) ", "nothing changes, nothing is claimed: " + boundaries(r.result()));

    Composition silent = threeSections();
    for (Track& t : silent.tracks) t.muted = true;
    r = Song(silent).studio({"song", "sections"});
    EXPECT(boundaries(r.result()) == "Intro=unknown(no_notes) Verse=unknown(no_notes) Chorus=unknown(no_notes) ", "a silent song: " + boundaries(r.result()));
    // One bar after the place is too little to compare: the chorus stops after its first bar.
    Composition brief = threeSections();
    for (Track& t : brief.tracks) std::erase_if(t.notes, [&](const Note& n) { return n.start >= brief.timeMap.barToTick(9); });
    r = Song(brief).studio({"song", "sections"});
    EXPECT(boundaries(r.result()).find("Chorus=unknown") != std::string::npos, "too short to compare: " + boundaries(r.result()));
    Composition none = threeSections();
    none.sections.clear();
    r = Song(none).studio({"song", "sections"});
    EXPECT(r.result()["outcome"].asString() == "no_sections" && r.result()["changes"].dump() == "[1,5,9]", "no sections, but the changes are listed: " + r.text());
}

void sectionsFalse() {
    const Composition c = threeSections();
    const auto good = analysis::sectionBoundaries(c);
    EXPECT(analysis::verifySectionBoundaries(good, c).ok(), "the true report is accepted");
    const auto rejected = [&](const char* what, const char* code, const char* names, const std::function<void(analysis::SectionBoundaryReport&)>& plant) {
        auto bad = good;
        plant(bad);
        const Status s = analysis::verifySectionBoundaries(bad, c);
        EXPECT(!s.ok() && s.error().code == code && s.error().message.find(names) != std::string::npos,
               std::string(what) + (s.ok() ? " was accepted" : ": " + s.error().code + " " + s.error().message));
    };
    const auto unknown = [](auto& s, const char* why) {
        s.known = false;
        s.boundaryBar = 0;
        s.reason = why;
    };
    rejected("a missing section", "sections.missing", "Chorus", [](auto& r) { r.sections.pop_back(); });
    rejected("a missing label", "sections.label", "Verse", [](auto& r) { r.sections[1].label.clear(); });
    rejected("a wrong label", "sections.label", "Verse", [](auto& r) { r.sections[1].label = "Bridge"; });
    rejected("an invented boundary", "sections.boundary", "Verse", [](auto& r) { r.sections[1].boundaryBar = 6; });
    rejected("a boundary of another section", "sections.boundary", "Chorus", [](auto& r) { r.sections[2].boundaryBar = 5; });
    rejected("an empty boundary", "sections.unknown", "Verse", [&](auto& r) { unknown(r.sections[1], ""); });
    rejected("a found boundary called unknown", "sections.unknown", "Verse", [&](auto& r) { unknown(r.sections[1], "no_change_near"); });
    rejected("a false change", "sections.changes", "changes", [](auto& r) { r.changes.push_back(11); });
}

}  // namespace

MG_TEST_MAIN_ARGS(song_plan_reports_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "completeness") completeness();
        else if (mode == "completeness_false") completenessFalse();
        else if (mode == "sections") sections();
        else if (mode == "sections_false") sectionsFalse();
        else {
            std::printf("usage: song_plan_reports_check completeness|completeness_false|sections|sections_false\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("song_plan_reports_check", mode);
}
