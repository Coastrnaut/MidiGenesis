// MG-1589 Qt-free check (backlog.cap_0214.ac02_all_20_roles_in_song_flow): the AI song flow offers one choice per role
// profile (20), its default choice equals the flow's role list before MG-1589, every one of the 20 roles can be listed for
// a session and acts in an offline run (a run log entry of its own), and the default session is unchanged.
// Offline only: no provider, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"All roles\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "HARMONY main { Am | F | C | G }\n"
    "THEME HOOK { MOTIF A4 C5 E5 D5 C5 B4 A4 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME HOOK }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A3..E5 }\n";

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

std::size_t entriesBy(const Coordinator& c, const std::string& role) {
    return static_cast<std::size_t>(std::count_if(c.log().entries().begin(), c.log().entries().end(),
                                                  [&](const RunLogEntry& e) { return e.role == role; }));
}
}  // namespace

MG_TEST_MAIN(all_roles_song_flow_check) {
    // the role choices: 20, profile order, defaults = the flow's list before MG-1589
    const auto choices = aiSongRoleChoices();
    check(choices.size() == 20 && builtinRoleProfiles().size() == 20, "20 role choices");
    const auto defaults = aiSongSessionRoles();
    std::vector<std::string> defaultChosen;
    for (std::size_t i = 0; i < choices.size(); ++i) {
        check(choices[i].role == builtinRoleProfiles()[i].id && !choices[i].title.empty(), "choice " + std::to_string(i) + " is the profile");
        if (choices[i].defaultOn) defaultChosen.push_back(choices[i].role);
        check(choices[i].alwaysOn == (choices[i].role == "reviewer" || choices[i].role == "coordinator"), "always on: " + choices[i].role);
    }
    const std::vector<std::string> before = {"harmonic_analyst", "rhythmic_analyst", "mix_texture_reviewer", "music_theorist",
                                             "form_specialist", "melody_specialist", "bass_specialist", "rhythm_specialist",
                                             "orchestrator", "transition_specialist", "independent_critic", "revision_specialist",
                                             "reviewer"};
    check(defaults == before, "the flow's default role list is unchanged");
    auto fromDefaults = aiSongRolesFor(defaultChosen);
    check(fromDefaults.ok(), "default choice is valid");
    if (fromDefaults.ok()) {
        auto v = fromDefaults.value();
        v.erase(std::remove(v.begin(), v.end(), std::string("coordinator")), v.end());
        check(v == defaults, "default choice gives the default list");
    }
    check(!aiSongRolesFor({"reviewer", "coordinator"}).ok(), "no working role is refused");
    check(aiSongRolesFor({"reviewer"}).error().code == "orch.roles.empty", "orch.roles.empty");
    check(aiSongRolesFor({"nobody"}).error().code == "orch.roles.unknown", "orch.roles.unknown");

    // every role acts when chosen
    for (const auto& p : builtinRoleProfiles()) {
        std::vector<std::string> chosen = {p.id};
        if (p.id == "revision_specialist") chosen.insert(chosen.begin(), "independent_critic");
        auto roles = aiSongRolesFor(p.id == "reviewer" || p.id == "coordinator" ? std::vector<std::string>{p.id, "harmonic_analyst"} : chosen);
        check(roles.ok(), "choice with " + p.id + " is valid");
        if (!roles.ok()) continue;
        SessionConfig cfg;
        cfg.roles = roles.value();
        if (p.id == "lead_composer") {
            CompositionBrief b;
            b.genre = "pop";
            b.durationSeconds = 30;
            b.title = "All roles";
            cfg.brief = b;
        }
        check(!validateSessionConfig(cfg), "session with " + p.id + " validates");
        auto st = CompositionState::create(project());
        if (!st.state) {
            check(false, "fixture state");
            continue;
        }
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(entriesBy(coord, p.id) > 0, p.id + " acts (run log entry of its own)");
        if (p.id == "coordinator") {
            bool note = false;
            for (const auto& e : coord.log().entries()) note |= e.role == "coordinator" && e.message.rfind("coordinating: ", 0) == 0;
            check(note, "the chosen coordinator logs its coordination note");
            check(std::find(coord.roleOrder().begin(), coord.roleOrder().end(), "coordinator") == coord.roleOrder().end(),
                  "the coordinator adds no step");
        }
        if (p.id != "lead_composer" && p.id != "reviewer" && p.id != "coordinator") {
            bool started = false;
            for (const auto& e : coord.log().entries()) started |= e.role == p.id && e.event == "start";
            check(started, p.id + " runs as a step");
        }
    }

    // the default session is unchanged: none of the opt-in specialists runs
    {
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, {});
        coord.run();
        for (const char* r : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist"})
            check(entriesBy(coord, r) == 0, std::string("default session does not run ") + r);
        check(entriesBy(coord, "coordinator") > 0, "the coordinator still reports its status");
        const auto d = defaultSessionRoles();
        for (const char* r : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist"})
            check(std::find(d.begin(), d.end(), r) == d.end(), std::string("not a default role: ") + r);
    }

    if (failures) return 1;
    std::printf("all_roles_song_flow_check: OK\n");
    return 0;
}
