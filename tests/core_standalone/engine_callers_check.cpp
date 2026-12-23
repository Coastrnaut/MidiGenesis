// MG-4278 Qt-free check: the callers of the compiler that read only its errors now name the engine that played. The commands have their own
// test (cli.engine_swaps_commands), the window too (test_engine_swaps_window), and mgl.engine_callers lists every caller.
// Contract: specs/4278-mg-4278-every-song-command-names-the-engine-that-played/contracts/engine-callers.md. One case per run:
//   texts, song_again, same_list, register_fix, staged_change, draft, draft_without_notes, experiments
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/album_bible_arm.h"
#include "midigenesis/core/json.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/register_fix.h"
#include "midigenesis/orchestration/revision_arms.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;

// bass_walking needs an octave: in C2..G2 tresillo_bass plays, in C2..C4 it plays itself.
std::string plan(const std::string& bassRegister, const std::string& bassEngine) {
    return "MGL 1\nCOMPOSITION \"Narrow\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
           "HARMONY main { [I | vi | IV | V] }\n"
           "TRACK BASS { ENGINE " + bassEngine + "; ROLE bass; REGISTER " + bassRegister + " }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\n";
}
const std::string kNarrow = plan("C2..G2", "bass_walking");
const std::string kWide = plan("C2..C4", "bass_walking");

std::optional<mgl::Project> played(const std::string& text, std::uint64_t seed = 1) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    auto made = mgl::compile(*parsed.document, o);
    if (!made.ok()) return std::nullopt;
    return mgl::Project{*parsed.document, *made.composition};
}
bool isBassSwap(const gen::EngineSwap& s, const std::string& section) {
    const bool first = section == "A";
    return s.track == "BASS" && s.section == section && s.fromBar == (first ? 1 : 5) && s.toBar == (first ? 4 : 8) && s.asked == "bass_walking" &&
           s.played == "tresillo_bass" && s.code == "gen.bad_range";
}
bool bothSections(const std::vector<gen::EngineSwap>& swaps) { return swaps.size() == 2 && isBassSwap(swaps[0], "A") && isBassSwap(swaps[1], "B"); }
gen::ComposeRequest groundBass(const char* form) {  // af_ground_bass needs five bars
    gen::ComposeRequest r;
    r.preset = "rock";
    r.form = form;
    r.seed = 1;
    r.strategyOverride[TrackRole::Bass] = "af_ground_bass";
    return r;
}

// ---------------- the shared texts ----------------
int texts() {
    const gen::EngineSwap one{"BASS", "A", 1, 4, "bass_walking", "tresillo_bass", "gen.bad_range", "an octave is needed, not C2..G2"};
    const gen::EngineSwap silent{"BASS", "B", 5, 8, "bass_walking", "", "gen.bad_range", "one pitch"};
    const std::string a = gen::engineSwapText(one), b = gen::engineSwapText(silent);
    CHECK(gen::engineSwapNotice({}).empty() && gen::engineSwapLines({}).empty());
    CHECK(gen::engineSwapNotice({one}) == a + ".");
    CHECK(gen::engineSwapNotice({one, silent, one}) == a + ". " + b + ". " + a + ".");
    CHECK(gen::engineSwapNotice({one, silent, one, one, one}) == a + ". " + b + ". " + a + ". And 2 more.");
    CHECK(gen::engineSwapNotice({one, one, one, one}, 0) == a + ". " + a + ". " + a + ". " + a + ".");
    CHECK(gen::engineSwapLines({one, silent}) == "engine: " + a + "\nengine: " + b + "\n");
    CHECK(gen::engineSwapLines({one}, "item 'x': ") == "item 'x': " + a + "\n");

    // The list for a receiver of statistics: no reason, because a reason can hold a pitch.
    Json none = Json::object(), names = Json::object();
    gen::addEngineSwapNames(none, {});
    CHECK(none.dump() == R"({"engine_swap_count":0})");
    gen::addEngineSwapNames(names, {one, silent});
    CHECK(names["engine_swap_count"].asInt() == 2 && names["engine_swaps"].size() == 2);
    const Json& first = names["engine_swaps"].asArray()[0];
    CHECK(first["track"].asString() == "BASS" && first["section"].asString() == "A" && first["from_bar"].asInt() == 1 && first["to_bar"].asInt() == 4);
    CHECK(first["asked"].asString() == "bass_walking" && first["played"].asString() == "tresillo_bass" && !first["silent"].asBool(true));
    CHECK(names["engine_swaps"].asArray()[1]["silent"].asBool(false));
    for (const char* key : {"code", "reason", "message"}) CHECK(!first.contains(key));

    // The engines of one track in one line.
    gen::ComposeReport report;
    report.engines["bass"] = "af_ground_bass";
    CHECK(gen::enginesPlayed(report, "bass").empty());  // the asked engine wrote all of it
    gen::ComposeReport::Fallback f;
    f.track = "bass";
    f.section = "B";
    f.detail.requested = "af_ground_bass";
    f.detail.used = "bass_root_fifth";
    report.engines["bass"] = "af_ground_bass, bass_root_fifth";
    report.fallbacks = {f};
    CHECK(gen::enginesPlayed(report, "bass") == "af_ground_bass,bass_root_fifth");
    CHECK(gen::enginesPlayed(report, "lead").empty());
    f.detail.used.clear();
    report.fallbacks.push_back(f);
    CHECK(gen::enginesPlayed(report, "bass") == "af_ground_bass,bass_root_fifth,silent");
    report.fallbacks = {f};
    report.engines["bass"].clear();
    CHECK(gen::enginesPlayed(report, "bass") == "silent");
    return 0;
}

