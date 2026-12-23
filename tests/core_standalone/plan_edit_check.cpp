// MG-3986: a person's edit of the key or of a section name is used in full or refused with a reason (Qt-free, no network).
//   key      ai.plan_edit_key: the texts of the contract, the empty field, and the refusals.
//   section  ai.plan_edit_section: a renamed section keeps its details and its tracks; each edit of the table in FR-008; the stored
//            form; and every example plan gives the same text as before without edits.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/plan_report.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("plan_edit_check: FAIL %s\n", what.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// Each section has details of its own, so a mix-up shows. Bass plays only in Verse, Lead changes its engine in Chorus.
const char* const kPlan = R"MGL(MGL 1
COMPOSITION "Names"
KEY C_MINOR
TEMPO 124
METER 4/4
SECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.4; HARMONY low }
SECTION Chorus 8 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY high }
SECTION Outro 4 BARS { TYPE OUTRO; ENERGY 0.2; HARMONY low }
HARMONY low { Cm | Ab | Eb | Bb }
HARMONY high { Fm | Cm | Ab | Bb }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; SECTIONS Verse }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5; IN Chorus { ENGINE contour_wave } }
)MGL";

orch::PlanDraft draftOf(const mgl::Document& doc) {
    orch::PlanDraft d = orch::defaultPlanDraft();
    d.name = doc.title.value_or("Plan");
    d.brief.key = doc.key ? doc.key->tonic + " " + doc.key->mode : std::string();
    d.brief.tempoBpm = doc.tempos.empty() ? 120 : static_cast<int>(doc.tempos.front().bpm);
    if (!doc.meters.empty()) {
        d.brief.meterNumerator = doc.meters.front().numerator;
        d.brief.meterDenominator = doc.meters.front().denominator;
    }
    d.sections.clear();
    for (const auto& s : doc.sections) d.sections.push_back(orch::PlanSection{s.name, s.bars});
    return d;
}

orch::PlanDraft planDraft() { return draftOf(*mgl::loadPlanSource(kPlan).document); }

Result<std::string> textOf(const orch::PlanDraft& d) { return composer::generationPlanText(kPlan, d); }

// "Verse 8 verse 0.4 low" per section; "?" where a detail is missing. A refusal gives its code.
std::string sectionsOf(const orch::PlanDraft& d) {
    const auto text = textOf(d);
    if (!text.ok()) return text.error().code + ": " + text.error().message;
    const auto doc = mgl::loadPlanSource(text.value()).document;
    if (!doc) return "no plan";
    std::string out;
    for (const auto& s : doc->sections) {
        char energy[16] = "?";
        if (s.energy) std::snprintf(energy, sizeof energy, "%.1f", *s.energy);
        out += (out.empty() ? "" : ", ") + s.name + " " + std::to_string(s.bars) + " " + s.type.value_or("?") + " " + energy + " " + s.harmony.value_or("?");
    }
    return out;
}

void expectSections(const orch::PlanDraft& d, const std::string& want, const std::string& what) {
    const std::string got = sectionsOf(d);
    expect(got == want, what + "\n  expected " + want + "\n  got      " + got);
}

