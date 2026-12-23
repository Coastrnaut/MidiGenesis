// MG-1982: plans that are valid but give an empty or nearly empty song are accepted, flagged with the reason and counted
// apart from successes; a tuned drum on the bass note is named; each part of a brief, each statement a repair dropped, each
// time a theme is played and each number without effect is listed. One case for each CTest entry.
// The plans are made up for this test. Every model answer is scripted and nothing is sent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/value_ranges.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace fs = std::filesystem;

#define PH_CHECK(x) do { if (!(x)) { std::printf("plan_honesty_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string gSourceFolder;  // the second argument of the test

const std::string kHead = "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n";
const std::string kForm = "SECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY main { Am | F | C | G }\n";

// The two shapes seen: sections and chords without any track, and tracks that never play.
const std::string kNoTrack = kHead + kForm;
const std::string kSilentTracks = kHead + kForm + "TRACK LEAD { ROLE LEAD }\nTRACK KEYS { ROLE PIANO }\n";

const std::string kBassAndKeys = "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
const std::string kOrdinary = kHead + kForm + kBassAndKeys;
const std::string kSilentSection = kHead + kForm + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; SECTIONS A }\n";
const std::string kOnePitchClass = kHead + kForm +
                                   "THEME HIGH { MOTIF C4 C5 C4 C5; RHYTHM 1/4 1/4 1/4 1/4 }\nTHEME LOW { MOTIF G3 G3; RHYTHM 1/2 1/2 }\n"
                                   "TRACK LEAD { ROLE LEAD; THEME HIGH }\nTRACK KEYS { ROLE PIANO; THEME LOW }\n";
// The theme fills one of the four bars of each section, so it is played four times in each.
std::string themePlan(const std::string& development) {
    return kHead + kForm + "THEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT " + development +
           " }\nTRACK LEAD { ROLE LEAD; THEME HOOK }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n";
}

mgl::CompileResult compiled(const std::string& text) {
    const auto parsed = mgl::parseText(text);
    return parsed.ok() ? mgl::compile(*parsed.document) : mgl::CompileResult{};
}

std::vector<std::string> codes(const std::vector<mgl::SongFlag>& flags) {
    std::vector<std::string> out;
    for (const auto& f : flags) out.push_back(f.code);
    return out;
}

Json callTool(const char* tool, const Json& arguments, mcp::WorkspaceSessions* sessions = nullptr) {
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    ctx.workspace = sessions;
    const auto out = registry.call(tool, arguments, ctx);
    return out && !out->isError ? out->structured : Json();
}

Json withSource(const std::string& text) {
    Json a = Json::object();
    a["source"] = Json(text);
    return a;
}

ai::StructuredResponse answer(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage.inputTokens = 100;
    r.usage.outputTokens = 40;
    r.usage.reported = true;
    r.model = "scripted-model";
    return r;
}

bench::RealArmBudget oneAnswer() {
    bench::RealArmBudget b;
    b.allowMock = true;
    b.maxRepairs = 0;
    return b;
}

