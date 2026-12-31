// MG-4274 Qt-free check: when the asked engine cannot write a part, the answer names the engine that played (or says that the
// part is silent), the part, the section, the bars and the reason. Every answer that looked says how many swaps there are, also 0.
// Contract: specs/4274-mg-4274-engine-that-played/contracts/engine-swaps.md. One case per run:
//   list, song_report, one_section, locked_track, tools_song, tools_project, tools_silent, tools_plain, compose_draft, draft_review, search_tool,
//   evolution, benchmark
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/lab_commands.h"
#include "midigenesis/evolution/staged_campaign.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;
namespace fs = std::filesystem;

// A song of two sections with one bass and one lead; `bassRegister` decides if bass_walking can play (it needs an octave).
std::string plan(const std::string& bassRegister, const std::string& bassEngine = "bass_walking") {
    return "MGL 1\nCOMPOSITION \"Narrow\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
           "HARMONY main { [I | vi | IV | V] }\n"
           "TRACK BASS { ENGINE " + bassEngine + "; ROLE bass; REGISTER " + bassRegister + " }\n"
           "TRACK DRUMS { ENGINE drums_rock; ROLE drums; REGISTER C2..C4 }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\n";
}
const std::string kNarrow = plan("C2..G2");        // under an octave: another engine writes the bass
const std::string kOneNote = plan("C#2..C#2");     // one note: no engine can write the bass
const std::string kWide = plan("C2..C4");          // two octaves: bass_walking plays
const std::string kNarrowOwn = plan("C2..G2", "tresillo_bass");  // a bass that can play in the narrow register

std::string regenerate(const std::string& revision, const std::string& where, int seed) {
    return "{\"mgl_patch\":1,\"base_revision\":\"" + revision + "\",\"ops\":[{\"op\":\"adjust_track\",\"track\":\"LEAD\",\"transpose\":-12},"
           "{\"op\":\"adjust_track\",\"track\":\"BASS\",\"engine\":\"bass_walking\"},{\"op\":\"regenerate_phrase\",\"track\":\"BASS\"," + where + ",\"seed\":" + std::to_string(seed) + "}]}";
}

// The one entry an answer must have; nullptr when there is another number of entries.
const Json* only(const Json& answer) {
    const Json& list = answer["engine_swaps"];
    if (!list.isArray() || list.size() != 1 || answer["engine_swap_count"].asInt(-1) != 1) {
        std::fprintf(stderr, "want one entry: %s\n", answer.dump().substr(0, 1200).c_str());
        return nullptr;
    }
    return &list.asArray().front();
}
bool isBassSwap(const Json* e, const std::string& section, int from, int to) {
    if (!e) return false;
    const Json& s = *e;
    const std::string message = s["message"].asString(), played = s["played"].asString();
    const bool good = s["track"].asString() == "BASS" && s["section"].asString() == section && s["from_bar"].asInt() == from && s["to_bar"].asInt() == to &&
                      s["asked"].asString() == "bass_walking" && !played.empty() && played != "bass_walking" && !s["silent"].asBool(true) &&
                      s["code"].asString() == "gen.bad_range" && !s["reason"].asString().empty() &&
                      message.find("bass_walking could not write it") != std::string::npos && message.find(played + " played") != std::string::npos;
    if (!good) std::fprintf(stderr, "unexpected entry: %s\n", s.dump().c_str());
    return good;
}
bool bothSections(const Json& answer) {
    const Json& list = answer["engine_swaps"];
    if (!list.isArray() || list.size() != 2 || answer["engine_swap_count"].asInt(-1) != 2) {
        std::fprintf(stderr, "want two entries: %s\n", answer.dump().substr(0, 1200).c_str());
        return false;
    }
    return isBassSwap(&list.asArray()[0], "A", 1, 4) && isBassSwap(&list.asArray()[1], "B", 5, 8);
}
bool hasField(const Json& j, const std::string& name = "engine_swaps") {  // anywhere in the answer
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject())
            if (k == name || hasField(v, name)) return true;
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (hasField(v, name)) return true;
    }
    return false;
}
// The answer looked for swaps and found none: the number is there and 0, the list is not there.
bool saysNone(const Json& answer) { return answer["engine_swap_count"].asInt(-1) == 0 && !hasField(answer); }

// ---------------- the list ----------------
int list() {
    const gen::EngineSwap bass{"BASS", "A", 1, 4, "bass_walking", "tresillo_bass", "gen.bad_range", "bass range must span at least an octave"};
    CHECK(gen::engineSwapText(bass) == "BASS in section A (bars 1-4): bass_walking could not write it ([gen.bad_range] bass range must span at least an "
                                       "octave), so tresillo_bass played");
    const gen::EngineSwap silent{"BASS", "B", 5, 5, "bass_walking", "", "registry.bad_input", "low < high"};
    CHECK(gen::engineSwapText(silent) == "BASS in section B (bar 5): bass_walking could not write it ([registry.bad_input] low < high), so it is silent");

    Json plain = Json::object();
    plain["ok"] = true;
    const std::string before = plain.dump();
    gen::addEngineSwapList(plain, {});
    CHECK(plain.dump() == before);  // a pinned result without a swap does not change
    Json none = plain;
    gen::addEngineSwaps(none, {});
    CHECK(none.dump() == R"({"engine_swap_count":0,"ok":true})");  // an answer without a swap: this number and nothing else
    Json pinned = plain;
    gen::addEngineSwapList(pinned, {bass});
    CHECK(pinned["engine_swaps"].size() == 1 && !pinned.contains("engine_swap_count"));

    Json told = plain;
    gen::addEngineSwaps(told, {bass, silent});
    CHECK(told["engine_swaps"].size() == 2 && told["engine_swap_count"].asInt() == 2);
    CHECK(!told["engine_swaps"].asArray()[1].contains("played") && told["engine_swaps"].asArray()[1]["silent"].asBool());
    CHECK((gen::engineSwapsFromJson(told["engine_swaps"]) == std::vector<gen::EngineSwap>{bass, silent}));
    Json capped = plain;
    gen::addEngineSwaps(capped, {bass, silent}, 1);
    CHECK(capped["engine_swaps"].size() == 1 && capped["engine_swap_count"].asInt() == 2);

    // Bars 2-3 are written again without trouble: bars 1 and 4 still have the other engine.
    std::vector<gen::EngineSwap> swaps{bass, silent};
    gen::writeOverEngineSwaps(swaps, "BASS", 2, 3, {});
    CHECK(swaps.size() == 3);
    CHECK(swaps[0].fromBar == 1 && swaps[0].toBar == 1 && swaps[1].fromBar == 4 && swaps[1].toBar == 4 && swaps[2] == silent);
    // The same engine plays again for the same reason: the entry stays one. With another reason it is cut.
    std::vector<gen::EngineSwap> again{bass};
    gen::writeOverEngineSwaps(again, "BASS", 2, 3, {bass});
    CHECK((again == std::vector<gen::EngineSwap>{bass}));
    gen::EngineSwap otherReason = bass;
    otherReason.reason = "another reason";
    gen::writeOverEngineSwaps(again, "BASS", 2, 3, {otherReason});
    CHECK(again.size() == 3 && again[0].toBar == 1 && again[1].fromBar == 4 && again[2].fromBar == 2 && again[2].toBar == 3);
    // Another part does not matter; the new entry is cut at the bars that were written.
    std::vector<gen::EngineSwap> other;
    gen::writeOverEngineSwaps(other, "BASS", 3, 8, {bass, {"LEAD", "A", 1, 4, "x", "y", "c", "r"}});
    CHECK(other.size() == 1 && other[0].track == "BASS" && other[0].fromBar == 3 && other[0].toBar == 4);
    return 0;
}

