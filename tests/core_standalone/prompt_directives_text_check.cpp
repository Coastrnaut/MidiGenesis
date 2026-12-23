// MG-3950: core.prompt_directives_text. FOLLOW HARMONY on a THEME track, VARIATION, DEVELOPMENT and ENERGY a TO b change the notes or
// their loudness (MG-620, MG-637), so the newest version of every text an AI reads before it writes a plan must not call them without
// effect. The second part builds a small plan with and without each of the four, so the texts and the music cannot drift apart.
// Qt-free, offline, no provider call.
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define PD_CHECK(x) do { if (!(x)) { std::printf("prompt_directives_text_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

// ---- the texts ----

// What each corrected text says now, and what stood there before (specs/3950-mg-3950-plan-prompt-directives-text/data-model.md).
struct Corrected {
    const char* id;
    int older, newer;
    std::vector<std::pair<std::string, std::string>> nowAndBefore;
};
const std::string kDirections =
    ". These change the notes: FOLLOW HARMONY on a THEME track (fits the theme to the chords), VARIATION 0..1 on an ENGINE part, DEVELOPMENT "
    "in a THEME (its repeats), ENERGY a TO b (the loudness rises or falls). FOLLOW TRACK and FOLLOW on ENGINE tracks change nothing.";
const std::string kPlanDenial = ", and do not rely on FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO (they are recorded but not realised).";
const std::string kUnless = " unless its track says FOLLOW HARMONY";
const std::vector<Corrected> kCorrected = {
    {"plan.system", 4, 6, {{kDirections, kPlanDenial}}},
    {"plan.system", 5, 7, {{kDirections, kPlanDenial}}},
    {"songwriter.guide", 2, 3,
     {{kUnless, ""}, {"@end of the ENERGY rule@", "; ENERGY ... TO, VARIATION, DEVELOPMENT and FOLLOW are recorded but not generated, so do not rely on them"}}},
    {"mgl.reference.songwriting", 2, 3,
     {{kUnless, ""}, {"@end of the avoid list@", ", and do not rely on FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO (recorded but not realised)"}}},
    {"songwriter.role.form_specialist", 2, 3,
     {{"; ENERGY a TO b, VARIATION and DEVELOPMENT add growth and variety.",
       "; ENERGY ... TO, VARIATION, DEVELOPMENT and FOLLOW are recorded but not realised, so do not rely on them."}}},
    {"songwriter.role.melody_specialist", 1, 2, {{kUnless, ""}}},
    {"plan.from_spec.system", 1, 2,
     {{"6. You may use FOLLOW HARMONY on a THEME track, VARIATION on an ENGINE part, DEVELOPMENT in a THEME and ENERGY a TO b; ENERGY a TO b "
       "starts at the energy of the spec. Do not use FOLLOW TRACK, nor FOLLOW on an ENGINE part: they change nothing.",
       "6. Do not use FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO; contrast comes from rule 5."}}},
};

// The older text from the newer one: each new passage put back once. A passage marked with @ was only taken out: it is put back where the
// older text has it. "" when a passage is not there.
std::string undone(const Corrected& c, std::string text, const std::string& older) {
    for (const auto& [now, before] : c.nowAndBefore) {
        const bool removed = now.front() == '@';
        const auto at = removed ? older.find(before) : text.find(now);
        if (at == std::string::npos || at > text.size()) return {};
        text.replace(at, removed ? 0 : now.size(), before);
    }
    return text;
}

// Sentences with their white space made single; an ellipsis ("ENERGY ... TO") and a dot inside a word do not end one, a blank line and a
// new list item do (as in core.prompt_voicing_text).
std::vector<std::string> sentences(const std::string& text) {
    std::vector<std::string> out(1);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (!std::isspace(static_cast<unsigned char>(c))) {
            out.back() += c;
            continue;
        }
        const bool newItem = c == '\n' && i + 1 < text.size() && (text[i + 1] == '\n' || text[i + 1] == '-' || text[i + 1] == '#');
        const std::string& s = out.back();
        const bool ends = s.size() >= 2 && s.back() == '.' && s[s.size() - 2] != '.' && s[s.size() - 2] != ' ';
        if (newItem || ends) out.emplace_back();
        else if (!s.empty() && s.back() != ' ') out.back() += ' ';
    }
    return out;
}

// The sentence names a direction in a use that changes the notes: FOLLOW TRACK and FOLLOW on an ENGINE do not.
bool namesDirection(const std::string& s) {
    for (const char* word : {"VARIATION", "DEVELOPMENT", "ENERGY ... TO", "ENERGY a TO b"})
        if (contains(s, word)) return true;
    for (auto at = s.find("FOLLOW"); at != std::string::npos; at = s.find("FOLLOW", at + 6)) {
        const std::string after = s.substr(at + 6);
        if (!after.starts_with(" TRACK") && !after.starts_with(" on ENGINE") && !after.starts_with(" on an ENGINE")) return true;
    }
    return false;
}

// The first sentence that calls a direction without effect, or "" (the rule at the end of contracts/prompt-versions.md).
std::string denied(const std::string& text) {
    for (const auto& s : sentences(text)) {
        if (!namesDirection(s)) continue;
        for (const char* claim : {"not rely", "not generated", "not realised", "recorded", "changes no note", "changes nothing", "change nothing", "Do not use"})
            if (contains(s, claim)) return s;
    }
    return {};
}

// What main sent for the role comments before this feature (copied from prompt_kit.cpp at c5a5429958; the title is "Part").
const std::string kSentHead =
    "You are the Part role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on "
    "the findings given as JSON. Answer with one JSON object only: {\"commentary\": string}. Do not mention artists or "
    "existing songs; write original music only.\n"
    "Songwriter rules for your part (measured in song trials; the guard facts are alarms with bands, not goals, and you "
    "have not heard the song):\n"
    "";
const std::pair<const char*, const char*> kSentRules[] = {
    {"bass_specialist",
     "- The bass never goes below E1 (the gate checks the bass range whatever REGISTER says).\n"
     "- A bi_* bass engine needs at least 15 semitones of REGISTER.\n"
     "- Plan the band against the whole mix; a measured layout: bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio "
     "A5..A6. Leave the band above the bass to the harmony parts."},
    {"form_specialist",
     "- Sections play in order from bar 1; every section is 8 to 16 bars and a multiple of its 4-bar harmony loop; only an "
     "intro or outro may be 4 bars. Repeat sections instead of padding one long section.\n"
     "- Algorithmic form engines (af_*) fail on sections shorter than 5 bars.\n"
     "- Contrast between sections comes from harmony, register and density; ENERGY ... TO, VARIATION, DEVELOPMENT and "
     "FOLLOW are recorded but not realised, so do not rely on them."},
    {"melody_specialist",
     "- A THEME lasts exactly its harmony loop (or a whole multiple): it loops verbatim at a fixed pitch and does not "
     "follow chord changes, so a shorter hook drifts off the chords.\n"
     "- Strong-beat notes (1 and 3 in 4/4, 1 in 3/4) are chord tones of the chord sounding there; weak beats take steps, "
     "passing and neighbour tones.\n"
     "- About 60-75% of moves are steps (chord outlines near 0.3 are too jumpy, near 0.9 is dull); keep interval entropy at "
     "least 0.5. Every bar sums to the metre. The chorus peak is above every verse note.\n"
     "- An engine melody always has a REGISTER; motif and phrase engines ignore chords."},
    {"orchestrator",
     "- Plan registers for the whole mix (measured layout: bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio "
     "A5..A6); two sustained harmony parts never share a band, only the lead may overlap one accompaniment part.\n"
     "- Accompaniment parts span at least 24 semitones (gv_ghost_variation and at_ostinato_development too).\n"
     "- Contrast comes from register, density and muting per section.\n"
     "- Avoid cpx_contrary_motion, vl_register_aware, vl_contrary_outer, cnf_fugal_exposition and expect_phrase_arch."},
    {"rhythm_specialist",
     "- Mute the drums in the intro (IN INTRO { MUTE }).\n"
     "- Lift a chorus by switching the drum engine per section (IN CHORUS { ENGINE drums_rock }) or by DENSITY, not by "
     "filling every beat.\n"
     "- Keep the groove steady inside a section; drums need no REGISTER."},
};

int texts() {
    // Planted: the rule finds the older texts and leaves the true statements alone.
    for (const auto& c : kCorrected)
        if (std::string(c.id) != "songwriter.role.melody_specialist") PD_CHECK(!denied(findPrompt(c.id, c.older)->text).empty());
    PD_CHECK(!denied(composedPlanSystemPrompt(kPlanPromptVersionKit)).empty());
    PD_CHECK(!denied("- Loops. FOLLOW HARMONY is\n  recorded only.").empty());
    PD_CHECK(denied("- FOLLOW TRACK and FOLLOW on ENGINE tracks change nothing. VARIATION moves notes.").empty());

    bool ok = true;
    const auto expectRight = [&ok](const std::string& name, const std::string& text) {
        const std::string wrong = denied(text);
        if (wrong.empty()) return;
        std::printf("prompt_directives_text_check: %s still says: %s\n", name.c_str(), wrong.c_str());
        ok = false;
    };
    for (const auto& e : promptCatalogue())
        if (findPrompt(e.id) == &e) expectRight(e.id + " v" + std::to_string(e.version), e.text);
    // The role comments send main's text, byte for byte: the corrected rules are registered, but nobody approved sending them.
    PD_CHECK(songwriterGuideRoles().size() == std::size(kSentRules));
    for (const auto& [role, rules] : kSentRules) {
        const std::string sent = roleCommentarySystem("Part", role), main = kSentHead + rules;
        if (sent != main) std::printf("prompt_directives_text_check: the comment of %s is not the text of main:\n%s\n", role, sent.c_str());
        PD_CHECK(sent == main);
    }
    // Planted: one more version of every part is registered; the text that is sent stays the same, although the newest is another.
    auto more = promptCatalogue();
    for (const auto& role : songwriterGuideRoles()) {
        PromptEntry next = *findPrompt("songwriter.role." + role);
        ++next.version;
        next.text += " Planted.";
        more.push_back(next);
    }
    for (const auto& [role, rules] : kSentRules) {
        const PromptEntry* sent = songwriterRoleExcerpt(role, more);
        PD_CHECK(sent != nullptr && sent->text == rules);
        const PromptEntry* newest = nullptr;
        for (const auto& e : more)
            if (e.id == "songwriter.role." + std::string(role) && (!newest || e.version > newest->version)) newest = &e;
        PD_CHECK(newest != nullptr && newest->text != rules);
    }
    for (int v : {kPlanPromptVersionKitDirections, kPlanPromptVersionGuideDirections, kPlanPromptVersionRangesDirections}) {
        PD_CHECK(isPlanPromptVersion(v) && planPromptAllowsDirections(v) && !planPromptAllowsDirections(v - 3));
        const std::string text = composedPlanSystemPrompt(v);
        expectRight("plan prompt version " + std::to_string(v), text);
        PD_CHECK(contains(text, "expect_phrase_arch" + kDirections));  // what each one does, and the uses without effect
        PD_CHECK(contains(text, v == kPlanPromptVersionRangesDirections ? mgl::modelReferenceLintClean() : mgl::modelReference()));
        PlanPromptOptions options;
        options.version = v;
        PD_CHECK(llmPlanRequest(defaultPlanDraft(), "m", 4096, {}, options).system == text);
    }
    PD_CHECK(ok);
    PD_CHECK(!isPlanPromptVersion(kPlanPromptVersionLast + 1) && kPlanPromptVersionLast == kPlanPromptVersionRangesDirections);
    PD_CHECK(PlanPromptOptions{}.version == kPlanPromptVersionKit);
    const std::size_t largest = composedPlanSystemPrompt(kPlanPromptVersionGuideDirections).size();
    if (largest > 13600) std::printf("prompt_directives_text_check: version 9 has %zu bytes\n", largest);
    PD_CHECK(largest <= 13600);  // FR-011, the limit of core.songwriter_guide

    // A theme follows the chords when its track says so: every newest text that says it does not names the exception.
    for (const auto& e : promptCatalogue()) {
        if (findPrompt(e.id) != &e) continue;
        for (const char* claim : {"does not follow the chords", "does not follow chord changes"})
            for (auto at = e.text.find(claim); at != std::string::npos; at = e.text.find(claim, at + 1))
                if (!e.text.substr(at + std::string(claim).size()).starts_with(kUnless)) {
                    std::printf("prompt_directives_text_check: %s v%d says '%s' without the exception\n", e.id.c_str(), e.version, claim);
                    ok = false;
                }
    }
    PD_CHECK(ok);

    // FR-004: with the named passages put back, each corrected text is the older one.
    for (const auto& c : kCorrected) {
        const PromptEntry *older = findPrompt(c.id, c.older), *newer = findPrompt(c.id, c.newer);
        PD_CHECK(older && newer && older->text != newer->text && findPrompt(c.id) == (c.newer == 6 ? findPrompt(c.id, 7) : newer));
        if (undone(c, newer->text, older->text) != older->text) {
            std::printf("prompt_directives_text_check: %s v%d differs from v%d in more than the named passages\n", c.id, c.newer, c.older);
            ok = false;
        }
        PD_CHECK(undone(c, newer->text + " Planted.", older->text) != older->text);
    }
    PD_CHECK(ok);
    return 0;
}

// ---- the music ----

const char* const kSong =
    "MGL 1\nCOMPOSITION \"Planted small song\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
    "SECTION A 8 BARS { TYPE VERSE; ENERGY 0.3 }\n"
    "HARMONY main { C | F | G | Am }\n"
    "THEME TUNE { MOTIF C5 D5 E5 B4; RHYTHM 1/4 1/4 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME TUNE }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n";

struct Direction {
    const char *name, *from, *to;
};
const Direction kFour[] = {
    {"FOLLOW HARMONY", "THEME TUNE }\nTRACK BASS", "THEME TUNE; FOLLOW HARMONY }\nTRACK BASS"},
    {"VARIATION", "REGISTER G1..G3 }", "REGISTER G1..G3; VARIATION 0.8 }"},
    {"DEVELOPMENT", "RHYTHM 1/4 1/4 1/4 1/4 }", "RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT INVERSION }"},
    {"ENERGY a TO b", "ENERGY 0.3 }", "ENERGY 0.3 TO 0.9 }"},
};

// The notes of the song, or "" when the plan does not build.
using Build = std::function<mgl::CompileResult(const mgl::Document&)>;
std::string notesOf(const std::string& plan, const Build& build) {
    const auto parsed = mgl::parseAny(plan);
    if (!parsed.ok()) return {};
    const auto song = build(*parsed.document);
    if (!song.ok()) return {};
    std::string out;
    for (const auto& t : song.composition->tracks) {
        out += t.name + ":";
        for (const auto& n : t.notes)
            out += " " + std::to_string(n.start) + "/" + std::to_string(n.duration) + "/" + std::to_string(n.pitch) + "/" + std::to_string(n.velocity);
        out += "\n";
    }
    return out;
}

// The directions that leave the song as it is; "?" for a plan that does not build.
std::vector<std::string> withoutEffect(const Build& build) {
    std::vector<std::string> out;
    const std::string plain = notesOf(kSong, build);
    for (const auto& d : kFour) {
        std::string plan = kSong;
        const auto at = plan.find(d.from);
        if (at != std::string::npos) plan.replace(at, std::string(d.from).size(), d.to);
        const std::string changed = at == std::string::npos ? std::string() : notesOf(plan, build);
        if (plain.empty() || changed.empty()) out.push_back(std::string("? ") + d.name);
        else if (changed == plain) out.push_back(d.name);
    }
    return out;
}

int music() {
    const Build product = [](const mgl::Document& doc) { return mgl::compile(doc); };
    const auto none = withoutEffect(product);
    for (const auto& name : none) std::printf("prompt_directives_text_check: %s does not change the song\n", name.c_str());
    PD_CHECK(none.empty());

    // Planted: a build that ignores VARIATION is named.
    const Build noVariation = [](const mgl::Document& doc) {
        mgl::Document d = doc;
        for (auto& t : d.tracks) t.variation.reset();
        return mgl::compile(d);
    };
    PD_CHECK(withoutEffect(noVariation) == std::vector<std::string>{"VARIATION"});
    return 0;
}

}  // namespace

MG_TEST_MAIN(prompt_directives_text_check) {
    if (texts() != 0 || music() != 0) return 1;
    for (const auto& c : kCorrected) std::printf("prompt_directives_text_check: %s v%d -> v%d %s\n", c.id, c.older, c.newer, findPrompt(c.id, c.newer)->hash().c_str());
    std::printf("prompt_directives_text_check: OK\n");
    return 0;
}