int flaggedWithoutNotes() {
    // The two shapes: accepted, flagged, with the reason.
    const auto noTrack = mgl::checkPlan(kNoTrack);
    PH_CHECK(noTrack.ok() && codes(noTrack.flags) == std::vector<std::string>{mgl::kFlagNoNotes});
    PH_CHECK(noTrack.flags[0].countsApart && noTrack.flags[0].message == "the song has no notes: there is no track");
    const auto silent = mgl::checkPlan(kSilentTracks);
    PH_CHECK(silent.ok() && codes(silent.flags) == std::vector<std::string>{mgl::kFlagNoNotes});
    PH_CHECK(silent.flags[0].message == "the song has no notes: none of its 2 tracks plays a note");
    PH_CHECK(compiled(kNoTrack).ok());  // the song itself is still given

    const auto section = mgl::checkPlan(kSilentSection);
    PH_CHECK(section.ok() && codes(section.flags) == std::vector<std::string>{mgl::kFlagEmptySection});
    PH_CHECK(section.flags[0].section == "B" && section.flags[0].bar == 5 && section.flags[0].countsApart);
    const auto onePitch = mgl::checkPlan(kOnePitchClass);
    PH_CHECK(onePitch.ok() && codes(onePitch.flags) == std::vector<std::string>{mgl::kFlagOnePitchClass});
    PH_CHECK(mgl::checkPlan(kOrdinary).ok() && mgl::checkPlan(kOrdinary).flags.empty());

    // No shipped example with notes in every section is counted apart.
    std::size_t examined = 0;
    for (const auto& e : mgl::modelExamples()) {
        const auto r = compiled(e.text);
        if (!r.ok()) continue;
        const Composition& song = *r.composition;
        bool everySection = !song.sections.empty();
        for (const auto& s : song.sections) {
            const Tick from = song.timeMap.barToTick(s.startBar), to = song.timeMap.barToTick(s.startBar + s.bars);
            bool starts = false;
            for (const auto& t : song.tracks)
                for (const auto& n : t.notes) starts = starts || (n.start >= from && n.start < to);
            everySection = everySection && starts;
        }
        if (!everySection) continue;
        ++examined;
        PH_CHECK(!mgl::countsApart(mgl::songFlags(song)));
    }
    PH_CHECK(examined > 0);

    // A held note fills the next section.
    Composition held = *compiled(kSilentSection).composition;
    for (auto& t : held.tracks)
        for (auto& n : t.notes)
            if (n.start == 0) n.duration = held.timeMap.barToTick(8);
    PH_CHECK(mgl::songFlags(held).empty());

    // Written and read again.
    PH_CHECK(mgl::songFlagsFromJson(mgl::songFlagsJson(section.flags)) == section.flags);
    PH_CHECK(mgl::songFlagsFromJson(Json()).empty());

    // The assistant's tools say it too, and say nothing about an ordinary plan.
    for (const char* tool : {"mgl.validate", "mgl.lint"}) {
        const Json flagged = callTool(tool, withSource(kNoTrack));
        PH_CHECK(flagged["flags"].isArray() && flagged["flags"].asArray()[0]["code"].asString() == mgl::kFlagNoNotes);
        PH_CHECK(flagged["flags"].asArray()[0]["counts_apart"].asBool());
        PH_CHECK(!callTool(tool, withSource(kOrdinary)).contains("flags"));
    }
    const fs::path root = fs::temp_directory_path() / "mg_plan_honesty_check";
    fs::create_directories(root);
    mcp::WorkspaceConfig config;
    config.roots = {root};
    auto sessions = mcp::WorkspaceSessions::create(config);
    PH_CHECK(sessions.ok());
    const auto session = sessions.value()->openSession();
    PH_CHECK(session.ok());
    Json arguments = withSource(kNoTrack);
    arguments["session_id"] = Json(session.value());
    const Json candidate = callTool("mgl.compile_candidate", arguments, sessions.value().get());
    PH_CHECK(candidate["candidate_id"].isString() && candidate["notes"].asInt() == 0);  // kept
    PH_CHECK(candidate["flags"].asArray()[0]["code"].asString() == mgl::kFlagNoNotes);
    Json target = Json::object();
    target["session_id"] = Json(session.value());
    target["project_id"] = candidate["project_id"];
    target["candidate_id"] = candidate["candidate_id"];
    const Json summary = callTool("score.summary", target, sessions.value().get());
    PH_CHECK(summary["flags"].asArray()[0]["code"].asString() == mgl::kFlagNoNotes);
    std::error_code ignored;
    fs::remove_all(root, ignored);

    // A benchmark with one good and one empty plan: both cells are kept, one is counted as ok, one as flagged.
    bench::Prompt prompt;
    prompt.id = "Q001";
    prompt.text = "A calm test piece";
    bench::BenchReport report;
    report.config.seeds = {7};
    report.config.resamples = 200;
    report.promptSet = "tuning";
    report.prompts = 1;
    for (const auto& plan : {kOrdinary, kNoTrack}) {
        ai::ScriptedModelProvider model("local-mock", ai::claudeCapabilities(), {answer(plan)});
        bench::Cell cell;
        PH_CHECK(bench::generateRealArm("local-llm", prompt, 7, report.config, oneAnswer(), model, &cell).ok());
        PH_CHECK(cell.status == "ok" && model.calls() == 1);  // accepted, and not asked again
        cell.mock = false;  // scripted cells are never summarised; this one stands for a real one
        report.cells.push_back(cell);
        prompt.id = "Q002";
    }
    PH_CHECK(report.cells[0].flags.empty() && mgl::countsApart(report.cells[1].flags));
    const Json written = bench::reportToJson(report);
    const Json& cells = written["cells"];
    PH_CHECK(!cells.asArray()[0].contains("flags") && cells.asArray()[1]["flags"].asArray().size() == 1);
    const auto isOneOfEach = [](const Json& arm) { return arm["cells"].asInt() == 2 && arm["ok"].asInt() == 1 && arm["flagged"].asInt() == 1 && arm["failed"].asInt() == 0; };
    bool counted = false;
    std::function<void(const Json&)> look = [&](const Json& j) {
        if (j.isArray())
            for (const auto& x : j.asArray()) look(x);
        if (!j.isObject()) return;
        if (j["arm"].isString() && j.contains("cells") && isOneOfEach(j)) counted = true;
        for (const auto& [key, value] : j.asObject())
            if (key != "cells") look(value);
    };
    look(written);
    PH_CHECK(counted);
    const auto back = bench::reportFromJson(written);
    PH_CHECK(back.ok() && back.value().cells[1].flags == report.cells[1].flags);
    return 0;
}

