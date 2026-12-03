// MG-290 Qt-free check: every catalogue preset's form resolves through gen::formTemplate (named template or inline
// "label:bars,..." list) and the round-1 algorithmic planner produces a plan for every preset. Named historical
// templates must resolve exactly as before; malformed inline lists and unknown names keep their typed errors.
// Prints "planner_forms_check: OK <n> presets" on success; exit 1 with one FAIL line per violation otherwise.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/genre_profiles.h"

namespace {
int failures = 0;
void fail(const std::string& m) {
    ++failures;
    std::printf("FAIL %s\n", m.c_str());
}
bool sameSections(const std::vector<mg::gen::FormSection>& a, const std::vector<mg::gen::FormSection>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].label != b[i].label || a[i].type != b[i].type || a[i].bars != b[i].bars || a[i].energy != b[i].energy) return false;
    return true;
}
}  // namespace

MG_TEST_MAIN(planner_forms_check) {
    using namespace mg;
    // 1. Historical named templates (MG-060 specs, unchanged).
    const std::vector<std::pair<std::string, std::string>> named = {
        {"progressive_trance", "intro:16,build:32,theme:32,breakdown:16,climax:48,outro:16"},
        {"pop", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,bridge:8,chorus3:16,outro:8"},
        {"edm_short", "intro:8,build1:8,drop1:16,breakdown:8,build2:8,drop2:16,outro:8"},
        {"classical_aba", "a1:16,b:16,a2:16"},
        {"ambient_arc", "emerge:16,drift:32,bloom:24,dissolve:16"},
        {"jazz_aaba", "a1:8,a2:8,b:8,a3:8"},
        {"rock", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8"},
        {"cinematic", "opening:16,rise:24,climax:16,resolution:16"}};
    for (const auto& [name, spec] : named) {
        auto f = gen::formTemplate(name);
        auto p = gen::parseForm(spec);
        if (!f || !p || !sameSections(f.value(), p.value())) fail("named template '" + name + "' changed or failed");
        if (name.find(':') != std::string::npos) fail("template name '" + name + "' contains ':'");
    }
    for (const auto& name : gen::formTemplates())
        if (name.find(':') != std::string::npos) fail("template name '" + name + "' contains ':'");

    // 2. Error paths keep their typed codes.
    auto bad = gen::formTemplate("intro:0");
    if (bad.ok() || bad.error().code != "gen.bad_form") fail("'intro:0' must fail with gen.bad_form");
    auto bad2 = gen::formTemplate("intro");
    if (bad2.ok() || bad2.error().code != "gen.unknown_form") fail("'intro' must fail with gen.unknown_form");
    auto unknown = gen::formTemplate("no_such_form");
    if (unknown.ok() || unknown.error().code != "gen.unknown_form") fail("'no_such_form' must fail with gen.unknown_form");

    // 3. Every catalogue preset: form resolves and the planner plans.
    int presets = 0, inlineForms = 0;
    for (const auto& g : gen::genreProfiles()) {
        ++presets;
        const auto& form = g.preset.form;
        auto f = gen::formTemplate(form);
        if (!f) { fail("preset '" + g.preset.id + "': form '" + form + "' does not resolve: " + f.error().code); continue; }
        if (form.find(':') != std::string::npos) {
            ++inlineForms;
            auto p = gen::parseForm(form);
            if (!p || !sameSections(f.value(), p.value())) fail("preset '" + g.preset.id + "': inline form differs from parseForm");
        }
        int formBars = 0;
        for (const auto& s : f.value()) formBars += s.bars;
        ai::ConstraintSet c;
        c.genre = g.preset.id;
        try {
            auto plan = ai::planFromConstraints(c, 2026);
            if (!plan) { fail("preset '" + g.preset.id + "': planner failed: " + plan.error().code); continue; }
            int planBars = 0;
            for (const auto& s : plan.value().sections) planBars += s.bars;
            if (planBars != formBars || plan.value().sections.size() != f.value().size())
                fail("preset '" + g.preset.id + "': plan sections do not match the form");
        } catch (const std::exception& e) {
            fail("preset '" + g.preset.id + "': planner threw: " + e.what());
        }
    }
    if (inlineForms == 0) fail("no preset with an inline form found (the check would be vacuous)");
    if (failures) {
        std::printf("planner_forms_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("planner_forms_check: OK %d presets (%d inline forms)\n", presets, inlineForms);
    return 0;
}
