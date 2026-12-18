// MG-3562: a compile over a base song names every controller of an unlocked track that it leaves out.
// Contract: specs/3562-mg-3562-compile-base-keeps-controllers/contracts/compile-base-controllers.md.
//   function       the compile on a planted song: names, counts and bars per track; an event the plan writes again is kept; a locked
//                  track, a song without controllers and a compile without a base give no warning; the compiled song is unchanged.
//   commands EXE   `mgl compile --base` prints the warning and writes the same MIDI bytes as over the song without controllers.
// Usage: mg_core_tests compile_base_controllers_check function
//        mg_core_tests compile_base_controllers_check commands EXE WORK_DIR
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "mg_test_main.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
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

constexpr Tick kBar = 1920;
constexpr const char* kCode = "mgl.compile.base_controllers_dropped";

const char* kPlan = R"(MGL 1
COMPOSITION "Controllers"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

const std::string kRewrite = std::string(kPlan) + "PATCH TRACK LEAD BAR 1 { CC 7 = 80 AT BAR 1 }\n";

const std::string kLead = "track 'LEAD' loses 4 controller event(s) of the base song: controller 7 (1 event, bar 1); controller 64 (3 events, bars 2-3)";
const std::string kBass = "track 'BASS' loses 3 controller event(s) of the base song: program change (1 event, bar 1); pitch bend (2 events, bars 4-6)";

