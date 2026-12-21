// MG-3577: generate-class tools only stage candidates, host controls are closed to AI roles, and a shared theme is
// isolated before a local edit. Modes: `tools` (core.protect_writes_tools), `theme` (core.protect_writes_theme).
// Written for the pinned gate after MG-3570..3584; not run before it (BUILD-1000).
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/write_class.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/theme_isolation.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

mcp::ToolSpec planted(const std::string& name, mcp::SideEffect effect, std::vector<std::string> caps) {
    mcp::ToolSpec s;
    s.name = name;
    s.title = "Planted";
    s.description = "Planted tool for the write-class check";
    s.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
    s.outputSchema = Json::parse(R"({"type":"object"})").value();
    s.capabilities = std::move(caps);
    s.sideEffect = effect;
    s.handler = [](const Json&, mcp::ToolContext&) { return mcp::ToolOutcome{Json::object(), false, {}}; };
    return s;
}

int tools() {
    // The shipped registries keep the rule (SC-001, SC-002).
    for (const auto& reg : {mcp::builtinRegistry(), mcp::inAppRegistry()}) {
        const auto r = mcp::checkWriteClasses(reg);
        if (!r.ok()) std::fprintf(stderr, "%s", mcp::writeClassReportText(r).c_str());
        CHECK(r.ok());
    }
    const auto inApp = mcp::inAppRegistry();
    // Named apply tools store candidates only.
    for (const char* n : {"arrangement.apply", "rhythm.apply", "harmony.apply", "melody.apply_motif", "melody.harmonize", "generator.apply",
                          "evolve.refine_keep", "evolve.search"}) {
        const mcp::ToolSpec* s = inApp.find(n);
        if (!s) continue;  // reported as not registered, never a failure
        const auto w = mcp::writeClassOf(*s);
        CHECK(w.generateClass);
        CHECK(w.keeps == mcp::Keeps::Nothing || w.keeps == mcp::Keeps::CandidateOnly);
    }
    if (const mcp::ToolSpec* s = inApp.find("song.merge")) {
        const auto w = mcp::writeClassOf(*s);
        CHECK(w.hostControl && w.produces == mcp::Produces::HostAction && w.keeps == mcp::Keeps::SongWithApproval);
        CHECK(mcp::classifyTool(*s) == mcp::ToolAdmission::Inadmissible);
    }
    CHECK(mcp::isHostControl("song.promote") && mcp::isHostControl("song.merge"));
    // MG-3579 F1: session tools, candidate housekeeping and exports stay open.
    CHECK(!mcp::isHostControl("edit.undo") && !mcp::isHostControl("export.midi") && !mcp::isHostControl("workspace.open_session"));
    CHECK(!mcp::isHostControl("song.export") && !mcp::isHostControl("song.propose"));
    CHECK(mcp::isGenerateClass("generator.apply") && !mcp::isGenerateClass("score.notes"));
    CHECK(std::is_sorted(mcp::generateClassTools().begin(), mcp::generateClassTools().end()));
    CHECK(std::string(mcp::producesName(mcp::Produces::StoredCandidate)) == "stored_candidate");
    CHECK(std::string(mcp::keepsName(mcp::Keeps::SongWithApproval)) == "song_with_approval");

    // Planted breaches are named.
    mcp::ToolRegistry bad;
    CHECK(bad.add(planted("generator.apply", mcp::SideEffect::ProjectMutation, {"project.mutate"})).ok());
    CHECK(bad.add(planted("song.promote", mcp::SideEffect::ReadOnly, {"score.read"})).ok());
    const auto r = mcp::checkWriteClasses(bad);
    CHECK(!r.ok());
    CHECK(contains(r.generateThatKeepSong, "generator.apply"));
    CHECK(contains(r.hostAdmissible, "song.promote"));
    CHECK(contains(r.missing, "rhythm.apply"));  // listed, not registered: reported only
    const auto text = mcp::writeClassReportText(r);
    CHECK(text.find("generate tool can change the song: generator.apply") != std::string::npos);
    CHECK(text.find("host control open to AI roles: song.promote") != std::string::npos);
    CHECK(mcp::writeClassReportText(mcp::WriteClassReport{}) == "write classes: ok\n");
    return 0;
}

const char* kPlan = R"MGL(MGL 1
COMPOSITION "Shared hook"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
PHRASE CALL { HOOK; HOOK }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK PAD { ROLE PAD; THEME HOOK }
TRACK ECHO { ROLE LEAD; THEME CALL }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