// ---------------- the song generator ----------------
// af_ground_bass needs five bars: section A (8 bars) is its own, section B (2 bars) is not.
gen::ComposeRequest groundBass(const std::string& form) {
    gen::ComposeRequest r;
    r.preset = "rock";
    r.form = form;
    r.strategyOverride[TrackRole::Bass] = "af_ground_bass";
    r.seed = 3;
    return r;
}
int songReport() {
    gen::ComposeReport some, all, none;
    const auto a = gen::composeSong(groundBass("A:8,B:2"), &some);
    const auto b = gen::composeSong(groundBass("A:4,B:2"), &all);
    const auto c = gen::composeSong(groundBass("A:8,B:8"), &none);
    CHECK(a.ok() && b.ok() && c.ok());
    const auto swaps = gen::engineSwaps(some);
    CHECK(swaps.size() == 1);
    const std::string bass = swaps[0].track, played = swaps[0].played;
    CHECK(swaps[0].section == "B" && swaps[0].fromBar == 9 && swaps[0].toBar == 10 && swaps[0].asked == "af_ground_bass" && swaps[0].code == "form.infeasible");
    CHECK(!played.empty() && played != "af_ground_bass");
    CHECK(some.engines[bass] == "af_ground_bass, " + played);
    CHECK(gen::engineSwaps(all).size() == 2);
    CHECK(all.engines[bass].find("af_ground_bass") == std::string::npos && !all.engines[bass].empty());
    CHECK(gen::engineSwaps(none).empty() && none.engines[bass] == "af_ground_bass");
    // The saved song keeps the engine that was asked for, so its bytes stay the same (FR-012).
    CHECK(a.value().metadata.at("engine." + bass) == "af_ground_bass" && b.value().metadata.at("engine." + bass) == "af_ground_bass");
    return 0;
}

// ---------------- the tools ----------------
mgtest::ToolCall compileInto(mgtest::McpWorkspaceFixture& f, const std::string& session, const std::string& source) {
    return f.call("mgl.compile_candidate", args({{"source", Json(source)}, {"session_id", Json(session)}}));
}

// One song with a swap in section B only (af_ground_bass needs five bars), one without. Each route says the same about them, and both
// songs have the revision that the program before MG-4274 gave them (build of 9ad061f557, seed 1).
int oneSection() {
    struct Case {
        const char* title;
        const char* bars;
        const char* project;
        const char* song;
        bool swapped;
    };
    for (const Case& c : {Case{"one", "2", "r1-3b32b7f5a940f10aa4365b83fb242f308ff0f100a988000c59a3a418a51ebe3c",
                               "w1-2-f481b7e41e3cb33fd7466453a7337343c2e81c1a57dfd3b20fc1e1d9b93a9b69", true},
                          Case{"none", "8", "r1-9cd04806eb08ccefaa17986bfdeab431bd387a29e35835cfd42d9b54d58e1664",
                               "w1-2-b7c2090b9afdb02a56d20436d020127c412eea78a6792551a30f46e2dbc09192", false}}) {
        const std::string source = "MGL 1\nCOMPOSITION \"One section\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\nSECTION B " +
                                   std::string(c.bars) + " BARS\nHARMONY main { [I | vi | IV | V] }\n"
                                   "TRACK BASS { ENGINE af_ground_bass; ROLE bass; REGISTER C2..C4 }\n"
                                   "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\n";
        mgtest::McpWorkspaceFixture f({{"one.mgl", source}});
        const auto o = f.open("one.mgl");
        const auto opened = f.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}));
        const auto made = f.call("workspace.create_song", args({{"session_id", Json(o.session)}, {"title", Json(c.title)}, {"mgl", Json(source)}}));
        const auto compiled = compileInto(f, o.session, source);
        CHECK(!opened.isError && !made.isError && !compiled.isError);
        if (o.revision != c.project || made.structured["revision"].asString() != c.song)
            std::fprintf(stderr, "revisions: %s %s\n", o.revision.c_str(), made.structured["revision"].asString().c_str());
        CHECK(o.revision == c.project && made.structured["revision"].asString() == c.song);
        for (const Json* answer : {&opened.structured, &made.structured, &compiled.structured}) {
            if (!c.swapped) {
                CHECK(saysNone(*answer));
                continue;
            }
            const Json* e = only(*answer);
            CHECK(e);
            CHECK((*e)["track"].asString() == "BASS" && (*e)["section"].asString() == "B" && (*e)["from_bar"].asInt() == 9 && (*e)["to_bar"].asInt() == 10);
            CHECK((*e)["asked"].asString() == "af_ground_bass" && (*e)["played"].asString() == "bass_root_fifth");
            CHECK(e->dump() == only(opened.structured)->dump());  // the same words on every route
        }
    }
    return 0;
}

