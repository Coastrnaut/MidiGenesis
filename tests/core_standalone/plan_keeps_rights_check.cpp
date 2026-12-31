// MG-4351: a plan that is applied to a song keeps what the song says about rights: the licence declarations, the copyright line and
// the AI mark of an imported file. Contract: specs/4351-mg-4351-compile-keeps-the-songs-rights/quickstart.md. Offline, nothing is sent.
//   declarations   every way a plan becomes a version, with and without a locked track (the agents' run: without)
//   line_and_mark  a MIDI file with both, imported; every way, also with another tempo
//   export WORK    the package before and after
//   attach_step    ws::attachPlan alone
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../r6/autonomy/loop/auto_loop_common.h"
#include "mcp_workspace_fixture.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;
using Entries = std::map<std::string, std::string>;

const char* kEntryNames[] = {"reference_licences", "licence", "ai_provenance"};

std::string plan(const std::string& tempo, const std::string& bass) {
    return "MGL 1\nCOMPOSITION \"Rights\"\nKEY A_MINOR\nTEMPO " + tempo + "\nMETER 4/4\nSECTION VERSE 4 BARS\nHARMONY main { Am | F | C | G }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\nTRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER " + bass + " }\n";
}
const std::string kFirst = plan("110", "A1..A3"), kSecond = plan("110", "E1..E3"), kOtherTempo = plan("84", "E1..E3");

Entries entriesOf(const Composition& c) {
    Entries e;
    for (const char* name : kEntryNames)
        if (const auto it = c.metadata.find(name); it != c.metadata.end()) e[name] = it->second;
    return e;
}

std::string declarations() {
    return licenceDeclarationsJson({{"Folk melody 'The Old Road'", "Public domain (traditional)", "Song author", "https://example.org/old-road", "2026-12-18"},
                                    {"Drum loop pack 7", "CC BY 4.0", "Song author", "http://example.net/loops/7", "2024-02-29"}})
        .dump();
}

std::optional<Composition> made(const std::string& text) {
    auto r = orch::wb::loadPlan(text, 1);
    return r.composition;
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;

    explicit Song(const Composition& score) {
        auto s = ws::WorkspaceService::create(store, "rights");
        if (!s.ok()) return;
        svc.emplace(std::move(s).take());
        auto b = ws::DocumentBridge::attach(*svc);
        if (!b.ok() || !b.value().edit(score, "the song").ok()) return;
        person.emplace(std::move(b).take());
    }
};

// ---- the ways ----
using Way = std::function<std::optional<Composition>(const Composition&, const std::string&)>;

std::optional<Composition> applied(const Composition& song, const std::string& text) {  // MGL editor, Load MGL plan, studio plan apply
    Song s(song);
    if (!s.person) return std::nullopt;
    ws::CompileRequest req;
    req.source = text;
    req.baseToken = s.person->token();
    auto r = ws::compilePlan(*s.person, req);
    if (!r.ok()) {
        std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        return std::nullopt;
    }
    return s.person->score();
}

std::optional<Composition> withoutFolder(const Composition& song, const std::string& text) {  // Load MGL plan in a song without a folder
    auto r = orch::wb::loadPlan(text, 1, &song);
    return r.composition;
}

std::optional<Composition> inTheSession(const Composition& song, const std::string& text) {  // "Compose with AI"
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return std::nullopt;
    auto r = orch::compileOverSong(*parsed.document, {}, song);
    return r.made.composition;
}

std::optional<Composition> acceptedProposal(const Composition& song, const std::string& text) {
    auto before = mgl::parseText(kFirst), after = mgl::parseText(text);
    if (!before.ok() || !after.ok()) return std::nullopt;
    auto created = orch::CompositionState::create(mgl::Project{*before.document, song});
    if (!created.ok()) return std::nullopt;
    auto request = orch::requestOn(*created.state->current(), "lead_composer", orch::ChangeKind::PlanRevision);
    request.plan = *after.document;
    const auto staged = created.state->stage(request);
    if (!staged.ok()) return std::nullopt;
    const auto kept = created.state->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    if (!kept.ok()) return std::nullopt;
    return kept.snapshot->project.score;
}

