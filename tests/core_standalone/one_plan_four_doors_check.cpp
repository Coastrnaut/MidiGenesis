// MG-4889: one plan is the same music through `midigenesis mgl compile`, `midigenesis_ws import`, workspace.create_song and
// workspace.open_project (AC-1), and opening a plan file names every pad or bass line that was repaired (AC-2).
// The first case starts the two real programs. Planted failure: open_project compiles without the pad and bass guard.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "mcp_workspace_fixture.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;
using mgtest::McpWorkspaceFixture;
namespace fs = std::filesystem;

// Two sections over one chord. clave_son keeps the bass on one pitch, bass_walking does not.
std::string plan(const std::string& engine) {
    return "MGL 1\nCOMPOSITION \"Doors\"\nTEMPO 120\nMETER 4/4\nKEY D_MINOR\nSECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { Dm }\nTRACK Bass { ENGINE " +
           engine + "; ROLE bass; FOLLOW HARMONY }\n";
}

std::string noteHash(const Composition& c) {
    std::string all;
    for (const auto& t : c.tracks) {
        all += t.name + "\n";
        for (const auto& n : t.notes)
            all += std::to_string(n.start) + " " + std::to_string(n.duration) + " " + std::to_string(n.pitch) + " " + std::to_string(n.velocity) + "\n";
    }
    return sha256Hex(all);
}

bool stuck(const Composition& c) {
    for (const auto& t : c.tracks)
        if (!gen::padBassFindings(t.notes, c.timeMap, 0, c.totalBars()).empty()) return true;
    return false;
}

std::string quoted(const fs::path& p) { return "\"" + p.string() + "\""; }
bool runs(std::string command, const fs::path& log) {
    command += " > " + quoted(log) + " 2>&1";
#ifdef _WIN32
    command = "\"" + command + "\"";  // cmd.exe removes the outer pair
#endif
    if (std::system(command.c_str()) == 0) return true;
    std::fprintf(stderr, "failed: %s\n", command.c_str());
    return false;
}

const Composition& opened(McpWorkspaceFixture& f, const McpWorkspaceFixture::Opened& o) {
    return f.ws()->session(o.session)->open.at(o.project).project.score;
}

int fourDoors(const std::string& midigenesis, const std::string& midigenesisWs) {
    for (const std::string engine : {"clave_son", "bass_walking"}) {
        McpWorkspaceFixture f({{"doors.mgl", plan(engine)}});
        const fs::path file = f.base() / "root" / "doors.mgl", out = f.base() / "out";
        fs::create_directories(out);

        CHECK(runs("\"" + midigenesis + "\" mgl compile " + quoted(file) + " --out " + quoted(out / "a.mid") + " --project " + quoted(out / "a.mgproj"), out / "a.log"));
        const auto compiled = loadProject((out / "a.mgproj").string());
        CHECK(compiled.ok());

        CHECK(runs("\"" + midigenesisWs + "\" import " + quoted(file) + " --into " + quoted(out / "song"), out / "b.log"));
        CHECK(runs("\"" + midigenesisWs + "\" export " + quoted(out / "song") + " --out " + quoted(out / "b.mgproj") + " --format mgproj", out / "c.log"));
        const auto imported = loadProject((out / "b.mgproj").string());
        CHECK(imported.ok());

        const auto o = f.open("doors.mgl");
        const auto made = f.call("workspace.create_song", args({{"session_id", Json(o.session)}, {"title", Json("Doors")}, {"mgl", Json(plan(engine))}}));
        CHECK(!made.isError);
        const auto created = f.ws()->openSong(o.session, made.structured["song_id"].asString());
        CHECK(created.ok());

        const std::string hash = noteHash(compiled.value());
        CHECK(!compiled->tracks.empty() && !compiled->tracks[0].notes.empty());
        CHECK(!stuck(compiled.value()));
        CHECK(noteHash(imported.value()) == hash);
        CHECK(noteHash(created->score) == hash);
        CHECK(noteHash(opened(f, o)) == hash);
    }
    return 0;
}

int repairsNamed() {
    McpWorkspaceFixture f({{"stuck.mgl", plan("clave_son")}, {"sound.mgl", plan("bass_walking")}});
    const auto o = f.open("stuck.mgl");
    CHECK(!stuck(opened(f, o)));
    // The first answer and the answer of a second opening name both sections.
    const auto a = f.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}));
    CHECK(!a.isError && a.structured["pad_bass_repairs"].isArray());
    const auto& repairs = a.structured["pad_bass_repairs"].asArray();
    CHECK(repairs.size() == 2);
    CHECK(repairs[0]["track"].asString() == "Bass" && repairs[0]["section"].asString() == "A" && repairs[0]["start_bar"].asInt() == 1);
    CHECK(repairs[1]["track"].asString() == "Bass" && repairs[1]["section"].asString() == "B" && repairs[1]["start_bar"].asInt() == 9);
    for (const auto& r : repairs) CHECK(r["bars"].asInt() == 8 && r["engine"].asString() == "clave_son" && !r["reasons"].asArray().empty());

    // A draft regenerated from the project keeps the guard.
    const auto draft = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                                       {"track", Json("Bass")}, {"strategy", Json("clave_son")}, {"section", Json("A")}, {"seed", Json(5)}}));
    if (draft.isError) std::fprintf(stderr, "generator.apply: %s\n", draft.text.c_str());
    CHECK(!draft.isError);
    CHECK(!stuck(f.ws()->session(o.session)->candidates.at(draft.structured["candidate_id"].asString()).project.score));

    // A plan without a stuck line: no new field, and the revision that a compile without the guard gives.
    const auto s = f.open("sound.mgl");
    const auto b = f.call("workspace.open_project", args({{"session_id", Json(s.session)}, {"project_id", Json(s.project)}}));
    CHECK(!b.isError && !b.structured.contains("pad_bass_repairs"));
    const auto parsed = mgl::parseText(plan("bass_walking"));
    CHECK(parsed.ok());
    const auto before = mgl::compile(*parsed.document);
    CHECK(before.ok());
    CHECK(s.revision == mgl::revisionOf(mgl::Project{*parsed.document, *before.composition}));
    CHECK(noteHash(opened(f, s)) == noteHash(*before.composition));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(one_plan_four_doors_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01_four_doors" && argc > 3) rc = fourDoors(argv[2], argv[3]);
    else if (which == "ac02_repairs_named") rc = repairsNamed();
    if (rc == 0) std::printf("one_plan_four_doors_check %s: OK\n", which.c_str());
    return rc;
}
