// MG-4841: the plan a song came from can be applied again whatever is locked in it, and a refused lock change names the lock.
//   rule               song folders in memory, the names in the refusals, and the fault of R284 planted: a compile that loses the lock
//   commands EXE DIR   midigenesis_ws import and studio plan apply on synthetic songs in a folder of their own
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "subprocess.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int g_failed = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failed;
    std::printf("FAIL %s\n", what.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

const std::string kPlan =
    "MGL 1\nCOMPOSITION \"Locked bars\"\nPPQ 480\nTEMPO 100\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main; REGISTER C2..C3 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE pad; FOLLOW HARMONY main; REGISTER C4..C5 }\n";

struct Lock {
    const char* name;
    std::function<void(Composition&)> set;
    const char* named;  // in the refusal when a step drops it
};
std::function<void(Composition&)> bars(const char* aspect) {
    return [=](Composition& c) {
        RegionLock l;
        l.id = "rl1";
        l.start = 1920;
        l.end = 3840;
        l.aspect = aspect;
        if (std::string(aspect) != "all") l.kinds = kRegionNotes;  // time and edit locks protect notes only (region.bad_aspect)
        l.reason = "approved riff";
        l.tracks = {c.tracks[0].id};
        (void)setRegionLocks(c, {l});
    };
}
std::vector<Lock> locks() {
    return {{"track", [](Composition& c) { c.tracks[0].locked = true; }, "track:BASS"},
            {"note", [](Composition& c) { c.tracks[0].notes[1].locked = true; }, "note:"},
            {"chord", [](Composition& c) { c.chords[1].locked = true; }, "chord:1"},
            {"section", [](Composition& c) { c.sections[0].locked = true; }, "section:A"},
            {"bars", bars("all"), "approved riff"},
            {"bars, edit only", bars("edit"), "approved riff"},
            {"bars, time only", bars("time"), "approved riff"}};
}
std::string lockText(const Composition& c) {
    std::string out;
    for (const auto& k : ws::lockDelta(c, c).before) out += k + "\n";
    return out;
}
// The same plan and seed: every bass note sounds as before. A compile gives new numbers to the notes that no lock holds (MG-3558), so only a
// locked note, or a note of the locked track, must also keep its number.
bool sameLockedNotes(const Composition& a, const Composition& b) {
    if (a.tracks.empty() || b.tracks.empty() || a.tracks[0].notes.size() != b.tracks[0].notes.size() || a.tracks[0].notes.empty()) return false;
    for (std::size_t i = 0; i < a.tracks[0].notes.size(); ++i) {
        const Note& was = a.tracks[0].notes[i];
        Note now = b.tracks[0].notes[i];
        if (!was.locked && !a.tracks[0].locked) now.id = was.id;
        if (!(now == was)) return false;
    }
    return true;
}
template <class R> std::string answer(const R& r) { return r.ok() ? "ok" : r.error().code + " " + r.error().message; }
bool acceptedOrNothingToDo(const std::string& said) { return said == "ok" || has(said, "ws.service.noop") || has(said, "ws.bridge.noop"); }

int rule() {
    for (const auto& k : locks()) {
        const std::string name = k.name;
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "same plan").take();
        auto song = ws::DocumentBridge::attach(svc).take();
        const auto first = ws::compilePlan(song, {kPlan, 7, song.token(), "plan"});
        check(first.ok(), name + ": the plan is stored: " + answer(first));
        if (!first.ok()) continue;
        Composition c = song.score();
        k.set(c);
        const auto locked = song.edit(c, "lock");
        check(locked.ok(), name + ": the lock is stored: " + answer(locked));
        const Composition before = song.score();
        check(!lockText(before).empty(), name + ": the song has a lock");
        const auto again = ws::compilePlan(song, {kPlan, 7, song.token(), "same plan"});
        check(acceptedOrNothingToDo(answer(again)), name + ": the same plan is accepted: " + answer(again));
        check(lockText(song.score()) == lockText(before) && sameLockedNotes(before, song.score()), name + ": locks and notes stay");

        // Planted, the fault of R284: compiled without the song under it, so the lock is gone. The refusal names the lock.
        const auto parsed = mgl::parseText(kPlan);
        mgl::CompileOptions o;
        o.seed = 7;
        const auto lost = mgl::compile(*parsed.document, o);
        check(lost.ok(), name + ": the plan compiles");
        if (!lost.ok()) continue;
        auto env = ws::compiledEnvelope(song.head().envelope, *parsed.document, *lost.composition);
        check(env.ok(), name + ": the version without the lock is built");
        if (!env.ok()) continue;
        const std::string said = answer(song.commitCompiled(std::move(env).take(), song.token(), "lost lock", std::nullopt));
        check(has(said, "ws.service.locked lock changes need kind lock_change; this change clears ") && has(said, k.named), name + ": planted: refused and named: " + said);
    }

    // Two tracks and two sections of one name: a lock that moves from one to the other is named by place.
    Composition c;
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        t.notes.push_back({c.allocateId(), 0, 480, 60 + i, 90});
        c.tracks.push_back(t);
        c.sections.push_back({"Chorus", "custom", i * 4, 4, 0.5, 0.5, false});
    }
    const auto step = [](const Composition& from, const Composition& to) {
        return answer(ws::checkLockRule(from, to, ws::lockDelta(from, to), ws::LockStep::Edit, ws::ListeningAids::Strict));
    };
    Composition one = c, two = c;
    one.tracks[0].locked = two.tracks[1].locked = true;
    std::string said = step(one, two);
    const std::string id1 = std::to_string(c.tracks[0].id), id2 = std::to_string(c.tracks[1].id);
    check(has(said, "clears track 'Lead' (id " + id1 + ") and sets track 'Lead' (id " + id2 + ")"),
          "a lock moved between two tracks of one name is named: " + said);
    said = step(c, one);
    check(has(said, "this change sets track 'Lead' (id " + id1 + ")"), "a lock set on one of two tracks of one name is named: " + said);
    said = step(two, c);
    check(has(said, "this change clears track 'Lead' (id " + id2 + ")"), "a lock taken off one of two tracks of one name is named: " + said);
    one = two = c;
    one.sections[0].locked = two.sections[1].locked = true;
    said = step(one, two);
    check(has(said, "clears section 'Chorus' at bar 1 and sets section 'Chorus' at bar 5"),
          "a lock moved between two sections of one name is named: " + said);
    said = step(two, c);
    check(has(said, "this change clears section 'Chorus' at bar 5"), "a lock taken off one of two sections of one name is named: " + said);
    return 0;
}