// ---------------- key ----------------
void keyCase() {
    struct Row { const char* text; const char* tonic; const char* mode; };
    const std::vector<Row> read = {
        {"F#m", "F#", "minor"}, {"F# minor", "F#", "minor"}, {"f# minor", "F#", "minor"}, {"F-sharp minor", "F#", "minor"},
        {"F\xE2\x99\xAFm", "F#", "minor"},
        {"E", "E", "major"}, {"e", "E", "major"}, {"E major", "E", "major"}, {"E maj", "E", "major"},
        {"Bb", "Bb", "major"}, {"B-flat", "Bb", "major"}, {"B\xE2\x99\xAD major", "Bb", "major"},
        {"D minor", "D", "minor"}, {"D:minor", "D", "minor"}, {"D_MINOR", "D", "minor"}, {"Dm", "D", "minor"}, {"  D minor ", "D", "minor"},
        {"E minor pentatonic", "E", "minor_pentatonic"}, {"E dorian", "E", "dorian"}, {"A harmonic_minor", "A", "harmonic_minor"},
        {"in E minor", "E", "minor"}, {"key of E minor", "E", "minor"}, {"in the key of E", "E", "major"},
    };
    for (const auto& r : read) {
        const auto k = composer::planKeyFromText(r.text);
        expect(k.ok() && k.value().tonic == r.tonic && k.value().mode == r.mode,
               std::string("\"") + r.text + "\" gives " + r.tonic + " " + r.mode + ", got " + (k.ok() ? k.value().tonic + " " + k.value().mode : k.error().message));
        orch::PlanDraft d = planDraft();
        d.brief.key = r.text;
        const auto text = textOf(d);
        const auto doc = text.ok() ? mgl::loadPlanSource(text.value()).document : std::nullopt;
        expect(doc && doc->key && doc->key->tonic == r.tonic && doc->key->mode == r.mode, std::string("the plan has the key of \"") + r.text + "\"");
    }
    for (const char* t : {"H sharp-ish", "E and dark", "E happy", "D minor then F major", "minor", "#", "in"}) {
        orch::PlanDraft d = planDraft();
        d.brief.key = t;
        const auto text = textOf(d);
        expect(!text.ok() && text.error().code == "composer.flow.key" &&
                   text.error().message == std::string("the key field: \"") + t + "\" can't be read as a key; write it like F#m, F# minor or E",
               std::string("\"") + t + "\" is refused by name: " + (text.ok() ? "accepted" : text.error().code + " " + text.error().message));
    }
    for (const char* t : {"", "  "}) {  // an empty field keeps the plan's key
        orch::PlanDraft d = planDraft();
        d.brief.key = t;
        const auto text = textOf(d);
        expect(text.ok() && has(text.value(), "KEY C_MINOR\n"), "an empty key field keeps the plan's key");
    }
    // The report on brief and plan compares keys, not the way they are written.
    struct Same { const char* brief; const char* plan; const char* result; };
    for (const Same& r : {Same{"F#m", "F#_MINOR", orch::kPartKept}, Same{"E", "E_MAJOR", orch::kPartKept}, Same{"B-flat", "Bb_MAJOR", orch::kPartKept},
                          Same{"Gb", "F#_MAJOR", orch::kPartKept}, Same{"D minor", "D_MINOR", orch::kPartKept}, Same{"E", "E_MINOR", orch::kPartChanged},
                          Same{"F#m", "F_MINOR", orch::kPartChanged}, Same{"E dorian", "E_MINOR", orch::kPartChanged}, Same{"E and dark", "E_MAJOR", orch::kPartChanged}}) {
        std::string plan = kPlan;
        plan.replace(plan.find("C_MINOR"), 7, r.plan);
        const auto doc = mgl::loadPlanSource(plan).document;
        orch::PlanDraft d = planDraft();
        d.brief.key = r.brief;
        const auto parts = doc ? orch::planTranslation(d, *doc) : std::vector<orch::PlanPart>{};
        expect(!parts.empty() && parts[0].part == "key" && parts[0].brief == r.brief && parts[0].result == r.result,
               std::string("brief \"") + r.brief + "\" and plan " + r.plan + ": " + r.result + ", got " + (parts.empty() ? "no row" : parts[0].result));
    }
}

// ---------------- section ----------------
// The function as it was before MG-3986, for plans without edits.
Result<std::string> textBefore(std::string_view proposed, const orch::PlanDraft& d) {
    auto loaded = mgl::loadPlanSource(proposed);
    if (!loaded.document) return Error{"composer.flow.mgl", ""};
    mgl::Document doc = std::move(*loaded.document);
    doc.title = d.name;
    if (const auto sp = d.brief.key.find(' '); sp != std::string::npos) doc.key = mgl::KeySpec{d.brief.key.substr(0, sp), d.brief.key.substr(sp + 1), {}};
    if (doc.tempos.empty()) doc.tempos.push_back(mgl::TempoStmt{});
    doc.tempos.front().bpm = static_cast<double>(d.brief.tempoBpm);
    if (doc.meters.empty()) doc.meters.push_back(mgl::MeterStmt{});
    doc.meters.front().numerator = d.brief.meterNumerator;
    doc.meters.front().denominator = d.brief.meterDenominator;
    std::map<std::string, mgl::SectionStmt> old;
    for (const auto& s : doc.sections) old.emplace(s.name, s);
    std::vector<mgl::SectionStmt> sections;
    for (const auto& s : d.sections) {
        mgl::SectionStmt st;
        if (auto it = old.find(s.label); it != old.end()) st = it->second;
        st.name = s.label;
        st.bars = s.bars;
        sections.push_back(std::move(st));
    }
    doc.sections = std::move(sections);
    mgl::snapAuthoredLeads(doc);
    auto text = mgl::formatText(doc);
    if (!text.ok() || !mgl::checkPlan(*text.text).ok()) return Error{"composer.flow.plan", ""};
    return *text.text;
}