// The bass of the song is locked and the new plan asks for an engine that cannot write it: the notes stay, so nothing is named or counted.
// A lock on another part, or on one note of the bass, does not silence the answer.
int lockedTrack() {
    enum class Lock { Bass, Lead, OneBassNote };
    const auto before = mgl::parseText(kNarrowOwn), after = mgl::parseText(kNarrow);
    CHECK(before.ok() && after.ok());
    mgl::CompileOptions o;
    o.seed = 1;
    const auto first = mgl::compile(*before.document, o);
    CHECK(first.ok() && mgl::engineSwaps(first).empty());
    for (const Lock lock : {Lock::Bass, Lock::Lead, Lock::OneBassNote}) {
        Composition song = *first.composition;
        CHECK(song.tracks.size() == 3 && song.tracks[0].name == "BASS" && song.tracks[2].name == "LEAD" && !song.tracks[0].notes.empty());
        if (lock == Lock::OneBassNote) song.tracks[0].notes.front().locked = true;
        else song.tracks[lock == Lock::Bass ? 0 : 2].locked = true;
        const std::size_t want = lock == Lock::Bass ? 0 : 2;

        o.base = &song;
        const auto made = mgl::compile(*after.document, o);
        CHECK(made.ok());
        if (lock == Lock::Bass) CHECK(made.composition->tracks[0] == song.tracks[0]);
        const auto swaps = mgl::engineSwaps(made);
        CHECK(swaps.size() == want && made.familyCounts.fallback == want);
        std::size_t warned = 0;
        for (const auto& d : made.diagnostics) warned += d.code == "mgl.compile.engine_fallback";
        CHECK(warned == want);
        Json answer = Json::object();
        gen::addEngineSwaps(answer, swaps);
        CHECK(want == 0 ? saysNone(answer) : bothSections(answer));

        // The plan opened over the song, and the plan as a staged change: the same list.
        const auto loaded = orch::wb::loadPlan(kNarrow, 1, &song);
        CHECK(loaded.composition && loaded.engineSwaps == swaps);
        const auto state = std::move(orch::CompositionState::create(mgl::Project{*before.document, song}).state);
        CHECK(state);
        auto request = orch::requestOn(*state->current(), orch::kUserAuthor, orch::ChangeKind::PlanRevision);
        request.plan = *after.document;
        request.seed = 1;
        const auto staged = state->stage(request);
        if (!staged.ok()) std::fprintf(stderr, "%s: %s\n", staged.error.code.c_str(), staged.error.message.c_str());
        CHECK(staged.ok() && staged.pending->preview.engineSwaps == swaps);
    }
    return 0;
}

int toolsSong() {
    mgtest::McpWorkspaceFixture f({{"narrow.mgl", kNarrow}});
    const std::string sid = f.open("narrow.mgl").session;
    const auto made = f.call("workspace.create_song", args({{"session_id", Json(sid)}, {"title", Json("Narrow")}, {"mgl", Json(kNarrow)}}));
    CHECK(!made.isError && bothSections(made.structured));
    const Json song = made.structured["song_id"];
    const auto revised = f.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", song}, {"base_revision", made.structured["revision"]},
                                                               {"transaction", Json(regenerate("r1-any", "\"section\":\"B\"", 77))}}));
    CHECK(!revised.isError && isBassSwap(only(revised.structured), "B", 5, 8));
    const auto kept = f.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", song}, {"proposal_id", revised.structured["proposal_id"]},
                                                            {"base_revision", made.structured["revision"]}}));
    CHECK(!kept.isError && isBassSwap(only(kept.structured), "B", 5, 8));

    CHECK(bothSections(compileInto(f, sid, kNarrow).structured));  // mgl.compile_candidate, session target
    // mgl.compile_candidate, song target
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song");
    CHECK(svc.ok());
    mcp::ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + std::chrono::minutes(5);
    ctx.songWorkspace = &svc.value();
    const auto head = svc.value().snapshot("main");
    CHECK(head.ok());
    const auto stored = f.registry().call("mgl.compile_candidate", args({{"source", Json(kNarrow)}, {"base_revision", Json(head->token.str())}}), ctx);
    CHECK(stored && !stored->isError && bothSections(stored->structured));
    return 0;
}

