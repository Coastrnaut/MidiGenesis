// MG-1544 backlog.cap_0182.ac02_pad_bass_guard_on_every_route: every route that makes notes can switch the pad and bass
// guard on; it stores the setting with the song, names each repair and leaves no stuck line; off, nothing changes.
// (specs/1544-mg-1544-generation-engines-musician-guard, amendment 004)
// The stuck line is made by a real engine: over one chord, "kStuckBass" repeats one pitch for the whole section.
//   1. MGL compile: off = no option at all, byte for byte; on: no finding on the whole track (also across the section
//      boundary), each repair named, setting stored; a written THEME in the bass is not touched;
//   2. MGL load over a song that stored the guard keeps it; replay of that song's plan gives the same bytes;
//   3. transaction: guard_pad_bass in the patch JSON, regenerate_phrase, the setting stays for the next transaction;
//   4. regenerate region and selection proposals: explicit switch, then the stored setting alone;
//   5. a new part and its alternatives; variants keep the song's setting;
//   6. pipeline document key; 7. recipe; 8. song from a source; 9. the plan of a model turned into a request;
//  10. locked notes are read and never changed; what cannot be repaired is said.
//   pad_bass_routes_check [scan]   scan prints the engines that make a stuck line (for choosing kStuckBass)
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/arrange/part_proposals.h"
#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/recipes.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/workbench.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

const std::string kStuckBass = "clave_son";

// Two sections of 8 bars over one chord. The bass engine is the stuck one.
std::string plan(const std::string& engine, const std::string& extra = std::string()) {
    return "MGL 1\nCOMPOSITION \"Guard\"\nTEMPO 120\nMETER 4/4\nKEY D_MINOR\nSECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { Dm }\n" + extra +
           "TRACK Bass { ENGINE " + engine + "; ROLE bass; FOLLOW HARMONY }\n";
}

const Track* bassOf(const Composition& c) {
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Bass) return &t;
    return nullptr;
}

// Findings of the whole bass track (so a run across a section boundary counts too).
std::size_t stuck(const Composition& c) {
    const Track* t = bassOf(c);
    return t ? gen::padBassFindings(t->notes, c.timeMap, 0, c.totalBars()).size() : 999;
}

// Findings of the pad of a song.
std::size_t stuckPad(const Composition& c) {
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Pad) return gen::padBassFindings(t.notes, c.timeMap, 0, c.totalBars(), true).size();
    return 0;
}

bool named(const std::vector<gen::PadBassRepair>& repairs) {
    return !repairs.empty() && std::all_of(repairs.begin(), repairs.end(), [](const gen::PadBassRepair& r) {
        return !r.track.empty() && !r.engine.empty() && !r.reasons.empty() && gen::padBassRepairText(r).find(r.track) != std::string::npos;
    });
}

std::string bytes(const Composition& c) { return projectText(c); }