orch::PlanDraft brief() {
    orch::PlanDraft d = orch::defaultPlanDraft();
    d.name = "Made up";
    d.brief.prompt = "A calm song.";
    d.brief.key = "A minor";
    d.brief.tempoBpm = 96;
    d.brief.targetSeconds = 20;  // 8 bars of 4/4 at 96
    d.brief.instruments = {"bass", "keys", "flute"};
    d.brief.constraints = {"no drums in the first section"};
    d.sections = {{"A", 4}, {"B", 8}, {"C", 4}};
    return d;
}

int flaggedPlanIsStored() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-honesty", ids).take();
    composer::SongBrief saved;
    saved.prompt = "A calm song.";
    const auto ticket = composer::saveForDispatch(song, "main", saved);
    PH_CHECK(ticket.ok());
    orch::SongSessionPlanner planner(song, ids);
    auto model = std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(), std::vector<ai::StructuredResponse>{answer(kNoTrack)});
    const auto out = planner.run(*model, brief(), ticket.value().hash);
    PH_CHECK(out.ok() && out.value().status == orch::LlmPlanStatus::Proposed && model->calls() == 1);
    PH_CHECK(codes(out.value().flags) == std::vector<std::string>{mgl::kFlagNoNotes});
    PH_CHECK(out.value().repair.empty());
    const auto stored = planner.attempt(out.value().attempt);
    PH_CHECK(stored.ok() && stored.value() && stored.value()->flags == out.value().flags && stored.value()->translation == out.value().translation);
    PH_CHECK(stored.value()->mgl == kNoTrack || !stored.value()->mgl.empty());

    // The person reads it.
    const auto flow = composer::flowSnapshot(song, "main");
    PH_CHECK(flow.ok() && flow.value().step == composer::AiFlowStep::Review);
    PH_CHECK(flow.value().note.find("the song has no notes: there is no track. Ask for a new plan, or approve this one and add a track") != std::string::npos);
    PH_CHECK(composer::planReviewNote({}, {}, {}).empty());  // nothing to say about an ordinary plan
    PH_CHECK(flow.value().note.find("instrument bass dropped") != std::string::npos);
    return 0;
}

Composition drumAndBass(int drumPitch, int drumChannel) {
    Composition song;
    song.sections.push_back(Section{"A", "verse", 0, 1});
    Track bass;
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    Track tom;
    tom.name = "TOM";
    tom.role = TrackRole::Percussion;
    tom.channel = drumChannel;
    const Tick beat = song.timeMap.barToTick(1) / 4;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.start = i * beat;
        n.duration = beat;
        n.pitch = i < 2 ? 36 : 41;
        bass.notes.push_back(n);
    }
    Note hit;
    hit.start = beat / 2;  // while the first bass note sounds
    hit.duration = beat / 4;
    hit.pitch = drumPitch;
    tom.notes.push_back(hit);
    song.tracks = {bass, tom};
    return song;
}

int pitchedDrumBassClash() {
    for (int pitch : {36, 48, 55, 60}) {  // on the note, an octave, harmonics 3 and 4
        const auto flags = mgl::songFlags(drumAndBass(pitch, 5));
        PH_CHECK(codes(flags) == std::vector<std::string>{mgl::kFlagDrumOnBass});
        PH_CHECK(flags[0].track == "TOM" && flags[0].bar == 1 && !flags[0].countsApart);
    }
    PH_CHECK(mgl::songFlags(drumAndBass(36, 5))[0].message.find("on the bass note") != std::string::npos);
    PH_CHECK(mgl::songFlags(drumAndBass(48, 5))[0].message.find("12 semitones above") != std::string::npos);
    PH_CHECK(mgl::songFlags(drumAndBass(41, 5)).empty());                  // a fourth; the same note comes later only
    PH_CHECK(mgl::songFlags(drumAndBass(48, kPercussionChannel)).empty());  // an ordinary kit
    // A name from an imported file stays short and on one line.
    Composition imported = drumAndBass(36, 5);
    imported.tracks[1].name = "TOM\nnext line" + std::string(500, 'x');
    const auto named = mgl::songFlags(imported);
    PH_CHECK(named.size() == 1 && named[0].track.size() <= 64 && named[0].message.size() < 250);
    PH_CHECK(named[0].track.find('\n') == std::string::npos && named[0].message.find('\n') == std::string::npos);
    return 0;
}

std::string resultOf(const std::vector<orch::PlanPart>& parts, const std::string& part) {
    for (const auto& p : parts)
        if (p.part == part) return p.result;
    return "missing";
}

int countOf(const std::string& text, const std::string& part) {
    int n = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}