// ---------------- a song of a package made again, a routed song ----------------
int songAgain() {
    for (const bool swapped : {true, false}) {
        const auto request = groundBass(swapped ? "A:8,B:2" : "A:8,B:8");
        Json manifest = Json::object();
        manifest["deterministic"] = true;
        manifest["engines"] = Json::object();
        manifest["request"] = exporter::requestToJson(request);
        const auto r = exporter::reproduce(manifest, "another song");
        CHECK(r.deterministic && !r.identical);  // the swap is told whatever the result of the comparison
        CHECK(r.engineSwaps.size() == (swapped ? 1u : 0u));
        std::vector<gen::EngineSwap> routed{{"old", "", 0, 0, "", "", "", ""}};
        const auto song = ai::composeRouted(request, {}, ai::OfflineAvailability{}, nullptr, &routed);
        CHECK(song.ok() && routed == r.engineSwaps);
        if (swapped)
            CHECK(routed[0].section == "B" && routed[0].fromBar == 9 && routed[0].toBar == 10 && routed[0].asked == "af_ground_bass" &&
                  routed[0].played == "bass_root_fifth");
    }
    return 0;
}

// ---------------- a tool for assistants and the call behind a command give the same list ----------------
int sameList() {
    for (const std::string& text : {kNarrow, kWide}) {
        mgtest::McpWorkspaceFixture f({{"song.mgl", kWide}});
        f.setToolBudget(std::chrono::minutes(5));
        const Json session(f.open("song.mgl").session);
        const auto made = f.call("workspace.create_song", args({{"session_id", session}, {"title", Json("Narrow")}, {"mgl", Json(text)}}));
        CHECK(!made.isError);
        const Json& tool = made.structured;
        auto parsed = mgl::parseText(text);
        CHECK(parsed.ok());
        mgl::CompileOptions o;
        o.seed = 1;
        Json command = Json::object();
        gen::addEngineSwaps(command, mgl::engineSwaps(mgl::compile(*parsed.document, o)));
        CHECK(tool["engine_swap_count"].dump() == command["engine_swap_count"].dump());
        CHECK(tool["engine_swaps"].dump() == command["engine_swaps"].dump());
        CHECK(command["engine_swap_count"].asInt(-1) == (text == kNarrow ? 2 : 0));
    }
    return 0;
}

// ---------------- the staged fix of a register ----------------
int registerFix() {
    for (const bool swapped : {true, false}) {
        // The pad and the piano share a band: the fix moves one of them. The bass is not touched, but the whole song is made again.
        const std::string text = "MGL 1\nCOMPOSITION \"Planted band check\"\nKEY D_MINOR\nTEMPO 96\nMETER 4/4\n"
                                 "SECTION A 8 BARS { TYPE VERSE; HARMONY loop }\nHARMONY loop { Dm | Bb | F | C }\n"
                                 "TRACK LOW { ENGINE bass_walking; ROLE BASS; REGISTER " + std::string(swapped ? "D1..A1" : "D1..A2") + "; PROGRAM 33 }\n"
                                 "TRACK WASH { ENGINE pad_voice_led; ROLE PAD; REGISTER D3..A4; PROGRAM 89 }\n"
                                 "TRACK COMP { ENGINE comp_comping; ROLE PIANO; REGISTER D3..A4; PROGRAM 0 }\n";
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "fix", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        CHECK(ws::compilePlan(person, {text, 1, person.token(), "compile planted plan"}).ok());
        const auto fix = orch::stageRegisterFix(song, "main", ws::Actor::user());
        if (!fix.ok()) std::fprintf(stderr, "%s: %s\n", fix.error().code.c_str(), fix.error().message.c_str());
        CHECK(fix.ok());
        const std::string shown = fix.value().text(), end = "the current version is unchanged";
        const auto at = shown.find(end);
        CHECK(at != std::string::npos);
        if (swapped) {
            CHECK(fix.value().engineSwaps.size() == 1 && fix.value().engineSwaps[0].track == "LOW");
            CHECK(shown.substr(at + end.size()) == ". " + gen::engineSwapNotice(fix.value().engineSwaps));
        } else {
            CHECK(fix.value().engineSwaps.empty() && at + end.size() == shown.size());  // the text of before
        }
    }
    return 0;
}

