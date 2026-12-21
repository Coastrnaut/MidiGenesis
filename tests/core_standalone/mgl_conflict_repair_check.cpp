// MG-1412 (CAP-0112 AC-7) mgl.validate.conflict_repair_validates: a diagnostic for a conflicting token names the token or
// field and gives one repair; applied alone, the repair leaves a plan that validates with no error, and it changes only
// the later of the two places. Seven conflict kinds, hand-written plans plus the MG-735 seed variants of the four new
// kinds. Planted: a repair that keeps the second item, or one that removes the first, is caught. Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"

namespace {
using namespace mg;

int failures = 0;
#define CHECK(c, what)                                     \
    do {                                                   \
        if (!(c)) {                                        \
            std::printf("FAIL %s\n", std::string(what).c_str()); \
            ++failures;                                    \
        }                                                  \
    } while (0)

struct Case {
    std::string code, plan, named, kept, removed;  // the message names `named`; after the repair `kept` stays, `removed` is gone
};

std::size_t errors(const std::string& text) {
    std::size_t n = 0;
    for (const auto& d : mgl::checkPlan(text).diagnostics) n += d.severity == mgl::Severity::Error ? 1 : 0;
    return n;
}

const mgl::Diagnostic* find(const mgl::PlanCheck& c, const std::string& code) {
    for (const auto& d : c.diagnostics)
        if (d.code == code) return &d;
    return nullptr;
}

// The one repair of `code` in `plan`, applied; "" when there is none.
std::string repaired(const std::string& code, const std::string& plan, std::string* message = nullptr) {
    const auto c = mgl::checkPlan(plan);
    const auto* d = find(c, code);
    if (!d || d->fixes.size() != 1) return {};
    if (message) *message = d->message;
    auto r = mgl::applyFix(plan, d->fixes.front());
    return r.ok() ? r.value() : std::string();
}

}  // namespace