Track* named(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// LEAD: volume in bar 1 and the pedal three times in bars 2-3; BASS: an instrument in bar 1 and two bends in bars 4 and 6.
Composition withControllers(Composition c) {
    Track* lead = named(c, "LEAD");
    Track* bass = named(c, "BASS");
    check(lead && bass, "the song has LEAD and BASS");
    if (!lead || !bass) return c;
    lead->controls.push_back({0, ControlType::ControlChange, 7, 80});
    lead->controls.push_back({kBar, ControlType::ControlChange, 64, 127});
    lead->controls.push_back({kBar + kBar / 2, ControlType::ControlChange, 64, 0});
    lead->controls.push_back({2 * kBar, ControlType::ControlChange, 64, 127});
    bass->controls.push_back({0, ControlType::ProgramChange, 33, 0});
    bass->controls.push_back({3 * kBar, ControlType::PitchBend, 0, 1000});
    bass->controls.push_back({5 * kBar + 100, ControlType::PitchBend, 0, 0});
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

mgl::CompileResult compileOver(const std::string& plan, const Composition* base) {
    auto parsed = mgl::parseAny(plan);
    check(parsed.ok(), "parse the plan");
    if (!parsed.ok()) return {};
    mgl::CompileOptions o;
    o.seed = 7;
    o.base = base;
    return mgl::compile(*parsed.document, o);
}

std::vector<std::string> warnings(const mgl::CompileResult& r) {
    std::vector<std::string> out;
    for (const auto& d : r.diagnostics)
        if (d.code == kCode) {
            check(d.severity == mgl::Severity::Warning, "the diagnostic is a warning");
            check(has(d.hint, "PATCH") && has(d.hint, "lock the track"), "the hint says how to keep them: " + d.hint);
            out.push_back(d.message);
        }
    return out;
}

std::string text(const Composition& c) { return toJson(c).dump(); }

void functionCases() {
    const auto first = compileOver(kPlan, nullptr);
    check(first.ok(), "compile the plan");
    if (!first.ok()) return;
    check(warnings(first).empty(), "no warning without a base");
    const Composition plain = *first.composition;
    const Composition loud = withControllers(plain);

    // Every controller that goes is named, per track in the song's order, with counts and bars.
    const auto over = compileOver(kPlan, &loud);
    check(over.ok(), "compile over the song with controllers");
    const auto w = warnings(over);
    check(w.size() == 2, "one warning per track, not " + std::to_string(w.size()));
    const std::size_t bassAt = named(const_cast<Composition&>(plain), "BASS") - &plain.tracks[0];
    const std::size_t leadAt = named(const_cast<Composition&>(plain), "LEAD") - &plain.tracks[0];
    if (w.size() == 2) {
        check(w[bassAt < leadAt ? 0 : 1] == kBass, "BASS: " + w[bassAt < leadAt ? 0 : 1]);
        check(w[bassAt < leadAt ? 1 : 0] == kLead, "LEAD: " + w[bassAt < leadAt ? 1 : 0]);
    }
    for (const auto& d : over.diagnostics)
        if (d.code == kCode) check(d.path == "/tracks/" + std::to_string(has(d.message, "'LEAD'") ? leadAt : bassAt), "the path names the track: " + d.path);

    // The compiled song is the same as over the song without controllers.
    const auto quiet = compileOver(kPlan, &plain);
    check(quiet.ok() && warnings(quiet).empty(), "no warning over a song without controllers");
    check(over.ok() && quiet.ok() && text(*over.composition) == text(*quiet.composition), "the compiled song does not change");

    // An event that the plan writes again exactly is kept, so it is not named.
    const auto again = compileOver(kRewrite, &loud);
    check(again.ok(), "compile the plan with a PATCH over the song");
    const auto wa = warnings(again);
    bool leadNamed = false;
    for (const auto& m : wa)
        if (has(m, "'LEAD'")) {
            leadNamed = true;
            check(m == "track 'LEAD' loses 3 controller event(s) of the base song: controller 64 (3 events, bars 2-3)", "LEAD after the PATCH: " + m);
        }
    check(leadNamed && wa.size() == 2, "both tracks are still named after the PATCH");

    // A locked track keeps its controllers: only BASS is named.
    Composition locked = loud;
    named(locked, "LEAD")->locked = true;
    const auto kept = compileOver(kPlan, &locked);
    check(kept.ok(), "compile over the song with a locked LEAD");
    const auto wk = warnings(kept);
    check(wk.size() == 1 && wk[0] == kBass, "only BASS is named when LEAD is locked");
    const Track* keptLead = kept.ok() ? named(const_cast<Composition&>(*kept.composition), "LEAD") : nullptr;
    check(keptLead && keptLead->controls == named(locked, "LEAD")->controls, "the locked LEAD keeps its controllers");
}

struct Commands {
    std::string exe;
    fs::path dir;
    std::string file(const std::string& name) const {
        const auto u = (dir / name).u8string();
        return std::string(u.begin(), u.end());
    }
    mgh::RunResult run(std::vector<std::string> args) const {
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = std::move(args);
        spec.workingDir = file("");
        spec.timeoutSeconds = 300;
        return mgh::run(spec);
    }
    std::string read(const std::string& name) const {
        std::ifstream in(dir / name, std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        return s.str();
    }
};

void commandCases(const Commands& x) {
    std::ofstream(x.dir / "plan.mgl", std::ios::binary) << kPlan;
    auto r = x.run({"mgl", "compile", "plan.mgl", "--seed", "7", "--out", "p.mid", "--project", "p.mgproj"});
    check(r.exitCode == 0, "compile the plan: " + r.out + r.err);
    auto loaded = loadProject(x.file("p.mgproj"));
    check(loaded.ok(), "read the compiled song");
    if (!loaded.ok()) return;
    check(saveProject(x.file("loud.mgproj"), withControllers(loaded.value())).ok(), "save the song with controllers");

    const auto loud = x.run({"mgl", "compile", "plan.mgl", "--seed", "7", "--base", "loud.mgproj", "--out", "a.mid"});
    check(loud.exitCode == 0, "compile --base over the song with controllers: " + loud.out + loud.err);
    check(has(loud.out + loud.err, kCode) && has(loud.out + loud.err, kLead) && has(loud.out + loud.err, kBass),
          "the command names the controllers: " + loud.out + loud.err);
    const auto quiet = x.run({"mgl", "compile", "plan.mgl", "--seed", "7", "--base", "p.mgproj", "--out", "b.mid"});
    check(quiet.exitCode == 0, "compile --base over the song without controllers: " + quiet.out + quiet.err);
    check(!has(quiet.out + quiet.err, kCode), "no warning over the song without controllers");
    const std::string a = x.read("a.mid"), b = x.read("b.mid");
    check(!a.empty() && a == b, "the same MIDI bytes over both songs");
}

}  // namespace

MG_TEST_MAIN_ARGS(compile_base_controllers_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "function") {
        functionCases();
    } else if (part == "commands" && argc == 4) {
        Commands x{argv[2], pathFromUtf8(argv[3])};
        std::error_code ec;
        fs::remove_all(x.dir, ec);
        fs::create_directories(x.dir, ec);
        commandCases(x);
    } else {
        std::printf("usage: compile_base_controllers_check function | commands EXE WORK_DIR\n");
        return 2;
    }
    if (g_failed) {
        std::printf("compile_base_controllers_check: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("compile_base_controllers_check: OK\n");
    return 0;
}