void unchangedPlans() {
    int same = 0;
    for (const auto* list : {&mgl::modelExamples(), &mgl::modelExamplesLintClean()})
        for (const auto& e : *list) {
            const auto loaded = mgl::loadPlanSource(e.text);
            if (!loaded.document) continue;
            const orch::PlanDraft d = draftOf(*loaded.document);
            const auto was = textBefore(e.text, d), is = composer::generationPlanText(e.text, d);
            expect(was.ok() == is.ok() && (was.ok() ? was.value() == is.value() : was.error().code == is.error().code), std::string("example ") + e.id + " keeps its bytes");
            same += was.ok() ? 1 : 0;
        }
    expect(same >= 10, "at least 10 example plans were compared, got " + std::to_string(same));
    // The order inside a section line, written out: a change of the writer itself shows too.
    const auto text = textOf(planDraft());
    expect(text.ok() && has(text.value(), "SECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.4; HARMONY low }\nSECTION Chorus 8 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY high }\n"),
           "the section lines of an unedited plan");
}

void storedForm() {
    orch::PlanDraft d = planDraft();
    const std::string plain = orch::planDraftToJson(d).dump();
    expect(!has(plain, "\"from\""), "a plan without a renamed section is stored as before");
    d.sections[0].from = "Verse";  // its own name: no rename
    expect(orch::planDraftToJson(d).dump() == plain, "a section with its own name is no rename");
    d.sections[0].label = "Story";
    const auto j = orch::planDraftToJson(d);
    const auto back = orch::planDraftFromJson(j);
    expect(back.ok() && back.value().sections == d.sections && orch::planDraftToJson(back.value()).dump() == j.dump(), "a renamed section is stored and read back");
    d.sections[0].from = "two\nlines";
    expect(!orch::planTextProblems(d).empty(), "the earlier name is checked like the name");
}