// ---------------- a staged change and a model's draft ----------------
// The start has a bass that can play in both registers; the change asks for bass_walking.
std::unique_ptr<orch::CompositionState> start(const std::string& bassRegister, int moved = 0) {
    auto song = played(plan(bassRegister, "bass_root_fifth"));
    if (!song) return nullptr;
    for (auto& t : song->score.tracks)
        if (moved != 0 && !t.notes.empty()) t.notes.front().pitch += moved;  // another song with the same statistics of the plan
    return std::move(orch::CompositionState::create(std::move(*song)).state);
}
const std::string kWalkInB = R"({"ops":[{"op":"adjust_track","track":"BASS","engine":"bass_walking"},)"
                             R"({"op":"regenerate_phrase","track":"BASS","section":"B","seed":5}]})";
struct DraftCase {
    const char* bassRegister;
    const char* kind;
    std::string text;
    int swaps;
};
std::vector<DraftCase> draftCases() {
    return {{"C2..G2", "transaction", kWalkInB, 1}, {"C2..C4", "transaction", kWalkInB, 0}, {"C2..G2", "plan", kNarrow, 2}, {"C2..C4", "plan", kWide, 0}};
}

int stagedChange() {
    for (const auto& c : draftCases()) {
        const auto state = start(c.bassRegister);
        CHECK(state);
        const auto request = orch::parseDraftChange(*state->current(), "bass_specialist", c.kind, c.text);
        CHECK(request.ok());
        const auto staged = state->stage(request.value());
        if (!staged.ok()) std::fprintf(stderr, "%s: %s\n", staged.error.code.c_str(), staged.error.message.c_str());
        CHECK(staged.ok());
        const auto& preview = staged.pending->preview;
        CHECK(static_cast<int>(preview.engineSwaps.size()) == c.swaps);
        CHECK(preview.summary.find("could not write it") == std::string::npos);  // the summary goes into the history: unchanged
        if (c.swaps == 2) CHECK(bothSections(preview.engineSwaps));
        if (c.swaps == 1) CHECK(isBassSwap(preview.engineSwaps[0], "B"));
    }
    return 0;
}

struct Answers {
    Json check, proposal;
};
std::optional<Answers> ask(const DraftCase& c, orch::ContentScope scope, int moved = 0) {
    const auto state = start(c.bassRegister, moved);
    if (!state) return std::nullopt;
    orch::SongToolTarget target;
    target.snapshot = state->current();
    target.role = "bass_specialist";
    target.scope = scope;
    target.propose = [](const orch::ProposedChange&) {
        Json receipt = Json::object();
        receipt["proposal"] = "s1";
        return Result<Json>(receipt);
    };
    const auto check = orch::runSongTool("song.check_draft", args({{"kind", Json(c.kind)}, {"draft", Json(c.text)}, {"family", Json("")}}), target);
    const auto proposal = orch::runSongTool("song.propose_change", args({{"kind", Json(c.kind)}, {"change", Json(c.text)}, {"reason", Json("a walking bass")}}), target);
    const auto a = Json::parse(check.content), b = Json::parse(proposal.content);
    if (!check.ok || !proposal.ok || !a.ok() || !b.ok() || !a.value()["accepted"].asBool()) {
        std::fprintf(stderr, "%s\n%s\n", check.content.c_str(), proposal.content.c_str());
        return std::nullopt;
    }
    return Answers{a.value(), b.value()};
}

int draft() {
    for (const auto& c : draftCases()) {
        const auto got = ask(c, orch::ContentScope::LiteralNotes);
        CHECK(got);
        CHECK(got->proposal["proposal"].asString() == "s1");
        for (const Json* answer : {&got->check, &got->proposal}) {
            CHECK((*answer)["engine_swap_count"].asInt(-1) == c.swaps);
            const auto swaps = gen::engineSwapsFromJson((*answer)["engine_swaps"]);
            CHECK(static_cast<int>(swaps.size()) == c.swaps && answer->contains("engine_swaps") == (c.swaps > 0));
            if (c.swaps == 2) CHECK(bothSections(swaps));
            if (c.swaps == 1) CHECK(isBassSwap(swaps[0], "B"));
        }
    }
    // A refused draft made no notes: it says nothing about engines.
    const auto state = start("C2..C4");
    CHECK(state);
    orch::SongToolTarget target;
    target.snapshot = state->current();
    target.role = "bass_specialist";
    const auto refused = orch::runSongTool("song.check_draft", args({{"kind", Json("plan")}, {"draft", Json("not a plan")}, {"family", Json("")}}), target);
    CHECK(refused.content.find("\"accepted\":false") != std::string::npos && refused.content.find("engine_swap") == std::string::npos);
    return 0;
}