int toolsProject() {
    mgtest::McpWorkspaceFixture f({{"narrow.mgl", kNarrow}});
    const auto o = f.open("narrow.mgl");
    const Json project = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    CHECK(bothSections(f.call("workspace.open_project", project).structured));

    auto with = [&](std::initializer_list<std::pair<const char*, Json>> more) {
        Json a = project;
        for (const auto& [k, v] : more) a[k] = v;
        return a;
    };
    const Json inB = Json(regenerate(o.revision, "\"section\":\"B\"", 5));
    CHECK(isBassSwap(only(f.call("candidate.create", with({{"transaction", inB}})).structured), "B", 5, 8));
    CHECK(isBassSwap(only(f.call("edit.preview", with({{"patch", inB}})).structured), "B", 5, 8));
    CHECK(isBassSwap(only(f.call("edit.apply", with({{"patch", inB}})).structured), "B", 5, 8));
    // Only two bars of A are written: only they are named.
    const Json twoBars = Json(regenerate(o.revision, "\"from\":2,\"to\":3", 5));
    CHECK(isBassSwap(only(f.call("edit.apply", with({{"patch", twoBars}})).structured), "A", 2, 3));
    // An edit that writes nothing new has nothing to tell, whatever the opened song has.
    const Json louder = Json("{\"mgl_patch\":1,\"base_revision\":\"" + o.revision + "\",\"ops\":[{\"op\":\"adjust_track\",\"track\":\"LEAD\",\"transpose\":-12}]}");
    const auto quiet = f.call("edit.preview", with({{"patch", louder}}));
    CHECK(!quiet.isError && quiet.structured["ok"].asBool() && saysNone(quiet.structured));
    // A refused edit looked at nothing, so it gives no number.
    const Json noTrack = Json("{\"mgl_patch\":1,\"base_revision\":\"" + o.revision + "\",\"ops\":[{\"op\":\"adjust_track\",\"track\":\"NOBODY\",\"transpose\":-12}]}");
    const auto refused = f.call("edit.preview", with({{"patch", noTrack}}));
    CHECK(!refused.isError && !refused.structured["ok"].asBool(true) && !hasField(refused.structured, "engine_swap_count"));
    // Reading the music around the region runs the named engine itself, or fails.
    const auto around = f.call("generator.apply", with({{"base_revision", Json(o.revision)}, {"track", Json("BASS")}, {"strategy", Json("tresillo_bass")},
                                                        {"seed", Json(5)}, {"section", Json("B")}, {"context", Json(true)}}));
    if (around.isError) std::fprintf(stderr, "%s\n", around.text.c_str());
    CHECK(!around.isError && saysNone(around.structured));

    CHECK(isBassSwap(only(f.call("generator.apply", with({{"base_revision", Json(o.revision)}, {"track", Json("BASS")}, {"strategy", Json("bass_walking")},
                                                          {"seed", Json(5)}, {"section", Json("B")}}))
                              .structured),
                     "B", 5, 8));
    // pc_tom_fill needs the drum keys 35..81; the part has C2..C4.
    const auto drums = f.call("rhythm.apply", with({{"base_revision", Json(o.revision)}, {"track", Json("DRUMS")}, {"strategy", Json("pc_tom_fill")},
                                                    {"seed", Json(5)}, {"section", Json("B")}}));
    CHECK(!drums.isError);
    const Json* d = only(drums.structured);
    CHECK(d && (*d)["track"].asString() == "DRUMS" && (*d)["asked"].asString() == "pc_tom_fill" && (*d)["played"].asString() == "drums_rock" &&
          (*d)["section"].asString() == "B");
    return 0;
}

int toolsSilent() {
    mgtest::McpWorkspaceFixture f({{"one.mgl", kOneNote}});
    const auto o = f.open("one.mgl");
    const auto opened = f.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}));
    CHECK(opened.structured["engine_swaps"].size() == 2);
    for (const Json& e : opened.structured["engine_swaps"].asArray()) {
        CHECK(e["track"].asString() == "BASS" && e["asked"].asString() == "bass_walking" && e["silent"].asBool() && !e.contains("played"));
        CHECK(e["message"].asString().find("so it is silent") != std::string::npos);
    }
    return 0;
}

int toolsPlain() {
    mgtest::McpWorkspaceFixture f({{"wide.mgl", kWide}});
    const auto o = f.open("wide.mgl");
    const Json project = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    const Json inB = Json(regenerate(o.revision, "\"section\":\"B\"", 5));
    std::vector<std::pair<const char*, mgtest::ToolCall>> calls;
    calls.emplace_back("open_project", f.call("workspace.open_project", project));
    calls.emplace_back("compile", compileInto(f, o.session, kWide));
    calls.emplace_back("create_song", f.call("workspace.create_song", args({{"session_id", Json(o.session)}, {"title", Json("Wide")}, {"mgl", Json(kWide)}})));
    for (const char* tool : {"edit.preview", "edit.apply", "candidate.create"}) {
        Json a = project;
        a[std::string(tool) == "candidate.create" ? "transaction" : "patch"] = inB;
        calls.emplace_back(tool, f.call(tool, a));
    }
    for (const auto& [name, r] : calls) {
        if (r.isError || !saysNone(r.structured)) std::fprintf(stderr, "%s: %s\n", name, r.isError ? r.text.c_str() : "does not say that there is no swap");
        CHECK(!r.isError && saysNone(r.structured));
    }
    // Every tool of the feature describes the field, so a client knows it before it comes.
    for (const char* tool : {"workspace.open_project", "workspace.create_song", "workspace.revise_song", "workspace.commit_song", "candidate.create", "edit.preview",
                             "edit.apply", "generator.apply", "rhythm.apply", "mgl.compile_candidate"})
        CHECK(f.registry().find(tool)->outputSchema["properties"].contains("engine_swaps") &&
              f.registry().find(tool)->outputSchema["properties"].contains("engine_swap_count"));
    return 0;
}

