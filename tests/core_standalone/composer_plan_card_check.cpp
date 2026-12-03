// Qt-free plan card check (MG-451): links only mg_core and runs in every preset incl. core-only.
// A hand-written fixture plan (tempo and meter changes, two harmonies with a repeat group, a transformed theme, five
// tracks) against independent oracles for sections, chords per bar, themes, tracks and the duration estimate; the
// advanced text re-parses to an equal document for the fixture, every model example and offline lead composer plans
// for every genre preset; workspace plans (none, attached, detached) and the brief preview change no stored record.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/plan_card.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::composer;

namespace {

const char* kFixture = R"MGL(MGL 1
COMPOSITION "Card fixture"
KEY D_MINOR
TEMPO 90
TEMPO 120 AT BAR 9
METER 4/4
METER 3/4 AT BAR 13
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.4 }
SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.5 }
SECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8; HARMONY chorus }
SECTION BRIDGE 4 BARS { TYPE BRIDGE }
SECTION CHORUS2 8 BARS { TYPE CHORUS; HARMONY chorus }
SECTION OUTRO 4 BARS { TYPE OUTRO }
HARMONY main { Dm | [ Bb | C ] x2 | A7 }
HARMONY chorus { F C | Dm | Bb | A }
THEME HOOK { MOTIF D4 F4 A4 R G4; RHYTHM 1/4 1/8 1/8 1/4 1/4 }
THEME ANSWER FROM HOOK { TRANSFORM TRANSPOSE 5; TRANSFORM RETROGRADE }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK ECHO { ROLE LEAD; THEME ANSWER; SECTIONS BRIDGE }
TRACK BASS { ENGINE bass_octave; ROLE BASS; INSTRUMENT electric_bass }
TRACK KEYS { ENGINE comp_block; ROLE PIANO }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }
)MGL";

mgl::Document parse(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", d.message.c_str());
        return {};
    }
    return *r.document;
}

std::string fingerprint(ws::WorkspaceStore& store) {
    auto r = store.read();
    auto& rd = *r.value();
    std::string fp;
    for (const auto& b : rd.branches().value()) {
        fp += b.name + "=" + (b.head ? b.head->str() : "-") + ";";
        auto cp = rd.latestCheckpoint(b.id);
        if (cp.ok() && cp.value()) fp += cp.value()->id.str() + ";";
    }
    fp += std::to_string(rd.events(1000).value().size()) + ";" + std::to_string(rd.maxSequence().value()) + ";";
    return fp;
}

}  // namespace