std::optional<Composition> mcpCandidate(const Composition& song, const std::string& text) {
    Song s(song);
    if (!s.svc) return std::nullopt;
    mgtest::McpWorkspaceFixture f({{"rights.mgl", kFirst}});
    mcp::ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + std::chrono::minutes(5);
    ctx.songWorkspace = &*s.svc;
    const auto r = f.registry().call("mgl.compile_candidate", mgtest::args({{"source", Json(text)}, {"base_revision", Json(s.person->token())}}), ctx);
    if (!r || r->isError) return std::nullopt;
    const auto id = ws::RevisionId::parse(r->structured["candidate_revision"].asString());
    if (!id.ok()) return std::nullopt;
    const auto env = ws::loadStoredCandidate(*s.svc, id.value(), r->structured["candidate_hash"].asString());
    if (!env.ok()) return std::nullopt;
    return env.value().score;
}

const std::vector<std::pair<const char*, Way>>& ways() {
    static const std::vector<std::pair<const char*, Way>> all{{"applied in a song folder", applied},
                                                              {"loaded in a song without a folder", withoutFolder},
                                                              {"the composer's session", inTheSession},
                                                              {"an accepted proposal", acceptedProposal},
                                                              {"a candidate by MCP", mcpCandidate}};
    return all;
}

int everyWay(const Composition& song, const std::string& text, const Entries& want, const char* what) {
    int wrong = 0;
    for (const auto& [name, way] : ways()) {
        const auto after = way(song, text);
        if (!after || entriesOf(*after) != want) {
            std::fprintf(stderr, "%s, %s: %s\n", what, name, after ? "the entries differ" : "no version was made");
            ++wrong;
        } else if (after->tracks == song.tracks) {
            std::fprintf(stderr, "%s, %s: the plan changed no note, so this shows nothing\n", what, name);
            ++wrong;
        }
    }
    return wrong;
}

// The agents' run: its first draft is the plan's song; a later one repairs bars in place, or makes the whole song again.
int agentsRun(const std::string& root, const Entries& want) {
    const auto cases = autoloop::locatedCases(root, 1);
    CHECK(!cases.empty());
    for (const orch::LoopArm arm : {orch::LoopArm::LocatedRepair, orch::LoopArm::Resample}) {
        autoloop::World w;
        CHECK(w.ok);
        auto draft = ws::DocumentBridge::attach(*w.song, "draft-auto");
        CHECK(draft.ok());
        Composition start = w.draftScore();
        for (const auto& [name, text] : want) start.metadata[name] = text;
        if (!want.empty()) CHECK(draft.value().edit(start, "what the song says about rights").ok());
        auto o = autoloop::frozenOptions(cases.front());
        o.arm = arm;
        const auto run = w.loop->run(w.session, o);
        CHECK(run.ok() && run.value().staged.size() > 1);  // the first draft and at least one more
        CHECK(entriesOf(w.draftScore()) == want);
        CHECK(run.value().stateCheck && run.value().stateCheck->status == "ok");  // what the run chose is what is stored
    }
    return 0;
}

int declarationsStay(const std::string& root) {
    auto song = made(kFirst);
    CHECK(song && song->tracks.size() == 2);
    CHECK(everyWay(*song, kSecond, {}, "a song without entries") == 0);  // and no empty entry is written
    song->metadata["reference_licences"] = declarations();
    const Entries want{{"reference_licences", declarations()}};
    CHECK(licenceDeclarationsOf(*song).value().size() == 2);
    CHECK(everyWay(*song, kSecond, want, "two declarations") == 0);
    CHECK(everyWay(*song, kOtherTempo, want, "two declarations, another tempo") == 0);
    Composition locked = *song;
    locked.tracks[0].locked = true;
    CHECK(everyWay(locked, kSecond, want, "two declarations, a locked track") == 0);
    // A list from a later version can't be read here; it stays as it is.
    song->metadata["reference_licences"] = R"([{"from":"later"}])";
    CHECK(everyWay(*song, kSecond, {{"reference_licences", R"([{"from":"later"}])"}}, "a list that can't be read") == 0);
    if (agentsRun(root, {})) return 1;
    return agentsRun(root, want);
}