// ---------------- the search tool ----------------
// song.compose_draft: a whole song from a preset. The piano's engine for a fugue needs four bars, so a section B of two bars is swapped.
struct Draft {
    ws::MemoryWorkspaceStore store;
    ws::WorkspaceService service = ws::WorkspaceService::create(store, "song").take();
    Json answer;
    explicit Draft(const char* form, int rounds, const char* preset = "baroque_fugue", int seed = 7) {
        mcp::ToolRegistry tools;
        mcp::registerSongWorkspaceTools(tools);
        mcp::ToolContext ctx;
        ctx.songWorkspace = &service;
        ctx.deadline = std::chrono::steady_clock::now() + std::chrono::minutes(10);  // a busy machine must not end the review
        const auto o = tools.call("song.compose_draft",
                                  args({{"preset", Json(preset)}, {"form", Json(form)}, {"seed", Json(seed)}, {"critique_rounds", Json(rounds)}}), ctx);
        if (o && !o->isError) answer = o->structured;
        else std::fprintf(stderr, "song.compose_draft: %s\n", o ? o->text.c_str() : "unknown tool");
    }
};
// The bars of the chords' section A (bars 1 to 3) whose notes in the proposal are still those of the song before the review.
std::vector<int> chordBarsLeft(Draft& d) {
    const auto made = d.service.snapshot(d.answer["composed_branch"].asString()), now = d.service.snapshot(d.answer["proposal_branch"].asString());
    std::vector<int> left;
    if (!made.ok() || !now.ok()) return {-1};
    const auto notes = [](const Composition& c, int bar) {
        std::vector<std::vector<std::int64_t>> out;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (t.name == "chords" && n.start >= c.timeMap.barToTick(bar - 1) && n.start < c.timeMap.barToTick(bar)) out.push_back({n.start, n.pitch, n.duration, n.velocity});
        std::sort(out.begin(), out.end());
        return out;
    };
    for (int bar = 1; bar <= 3; ++bar) {
        const auto before = notes(made.value().envelope.score, bar);
        if (before.empty()) return {-1};
        if (before == notes(now.value().envelope.score, bar)) left.push_back(bar);
    }
    return left;
}
bool isChordSwap(const Json* s, int from, int to) {
    return s && (*s)["track"].asString() == "chords" && (*s)["asked"].asString() == "vl_contrary_outer" && (*s)["played"].asString() == "comp_block" &&
           (*s)["from_bar"].asInt() == from && (*s)["to_bar"].asInt() == to;
}
bool isFugueSwap(const Json& s) {
    return s["track"].asString() == "piano" && s["section"].asString() == "B" && s["from_bar"].asInt() == 9 && s["to_bar"].asInt() == 10 &&
           s["asked"].asString() == "cnf_fugal_exposition" && s["played"].asString() == "comp_block" && s["code"].asString() == "canon.infeasible";
}
int composeDraft() {
    // The first hashes were those of the tool before this change (build of 9ad061f557). Renewed for MG-5403 and MG-5404: the first note of
    // section B starts 2 ticks early and is no longer cut off.
    const Draft swapped("A:8,B:2", 0), plain("A:8,B:8", 0), reviewed("A:8,B:2", 3);
    CHECK(swapped.answer["proposal_hash"].asString() == "1e604b872d3ef826cca794c0e6f122d3c06910271a3ffcd7fea1c5614ee7328e");
    CHECK(plain.answer["proposal_hash"].asString() == "d1251575ff986051ee2a9c342c771308015174dda565a188363250f0b14cd56f");
    CHECK(reviewed.answer["proposal_hash"].asString() == "fe677950cb65988451b99ab30d6d0205776c3c06b64a33c455ec715533dffae2");
    const Json* e = only(swapped.answer);
    CHECK(e && isFugueSwap(*e));
    CHECK(saysNone(plain.answer));
    // The review kept one round, which rewrote the piano in section A: the swap in section B is still told, once.
    CHECK(reviewed.answer["proposal_branch"].asString() != reviewed.answer["composed_branch"].asString());
    const Json& told = reviewed.answer["engine_swaps"];
    CHECK(told.isArray() && static_cast<std::int64_t>(told.size()) == reviewed.answer["engine_swap_count"].asInt(-1));
    int fugue = 0;
    for (const Json& s : told.asArray()) {
        if (isFugueSwap(s)) ++fugue;
        else CHECK(s["track"].asString() == "piano" && s["section"].asString() == "A");  // only what the review itself wrote
    }
    CHECK(fugue == 1);
    // T038: kept rounds that take a swap away. comp_block plays the chords of section A in bars 1 to 3; the first round writes bar 1 again and
    // the third the rest, as one held chord a bar. The notes of the song say which bars are left, and the answer names just these.
    // Wrong program: one that gives the list of the made song without the rounds, or adds the rounds to it (both still tell bar 1).
    Draft none("A:3,B:5", 0, "chorale", 3), two("A:3,B:5", 2, "chorale", 3), three("A:3,B:5", 3, "chorale", 3);
    CHECK(isChordSwap(only(none.answer), 1, 3));
    CHECK((chordBarsLeft(two) == std::vector<int>{2, 3}));
    CHECK(isChordSwap(only(two.answer), 2, 3));
    CHECK(chordBarsLeft(three).empty());
    CHECK(saysNone(three.answer) && three.answer["proposal_hash"].asString() != two.answer["proposal_hash"].asString());
    // A part that no engine wrote is not told: here the piano is asked from a provider that is not there, so it is not written.
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "song").take();
    orch::FullSongOptions o;
    o.request.emplace();
    o.request->preset = "baroque_fugue";
    o.request->form = "A:8,B:2";
    o.request->seed = 7;
    o.critiqueRounds = 0;
    const auto native = orch::runFullSongWorkflow(service, o);
    CHECK(native.ok() && native.value().engineSwaps.size() == 1);
    o.variant = orch::WorkflowVariant::PlanOnly;
    o.providers = [] { return std::unique_ptr<ai::ModelProvider>(); };
    o.providerWindows = [](const orch::StudyWindow& w) { return w.track == "piano"; };
    const auto missing = orch::runFullSongWorkflow(service, o);
    CHECK(missing.ok() && missing.value().engineSwaps.empty());
    return 0;
}

// A kept review round writes some bars again: what the list said about these bars goes, the rest stays.
int draftReview() {
    Draft d("A:8,B:2", 0);
    const auto base = d.service.snapshot(d.answer["composed_branch"].asString());
    CHECK(base.ok());
    const Composition& song = base.value().envelope.score;
    auto read = mgl::decompile(song);
    CHECK(read.ok());
    orch::CritiqueLoopConfig c;
    c.loop = "study-review";
    c.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    c.base = base.value();
    c.plan = std::move(*read.document);  // as the workflow does: the plan of the song with the engines that were asked for
    c.plan->patches.clear();
    for (std::size_t i = 0; i < read.trackNames.size() && i < song.tracks.size(); ++i)
        for (auto& t : c.plan->tracks)
            if (t.name == read.trackNames[i]) t.engine = song.tracks[i].engine;
    c.options.maxRounds = 3;
    c.options.patience = 1;
    c.options.margin = 0.0;
    c.options.seed = 1;
    std::vector<gen::EngineSwap> known;
    for (const auto& t : song.tracks) known.push_back({t.name, "A", 1, 8, "asked before", "played before", "c", "r"});
    c.engineSwaps = &known;
    const auto done = orch::DurableCritiqueLoop(d.service).run(c);
    CHECK(done.ok());
    std::map<std::string, std::vector<bool>> rewritten;  // part -> bars 1..10
    for (const auto& t : song.tracks) rewritten[t.name].assign(11, false);
    int kept = 0;
    for (const auto& r : done.value().rounds) {
        if (!r.kept) continue;
        ++kept;
        auto reader = d.service.store().read();
        CHECK(reader.ok());
        const auto bytes = reader.value()->blobs().get(r.patchHash, ws::BlobKind::Patch);
        CHECK(bytes.ok());
        const auto patch = mgl::loadTransactionJson(bytes.value());
        CHECK(patch.ok());
        for (const auto& op : patch.transaction->ops)
            for (int bar = *op.from; bar <= *op.to; ++bar) rewritten[op.track][static_cast<std::size_t>(bar)] = true;
    }
    CHECK(kept > 0);  // else this case proves nothing
    for (const auto& t : song.tracks)
        for (int bar = 1; bar <= 8; ++bar) {
            int before = 0;
            for (const auto& s : known) before += s.track == t.name && s.played == "played before" && s.fromBar <= bar && bar <= s.toBar;
            CHECK(before == (rewritten[t.name][static_cast<std::size_t>(bar)] ? 0 : 1));
        }
    return 0;
}