void sectionCase() {
    const std::string verse = " 8 verse 0.4 low", chorus = " 8 chorus 0.9 high", outro = "Outro 4 outro 0.2 low";
    expectSections(planDraft(), "Verse" + verse + ", Chorus" + chorus + ", " + outro, "no edit");

    orch::PlanDraft d = planDraft();
    d.sections[0] = {"Story", 12, "Verse"};
    expectSections(d, "Story 12 verse 0.4 low, Chorus" + chorus + ", " + outro, "a renamed and longer section keeps its details");
    auto text = textOf(d);
    expect(text.ok() && has(text.value(), "SECTIONS Story") && !has(text.value(), "Verse"), "the track that played in Verse plays in Story");

    d = planDraft();
    d.sections[1] = {"Hook", 8, "Chorus"};
    text = textOf(d);
    expect(text.ok() && has(text.value(), "IN Hook {") && !has(text.value(), "Chorus"), "a track's settings for Chorus follow the rename");

    d = planDraft();  // renamed and moved
    d.sections = {{"Outro", 4}, {"Story", 8, "Verse"}, {"Chorus", 8}};
    expectSections(d, outro + ", Story" + verse + ", Chorus" + chorus, "a renamed and moved section keeps its details");

    d = planDraft();  // exchanged names
    d.sections = {{"Chorus", 8, "Verse"}, {"Verse", 8, "Chorus"}, {"Outro", 4}};
    expectSections(d, "Chorus" + verse + ", Verse" + chorus + ", " + outro, "exchanged names: the details stay with the row");
    text = textOf(d);
    expect(text.ok() && has(text.value(), "SECTIONS Chorus") && has(text.value(), "IN Verse {"), "exchanged names: the tracks follow in one step");

    d = planDraft();  // added rows
    d.sections.insert(d.sections.begin() + 1, orch::PlanSection{"Bridge", 4});
    expectSections(d, "Verse" + verse + ", Bridge 4 ? ? ?, Chorus" + chorus + ", " + outro, "an added section has a name and a length only");
    d = planDraft();
    d.sections[0] = {"Story", 8, "Verse"};
    d.sections.push_back({"Verse", 4});
    expectSections(d, "Story" + verse + ", Chorus" + chorus + ", " + outro + ", Verse 4 ? ? ?", "a new row with the old name gets no details of the renamed section");
    d = planDraft();
    d.sections = {{"Verse", 8}, {"Chorus", 8}, {"Coda", 4}, {"Outro", 6}};
    expectSections(d, "Verse" + verse + ", Chorus" + chorus + ", Coda 4 ? ? ?, Outro 6 outro 0.2 low", "a removed and added section is that section again");
    d = planDraft();
    d.sections = {{"Story", 8, "Verse"}, {"Tale", 8, "Verse"}, {"Chorus", 8}};
    expectSections(d, "Story" + verse + ", Tale 8 ? ? ?, Chorus" + chorus, "one section's details go to one row only");

    // refusals
    struct Refusal { std::vector<orch::PlanSection> rows; std::string message; };
    const std::vector<Refusal> refused = {
        {{{"Verse", 8}, {"Chorus", 8}, {"Verse", 4, "Outro"}}, "sections 1 and 3 have the same name \"Verse\"; give one of them another name"},
        {{{"Verse", 8}, {"VERSE", 8, "Chorus"}}, "sections 1 and 2 have the same name \"VERSE\"; give one of them another name"},
        {{{"Verse", 8}, {"", 8, "Chorus"}}, "section 2 has no name"},
        {{{"my verse", 8, "Verse"}, {"Chorus", 8}}, "section 1: \"my verse\" can't be a section name; use letters, digits and _, for example my_verse"},
        {{{"Chorus", 8}, {"Verse", 4, "Outro"}},
         "track \"BASS\" plays in section \"Verse\", which was removed, and another section now has that name; give that section another name"},
    };
    for (const auto& r : refused) {
        d = planDraft();
        d.sections = r.rows;
        expectSections(d, "composer.flow.section: " + r.message, "refused by name");
    }
    d = planDraft();  // a removed section that a track names, as before
    d.sections.erase(d.sections.begin());
    text = textOf(d);
    expect(!text.ok() && text.error().code == "composer.flow.plan", "a removed section that a track names is refused as before");

    // Names that differ only in capitals are one name for the person, but the AI's own plan may have both.
    std::string both = kPlan;
    for (std::size_t at = 0; (at = both.find("Outro", at)) != std::string::npos;) both.replace(at, 5, "VERSE");
    const auto own = mgl::loadPlanSource(both).document;
    expect(own.has_value() && composer::generationPlanText(both, draftOf(*own)).ok(), "an unedited plan with Verse and VERSE is used as it is");
    // In that plan (Verse, Chorus, VERSE) one more row of either name, or a rename to it, is still refused with both row numbers.
    const std::vector<Refusal> third = {
        {{{"Verse", 8}, {"Chorus", 8}, {"VERSE", 4}, {"VERSE", 4}}, "sections 3 and 4 have the same name \"VERSE\"; give one of them another name"},
        {{{"Verse", 8}, {"Chorus", 8}, {"VERSE", 4}, {"Verse", 4}}, "sections 1 and 4 have the same name \"Verse\"; give one of them another name"},
        {{{"Verse", 8}, {"Chorus", 8}, {"VERSE", 4}, {"verse", 4}}, "sections 1 and 4 have the same name \"verse\"; give one of them another name"},
        {{{"Verse", 8}, {"VERSE", 8, "Chorus"}, {"VERSE", 4}}, "sections 2 and 3 have the same name \"VERSE\"; give one of them another name"},
    };
    for (const auto& r : third) {
        if (!own) break;
        d = draftOf(*own);
        d.sections = r.rows;
        text = composer::generationPlanText(both, d);
        const std::string got = text.ok() ? std::string("a plan") : text.error().code + ": " + text.error().message;
        expect(got == "composer.flow.section: " + r.message, "a plan with Verse and VERSE: got " + got + ", expected " + r.message);
    }

    expect(composer::allowedSectionName("section_4") == "section_4" && composer::allowedSectionName("section_4", {"Section_4", "section_4_2"}) == "section_4_3" &&
               composer::allowedSectionName(" 2nd verse!") == "section_2nd_verse" && composer::allowedSectionName("\xC3\xA9") == "section",
           "suggested names");
    const std::string longName = composer::allowedSectionName(std::string(200, 'x'), {std::string(56, 'x')});
    expect(mgl::isIdentifier(longName), "a long suggested name still fits: " + longName);

    storedForm();
    unchangedPlans();
}

}  // namespace

MG_TEST_MAIN_ARGS(plan_edit_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "key") keyCase();
    else if (mode == "section") sectionCase();
    else {
        std::printf("usage: plan_edit_check key|section\n");
        return 2;
    }
    if (g_failures) return 1;
    std::printf("plan_edit_check: OK\n");
    return 0;
}
