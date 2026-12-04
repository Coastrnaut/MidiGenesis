// MG-621 owner amendment 2026-12-03 (second): chord_snap on for AI- and template-written leads, engine default off.
// Checks the shared plan rewrite (lead tracks on chord-aware engines get chord_snap = 1; explicit values, other tracks
// and other engines untouched; IN-block engine switches; idempotent), the AI song flow's generation plan, the
// lead-composer planner, the one-step AI plan request, and that hand-written plans compile exactly as before.
// Offline: no provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/orchestration/lead_composer.h"

using namespace mg;

#define AL_CHECK(x) do { if (!(x)) { std::printf("authored_leads_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const char* kPlan =
    "MGL 1\n"
    "COMPOSITION \"Authored\"\n"
    "KEY C_MAJOR\n"
    "TEMPO 100\n"
    "METER 4/4\n"
    "SECTION A1 8 BARS { TYPE VERSE; HARMONY loop_a }\n"
    "SECTION B1 8 BARS { TYPE CHORUS; HARMONY loop_b }\n"
    "HARMONY loop_a { C | Am | F | G }\n"
    "HARMONY loop_b { F | G | C | C }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n"
    "TRACK LEAD { ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6 }\n"
    "TRACK KEEP0 { ENGINE phrase_sentence; ROLE LEAD; REGISTER C4..C6; PARAM chord_snap = 0 }\n"
    "TRACK SEARCH { ENGINE search_cadence_target; ROLE LEAD; REGISTER C4..C6 }\n"
    "TRACK STR { ENGINE motif_inversion_answer; ROLE STRINGS; REGISTER C3..C5 }\n"
    "TRACK SWITCH { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN B1 { ENGINE phrase_sentence } }\n"
    "TRACK MIXED { ENGINE antecedent_consequent; ROLE LEAD; REGISTER C4..C6; IN A1 { DENSITY 0.9 }; IN B1 { ENGINE contour_wave } }\n"
    "TRACK INKEEP { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN B1 { ENGINE motif_sequence_up; PARAM chord_snap = 0 } }\n"
    "TRACK PART { ENGINE phrase_sentence; ROLE LEAD; REGISTER C4..C6; IN B1 { PARAM chord_snap = 0 } }\n";