int searchTool() {
    mgtest::McpWorkspaceFixture f({{"narrow.mgl", kNarrowOwn}});
    f.setToolBudget(std::chrono::minutes(10));
    const auto o = f.open("narrow.mgl");
    Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)}, {"population", Json(4)},
                   {"generations", Json(1)}, {"max_evaluations", Json(6)}, {"keep", Json(4)}, {"seed", Json(5)}, {"guards", Json(false)}});
    a["genes"] = Json(JsonArray{args({{"track", Json("BASS")}, {"section", Json("B")}, {"strategies", Json(JsonArray{Json("bass_walking"), Json("tresillo_bass")})}})});
    a["objectives"] = Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}})});
    const auto r = f.call("evolve.search", a);
    if (r.isError) std::fprintf(stderr, "%s\n", r.text.c_str());
    CHECK(!r.isError);
    int walking = 0, own = 0, kept = 0;
    std::map<std::string, bool> swapped;
    for (const Json& ind : r.structured["individuals"].asArray()) {
        const Json& gene = ind["genome"].asArray().front();
        if (gene["strategy"].asString() == "bass_walking") {
            CHECK(isBassSwap(only(gene), "B", 5, 8));
            swapped[ind["id"].asString()] = true;
            ++walking;
        } else {
            CHECK(saysNone(gene));
            ++own;
        }
    }
    for (const Json& s : r.structured["stored"].asArray()) {
        const bool other = swapped.count(s["individual"].asString()) > 0;
        CHECK(other ? isBassSwap(only(s), "B", 5, 8) : saysNone(s));
        kept += other ? 1 : 0;
    }
    std::printf("search: %d walking, %d tresillo, %d kept with a swap\n", walking, own, kept);
    CHECK(walking > 0 && own > 0 && kept > 0);

    // A version whose edit was refused: the lead has a setting that only its own engine knows, so the plan with the other engine
    // isn't valid. Nobody looked at this version, so its genes give no number, not 0; the versions beside it say 0.
    std::string tuned = kWide;
    const std::string leadEngine = "ENGINE contour_arch; ROLE lead";
    tuned.replace(tuned.find(leadEngine), leadEngine.size(), "ENGINE chord_tone_weighted; ROLE lead; PARAM harmonicity = 8");
    mgtest::McpWorkspaceFixture h({{"tuned.mgl", tuned}});
    h.setToolBudget(std::chrono::minutes(10));
    const auto p = h.open("tuned.mgl");
    Json b = a;
    b["session_id"] = Json(p.session);
    b["project_id"] = Json(p.project);
    b["base_revision"] = Json(p.revision);
    b["genes"] = Json(JsonArray{args({{"track", Json("LEAD")}, {"section", Json("B")}, {"strategies", Json(JsonArray{Json("chord_tone_weighted"), Json("contour_arch")})}})});
    const auto part = h.call("evolve.search", b);
    if (part.isError) std::fprintf(stderr, "%s\n", part.text.c_str());
    CHECK(!part.isError);
    int refused = 0, looked = 0;
    for (const Json& ind : part.structured["individuals"].asArray()) {
        const Json& gene = ind["genome"].asArray().front();
        const bool other = gene["strategy"].asString() == "contour_arch";
        CHECK(ind.contains("rejected") == other);
        if (other) CHECK(ind["rejected"].asString() == "mgl.tx.invalid_plan" && !hasField(gene) && !hasField(gene, "engine_swap_count"));
        else CHECK(saysNone(gene));
        ++(other ? refused : looked);
    }
    std::printf("search: %d refused without a number, %d with 0\n", refused, looked);
    CHECK(refused > 0 && looked > 0);

    // Forty versions of eight sections: each version names the engine that played once, with the number of its swaps, and the answer
    // keeps its size limit.
    std::string eight = kNarrowOwn;
    for (const char* s : {"C", "D", "E", "F", "G", "H"}) eight.insert(eight.find("HARMONY"), "SECTION " + std::string(s) + " 4 BARS\n");
    mgtest::McpWorkspaceFixture g({{"long.mgl", eight}});
    g.setToolBudget(std::chrono::minutes(10));
    const auto l = g.open("long.mgl");
    a["session_id"] = Json(l.session);
    a["project_id"] = Json(l.project);
    a["base_revision"] = Json(l.revision);
    a["population"] = Json(8);
    a["generations"] = Json(8);
    a["max_evaluations"] = Json(40);
    a["genes"] = Json(JsonArray{args({{"track", Json("BASS")}, {"from_bar", Json(1)}, {"to_bar", Json(32)}, {"strategies", Json(JsonArray{Json("bass_walking")})}})});
    const auto many = g.call("evolve.search", a);
    if (many.isError) std::fprintf(stderr, "%s\n", many.text.c_str());
    CHECK(!many.isError && many.structured["individuals"].size() == 40);
    for (const Json& ind : many.structured["individuals"].asArray()) {
        const Json& gene = ind["genome"].asArray().front();
        CHECK(gene["engine_swaps"].size() == 1 && isBassSwap(&gene["engine_swaps"].asArray().front(), "A", 1, 4) && gene["engine_swap_count"].asInt() == 8);
    }
    const Json& all = many.structured["stored"].asArray().front();
    CHECK(all["engine_swaps"].size() == 8 && all["engine_swap_count"].asInt() == 8);  // a kept version has all of them
    return 0;
}

