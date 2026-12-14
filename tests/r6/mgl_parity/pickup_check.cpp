// MG-831 (plan item 255, RP-178 F4-04): a PICKUP sounds where the guide says. The model-reference pickup_melody example compiles
// with a note inside the pickup (before the first downbeat of bar 1) at several seeds; a PICKUP plan with no note written
// into bar 0 gets exactly one warning mgl.compile.pickup_empty from compile and from the shared validation (checkPlan),
// without changing ok; plans with a bar-0 PATCH NOTE or without PICKUP get none. mg_core only (Qt-free), offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"

namespace {

using namespace mg;
int failures = 0;
void fail(const std::string& what) {
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n", what.c_str());
}

std::size_t count(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code; }));
}

constexpr const char* kCode = "mgl.compile.pickup_empty";

struct Compiled {
    bool ok = false;
    std::size_t warnings = 0;      // pickup_empty count
    std::size_t inPickup = 0;      // notes starting before the first downbeat
    Tick firstStart = -1, downbeat = 0;
};

Compiled compileText(const std::string& name, const std::string& text, std::uint64_t seed) {
    Compiled r;
    auto p = mgl::parseText(text);
    if (!p.ok()) { fail(name + ": does not parse"); return r; }
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(*p.document, o);
    r.warnings = count(c.diagnostics, kCode);
    if (!c.ok()) { fail(name + ": does not compile"); return r; }
    r.ok = true;
    const Tick ppq = c.composition->timeMap.ppq();
    if (p.document->pickup) {
        const Rational v = p.document->pickup->value();
        r.downbeat = ppq * 4 * v.num / v.den;
    }
    for (const auto& t : c.composition->tracks)
        for (const auto& n : t.notes) {
            if (n.start < r.downbeat) ++r.inPickup;
            if (r.firstStart < 0 || n.start < r.firstStart) r.firstStart = n.start;
        }
    return r;
}

std::size_t checkWarnings(const std::string& text, bool& ok) {
    auto chk = mgl::checkPlan(text);
    ok = chk.ok();
    return count(chk.diagnostics, kCode);
}

const std::string kHead = "MGL 1\nPICKUP 1/4\nKEY C_MAJOR\nSECTION A 2 BARS\nHARMONY h { C | G }\n"
                          "THEME T { MOTIF E4 D4 C4; RHYTHM 1/2 1/2 1/1 }\nTRACK L { ROLE LEAD; THEME T }\n";

}  // namespace

MG_TEST_MAIN(r6_mgl_pickup_sounds) {
    // US2-1: the reference example sounds its pickup.
    const mgl::ModelExample* ex = nullptr;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "pickup_melody") ex = &e;
    if (!ex) {
        fail("model example pickup_melody missing");
    } else {
        for (std::uint64_t seed : {1ull, 7ull, 42ull}) {
            auto r = compileText("pickup_melody seed " + std::to_string(seed), ex->text, seed);
            if (!r.ok) continue;
            if (r.downbeat <= 0) fail("pickup_melody has no pickup");
            if (r.inPickup < 1) fail("pickup_melody seed " + std::to_string(seed) + ": no note before the first downbeat (tick " + std::to_string(r.downbeat) + ")");
            if (r.firstStart < 0 || r.firstStart >= r.downbeat) fail("pickup_melody seed " + std::to_string(seed) + ": first note at tick " + std::to_string(r.firstStart));
            if (r.warnings != 0) fail("pickup_melody: unexpected " + std::string(kCode));
        }
        bool ok = false;
        if (checkWarnings(ex->text, ok) != 0 || !ok) fail("pickup_melody: validation warns or fails");
    }

    // US2-2: PICKUP and nothing written into bar 0: one warning in compile and in validation, ok unchanged.
    {
        auto r = compileText("silent pickup", kHead, 1);
        if (r.warnings != 1) fail("silent pickup: compile gives " + std::to_string(r.warnings) + " warnings, expected 1");
        if (r.inPickup != 0) fail("silent pickup: unexpected note in the pickup");
        bool ok = false;
        if (checkWarnings(kHead, ok) != 1) fail("silent pickup: validation does not warn exactly once");
        if (!ok) fail("silent pickup: the warning changed ok");
        const std::string clearOnly = kHead + "PATCH TRACK L BAR 0 { CLEAR }\n";
        if (checkWarnings(clearOnly, ok) != 1 || !ok) fail("CLEAR-only bar 0 PATCH: expected one warning and ok");
    }
    // US2-3: a bar-0 PATCH NOTE sounds and is not warned.
    {
        const std::string text = kHead + "PATCH TRACK L BAR 0 { NOTE G4 AT BAR 0 BEAT 4 LENGTH 1/4 }\n";
        auto r = compileText("patched pickup", text, 1);
        if (r.warnings != 0) fail("patched pickup: unexpected warning");
        if (r.inPickup != 1) fail("patched pickup: expected 1 note in the pickup, got " + std::to_string(r.inPickup));
        bool ok = false;
        if (checkWarnings(text, ok) != 0 || !ok) fail("patched pickup: validation warns or fails");
    }
    // US2-4: no PICKUP, no warning.
    {
        std::string text = kHead;
        text.erase(text.find("PICKUP 1/4\n"), 11);
        auto r = compileText("no pickup", text, 1);
        bool ok = false;
        if (r.warnings != 0 || checkWarnings(text, ok) != 0 || !ok) fail("no pickup: unexpected warning");
    }
    if (failures) {
        std::fprintf(stderr, "r6_mgl_pickup_sounds: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_pickup_sounds: OK\n");
    return 0;
}