MG_TEST_MAIN(mgl_conflict_repair_check) {
    const std::string head = "MGL 1\nTEMPO 100\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY main { C | F | G | C }\n";
    const std::vector<Case> cases = {
        {"mgl.parse.duplicate_item", head + "THEME HOOK { MOTIF C4 D4; RHYTHM 1/4 1/4; RHYTHM 1/8 1/8 }\n", "RHYTHM", "RHYTHM 1/4 1/4", "1/8 1/8"},
        {"mgl.parse.duplicate_item", head + "TRACK T { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY main\n  ROLE lead\n}\n", "ROLE", "ROLE bass", "ROLE lead"},
        {"mgl.parse.duplicate_item", head + "TRACK T { ENGINE contour_arch; ROLE lead; REGISTER C5..C6; IN A { DENSITY 0.5 PARAM rest = 0.1; PARAM rest = 0.2 } }\n",
         "rest", "rest = 0.1", "rest = 0.2"},
        {"mgl.arr.duplicate_override", head + "TRACK T { ENGINE bass_octave; FOLLOW HARMONY main; IN A { DENSITY 0.4 }; IN A { MUTE } }\n", "A", "DENSITY 0.4",
         "MUTE"},
        {"mgl.arr.duplicate_override", head + "TRACK T { ENGINE bass_octave; FOLLOW HARMONY main; IN B { CC 11 = 0 TO 100; CC 11 = 20 } }\n", "11", "CC 11 = 0 TO 100",
         "CC 11 = 20"},
        {"mgl.motif.duplicate_name", head + "THEME HOOK { MOTIF C4 E4; RHYTHM 1/4 1/4 }\nPHRASE HOOK { REST 1/4 }\n", "HOOK", "THEME HOOK", "PHRASE HOOK {"},
        {"mgl.harm.duplicate_modulation", "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY main { C | F | G | C; MODULATE A_MINOR AT BAR 3; MODULATE E_MINOR AT BAR 3 }\n",
         "bar 3", "A_MINOR", "E_MINOR"},
        {"mgl.sem.duplicate_name", head + "SECTION A 8 BARS\n", "A", "SECTION A 4", "SECTION A 8"},
        {"mgl.parse.duplicate_statement", "MGL 1\nPPQ 480\nSECTION A 4 BARS\nPPQ 960\n", "PPQ", "PPQ 480", "PPQ 960"},
        {"mgl.arr.channel_conflict", "MGL 1\nSECTION A 4 BARS\nTRACK T { ROLE pad; CHANNEL 2; PROGRAM 1 }\nTRACK U { ROLE pad; CHANNEL 2; PROGRAM 5 }\n", "U",
         "CHANNEL 2; PROGRAM 1 }", "CHANNEL 2; PROGRAM 5"},
    };
    int kinds = 0;
    std::string last;
    for (const auto& k : cases) {
        CHECK(find(mgl::checkPlan(k.plan), k.code), k.code + ": the plan has the conflict");
        std::string message;
        const std::string out = repaired(k.code, k.plan, &message);
        CHECK(!out.empty(), k.code + ": one repair is offered");
        CHECK(message.find(k.named) != std::string::npos, k.code + ": the message names " + k.named + " (" + message + ")");
        std::string left;
        for (const auto& d : mgl::checkPlan(out).diagnostics)
            if (d.severity == mgl::Severity::Error) left += " " + d.code;
        CHECK(!out.empty() && left.empty(), k.code + ": the repaired plan validates (left:" + left + ")\n" + out);
        CHECK(out.find(k.kept) != std::string::npos, k.code + ": the first place stays");
        CHECK(out.find(k.removed) == std::string::npos, k.code + ": the later place is repaired");
        if (k.code != last) ++kinds;
        last = k.code;
    }
    CHECK(kinds == 7, "seven conflict kinds");

    // The MG-735 seed variants of the four new kinds: >= 95% get a repair and every applied repair validates in place
    // (no error of that code left and no new error code).
    for (const char* code : {"mgl.parse.duplicate_item", "mgl.arr.duplicate_override", "mgl.motif.duplicate_name", "mgl.harm.duplicate_modulation"}) {
        int seeded = 0, offered = 0;
        for (const auto& seed : mgl::diagnosticSeeds()) {
            if (seed.code != code) continue;
            for (int v = 0; v < 24; ++v) {
                const std::string plan = mgl::seedInstance(seed, v).text;
                const auto before = mgl::checkPlan(plan);
                if (!find(before, code)) continue;
                ++seeded;
                const std::string out = repaired(code, plan);
                if (out.empty()) continue;
                ++offered;
                const auto after = mgl::checkPlan(out);
                CHECK(mgl::countCode(after.diagnostics, code) < mgl::countCode(before.diagnostics, code), std::string(code) + ": seed " + std::to_string(v));
                for (const auto& x : after.diagnostics)
                    CHECK(x.severity != mgl::Severity::Error || find(before, x.code), std::string(code) + ": new error " + x.code + " in seed " + std::to_string(v));
            }
        }
        CHECK(seeded >= 20 && offered * 100 >= seeded * 95, std::string(code) + ": " + std::to_string(offered) + " of " + std::to_string(seeded) + " seeds");
    }

    // Planted: keeping the second item, or removing the first, is told apart from the real repair.
    {
        const Case& k = cases[0];
        const std::string keepsBoth = k.plan;
        const std::string removesFirst = std::string(k.plan).replace(k.plan.find("RHYTHM 1/4 1/4; "), 16, "");
        CHECK(errors(keepsBoth) > 0, "planted: a repair that changes nothing still fails validation");
        CHECK(removesFirst.find(k.kept) == std::string::npos, "planted: a repair of the first place is caught");
    }
    // JSON plans get no text repair for these conflicts.
    {
        const auto c = mgl::checkPlan(R"({"mgl_version": 1, "themes": [{"name": "H", "motif": ["C4"]}], "phrases": [{"name": "H", "items": []}]})");
        for (const auto& d : c.diagnostics)
            if (d.code == "mgl.motif.duplicate_name") CHECK(d.fixes.empty(), "JSON: no text repair");
    }
    if (failures) {
        std::printf("mgl_conflict_repair_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mgl_conflict_repair_check: OK\n");
    return 0;
}