// ---------------- batch, crossing, change, campaign ----------------
const auto kNoteCount = [](const Composition& c) {
    double n = 0;
    for (const auto& t : c.tracks) n += static_cast<double>(t.notes.size());
    return n;
};
int evolution() {
    const auto batch = evo::generateBatch(groundBass("A:8,B:2"), {3, 11, 0, 50'000'000}, kNoteCount);
    CHECK(batch.candidates.size() == 3);
    for (const auto& c : batch.candidates) CHECK(c.engineSwaps.size() == 1 && c.engineSwaps[0].section == "B" && c.engineSwaps[0].asked == "af_ground_bass");
    CHECK(evo::generateBatch(groundBass("A:8,B:8"), {1, 11, 0, 50'000'000}, kNoteCount).candidates.at(0).engineSwaps.empty());

    // Crossing says for each section which parent it is from.
    RandomStream rng(4);
    const auto crossed = evo::crossover(batch.candidates[0].comp, batch.candidates[1].comp, rng);
    CHECK(crossed.ok() && crossed.value().fromB.size() == 2);
    for (std::size_t s = 0; s < 2; ++s)
        CHECK(crossed.value().log[s].back() == (crossed.value().fromB[s] ? 'B' : 'A'));

    // The child has what each parent says about the sections it gave.
    evo::Candidate one = batch.candidates[0], two = batch.candidates[1];
    one.engineSwaps = {{"bass", "A", 1, 8, "x", "one", "c", "r"}, {"bass", "B", 9, 10, "x", "one", "c", "r"}};
    two.engineSwaps = {{"bass", "A", 1, 8, "x", "two", "c", "r"}, {"bass", "B", 9, 10, "x", "two", "c", "r"}};
    evo::CrossoverResult half;
    half.fromB = {false, true};
    const auto child = evo::crossedEngineSwaps(one, two, half);
    CHECK(child.size() == 2 && child[0].section == "A" && child[0].played == "one" && child[1].section == "B" && child[1].played == "two");

    // A rewritten phrase names its part and bars.
    bool rewritten = false;
    for (std::uint64_t seed = 1; seed <= 40 && !rewritten; ++seed) {
        Composition c = batch.candidates[0].comp;
        RandomStream r(seed);
        const auto m = evo::mutate(c, evo::Mutation::Phrase, r);
        if (!m.applied) continue;
        rewritten = true;
        CHECK(!m.rewrittenTrack.empty() && m.description.find(m.rewrittenTrack) != std::string::npos);
        CHECK((m.fromBar == 1 && m.toBar == 8) || (m.fromBar == 9 && m.toBar == 10));
    }
    CHECK(rewritten);

    // A whole run: only crossings and copies of a song whose section B was never written by af_ground_bass.
    evo::EvolutionConfig cfg;
    cfg.population = 6;
    cfg.generations = 3;
    cfg.selection = {3, 1, 0.3};
    cfg.mutationRate = 0.0;
    cfg.crossoverRate = 1.0;
    cfg.seed = 9;
    const auto run = evo::evolve(groundBass("A:8,B:2"), cfg, [](const Composition& c) { return kNoteCount(c) + (c.metadata.count("lineage") ? 1000.0 : 0.0); });
    CHECK(run.best.generation > 0);  // a crossed song won
    CHECK(run.best.engineSwaps.size() == 1 && run.best.engineSwaps[0].section == "B" && run.best.engineSwaps[0].fromBar == 9);

    // A whole run in which a phrase is written again by its own engine: the bass is asked under an octave, where bass_walking can't
    // play, and the change of a phrase asks for an octave, so there it plays. The song that won then says nothing more about the
    // section that was written again and still tells the other one. The score asks for a wide bass, which only such a change (or
    // an octave shift, which leaves both entries) gives.
    gen::ComposeRequest narrow;
    narrow.preset = "rock";
    narrow.form = "A:4,B:4";
    gen::RoleSpec bass, lead;
    bass.role = TrackRole::Bass;
    bass.strategy = "bass_walking";
    bass.name = "bass";
    bass.low = 36;
    bass.high = 43;
    lead.role = TrackRole::Lead;
    lead.strategy = "contour_arch";
    lead.name = "lead";
    narrow.roleSpecs = {bass, lead};
    evo::EvolutionConfig phrases;
    phrases.population = 12;
    phrases.generations = 1;
    phrases.selection = {2, 1, 0.3};
    phrases.mutationRate = 1.0;
    phrases.crossoverRate = 0.0;
    const auto bassSpan = [](const Composition& c) {
        int lo = 127, hi = 0;
        for (const auto& t : c.tracks)
            if (t.role == TrackRole::Bass)
                for (const auto& n : t.notes) lo = std::min(lo, n.pitch), hi = std::max(hi, n.pitch);
        return static_cast<double>(hi - lo);
    };
    int again = 0, other = 0;
    for (std::uint64_t seed = 1; seed <= 30 && (again == 0 || other == 0); ++seed) {
        phrases.seed = seed;
        const auto best = evo::evolve(narrow, phrases, bassSpan).best;
        const std::string last = best.lineage.empty() ? "" : best.lineage.back();
        const std::string by = "regenerated bass in section ", with = " with bass_walking";
        const auto at = last.find(by);
        if (at != std::string::npos && last.find(with) != std::string::npos) {
            const bool first = last[at + by.size()] == '0';
            CHECK(best.engineSwaps.size() == 1 && best.engineSwaps[0].asked == "bass_walking" && best.engineSwaps[0].section == (first ? "B" : "A"));
            ++again;
        } else {
            CHECK(best.engineSwaps.size() == 2);  // no change of the bass by an engine: both sections are told
            ++other;
        }
    }
    std::printf("evolution: %d winners with a phrase written again, %d without\n", again, other);
    CHECK(again > 0);

    // The two campaigns write it into the record of the job.
    std::random_device rd;
    const fs::path dir = fs::temp_directory_path() / ("mg_4274_" + std::to_string(rd()));
    auto recordOf = [](const fs::path& p) {
        std::ifstream in(p, std::ios::binary);
        return Json::parse(std::string(std::istreambuf_iterator<char>(in), {}));
    };
    evo::EvolutionConfig small;
    small.population = 2;
    small.generations = 1;
    small.selection = {1, 1, 0.3};
    small.mutationRate = 0.0;
    small.crossoverRate = 0.0;
    evo::CampaignConfig cc;
    cc.evolution = small;
    cc.jobs.push_back({"swap", groundBass("A:8,B:2"), 1, "", std::nullopt});
    cc.jobs.push_back({"plain", groundBass("A:8,B:8"), 1, "", std::nullopt});
    const auto campaign = evo::runCampaign(cc, (dir / "c").string());
    evo::StagedCampaignConfig sc;
    sc.evolution = small;
    evo::StagedJob job;
    job.id = "swap";
    job.request = groundBass("A:8,B:2");
    sc.jobs.push_back(job);
    evo::StagedOptions firstStage;
    firstStage.maxStages = 1;
    const auto staged = evo::runStagedCampaign(sc, (dir / "s").string(), firstStage);
    const auto swap = recordOf(dir / "c" / "jobs" / "swap" / "result.json"), plain = recordOf(dir / "c" / "jobs" / "plain" / "result.json"),
               first = recordOf(dir / "s" / "jobs" / "swap" / "evolve.json");
    std::error_code ec;
    fs::remove_all(dir, ec);
    if (!campaign.ok()) std::fprintf(stderr, "%s\n", campaign.error().message.c_str());
    if (!staged.ok()) std::fprintf(stderr, "%s\n", staged.error().message.c_str());
    CHECK(campaign.ok() && staged.ok() && swap.ok() && plain.ok() && first.ok());
    CHECK(swap.value()["engine_swaps"].size() == 1 && swap.value()["engine_swaps"].asArray()[0]["asked"].asString() == "af_ground_bass");
    CHECK(!hasField(plain.value()));
    CHECK(first.value()["engine_swaps"].size() == 1);
    for (const Json* record : {&swap.value(), &plain.value(), &first.value()}) CHECK(!hasField(*record, "engine_swap_count"));  // campaign records are pinned
    return 0;
}