using Ev = std::tuple<Tick, int, Tick, int>;
std::vector<Ev> events(const Composition& c, const std::string& track, Tick from, Tick to) {
    std::vector<Ev> out;
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) out.emplace_back(n.start, n.pitch, n.duration, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

int theme() {
    auto parsed = mgl::parseText(kPlan);
    CHECK(parsed.ok());
    const mgl::Document& plan = *parsed.document;

    // FR-004: four direct cells and two phrase cells, in track then section order; BASS (engine) is not one.
    const auto cells = mgl::themeConsumers(plan, "HOOK");
    CHECK(cells.size() == 6);
    CHECK(cells[0].track == "LEAD" && cells[0].section == "A" && !cells[0].viaPhrase);
    CHECK(cells[3].track == "PAD" && cells[3].section == "B");
    CHECK(cells[4].track == "ECHO" && cells[4].viaPhrase && cells[4].phrase == "CALL");
    CHECK(mgl::themeConsumers(plan, "NOPE").empty());

    // Refusals leave the plan alone (FR-006).
    const auto code = [&](const char* th, const char* tr, const char* se) {
        auto r = mgl::cloneThemeForCell(plan, th, tr, se);
        return r.ok() ? std::string("ok") : r.error().code;
    };
    CHECK(code("NOPE", "LEAD", "B") == "mgl.clone.unknown_theme");
    CHECK(code("HOOK", "NOPE", "B") == "mgl.clone.unknown_track");
    CHECK(code("HOOK", "LEAD", "C") == "mgl.clone.unknown_section");
    CHECK(code("HOOK", "BASS", "B") == "mgl.clone.not_used");
    CHECK(code("HOOK", "ECHO", "B") == "mgl.clone.via_phrase");

    // FR-005: the clone changes no note.
    auto cl = mgl::cloneThemeForCell(plan, "HOOK", "LEAD", "B");
    CHECK(cl.ok());
    CHECK(cl->name == "HOOK_LEAD_B");
    CHECK(cl->plan.themes.size() == plan.themes.size() + 1);
    auto again = mgl::cloneThemeForCell(cl->plan, "HOOK", "LEAD", "A");
    CHECK(again.ok() && again->name == "HOOK_LEAD_A");
    const auto after = mgl::themeConsumers(cl->plan, "HOOK");
    CHECK(after.size() == 5);  // (LEAD, B) now plays the copy
    CHECK(mgl::themeConsumers(cl->plan, "HOOK_LEAD_B").size() == 1);

    mgl::CompileOptions o;
    o.seed = 11;
    auto before = mgl::compile(plan, o);
    auto cloned = mgl::compile(cl->plan, o);
    CHECK(before.ok() && cloned.ok());
    const Composition& c0 = *before.composition;
    const Composition& c1 = *cloned.composition;
    const Tick end = std::numeric_limits<Tick>::max();
    for (const char* t : {"LEAD", "PAD", "ECHO", "BASS"}) CHECK(events(c0, t, 0, end) == events(c1, t, 0, end));

    // replace_motif on the copy changes only LEAD in B.
    Tick b0 = -1;
    for (const auto& s : c1.sections)
        if (lower(s.label) == "b") b0 = c1.timeMap.barToTick(s.startBar);
    CHECK(b0 > 0);
    mgl::Project project{cl->plan, c1};
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::ReplaceMotif;
    op.theme = cl->name;
    op.motif = {"A4", "G4", "F4", "D4"};
    for (int i = 0; i < 4; ++i) op.rhythm.push_back(mgl::Duration::parse("1/4").value());
    auto receipt = mgl::applyTransaction(project, mgl::Transaction{mgl::revisionOf(project), {op}});
    CHECK(receipt.ok);
    const Composition& c2 = project.score;
    CHECK(events(c2, "LEAD", 0, b0) == events(c1, "LEAD", 0, b0));
    CHECK(events(c2, "LEAD", b0, end) != events(c1, "LEAD", b0, end));
    for (const char* t : {"PAD", "ECHO", "BASS"}) CHECK(events(c2, t, 0, end) == events(c1, t, 0, end));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(protect_writes_core_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "all";
    if (mode == "tools" || mode == "all")
        if (int r = tools()) return r;
    if (mode == "theme" || mode == "all")
        if (int r = theme()) return r;
    std::printf("protect_writes_check: OK\n");
    return 0;
}