// What the person reads after a model answered `wish` with a plan at 96 in 4/4 with the sections A and B.
std::string noteAfterPlan(const composer::SongBrief& wish) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-honesty", ids).take();
    const auto ticket = composer::saveForDispatch(song, "main", wish);
    if (!ticket.ok()) return "FAILED: the brief is not saved";
    orch::SongSessionPlanner planner(song, ids);
    ai::ScriptedModelProvider model("scripted-planner", ai::claudeCapabilities(), std::vector<ai::StructuredResponse>{answer(kOrdinary)});
    const auto out = planner.run(model, composer::planDraftFromBrief(wish), ticket.value().hash);
    if (!out.ok() || out.value().status != orch::LlmPlanStatus::Proposed) return "FAILED: no plan is stored";
    // The differences of tempo and metre have their own sentence; the rest names only what the plan decided.
    if (composer::planReviewNote(out.value().flags, out.value().translation, out.value().repair) != orch::planValuesUsedText(out.value().translation))
        return "FAILED: the review note says more than the plan's values";
    const auto flow = composer::flowSnapshot(song, "main");
    return flow.ok() ? flow.value().note : "FAILED: the flow is not read";
}

// The program's own starting values (120, 4/4, intro, verse, chorus) are no wishes of the person.
int defaultsAreNoWishes() {
    composer::SongBrief wish;
    wish.prompt = "A calm song.";
    const auto ordinary = mgl::parseText(kOrdinary);
    PH_CHECK(ordinary.ok());
    const auto parts = orch::planTranslation(composer::planDraftFromBrief(wish), *ordinary.document);
    for (const char* part : {"tempo", "metre", "section intro", "section verse", "section chorus"}) PH_CHECK(resultOf(parts, part) == orch::kPartDefault);
    PH_CHECK(orch::planTranslationText(parts).empty());
    const std::string silent = noteAfterPlan(wish);
    PH_CHECK(silent.find("Brief and plan differ") == std::string::npos && silent.find("intro") == std::string::npos && silent.find("FAILED") == std::string::npos);
    PH_CHECK(silent.find("brief") == std::string::npos && silent.find("120") == std::string::npos);
    PH_CHECK(countOf(silent, "Tempo 96 BPM from the plan.") == 1);

    wish.tempo = 120;
    PH_CHECK(resultOf(orch::planTranslation(composer::planDraftFromBrief(wish), *ordinary.document), "tempo") == orch::kPartChanged);
    const std::string once = noteAfterPlan(wish);
    PH_CHECK(countOf(once, "tempo") == 1 && countOf(once, "96") == 1 && countOf(once, "120") == 1 && once.find("your brief's 120") != std::string::npos);

    wish.tempo = 96;
    wish.meter = composer::Meter{3, 4};
    const std::string metre = noteAfterPlan(wish);
    PH_CHECK(countOf(metre, "4/4") == 1 && countOf(metre, "3/4") == 1 && countOf(metre, "tempo") == 0);

    // A tempo in the text of the brief is a wish too. What is stored of a draft does not change.
    composer::SongBrief written;
    written.prompt = "A calm song at 120 BPM.";
    PH_CHECK(!composer::planDraftFromBrief(written).defaults.tempo);
    PH_CHECK(orch::planDraftToJson(composer::planDraftFromBrief(written)).dump().find("defaults") == std::string::npos);
    return 0;
}