const mgl::TrackStmt* track(const mgl::Document& d, const std::string& name) {
    for (const auto& t : d.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const mgl::SectionOverride* block(const mgl::TrackStmt& t, const std::string& sec) {
    for (const auto& o : t.overrides)
        if (o.section == sec) return &o;
    return nullptr;
}
bool hasSnap(const std::map<std::string, double>& p, double v) {
    auto it = p.find(mgl::kChordSnapParam);
    return it != p.end() && it->second == v;
}
bool noSnap(const std::map<std::string, double>& p) { return !p.count(mgl::kChordSnapParam); }

std::string notesKey(const Track& t) {
    std::string k;
    for (const auto& n : t.notes) k += std::to_string(n.start) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.duration) + ";";
    return k;
}
// Timing and pitch class: composeSong's clash resolution may move a lower-priority note by an octave when the lead moves.
std::string classKey(const Track& t) {
    std::string k;
    for (const auto& n : t.notes) k += std::to_string(n.start) + ":" + std::to_string(n.pitch % 12) + ":" + std::to_string(n.duration) + ";";
    return k;
}
const Track* scoreTrack(const Composition& c, TrackRole r) {
    for (const auto& t : c.tracks)
        if (t.role == r) return &t;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(authored_leads_check) {
    // ---- engine test ----
    AL_CHECK(mgl::engineTakesChordSnap("motif_interval_contraction") && mgl::engineTakesChordSnap("phrase_sentence"));
    AL_CHECK(mgl::engineTakesChordSnap("antecedent_consequent") && mgl::engineTakesChordSnap("call_response"));
    AL_CHECK(!mgl::engineTakesChordSnap("search_cadence_target") && !mgl::engineTakesChordSnap("contour_arch"));
    AL_CHECK(!mgl::engineTakesChordSnap("bass_root_fifth") && !mgl::engineTakesChordSnap("no_such_engine"));

    // ---- the plan rewrite ----
    auto loaded = mgl::loadPlanSource(kPlan);
    AL_CHECK(loaded.document.has_value());
    AL_CHECK(mgl::checkPlan(kPlan).ok());
    mgl::Document doc = *loaded.document;
    const auto adds = mgl::snapAuthoredLeads(doc);
    AL_CHECK(adds.size() == 4);  // LEAD (track), SWITCH B1, MIXED A1, PART (track)
    AL_CHECK(hasSnap(track(doc, "LEAD")->params, 1.0));
    AL_CHECK(hasSnap(track(doc, "KEEP0")->params, 0.0));                          // explicit 0 kept
    AL_CHECK(noSnap(track(doc, "SEARCH")->params));                               // engine without the parameter
    AL_CHECK(noSnap(track(doc, "STR")->params));                                  // not a lead
    AL_CHECK(noSnap(track(doc, "BASS")->params));
    AL_CHECK(noSnap(track(doc, "SWITCH")->params) && hasSnap(block(*track(doc, "SWITCH"), "B1")->params, 1.0));
    AL_CHECK(noSnap(track(doc, "MIXED")->params) && hasSnap(block(*track(doc, "MIXED"), "A1")->params, 1.0));
    AL_CHECK(noSnap(block(*track(doc, "MIXED"), "B1")->params));                  // contour engine in that block
    AL_CHECK(noSnap(track(doc, "INKEEP")->params) && hasSnap(block(*track(doc, "INKEEP"), "B1")->params, 0.0));
    // explicit value in one IN block only: the track value covers the other sections, the block keeps its 0 (T053)
    AL_CHECK(hasSnap(track(doc, "PART")->params, 1.0) && hasSnap(block(*track(doc, "PART"), "B1")->params, 0.0));
    bool sawTrackLevel = false;
    for (const auto& a : adds) sawTrackLevel = sawTrackLevel || (a.track == "LEAD" && a.section.empty() && a.engine == "motif_interval_contraction");
    AL_CHECK(sawTrackLevel);
    AL_CHECK(mgl::snapAuthoredLeads(doc).empty());  // idempotent
    auto text = mgl::formatText(doc);
    AL_CHECK(text.ok() && mgl::checkPlan(*text.text).ok());  // still a valid plan

    // ---- hand-written plans: byte-identical text and notes (engine default stays 0) ----
    auto plainText = mgl::formatText(*loaded.document);
    AL_CHECK(plainText.ok() && plainText.text->find("chord_snap = 1") == std::string::npos);
    mgl::Document explicitOff = *loaded.document;
    for (auto& t : explicitOff.tracks)
        if (t.name == "LEAD") t.params[mgl::kChordSnapParam] = 0.0;
    auto c0 = mgl::compile(*loaded.document);
    auto c1 = mgl::compile(explicitOff);
    auto cs = mgl::compile(doc);
    AL_CHECK(c0.ok() && c1.ok() && cs.ok());
    std::size_t leadDiff = 0;
    for (std::size_t i = 0; i < c0.composition->tracks.size(); ++i) {
        const Track& a = c0.composition->tracks[i];
        AL_CHECK(notesKey(a) == notesKey(c1.composition->tracks[i]));  // absent == explicit 0
        if (a.name == "LEAD" && notesKey(a) != notesKey(cs.composition->tracks[i])) ++leadDiff;
        if (a.name == "BASS" || a.name == "STR" || a.name == "SEARCH" || a.name == "KEEP0")
            AL_CHECK(notesKey(a) == notesKey(cs.composition->tracks[i]));  // untouched tracks
    }
    AL_CHECK(leadDiff == 1);  // the snapped lead really changed

    // ---- AI song flow generation plan ----
    orch::PlanDraft d;
    d.name = "Authored";
    d.brief.key = "C major";
    d.brief.tempoBpm = 100;
    d.sections = {orch::PlanSection{"A1", 8}, orch::PlanSection{"B1", 8}};
    auto gen = composer::generationPlanText(kPlan, d);
    AL_CHECK(gen.ok());
    auto genDoc = mgl::loadPlanSource(gen.value()).document;
    AL_CHECK(genDoc && hasSnap(track(*genDoc, "LEAD")->params, 1.0) && hasSnap(track(*genDoc, "KEEP0")->params, 0.0));
    AL_CHECK(noSnap(track(*genDoc, "STR")->params) && noSnap(track(*genDoc, "SEARCH")->params));

    // ---- lead-composer planner (offline fallback): the hook lead has no engine, nothing added ----
    orch::CompositionBrief brief;
    brief.text = "a calm folk song";
    auto lead = orch::planComposition(brief);
    AL_CHECK(lead.ok());
    mgl::Document planned = lead.plan->plan;
    AL_CHECK(mgl::snapAuthoredLeads(planned).empty());

    // ---- one-step AI plan (algorithmic fallback) ----
    auto plan = ai::planWithFallback(nullptr, "a bright pop song", 1, 7);
    AL_CHECK(plan.ok());
    ai::SongPlan sp = plan.value();
    bool hasLead = false;
    for (auto& t : sp.tracks)
        if (t.role == TrackRole::Lead) { t.engine = "motif_interval_contraction"; hasLead = true; }
    AL_CHECK(hasLead);
    gen::ComposeRequest req = ai::requestFromPlan(sp, 7);
    AL_CHECK(req.roleParams.count(TrackRole::Lead) && hasSnap(req.roleParams.at(TrackRole::Lead), 1.0));
    AL_CHECK(req.roleParams.size() == 1);
    gen::ComposeRequest plain = req;
    plain.roleParams.clear();
    auto songSnap = gen::composeSong(req);
    auto songPlain = gen::composeSong(plain);
    AL_CHECK(songSnap.ok() && songPlain.ok());
    AL_CHECK(songSnap.value().tracks.size() == songPlain.value().tracks.size());
    for (std::size_t i = 0; i < songPlain.value().tracks.size(); ++i) {
        const Track& a = songPlain.value().tracks[i];
        if (a.role != TrackRole::Lead) AL_CHECK(classKey(a) == classKey(songSnap.value().tracks[i]));
    }
    AL_CHECK(notesKey(*scoreTrack(songPlain.value(), TrackRole::Lead)) != notesKey(*scoreTrack(songSnap.value(), TrackRole::Lead)));
    // an engine without the parameter: the request value is ignored, the song is identical
    for (auto& t : sp.tracks)
        if (t.role == TrackRole::Lead) t.engine = "contour_arch";
    gen::ComposeRequest contour = ai::requestFromPlan(sp, 7);
    gen::ComposeRequest contourPlain = contour;
    contourPlain.roleParams.clear();
    auto cA = gen::composeSong(contour);
    auto cB = gen::composeSong(contourPlain);
    AL_CHECK(cA.ok() && cB.ok());
    for (std::size_t i = 0; i < cA.value().tracks.size(); ++i) AL_CHECK(notesKey(cA.value().tracks[i]) == notesKey(cB.value().tracks[i]));
    // a compose request without an AI plan carries no role parameters
    AL_CHECK(gen::ComposeRequest{}.roleParams.empty());

    std::printf("authored_leads_check: plan rewrite (4 additions, explicit values kept, idempotent), hand-written identity, "
                "generation plan, offline planner, one-step request passed; network requests: 0\n");
    std::printf("authored_leads_check: OK\n");
    return 0;
}