int draftWithoutNotes() {
    for (const auto& c : draftCases()) {
        const auto got = ask(c, orch::ContentScope::StatisticsOnly), other = ask(c, orch::ContentScope::StatisticsOnly, 1);
        CHECK(got && other);
        // Two songs that differ only in their notes get the same answer.
        CHECK(got->check.dump() == other->check.dump() && got->proposal.dump() == other->proposal.dump());
        for (const Json* answer : {&got->check, &got->proposal}) {
            CHECK((*answer)["engine_swap_count"].asInt(-1) == c.swaps && static_cast<int>((*answer)["engine_swaps"].size()) == c.swaps);
            if (c.swaps == 0) continue;
            for (const Json& s : (*answer)["engine_swaps"].asArray()) {
                CHECK(s["asked"].asString() == "bass_walking" && s["played"].asString() == "tresillo_bass");
                for (const char* key : {"code", "reason", "message"}) CHECK(!s.contains(key));
            }
        }
    }
    return 0;
}

// ---------------- experiments: the list, never the number, and nothing without a swap ----------------
class SilentMock final : public ai::ModelProvider {  // an empty answer: the arm uses the plan of the brief
public:
    std::string name() const override { return "silent-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    void resetCancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

int experiments() {
    // Revision arms: each round names the swaps of the part it wrote, not those of the others.
    for (const orch::RevisionArm arm : {orch::RevisionArm::LocatedRepair, orch::RevisionArm::Resample})
        for (const char* part : {"BASS", "LEAD"})
            for (const std::string& text : {kNarrow, kWide}) {
                const auto song = played(text);
                CHECK(song);
                orch::LocatedConstraint where;
                where.track = part;
                where.fromBar = 5;
                where.toBar = 8;
                where.kind = "max_pitch";
                orch::ArmOptions o;
                o.rounds = 2;
                const auto r = orch::runArm(arm, "planted", *song, where, o);
                if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
                CHECK(r.ok() && r.value().rounds.size() == 2);
                const bool swapped = text == kNarrow && std::string(part) == "BASS";
                const Json record = r.value().json();
                CHECK(record.dump().find("engine_swap_count") == std::string::npos);
                for (const Json& round : record["rounds"].asArray()) {
                    CHECK(round.contains("engine_swaps") == swapped);
                    if (!swapped) continue;
                    const auto swaps = gen::engineSwapsFromJson(round["engine_swaps"]);
                    if (arm == orch::RevisionArm::Resample) CHECK(bothSections(swaps));  // the whole part is written again
                    else CHECK(swaps.size() == 1 && isBassSwap(swaps[0], "B"));
                }
            }

    // The album arm: each song has its own list.
    album::BibleArmOptions brief;
    brief.songs = {{"narrow", kNarrow}, {"wide", kWide}};
    SilentMock mock;
    const auto album = album::realiseBibleArm(brief, mock);
    CHECK(album.ok() && album.value().songs.size() == 2);
    const Json songs = album.value().toJson()["songs"];
    CHECK(bothSections(gen::engineSwapsFromJson(songs.asArray()[0]["engine_swaps"])));
    CHECK(!songs.asArray()[1].contains("engine_swaps") && songs.dump().find("engine_swap_count") == std::string::npos);

    // Rounds of the critique loop.
    orch::IterationResult loop;
    loop.rounds.resize(2);
    loop.rounds[0].engineSwaps = album.value().songs[0].engineSwaps;
    const Json rounds = orch::iterationResultToJson(loop)["rounds"];
    CHECK(rounds.asArray()[0]["engine_swaps"].size() == 2 && !rounds.asArray()[1].contains("engine_swaps"));
    CHECK(rounds.dump().find("engine_swap_count") == std::string::npos);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(engine_callers_check, int argc, char** argv) {
    const std::map<std::string, int (*)()> cases{{"texts", texts}, {"song_again", songAgain}, {"same_list", sameList}, {"register_fix", registerFix},
                                                 {"staged_change", stagedChange}, {"draft", draft}, {"draft_without_notes", draftWithoutNotes},
                                                 {"experiments", experiments}};
    const auto it = cases.find(argc > 1 ? argv[1] : "");
    CHECK(it != cases.end());
    const int rc = it->second();
    if (rc == 0) std::printf("engine_callers_check %s: OK\n", it->first.c_str());
    return rc;
}