MG_TEST_MAIN(composer_plan_card_check) {
    const mgl::Document doc = parse(kFixture);
    CHECK(doc.sections.size() == 6);
    // ---- card content against oracles ----
    auto card = buildPlanCard(doc, PlanSource::Accepted);
    CHECK(card.ok());
    const PlanCard& c = card.value();
    CHECK(c.title == std::string("Card fixture"));
    CHECK(c.key == std::string("D minor"));
    CHECK(c.tempos.size() == 2 && c.tempos[1].first == 9 && c.tempos[1].second == 120.0);
    CHECK(c.meters.size() == 2 && c.meters[1].first == 13 && c.meters[1].second.first == 3);
    CHECK(c.totalBars == 36);
    const char* names[] = {"INTRO", "VERSE", "CHORUS", "BRIDGE", "CHORUS2", "OUTRO"};
    const int starts[] = {1, 5, 13, 21, 25, 33};
    for (int i = 0; i < 6; ++i) {
        CHECK(c.sections[static_cast<std::size_t>(i)].name == names[i]);
        CHECK(c.sections[static_cast<std::size_t>(i)].startBar == starts[i]);
        CHECK(c.sections[static_cast<std::size_t>(i)].bars == doc.sections[static_cast<std::size_t>(i)].bars);
    }
    CHECK(c.sections[0].energy == 0.2 && c.sections[0].energyTo == 0.4);
    // chord oracle: main expands to Dm Bb C Bb C A7 (6 bars), chorus to "F C" Dm Bb A (4 bars), cycling per section
    const std::vector<std::string> mainBars = {"Dm", "Bb", "C", "Bb", "C", "A7"};
    const std::vector<std::string> chorusBars = {"F C", "Dm", "Bb", "A"};
    for (std::size_t i = 0; i < 6; ++i) {
        const auto& s = c.sections[i];
        const auto& oracle = (i == 2 || i == 4) ? chorusBars : mainBars;
        CHECK(s.harmony == ((i == 2 || i == 4) ? "chorus" : "main"));
        CHECK(static_cast<int>(s.chordBars.size()) == s.bars && s.moreBars == 0);
        for (std::size_t b = 0; b < s.chordBars.size(); ++b) CHECK(s.chordBars[b] == oracle[b % oracle.size()]);
    }
    CHECK(c.themes.size() == 2 && c.themes[0].name == "HOOK" && c.themes[0].motifLength == 5);
    CHECK(c.themes[1].from == std::string("HOOK") && c.themes[1].transforms.size() == 2 && c.themes[1].transforms[0] == "transpose");
    CHECK(c.tracks.size() == 5);
    for (std::size_t i = 0; i < 5; ++i) CHECK(c.tracks[i].name == doc.tracks[i].name);
    CHECK(c.tracks[2].instrument == std::string("electric_bass") && c.tracks[2].role == std::string("bass"));
    // duration oracle: bars 1-8 at 90 BPM in 4/4, 9-12 at 120 in 4/4, 13-36 at 120 in 3/4
    const double oracle = 8 * 4 * 60.0 / 90 + 4 * 4 * 60.0 / 120 + 24 * 3 * 60.0 / 120;
    CHECK(c.estimatedSeconds.has_value() && std::abs(*c.estimatedSeconds - oracle) < 1e-9);
    CHECK(describeDuration(oracle) == "about 1 min 5 s (estimate)");
    CHECK(describeDuration(42.4) == "about 42 s (estimate)");
    bool sawChorusLine = false, sawTheme = false, sawTrack = false;
    for (const auto& l : c.lines) {
        sawChorusLine = sawChorusLine || l.find("CHORUS (chorus): bars 13-20") != std::string::npos;
        sawTheme = sawTheme || l.find("Theme ANSWER") != std::string::npos;
        sawTrack = sawTrack || l.find("Track BASS: electric_bass") != std::string::npos;
    }
    CHECK(sawChorusLine && sawTheme && sawTrack);
    CHECK(c.lines.front().find("accepted") != std::string::npos);

    // ---- advanced view equals the plan ----
    CHECK(advancedMatches(c, doc));
    mgl::Document changed = doc;
    changed.sections[0].bars = 5;
    CHECK(!advancedMatches(c, changed));
    std::size_t examples = 0;
    for (const auto& ex : mgl::modelExamples()) {
        const auto d = parse(ex.text);
        auto k = buildPlanCard(d, PlanSource::Preview);
        CHECK(k.ok() && advancedMatches(k.value(), d));
        ++examples;
    }
    CHECK(examples >= 5);
    std::size_t generated = 0;
    for (const auto& g : gen::genrePresets())
        for (double secs : {60.0, 200.0, 600.0}) {
            SongBrief b;
            b.genre = g.id;
            b.durationSeconds = secs;
            auto k = planCardFromBrief(b);
            if (!k.ok()) std::fprintf(stderr, "%s %g: %s\n", g.id.c_str(), secs, k.error().message.c_str());
            CHECK(k.ok());
            CHECK(k.value().source == PlanSource::Preview);
            auto reparsed = mgl::parseText(k.value().advancedText);
            CHECK(reparsed.ok());
            CHECK(advancedMatches(k.value(), *reparsed.document));
            CHECK(k.value().estimatedSeconds.has_value());
            ++generated;
        }
    CHECK(generated == gen::genrePresets().size() * 3);

    // ---- edge cases ----
    {
        const auto empty = parse("MGL 1\nCOMPOSITION \"Empty\"\nTEMPO 100\n");
        auto k = buildPlanCard(empty, PlanSource::Accepted);
        CHECK(k.ok() && !k.value().estimatedSeconds && k.value().sections.empty());
        bool noSections = false;
        for (const auto& l : k.value().lines) noSections = noSections || l == "The plan has no sections yet.";
        CHECK(noSections);
        const auto longPlan = parse("MGL 1\nTEMPO 100\nSECTION LONG 70 BARS\nHARMONY main { C | G }\n");
        auto lk = buildPlanCard(longPlan, PlanSource::Accepted);
        CHECK(lk.ok() && lk.value().sections[0].chordBars.size() == kMaxListedChordBars && lk.value().sections[0].moreBars == 6);
        const auto noHarmony = parse("MGL 1\nTEMPO 100\nSECTION A 4 BARS\n");
        auto nk = buildPlanCard(noHarmony, PlanSource::Accepted);
        CHECK(nk.ok() && nk.value().sections[0].chordBars.empty());
        SongBrief bad;
        bad.tempo = 5;
        CHECK(planCardFromBrief(bad).error().code == "composer.brief.tempo");
        SongBrief imitation;
        imitation.prompt = "in the style of a famous band";
        CHECK(planCardFromBrief(imitation).error().code == "composer.brief.artist_reference");
        CHECK(planCardFromBrief(SongBrief{}).error().code == "composer.brief.empty");
    }

    // ---- workspace: none, attached, detached; nothing is written ----
    {
        ws::MemoryWorkspaceStore store;
        auto created = ws::WorkspaceService::create(store, "Plan card");
        CHECK(created.ok());
        ws::WorkspaceService& s = created.value();
        auto none = planCardForSong(s, "main");
        CHECK(none.ok() && !none.value().has_value());
        // attach the fixture plan with an empty score (plan state attached)
        auto snap = s.snapshot("main");
        CHECK(snap.ok());
        ws::RevisionEnvelope env = snap.value().envelope;
        env.planState = ws::PlanState::Attached;
        env.plan = doc;
        ws::ChangeRequest req;
        req.branch = "main";
        req.baseToken = snap.value().token.str();
        req.proposed = env;
        req.kind = ws::ChangeKind::MglCompile;
        req.reason = "fixture plan";
        auto commit = s.commit(req, ws::Actor::user());
        if (!commit.ok()) std::fprintf(stderr, "%s %s\n", commit.error().code.c_str(), commit.error().message.c_str());
        CHECK(commit.ok());
        CHECK(ws::saveDraft(s, "main", kBriefDraftKey, "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\"}").ok());
        const std::string before = fingerprint(store);
        auto attached = planCardForSong(s, "main");
        CHECK(attached.ok() && attached.value().has_value());
        CHECK(attached.value()->source == PlanSource::Accepted && advancedMatches(*attached.value(), doc));
        SongBrief b;
        b.genre = "ambient";
        CHECK(planCardFromBrief(b).ok());
        CHECK(fingerprint(store) == before);
        auto drafts = ws::latestDrafts(s, "main");
        CHECK(drafts.ok() && drafts.value().get(kBriefDraftKey) == std::string("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\"}"));
        // detached: the score was edited after the plan
        auto snap2 = s.snapshot("main");
        ws::RevisionEnvelope env2 = snap2.value().envelope;
        env2.planState = ws::PlanState::Detached;
        env2.detachReason = "manual edit after the plan";
        Track t;
        t.id = env2.score.allocateId();
        t.name = "piano";
        env2.score.tracks.push_back(t);
        env2.locks = orch::lockSummaryOf(env2.score);
        ws::ChangeRequest req2;
        req2.branch = "main";
        req2.baseToken = snap2.value().token.str();
        req2.proposed = env2;
        req2.kind = ws::ChangeKind::ManualEdit;
        req2.reason = "edit";
        auto c2 = s.commit(req2, ws::Actor::user());
        if (!c2.ok()) std::fprintf(stderr, "%s %s\n", c2.error().code.c_str(), c2.error().message.c_str());
        CHECK(c2.ok());
        const std::string before2 = fingerprint(store);
        auto detached = planCardForSong(s, "main");
        CHECK(detached.ok() && detached.value().has_value() && detached.value()->source == PlanSource::Detached);
        CHECK(detached.value()->detachReason == "manual edit after the plan");
        CHECK(detached.value()->lines.front().find("reference only") != std::string::npos);
        CHECK(fingerprint(store) == before2);
    }
    // ---- MG-466 follow-up: "Edit plan" opens the MG-452 plan editor on the same plan ----
    {
        const PlanCard& fc = card.value();
        const orch::PlanDraft d = planDraftFromCard(fc, std::nullopt);
        CHECK(d.name == "Card fixture");
        CHECK(d.sections.size() == 6);
        const char* fixtureNames[] = {"INTRO", "VERSE", "CHORUS", "BRIDGE", "CHORUS2", "OUTRO"};
        const int cardBars[] = {4, 8, 8, 4, 8, 4};
        for (std::size_t i = 0; i < 6; ++i) CHECK(d.sections[i].label == fixtureNames[i] && d.sections[i].bars == cardBars[i]);
        CHECK(d.brief.key == "D minor");
        CHECK(d.brief.tempoBpm == 90 && d.brief.meterNumerator == 4 && d.brief.meterDenominator == 4);  // the plan's opening
        CHECK(fc.estimatedSeconds.has_value() && d.brief.targetSeconds == static_cast<int>(std::lround(*fc.estimatedSeconds)));
        CHECK(d.songKinds == orch::defaultPlanDraft().songKinds && d.sectionKinds == orch::defaultPlanDraft().sectionKinds);
        CHECK(!orch::hasPlanErrors(orch::validatePlanDraft(d)));
        CHECK(orch::previewPlan(d).totalBars == fc.totalBars);
        // With the brief: its free text and lists fill the brief fields; the card decides key, tempo, metre and sections.
        SongBrief b;
        b.prompt = "Dark and restless.";
        b.tempo = 140;
        b.instruments = {"piano"};
        const orch::PlanDraft withBrief = planDraftFromCard(fc, b);
        CHECK(withBrief.brief.prompt == "Dark and restless." && withBrief.brief.instruments == b.instruments);
        CHECK(withBrief.brief.tempoBpm == 90 && withBrief.sections == d.sections);
        // A card without sections or tempo keeps the default draft's sections and tempo.
        PlanCard empty;
        const orch::PlanDraft fromEmpty = planDraftFromCard(empty, std::nullopt);
        CHECK(fromEmpty.sections == orch::defaultPlanDraft().sections && fromEmpty.brief.tempoBpm == 120 && fromEmpty.name == "Plan");
    }
    std::printf("composer_plan_card_check: OK\n");
    return 0;
}