// A MIDI file with a copyright line and an AI mark, as its import leaves it.
std::optional<Composition> imported(Entries& says) {
    const auto song = made(kFirst);
    if (!song) return std::nullopt;
    exporter::AiProvenanceMark mark;
    mark.models = {"test-model"};
    mark.roles = {"lead_composer"};
    mark.appVersion = "0.0.0";
    mark.revisionToken = "r1";
    auto file = midi::compositionToSmf(*song);
    exporter::addToSmf(mark, file);
    exporter::addLicenceToSmf("(c) 2026 Somebody, all rights reserved", file);
    const auto read = midi::readSmf(midi::writeSmf(file));
    if (!read.ok()) return std::nullopt;
    midi::ImportReport report;
    auto back = midi::smfToComposition(read.value(), report);
    if (!back.ok()) return std::nullopt;
    says = {{"licence", "(c) 2026 Somebody, all rights reserved"}, {"ai_provenance", mark.text()}};
    return back.value();
}

int lineAndMark() {
    Entries want;
    auto song = imported(want);
    CHECK(song && entriesOf(*song) == want);
    CHECK(everyWay(*song, kSecond, want, "an imported file") == 0);
    CHECK(everyWay(*song, kOtherTempo, want, "an imported file, another tempo") == 0);
    song->metadata["reference_licences"] = declarations();
    want["reference_licences"] = declarations();
    CHECK(everyWay(*song, kSecond, want, "an imported file with declarations") == 0);
    return 0;
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

int exportAfterwards(const fs::path& work) {
    Entries want;
    auto song = imported(want);
    CHECK(song);
    song->metadata["reference_licences"] = want["reference_licences"] = declarations();
    const auto after = applied(*song, kSecond);
    CHECK(after);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    exporter::BundleOptions options;
    options.renderAudio = false;
    options.includeVariations = false;
    options.includeMusicXml = false;
    std::vector<std::string> lists;
    for (const Composition* c : std::vector<const Composition*>{&*song, &*after}) {
        const auto made = exporter::exportBundle(*c, nullptr, work.string(), c == &*song ? "before" : "after", options);
        CHECK(made.ok());
        const fs::path folder = made->directory;
        const auto manifest = Json::parse(slurp(folder / "manifest.json"));
        const auto data = Json::parse(slurp(folder / "composition.json"));
        CHECK(manifest.ok() && data.ok());
        lists.push_back(manifest.value()["referenceLicences"].dump());
        const auto score = compositionFromJson(data.value());
        CHECK(score.ok() && entriesOf(score.value()) == want);
    }
    CHECK(lists[0] == declarations() && lists[1] == lists[0]);
    return 0;
}

int attachStep() {
    const auto first = made(kFirst), second = made(kSecond);
    const auto document = mgl::parseText(kSecond);
    CHECK(first && second && document.ok());
    const auto base = ws::envelopeFromScore(*first);
    CHECK(base.ok());
    const auto plain = ws::attachPlan(base.value(), mgl::Project{*document.document, *second});
    CHECK(plain.ok() && toJson(plain.value().score).dump() == toJson(*second).dump());  // nothing to keep: byte for byte the compiled song
    ws::RevisionEnvelope declared = base.value();
    const Entries want{{"reference_licences", declarations()}, {"licence", "(c) Somebody"}, {"ai_provenance", "MidiGenesis AI provenance: test"}};
    for (const auto& [name, text] : want) declared.score.metadata[name] = text;
    Composition own = *second;
    own.metadata["licence"] = "from a plan";  // the song's own entry wins
    const auto kept = ws::attachPlan(declared, mgl::Project{*document.document, own});
    CHECK(kept.ok() && entriesOf(kept.value().score) == want);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(plan_keeps_rights_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::string arg = argc > 2 ? argv[2] : "";
    int rc = 2;
    if (mode == "declarations" && !arg.empty()) rc = declarationsStay(arg);
    if (mode == "line_and_mark") rc = lineAndMark();
    if (mode == "export" && !arg.empty()) rc = exportAfterwards(arg);
    if (mode == "attach_step") rc = attachStep();
    if (rc == 2) std::fprintf(stderr, "usage: plan_keeps_rights_check declarations ROOT | line_and_mark | export WORK | attach_step\n");
    if (rc == 0) std::printf("plan_keeps_rights_check %s: OK\n", mode.c_str());
    return rc;
}