// MG-1280 amendment 001: 120 BPM in 4/4 is only the program's filler, so a plan decides what nobody chose.
int planValueNobodyChose() {
    const std::string threeFour = "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 3/4\n" + kForm + kBassAndKeys;
    composer::SongBrief wish;
    wish.prompt = "A calm song.";
    const orch::PlanDraft base = composer::planDraftFromBrief(wish);
    const auto taken = orch::checkLlmPlanReply(threeFour, base);
    PH_CHECK(taken.ok && taken.divergences.empty());
    PH_CHECK(taken.draft.brief.tempoBpm == 96 && taken.draft.brief.meterNumerator == 3 && taken.draft.brief.meterDenominator == 4);
    PH_CHECK(resultOf(taken.translation, "tempo") == orch::kPartPlanUsed && resultOf(taken.translation, "metre") == orch::kPartPlanUsed);
    PH_CHECK(orch::planValuesUsedText(taken.translation) == "Tempo 96 BPM and metre 3/4 from the plan.");
    // The song that is made has these values.
    const auto text = composer::generationPlanText(taken.mgl, taken.draft);
    PH_CHECK(text.ok() && text.value().find("TEMPO 96") != std::string::npos && text.value().find("METER 3/4") != std::string::npos);

    // A chosen value stays, and it is the only difference.
    wish.tempo = 120;
    const auto chosen = orch::checkLlmPlanReply(threeFour, composer::planDraftFromBrief(wish));
    PH_CHECK(chosen.ok && chosen.draft.brief.tempoBpm == 120 && chosen.draft.brief.meterNumerator == 3);
    PH_CHECK(chosen.divergences == std::vector<orch::PlanDivergence>({{orch::kDivergenceTempo, "120", "96"}}));
    PH_CHECK(orch::planValuesUsedText(chosen.translation) == "Metre 3/4 from the plan.");

    // Nothing is said when the plan has the program's values.
    const auto same = orch::checkLlmPlanReply("MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 120\nMETER 4/4\n" + kForm + kBassAndKeys, base);
    PH_CHECK(same.ok && same.divergences.empty() && orch::planValuesUsedText(same.translation).empty());

    // A tempo that a song cannot have is not taken: the plan stays usable, and the difference is shown.
    const auto tooFast = orch::checkLlmPlanReply("MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 400\nMETER 4/4\n" + kForm + kBassAndKeys, base);
    PH_CHECK(tooFast.draft.brief.tempoBpm == 120 && orch::planValuesUsedText(tooFast.translation).empty());
    PH_CHECK(!tooFast.ok || tooFast.divergences.size() == 1);

    // The old rule, which the registered runs keep. Its stored result still reads as it was.
    orch::PlanDraft registered = base;
    registered.defaults.planDecides = false;
    const auto kept = orch::checkLlmPlanReply(threeFour, registered);
    PH_CHECK(kept.ok && kept.divergences.size() == 2 && kept.draft.brief.tempoBpm == 120 && orch::planValuesUsedText(kept.translation).empty());
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-old-rule", ids).take();
    orch::SongSessionPlanner planner(song, ids);
    ai::ScriptedModelProvider model("scripted-planner", ai::claudeCapabilities(), std::vector<ai::StructuredResponse>{answer(threeFour)});
    const auto out = planner.run(model, registered, "brief-hash");
    PH_CHECK(out.ok());
    const auto stored = planner.attempt(out.value().attempt);
    PH_CHECK(stored.ok() && stored.value() && stored.value()->divergences.size() == 2 && stored.value()->draft->brief.tempoBpm == 120);

    // MG-1288: when the plan decides, the request leaves out the tempo and metre nobody chose; the registered rule
    // still sends both lines, as before.
    std::string decidesText, registeredText;
    for (const auto& t : orch::llmPlanRequest(base).turns) decidesText += t.text + "\n";
    for (const auto& t : orch::llmPlanRequest(registered).turns) registeredText += t.text + "\n";
    PH_CHECK(decidesText.find("Tempo:") == std::string::npos && decidesText.find("Metre:") == std::string::npos);
    PH_CHECK(registeredText.find("Tempo: 120 BPM") != std::string::npos && registeredText.find("Metre: 4/4") != std::string::npos);
    return 0;
}