// ---------------- the offline benchmark and the lab arm ----------------
// The bass of this preset needs a bar that splits into twos and threes; 2/4 does not.
int benchmark() {
    const std::string text = "a polymetric additive piece in 2/4";
    const bench::Prompt prompt{"p1", text, "polymetric_additive", std::nullopt};
    bench::BenchConfig cfg;
    cfg.critiqueBudget = 1;
    bench::BenchReport report;
    report.promptSet = "tuning";
    for (const char* arm : {"A0", "A3"}) {
        bench::Cell cell;
        CHECK(bench::generateArm(arm, prompt, 1, cfg, &cell).ok() && cell.status == "ok");
        CHECK(!cell.engineSwaps.empty());
        for (const auto& s : cell.engineSwaps)
            CHECK(s.track == "bass" && s.asked == "rg_additive_grouping" && !s.played.empty() && s.played != s.asked && s.code == "rhythm.infeasible");
        report.cells.push_back(cell);
    }
    bench::Cell quiet;
    CHECK(bench::generateArm("A0", {"p2", "techno", "techno", std::nullopt}, 1, cfg, &quiet).ok() && quiet.engineSwaps.empty());
    report.cells.push_back(quiet);
    const Json written = bench::reportToJson(report);
    CHECK(written["cells"].asArray()[0].contains("engine_swaps") && written["cells"].asArray()[1].contains("engine_swaps"));
    CHECK(!written["cells"].asArray()[2].contains("engine_swaps") && !hasField(written, "engine_swap_count"));  // cells are pinned
    const auto again = bench::reportFromJson(written);  // a report read again keeps the list
    if (!again.ok()) std::fprintf(stderr, "%s\n", again.error().message.c_str());
    CHECK(again.ok() && again.value().cells[0].engineSwaps == report.cells[0].engineSwaps && again.value().cells[2].engineSwaps.empty());

    for (const char* arm : {"A0", "A3", "P-text"}) {
        labcmd::ArmRequest q;
        q.arm = arm;
        q.prompt = text;
        q.genreHint = "polymetric_additive";
        q.seed = 1;
        q.budget = 1;
        const auto r = labcmd::runArm(q);
        CHECK(r.ok() && r.value().result["engine_swaps"].size() > 0);
        CHECK(r.value().result["engine_swaps"].asArray()[0]["asked"].asString() == "rg_additive_grouping");
        q.prompt = "techno";
        q.genreHint = "techno";
        const auto plain = labcmd::runArm(q);
        CHECK(plain.ok() && !hasField(plain.value().result));
        // Registered experiments read this result: the list alone.
        CHECK(!hasField(r.value().result, "engine_swap_count") && !hasField(plain.value().result, "engine_swap_count"));
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(engine_that_played_check, int argc, char** argv) {
    const std::map<std::string, int (*)()> cases{{"list", list},           {"song_report", songReport},   {"one_section", oneSection}, {"tools_song", toolsSong},
                                                 {"locked_track", lockedTrack},
                                                 {"tools_project", toolsProject}, {"tools_silent", toolsSilent}, {"tools_plain", toolsPlain},
                                                 {"compose_draft", composeDraft}, {"draft_review", draftReview},
                                                 {"search_tool", searchTool},     {"evolution", evolution},      {"benchmark", benchmark}};
    const auto it = cases.find(argc > 1 ? argv[1] : "");
    CHECK(it != cases.end());
    const int rc = it->second();
    if (rc == 0) std::printf("engine_that_played_check %s: OK\n", it->first.c_str());
    return rc;
}
