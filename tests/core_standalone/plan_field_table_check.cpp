// MG-3987: walks every key of a plan's stored form, changes one at a time and compares the plan text that the song is made from. Each
// key acts on that text or is in composer::planFieldsWithoutEffect(), never both and never neither; an unknown key fails. Qt-free.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/orchestration/plan_editing.h"

using namespace mg;

namespace {
const char* const kPlan = R"MGL(MGL 1
COMPOSITION "Fields"
KEY C_MINOR
TEMPO 124
METER 4/4
SECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.4; HARMONY low }
SECTION Chorus 8 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY high }
SECTION Outro 4 BARS { TYPE OUTRO; ENERGY 0.2; HARMONY low }
HARMONY low { Cm | Ab | Eb | Bb }
HARMONY high { Fm | Cm | Ab | Bb }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5 }
)MGL";

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("plan_field_table_check: FAIL %s\n", what.c_str());
}

Json texts(const std::vector<std::string>& items) {
    Json a = Json::array();
    for (const auto& i : items) a.push(Json(i));
    return a;
}

// Every field has a value that is not its default, so the stored form has every key.
orch::PlanDraft full() {
    orch::PlanDraft d;
    d.name = "Fields";
    d.brief.prompt = "a calm piece";
    d.brief.genre = "ambient";
    d.brief.mood = "calm";
    d.brief.key = "D minor";
    d.brief.tempoBpm = 90;
    d.brief.meterNumerator = 6;
    d.brief.meterDenominator = 8;
    d.brief.targetSeconds = 60;
    d.brief.instruments = {"piano"};
    d.brief.constraints = {"no drums"};
    d.brief.layers = 4;
    d.brief.tuning = "drop_d";
    d.sections = {{"Story", 8, "Verse"}, {"Chorus", 8}};
    d.songKinds = {orch::TaskKind::Form, orch::TaskKind::Harmony};
    d.sectionKinds = {orch::TaskKind::Bass, orch::TaskKind::Rhythm};
    return d;
}

// Another value for each key. A key of the stored form that is missing here is unknown and fails.
const std::map<std::string, Json>& otherValues() {
    static const std::map<std::string, Json> v{{"name", Json("Other")},
                                               {"brief.prompt", Json("a loud piece")},
                                               {"brief.genre", Json("techno")},
                                               {"brief.mood", Json("dark")},
                                               {"brief.key", Json("E minor")},
                                               {"brief.tempoBpm", Json(100)},
                                               {"brief.meterNumerator", Json(3)},
                                               {"brief.meterDenominator", Json(4)},
                                               {"brief.targetSeconds", Json(180)},
                                               {"brief.instruments", texts({"piano", "strings"})},
                                               {"brief.constraints", texts({"no bass"})},
                                               {"brief.layers", Json(5)},
                                               {"brief.tuning", Json("drop_c")},
                                               {"sections.label", Json("Tale")},
                                               {"sections.bars", Json(12)},
                                               {"sections.from", Json("Outro")},
                                               {"songKinds", texts({"form"})},
                                               {"sectionKinds", texts({"bass"})}};
    return v;
}

// The stored form of full() with one key changed ("brief.mood", "sections.bars" of the first section, "name").
Json with(const std::string& key, const Json& value) {
    Json j = orch::planDraftToJson(full());
    const auto dot = key.find('.');
    if (dot == std::string::npos) {
        j[key] = value;
        return j;
    }
    const std::string group = key.substr(0, dot), field = key.substr(dot + 1);
    if (group != "sections") {
        j[group][field] = value;
        return j;
    }
    Json rows = Json::array();
    const Json stored = j["sections"];  // named, so that it lives as long as the loop
    for (const auto& row : stored.asArray()) {
        Json r = row;
        if (rows.asArray().empty()) r[field] = value;
        rows.push(r);
    }
    j["sections"] = rows;
    return j;
}
}  // namespace

MG_TEST_MAIN(plan_field_table_check) {
    const Json stored = orch::planDraftToJson(full());
    std::set<std::string> keys;
    for (const auto& [name, value] : stored.asObject()) {
        if (name == "schema") continue;
        if (name == "brief")
            for (const auto& [field, unused] : value.asObject()) { (void)unused; keys.insert("brief." + field); }
        else if (name == "sections")
            for (const auto& [field, unused] : value.asArray().front().asObject()) { (void)unused; keys.insert("sections." + field); }
        else
            keys.insert(name);
    }
    for (const auto& [key, value] : otherValues()) { (void)value; expect(keys.count(key) == 1, "the stored form has no key " + key); }

    // Approval takes these two from the AI's plan; the Plan editor has no field for them.
    const std::set<std::string> fromTheAiPlan{"brief.layers", "brief.tuning"};
    const auto& listed = composer::planFieldsWithoutEffect();
    for (const auto& key : listed) expect(keys.count(key) == 1, "listed, but not stored: " + key);
    const auto before = composer::generationPlanText(kPlan, full());
    expect(before.ok(), "the plan text of the unchanged draft");
    if (!before.ok()) return 1;
    for (const auto& key : keys) {
        const auto other = otherValues().find(key);
        if (other == otherValues().end()) {
            expect(false, "unknown key " + key + ": does it act on the song, or does it belong in planFieldsWithoutEffect()?");
            continue;
        }
        const auto changed = orch::planDraftFromJson(with(key, other->second));
        expect(changed.ok() && !(changed.value() == full()), "the change of " + key + " is read");
        if (!changed.ok()) continue;
        const auto text = composer::generationPlanText(kPlan, changed.value());
        expect(text.ok(), "the plan text after a change of " + key + (text.ok() ? "" : ": " + text.error().message));
        if (!text.ok()) continue;
        const bool acts = text.value() != before.value();
        const bool isListed = std::find(listed.begin(), listed.end(), key) != listed.end();
        if (fromTheAiPlan.count(key)) expect(!acts && !isListed, key + " comes from the AI's plan");
        else expect(acts != isListed, key + (acts ? " acts on the song and is listed as without effect" : " neither acts nor is listed"));
        const std::vector<std::string> named = composer::changedWithoutEffect(full(), changed.value());
        expect(named == (isListed ? std::vector<std::string>{key} : std::vector<std::string>{}), "what is named after a change of " + key);
    }
    expect(composer::changedWithoutEffect(full(), full()).empty(), "nothing is named without a change");
    if (failures) return 1;
    std::printf("plan_field_table_check: OK\n");
    return 0;
}