// MG-3517: the result of an AI song names the specialists that did not work on it.
int songSpecialistsSaid() {
    const auto roles = orch::aiSongSessionRoles();
    const std::vector<std::string> before = {"harmonic_analyst", "rhythmic_analyst", "mix_texture_reviewer", "music_theorist", "form_specialist",
                                             "melody_specialist", "bass_specialist", "rhythm_specialist", "orchestrator", "transition_specialist",
                                             "independent_critic", "revision_specialist", "reviewer"};
    PH_CHECK(roles == before);
    const auto today = orch::songSpecialists(roles, {}, roles);
    PH_CHECK(today.size() == 4);
    for (const auto& s : today) PH_CHECK(!s.run && !s.reason.empty());
    const std::string text = orch::songSpecialistsText(today);
    for (const char* name : {"harmony specialist (", "percussion specialist (", "counterpoint specialist (", "expression specialist ("})
        PH_CHECK(countOf(text, name) == 1);

    // The list follows the session: a role in it is "run", unless its turn never came.
    auto withHarmony = roles;
    withHarmony.push_back("harmony_specialist");
    const auto ran = orch::songSpecialists(withHarmony, {}, withHarmony);
    PH_CHECK(ran[0].run && ran[0].reason.empty() && !ran[1].run && !ran[2].run && !ran[3].run);
    PH_CHECK(orch::songSpecialistsText(ran).find("harmony specialist") == std::string::npos);
    const auto skipped = orch::songSpecialists(withHarmony, {"harmony_specialist"}, roles);
    PH_CHECK(!skipped[0].run && skipped[0].reason == "the session had no steps left");
    const auto ended = orch::songSpecialists(withHarmony, {}, {"music_theorist"});
    PH_CHECK(!ended[0].run && ended[0].reason == "the session ended before its turn");

    // A session knows whose turn came: none when it is cancelled first, every role when it runs to the end.
    mgl::Project song;
    song.plan = *mgl::parseText(kOrdinary).document;
    auto compiled = mgl::compile(song.plan);
    PH_CHECK(compiled.composition.has_value());
    song.score = *compiled.composition;
    orch::SessionConfig config;  // no provider: offline
    config.roles = roles;
    {
        auto state = orch::CompositionState::create(song);
        orch::Coordinator session(*state.state, config);
        session.cancel();
        PH_CHECK(session.run() == orch::SessionStatus::Cancelled && session.usage().startedRoles.empty());
    }
    {
        auto state = orch::CompositionState::create(song);
        orch::Coordinator session(*state.state, config);
        session.run();
        PH_CHECK(session.usage().startedRoles == session.roleOrder());
    }

    // Both guides for the AI composer name the four: the page's own text and the full guide folded into it under
    // "## Reference: AI composer guide (MG-575)" (owner decision 97, phase 2 wave 1).
    {
        std::ifstream file(fs::path(gSourceFolder) / "docs/guides/ai-composer.md");
        const std::string words((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        const std::size_t split = words.find("\n## Reference: AI composer guide (MG-575)");
        PH_CHECK(split != std::string::npos);
        for (const std::string& part : {words.substr(0, split), words.substr(split == std::string::npos ? 0 : split)})
            PH_CHECK(part.find("harmony, percussion, counterpoint and expression specialists") != std::string::npos);
    }

    const Json list = orch::songSpecialistsJson(orch::songSpecialistsWithoutRoles());
    PH_CHECK(list.size() == 4);
    for (const auto& entry : list.asArray())
        PH_CHECK(!entry["run"].asBool() && entry["reason"].asString() == "this command makes the song from the plan and runs no role");
    return 0;
}

int subtranslationFidelity() {
    if (defaultsAreNoWishes() != 0) return 1;
    const auto parsed = mgl::parseText(kHead + "SECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY main { Am | F | C | G }\n" + kBassAndKeys);
    PH_CHECK(parsed.ok());
    orch::PlanDraft wanted = brief();
    wanted.brief.tempoBpm = 120;
    wanted.brief.mood = "calm";
    const auto parts = orch::planTranslation(wanted, *parsed.document);
    PH_CHECK(parts.size() == 12);  // key, tempo, metre, length, 3 instruments, 3 sections, mood, 1 wish
    PH_CHECK(resultOf(parts, "key") == orch::kPartKept && resultOf(parts, "metre") == orch::kPartKept);
    PH_CHECK(resultOf(parts, "tempo") == orch::kPartChanged);
    PH_CHECK(resultOf(parts, "instrument bass") == orch::kPartKept && resultOf(parts, "instrument keys") == orch::kPartKept);
    PH_CHECK(resultOf(parts, "instrument flute") == orch::kPartDropped);
    PH_CHECK(resultOf(parts, "section A") == orch::kPartKept && resultOf(parts, "section B") == orch::kPartChanged && resultOf(parts, "section C") == orch::kPartDropped);
    PH_CHECK(resultOf(parts, "mood") == orch::kPartNotChecked && resultOf(parts, "wish 1") == orch::kPartNotChecked);
    PH_CHECK(resultOf(parts, "length") == orch::kPartChanged);  // 8 bars last 16 s at the brief's 120, not 20 s
    const auto silentPlan = mgl::parseText("MGL 1\nSECTION A 4 BARS\n");
    PH_CHECK(silentPlan.ok() && resultOf(orch::planTranslation(wanted, *silentPlan.document), "key") == orch::kPartBriefUsed);
    PH_CHECK(orch::planTranslationFromJson(orch::planTranslationJson(parts)) == parts);
    const std::string text = orch::planTranslationText(parts);
    PH_CHECK(text.find("instrument flute dropped") != std::string::npos && text.find("tempo changed (120 to 96)") != std::string::npos);
    return 0;
}

bool hasChange(const std::vector<orch::StatementChange>& changes, const std::string& statement, const std::string& name, const std::string& change) {
    return std::find(changes.begin(), changes.end(), orch::StatementChange{statement, name, change}) != changes.end();
}

int repairDroppedMaterial() {
    // The first answer has an unknown engine, one theme and a third track; the second one leaves both out.
    const std::string first = kHead + kForm +
                              "THEME HOOK { MOTIF A4 C5; RHYTHM 1/2 1/2 }\nTRACK LEAD {\n  ROLE LEAD\n  THEME HOOK\n}\n"
                              "TRACK BASS { ENGINE no_such_engine; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
    const auto changes = orch::compareStatements(first, kOrdinary);
    PH_CHECK(changes.size() == 3);
    PH_CHECK(hasChange(changes, "THEME", "HOOK", "dropped") && hasChange(changes, "TRACK", "LEAD", "dropped") && hasChange(changes, "TRACK", "BASS", "repaired"));
    // A first answer that is not MGL at all (a missing brace) gives the same list for what follows.
    const std::string broken = kHead + kForm + "TRACK LEAD { ROLE LEAD; THEME HOOK\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
    PH_CHECK(!mgl::parseText(broken).ok());
    const auto fromBroken = orch::compareStatements(broken, kOrdinary);
    PH_CHECK(fromBroken.size() == 1 && hasChange(fromBroken, "TRACK", "LEAD", "dropped"));
    PH_CHECK(orch::compareStatements(kOrdinary, "// a comment\n" + kOrdinary).empty());
    // Spaces beside a sign mean nothing; those in a text in quotes and between words do.
    PH_CHECK(orch::compareStatements("TRACK BASS { ENGINE bass_octave; ROLE BASS }", "TRACK BASS {ENGINE bass_octave ;\n ROLE  BASS}").empty());
    PH_CHECK(orch::compareStatements("COMPOSITION \"a ; b\"", "COMPOSITION \"a;b\"").size() == 1);
    // Round brackets and a colon belong to the word or number beside them, so a space there is a real repair.
    for (const auto& [wrong, right] : std::vector<std::pair<std::string, std::string>>{
             {"HARMONY main { C7 (b9) | F }", "HARMONY main { C7(b9) | F }"}, {"MOTIF A4 :1/2", "MOTIF A4:1/2"}}) {
        const auto repaired = orch::compareStatements(wrong, right);
        PH_CHECK(repaired.size() == 1 && repaired[0].change == "repaired");
    }
    const auto channels = orch::compareStatements("MGL 1\nTEMPO 120\n", "MGL 1\nCHANNELS REPEAT\nTEMPO 120\n");
    PH_CHECK(channels.size() == 1 && channels[0].statement == "CHANNELS" && channels[0].change == "added");
    const auto renamed = orch::compareStatements("SECTION A 4 BARS\n", "SECTION B 4 BARS\n");
    PH_CHECK(renamed.size() == 2 && hasChange(renamed, "SECTION", "A", "dropped") && hasChange(renamed, "SECTION", "B", "added"));
    PH_CHECK(hasChange(orch::compareStatements(kNoTrack, kOrdinary), "TRACK", "BASS", "added"));

    // Through the planner: stored with the failed checks and read again.
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-repair", ids).take();
    orch::SongSessionPlanner planner(song, ids);
    ai::ScriptedModelProvider model("scripted-planner", ai::claudeCapabilities(), {answer(first), answer(kOrdinary)});
    const auto out = planner.run(model, brief(), "brief-hash");
    PH_CHECK(out.ok() && out.value().status == orch::LlmPlanStatus::Proposed && model.calls() == 2);
    PH_CHECK(!out.value().repair.failedChecks.empty() && out.value().repair.changes == changes);
    const auto stored = planner.attempt(out.value().attempt);
    PH_CHECK(stored.ok() && stored.value() && stored.value()->repair == out.value().repair);
    PH_CHECK(orch::planRepairText(stored.value()->repair) == "THEME HOOK, TRACK LEAD");

    // A line that the program adds itself is no repair of the AI: both answers forget CHANNELS REPEAT.
    std::string wide = kHead + kForm;
    for (char name = 'A'; name < 'R'; ++name) wide += std::string("TRACK PAD_") + name + " { ENGINE pad_voice_led; ROLE PAD; REGISTER C4..C6 }\n";
    composer::SongBrief free;
    free.prompt = "A wide piece with many pads.";
    ai::ScriptedModelProvider forgetful("scripted-planner", ai::claudeCapabilities(),
                                        {answer(wide + "TRACK BASS { ENGINE no_such_engine; ROLE BASS; REGISTER E1..G2 }\n"),
                                         answer(wide + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..G2 }\n")});
    ws::MemoryWorkspaceStore otherStore;
    auto other = ws::WorkspaceService::create(otherStore, "plan-added-line", ids).take();
    orch::SongSessionPlanner otherPlanner(other, ids);
    const auto completed = otherPlanner.run(forgetful, composer::planDraftFromBrief(free), "other-hash");
    PH_CHECK(completed.ok() && completed.value().status == orch::LlmPlanStatus::Proposed && forgetful.calls() == 2);
    PH_CHECK(mgl::parseText(completed.value().mgl).document->repeatChannels);
    PH_CHECK(completed.value().repair.changes.size() == 1 && hasChange(completed.value().repair.changes, "TRACK", "BASS", "repaired"));
    return 0;
}

int motifOperations() {
    const auto r = compiled(themePlan("INVERSION"));
    PH_CHECK(r.ok() && r.motifOccurrences.size() == 8);
    for (std::size_t i = 0; i < r.motifOccurrences.size(); ++i) {
        const auto& o = r.motifOccurrences[i];
        PH_CHECK(o.motif == "HOOK" && o.track == "LEAD" && o.notes == 4);
        PH_CHECK(o.section == (i < 4 ? "A" : "B") && o.bar == static_cast<int>(i) + 1 && o.statement == static_cast<int>(i % 4) + 1);
        PH_CHECK(o.operation == (i % 2 == 0 ? "as written" : "inversion"));
    }
    const auto sequence = compiled(themePlan("SEQUENTIAL"));
    PH_CHECK(sequence.ok() && sequence.motifOccurrences[0].operation == "as written" && sequence.motifOccurrences[2].operation == "sequential, step 2");
    PH_CHECK(compiled(kOrdinary).motifOccurrences.empty());  // engines play no theme
    // Every tagged note belongs to one listed occurrence.
    std::size_t listed = 0, tagged = 0;
    for (const auto& o : r.motifOccurrences) listed += o.notes;
    for (const auto& t : r.composition->tracks)
        for (const auto& n : t.notes) tagged += n.motifId == "HOOK" ? 1 : 0;
    PH_CHECK(listed == tagged && tagged == 32);
    return 0;
}

int themeRecurrence() {
    const auto r = compiled(themePlan("INVERSION"));
    PH_CHECK(r.ok());
    const auto share = analysis::findMetric(analysis::computeMetrics(*r.composition), "longform.theme_recurrence");
    PH_CHECK(share && !share->unknown && share->value == 1.0);
    const auto none = analysis::findMetric(analysis::computeMetrics(*compiled(kOrdinary).composition), "longform.theme_recurrence");
    PH_CHECK(none && none->unknown);  // no theme: unknown, not 0
    return 0;
}

int identicalRanges() {
    // TENSION reaches only engine tracks; here a theme plays alone, so every tension gives the same notes.
    const std::string noEffect = kHead + "SECTION A 4 BARS { TENSION 0.8 }\nHARMONY main { Am | F | C | G }\nTHEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                         "TRACK LEAD { ROLE LEAD; THEME HOOK }\n";
    const auto plan = mgl::parseText(noEffect);
    PH_CHECK(plan.ok());
    const auto report = mgl::identicalOutputRanges(*plan.document);
    PH_CHECK(report.compiled && report.valuesTried == 1 && report.valuesLeft == 0 && report.ranges.size() == 1);
    PH_CHECK(report.ranges[0].path == "/sections/0/tension" && report.ranges[0].from == 0.0 && report.ranges[0].to == 1.0);
    PH_CHECK(mgl::formatValueRange(report.ranges[0]) == "section A TENSION 0.8: the same notes from 0 to 1 (11 values tried)");
    // ENERGY scales the velocity of the theme, so its neighbours sound different.
    const auto acts = mgl::parseText(kHead + "SECTION A 4 BARS { ENERGY 0.5 }\nHARMONY main { Am | F | C | G }\nTHEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                             "TRACK LEAD { ROLE LEAD; THEME HOOK }\n");
    PH_CHECK(acts.ok());
    const auto acting = mgl::identicalOutputRanges(*acts.document);
    PH_CHECK(acting.compiled && acting.valuesTried == 1 && acting.ranges.empty());
    // A value that counts in one section only is tried too.
    const auto inOne = mgl::parseText(kHead + kForm + "TRACK KEYS { ENGINE comp_block; ROLE PIANO; IN B { DENSITY 0.9 } }\n");
    PH_CHECK(inOne.ok());
    const auto oneSection = mgl::identicalOutputRanges(*inOne.document);
    PH_CHECK(oneSection.compiled && oneSection.valuesTried == 1);
    for (const auto& range : oneSection.ranges) PH_CHECK(range.path == "/tracks/0/overrides/0/density" && range.what == "track KEYS IN B DENSITY");
    // A limit leaves numbers out and says so.
    const auto two = mgl::parseText(kHead + "SECTION A 4 BARS { ENERGY 0.5; TENSION 0.8 }\nHARMONY main { Am | F | C | G }\n" + kBassAndKeys);
    PH_CHECK(two.ok());
    mgl::ValueRangeOptions one;
    one.maxValues = 1;
    // ENERGY, TENSION and (MG-4184) the BASS REGISTER are three numbers, so two are left over.
    PH_CHECK(mgl::identicalOutputRanges(*two.document, one).valuesLeft == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(plan_honesty_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    gSourceFolder = argc > 2 ? argv[2] : "";
    const std::vector<std::pair<std::string, int (*)()>> cases = {{"flagged_without_notes", flaggedWithoutNotes},
                                                                  {"flagged_plan_is_stored", flaggedPlanIsStored},
                                                                  {"pitched_drum_bass_clash", pitchedDrumBassClash},
                                                                  {"subtranslation_fidelity", subtranslationFidelity},
                                                                  {"plan_value_nobody_chose", planValueNobodyChose},
                                                                  {"song_specialists_said", songSpecialistsSaid},
                                                                  {"repair_dropped_material", repairDroppedMaterial},
                                                                  {"motif_operations", motifOperations},
                                                                  {"theme_recurrence_mgl", themeRecurrence},
                                                                  {"identical_output_ranges", identicalRanges}};
    for (const auto& [known, run] : cases) {
        if (known != name) continue;
        if (run() != 0) return 1;
        std::printf("plan_honesty_check %s: OK\n", name.c_str());
        return 0;
    }
    std::printf("plan_honesty_check: unknown case '%s'\n", name.c_str());
    return 2;
}