int commands(const std::string& exe, const std::string& work) {
    const fs::path dir = pathFromUtf8(work);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const auto file = [&](const std::string& name) { return pathToUtf8(dir / pathFromUtf8(name)); };
    const auto run = [&](std::vector<std::string> args) {
        mgh::RunSpec s;
        s.program = exe;
        s.args = std::move(args);
        return mgh::run(s);
    };
    check(writeTextAtomic(file("plan.mgl"), kPlan).ok(), "the plan is written");
    mgl::CompileOptions o;
    o.seed = 7;
    const auto made = mgl::compile(*mgl::parseText(kPlan).document, o);
    check(made.ok(), "the plan compiles");
    if (!made.ok()) return 1;
    int number = 0;
    for (const auto& k : locks()) {
        const std::string name = k.name, folder = file("song" + std::to_string(++number)), project = folder + ".mgproj", after = folder + "-after.mgproj";
        Composition c = *made.composition;
        k.set(c);
        check(saveProject(project, c).ok(), name + ": the song is written");
        const auto imported = run({"import", project, "--into", folder, "--json"});
        check(imported.exitCode == 0, name + ": import: " + imported.out + imported.err);
        const auto info = run({"studio", "info", "--project", folder, "--branch", "main", "--json"});
        const auto j = Json::parse(info.out.substr(std::min(info.out.find('{'), info.out.size())));
        check(j.ok(), name + ": info: " + info.out + info.err);
        if (!j.ok()) continue;
        const Json head = j.value()["result"]["head"];
        const std::string token = head["revision"].asString();  // --base-revision names the head revision id (studio compare-and-run)
        const auto applied = run({"studio", "plan", "apply", "--project", folder, "--mgl", file("plan.mgl"), "--seed", "7", "--replace", "--base-revision", token, "--json"});
        check(applied.exitCode == 0 || has(applied.out + applied.err, "ws.service.noop"), name + ": plan apply: exit " + std::to_string(applied.exitCode) + " " + applied.out + applied.err);
        const auto exported = run({"export", folder, "--branch", "main", "--format", "mgproj", "--out", after, "--overwrite", "--json"});
        check(exported.exitCode == 0, name + ": export: " + exported.out + exported.err);
        const auto now = loadProject(after);
        check(now.ok() && lockText(now.value()) == lockText(c) && sameLockedNotes(c, now.value()), name + ": the locks and the notes are as before");
    }
    fs::remove_all(dir, ec);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4841_same_plan_check, int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    if (what == "rule") (void)rule();
    else if (what == "commands" && argc > 3) (void)commands(argv[2], argv[3]);
    else {
        std::fprintf(stderr, "usage: mg4841_same_plan_check rule | commands EXE DIR\n");
        return 2;
    }
    if (g_failed) return 1;
    std::printf("mg4841_same_plan_check %s: OK\n", what.c_str());
    return 0;
}