int scan() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    const auto doc = mgl::loadPlanSource(plan("bass_root_fifth"));
    if (!doc.document) return 1;
    for (TrackRole role : {TrackRole::Bass, TrackRole::Pad})
        for (const auto& info : reg.list()) {
            if (info.sustained) continue;
            gen::StrategyInput in = gen::catalogFixtureInput(info);
            in.ctx.chords.resize(1);
            in.ctx.chords[0].duration = in.ctx.barTick(8);
            in.role = role;
            in.startBar = 0;
            in.bars = 8;
            in.low = role == TrackRole::Bass ? 28 : 48;
            in.high = role == TrackRole::Bass ? 55 : 84;
            auto made = reg.run(info.id, in, RandomStream(5));
            if (!made.ok()) continue;
            const auto found = gen::padBassFindings(made.value(), in.ctx.timeMap, 0, 8, role == TrackRole::Pad);
            if (!found.empty()) std::printf("%s %s %zu\n", roleName(role).c_str(), info.id.c_str(), found.size());
        }
    // Bass engines that stay stuck in a whole composed song (for the window test).
    for (const auto& info : reg.list()) {
        if (info.sustained) continue;
        gen::ComposeRequest q;
        q.preset = "progressive_trance";
        q.sections = {{"verse", "verse", 8, 0.8}, {"chorus", "chorus", 8, 0.8}};
        q.strategyOverride[TrackRole::Bass] = info.id;
        q.seed = 3;
        const auto song = gen::composeSong(q);
        if (song.ok() && bassOf(song.value()) && stuck(song.value()) > 0) std::printf("song %s %zu\n", info.id.c_str(), stuck(song.value()));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pad_bass_routes_check, int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "scan")) return scan();
    const std::string source = plan(kStuckBass);
    const auto loaded = mgl::loadPlanSource(source);
    CHECK(loaded.document);

    // 1. MGL compile.
    mgl::CompileOptions options;
    options.seed = 5;
    const auto off = mgl::compile(*loaded.document, options);
    CHECK(off.ok() && off.padBassRepairs.empty());
    CHECK(stuck(*off.composition) > 0);  // the planted line
    CHECK(!gen::padBassGuardOf(*off.composition).on && off.composition->metadata.count(gen::kPadBassGuardMetadata) == 0);
    options.guardPadBass = false;
    CHECK(bytes(*mgl::compile(*loaded.document, options).composition) == bytes(*off.composition));
    options.guardPadBass = true;
    const auto on = mgl::compile(*loaded.document, options);
    CHECK(on.ok() && stuck(*on.composition) == 0 && named(on.padBassRepairs));
    CHECK(gen::padBassGuardOf(*on.composition).on);
    CHECK(bassOf(*on.composition)->notes.size() >= 8);
    options.oneNoteRiff = {TrackRole::Bass};
    const auto riff = mgl::compile(*loaded.document, options);
    CHECK(riff.ok() && riff.padBassRepairs.empty() && bassOf(*riff.composition)->notes == bassOf(*off.composition)->notes);
    CHECK(gen::padBassGuardOf(*riff.composition).oneNoteRiff == std::vector<TrackRole>{TrackRole::Bass});

    // 2. Loading a plan over a song that stored the guard; replay.
    const auto again = orch::wb::loadPlan(source, 5, &*on.composition);
    CHECK(again.ok() && stuck(*again.composition) == 0 && named(again.padBassRepairs) && gen::padBassGuardOf(*again.composition).on);
    const auto fresh = orch::wb::loadPlan(source, 5);
    CHECK(fresh.ok() && stuck(*fresh.composition) > 0 && fresh.padBassRepairs.empty());
    const auto asked = orch::wb::loadPlan(source, 5, nullptr, true);
    CHECK(asked.ok() && stuck(*asked.composition) == 0);
    const auto turnedOff = orch::wb::loadPlan(source, 5, &*on.composition, false);
    CHECK(turnedOff.ok() && stuck(*turnedOff.composition) > 0 && !gen::padBassGuardOf(*turnedOff.composition).on);
    const auto replay = mgl::replayPlan(source, 5, gen::EngineMode::Default, gen::EngineFamily::Declared, false, 0, false, 2, gen::padBassGuardOf(*on.composition));
    CHECK(replay.ok() && replay.smf == midi::writeSmf(midi::compositionToSmf(*on.composition, midi::SmfExportVersion::V3)));

    // 3. Transactions (generator.apply uses the same path).
    {
        const mgl::Project start{*loaded.document, *off.composition};
        auto patch = [&](const mgl::Project& p, const std::string& head, const std::string& section) {
            const auto tx = mgl::loadTransactionJson(R"({"mgl_patch":1,"base_revision":")" + mgl::revisionOf(p) + "\"," + head +
                                                     R"("ops":[{"op":"regenerate_phrase","track":"Bass","section":")" + section + R"(","seed":5}]})");
            return tx.transaction;
        };
        mgl::Project plain = start;
        const auto txOff = patch(plain, "", "A");
        CHECK(txOff && !txOff->guardPadBass);
        CHECK(mgl::applyTransaction(plain, *txOff).ok && stuck(plain.score) > 0 && !gen::padBassGuardOf(plain.score).on);
        mgl::Project p = start;
        const auto txOn = patch(p, R"("guard_pad_bass":true,)", "A");
        CHECK(txOn && txOn->guardPadBass == std::optional<bool>(true));
        auto first = mgl::applyTransaction(p, *txOn);
        CHECK(first.ok && named(first.padBassRepairs) && gen::padBassGuardOf(p.score).on);
        const auto txNext = patch(p, "", "B");  // the stored setting alone
        auto second = mgl::applyTransaction(p, *txNext);
        CHECK(second.ok && named(second.padBassRepairs));
        CHECK(stuck(p.score) == 0);
        CHECK(!mgl::loadTransactionJson(R"({"mgl_patch":1,"base_revision":"x","guard_pad_bass":"yes","ops":[]})").transaction);
    }

    // 4. Regenerate a region, and the studio's selection proposal.
    {
        edit::RegenSpec spec;
        spec.tracks = {bassOf(*off.composition)->id};
        spec.startBar = 0;
        spec.endBar = 16;
        spec.seed = 9;
        spec.strategy = kStuckBass;
        Composition a = *off.composition;
        auto plain = edit::regenerateRegion(a, spec);
        CHECK(plain.ok() && stuck(a) > 0 && plain.value().padBassRepairs.empty() && !gen::padBassGuardOf(a).on);
        spec.guardPadBass = true;
        Composition b = *off.composition;
        auto guarded = edit::regenerateRegion(b, spec);
        CHECK(guarded.ok() && stuck(b) == 0 && named(guarded.value().padBassRepairs) && gen::padBassGuardOf(b).on);
        spec.guardPadBass.reset();
        auto stored = edit::regenerateRegion(b, spec);  // the setting of the song
        CHECK(stored.ok() && stuck(b) == 0 && named(stored.value().padBassRepairs));
        const Tick end = off.composition->timeMap.barToTick(16);
        auto chosen = edit::proposeSelectionRegeneration(*off.composition, "t", spec.tracks.front(), 0, end, 9, true);
        CHECK(chosen.ok() && stuck(chosen.value().proposal.result) == 0 && gen::padBassGuardOf(chosen.value().proposal.result).on);
        CHECK(named(chosen.value().padBassRepairs));
        CHECK(edit::selectionProposalText(*off.composition, chosen.value()).find(gen::padBassRepairText(chosen.value().padBassRepairs.front())) != std::string::npos);
    }

    // 5. A new part and versions of a part.
    {
        arrange::NewPartRequest part;
        part.role = TrackRole::Bass;
        part.name = "Bass 2";
        part.engine = kStuckBass;
        part.guardPadBass = true;
        const auto made = arrange::composeNewPart(*off.composition, part);
        CHECK(made.ok() && gen::padBassGuardOf(made.value().song).on && !made.value().remarks.empty());
        const auto& notes = made.value().song.tracks.back().notes;
        CHECK(!notes.empty() && gen::padBassFindings(notes, made.value().song.timeMap, 0, 16).empty());
        arrange::AlternativesRequest versions;
        versions.track = bassOf(*on.composition)->id;
        versions.startBar = 0;
        versions.endBar = 16;
        versions.engine = kStuckBass;
        versions.count = 1;
        const auto alternatives = arrange::composeAlternatives(*on.composition, versions);  // stored setting
        CHECK(alternatives.ok() && stuck(alternatives.value().versions.front().song) == 0);
    }

    // 6. Pipeline. A stage checks the roles of its engine, so the stuck line comes from a melody engine sent to the bass.
    {
        const std::string head = R"({"schema":"mg.pipeline","version":1,"seed":5,"startBar":0,"bars":16,)";
        const std::string body = R"("stages":[{"id":"b","op":"generate","strategy":"mandelbrot_escape_melody","low":28,"high":55}],"outputs":[{"layer":"b","role":"bass"}]})";
        auto run = [&](const std::string& key, Composition& song) -> Result<gen::ApplyReport> {
            std::string text = head + key + body;
            const std::string schema = gen::kPipelineSchema;
            text.replace(text.find("mg.pipeline"), std::strlen("mg.pipeline"), schema);
            auto p = gen::parsePipelineText(text);
            if (!p) return p.error();
            auto made = gen::runPipeline(p.value(), gen::contextFromComposition(song));
            if (!made) return made.error();
            return gen::applyPipeline(song, p.value(), made.value());
        };
        Composition a = *off.composition, b = *off.composition;
        auto plain = run("", a);
        if (!plain) std::fprintf(stderr, "%s: %s\n", plain.error().code.c_str(), plain.error().message.c_str());
        CHECK(plain.ok() && stuck(a) > 0 && plain.value().padBassRepairs.empty());
        auto guarded = run(R"("guardPadBass":true,)", b);
        CHECK(guarded.ok() && stuck(b) == 0 && named(guarded.value().padBassRepairs) && gen::padBassGuardOf(b).on);
        CHECK(!run(R"("guardPadBass":"yes",)", a).ok() && !run(R"("oneNoteRiff":["Bass"],)", a).ok());
    }

    // 7. Recipe. No engine that a recipe accepts was found stuck over a recipe's chords, so the switch, the storage and the
    // manifest are checked here and the repair in the request below (a recipe is composed by the same song engine).
    // 9. The request made from a plan of a model.
    {
        gen::Recipe recipe;
        for (const auto& r : gen::RecipeCatalog::builtin().recipes())
            if (std::any_of(r.roles.begin(), r.roles.end(), [](const gen::RecipeRole& x) { return x.role == TrackRole::Bass; })) { recipe = r; break; }
        for (auto& r : recipe.roles)
            if (r.role == TrackRole::Bass) { r.strategy = "bass_root_fifth"; r.params.clear(); }
        gen::RecipeComposeOptions o;
        o.guardPadBass = true;
        const auto made = gen::composeRecipe(recipe, o);
        if (!made) std::fprintf(stderr, "%s: %s\n", made.error().code.c_str(), made.error().message.c_str());
        CHECK(made.ok() && gen::padBassGuardOf(made.value().composition).on && stuck(made.value().composition) == 0);
        const Json manifest = gen::recipeComposeManifest(recipe, {}, o, made.value(), {});
        CHECK(manifest["guard_pad_bass"].asBool() && manifest["pad_bass_repairs"].isArray());
        o.guardPadBass = false;
        const auto plain = gen::composeRecipe(recipe, o);
        CHECK(plain.ok() && !gen::padBassGuardOf(plain.value().composition).on);
        CHECK(!gen::recipeComposeManifest(recipe, {}, o, plain.value(), {}).contains("guard_pad_bass"));

        ai::ConstraintSet wish;
        wish.genre = "pop";
        const auto planned = ai::planFromConstraints(wish, 5);
        CHECK(planned.ok());
        auto request = ai::requestFromPlan(planned.value(), 5);
        request.strategyOverride[TrackRole::Bass] = kStuckBass;
        const auto unguarded = gen::composeSong(request);
        CHECK(unguarded.ok() && stuck(unguarded.value()) > 0);
        request.guardPadBass = true;
        gen::ComposeReport report;
        const auto song = gen::composeSong(request, &report);
        CHECK(song.ok() && gen::padBassGuardOf(song.value()).on);
        for (const auto& t : song.value().tracks)
            if (t.role == TrackRole::Bass) CHECK(gen::padBassFindings(t.notes, song.value().timeMap, 0, song.value().totalBars()).empty());
    }

    // 8. Song from a source.
    {
        arrange::SongFromSourceRequest r;
        std::string eight = plan(kStuckBass);
        eight.erase(eight.find("SECTION B"), eight.find("HARMONY") - eight.find("SECTION B"));
        r.source = *mgl::compile(*mgl::loadPlanSource(eight).document, mgl::CompileOptions{}).composition;  // eight bars
        for (auto& chord : r.source.chords) chord.pitchClasses = {2};  // one chord tone: the pad has one pitch to play
        r.source.tracks.front().role = TrackRole::Lead;
        r.source.tracks.front().name = "Hook";
        r.preset = "synthwave";
        r.sections = {{"a", "verse", 16, 0.6, {TrackRole::Lead, TrackRole::Pad, TrackRole::Bass}, true, "none"},
                      {"b", "chorus", 16, 0.9, {TrackRole::Lead, TrackRole::Pad, TrackRole::Bass}, true, "none"}};
        r.requestedBars = 32;
        arrange::SongFromSourceReport off1, on1;
        const auto plain = arrange::songFromSource(r, &off1);
        if (!plain) std::fprintf(stderr, "%s: %s\n", plain.error().code.c_str(), plain.error().message.c_str());
        CHECK(plain.ok() && stuckPad(plain.value()) > 0 && off1.padBassRepairs.empty() && !gen::padBassGuardOf(plain.value()).on);
        r.guardPadBass = true;
        const auto guarded = arrange::songFromSource(r, &on1);
        CHECK(guarded.ok() && gen::padBassGuardOf(guarded.value()).on);
        CHECK(bassOf(guarded.value()) && stuck(guarded.value()) == 0 && stuckPad(guarded.value()) == 0 && named(on1.padBassRepairs));
        for (const auto& repair : on1.padBassRepairs) CHECK(repair.track != "Hook");
    }

    // 10. Locked notes.
    {
        std::vector<Note> open, fixed;
        const gen::Context ctx = gen::contextFromComposition(*off.composition);
        const Tick bar = ctx.barTick(1);
        for (int b = 0; b < 8; ++b) (b < 4 ? fixed : open).push_back({0, ctx.barTick(b), bar, 38, 90});
        for (auto& n : fixed) n.locked = true;
        std::vector<gen::PadBassRepair> repairs;
        const gen::PadBassTrack line{"Bass", TrackRole::Bass, 31, 55, {{"A", kStuckBass, 0, 8}}};
        const auto kept = fixed;
        auto fixedLine = gen::guardPadBassTrack(open, fixed, ctx, line, gen::GeneratorRegistry::builtin(), repairs);
        CHECK(fixed == kept && named(repairs));
        fixedLine.insert(fixedLine.end(), fixed.begin(), fixed.end());
        CHECK(gen::padBassFindings(fixedLine, ctx.timeMap, 0, 8).empty());
        // A range of one pitch leaves the guard nothing to change to: the repair says so.
        repairs.clear();
        for (int b = 0; b < 4; ++b) open.push_back({0, ctx.barTick(b), bar, 38, 90});
        (void)gen::guardPadBassTrack(open, {}, ctx, {"Bass", TrackRole::Bass, 38, 38, line.spans}, gen::GeneratorRegistry::builtin(), repairs);
        CHECK(!repairs.empty() && !repairs.front().left.empty());
    }
    std::printf("pad_bass_routes_check: OK\n");
    return 0;
}
