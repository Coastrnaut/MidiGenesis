// MG-2695 (extends MG-735; specs/2695-mg-2695-extends-mg-735-diagnostic-code-registry-and-diagnostic-quali):
//   ac02  every census seed variant of the thirteen codes whose census Q3 was 0 or low gives a first diagnostic of that
//         code whose message contains the seeded offending text; planted fault: the MG-735 message of each code fails
//         the same check.
//   ac03  the census seed of mgl.compile.no_effect really emits that warning; planted fault: the same run with the
//         warning removed fails the check.
//   mg_core_tests mgl_diag_messages_mg2695_check ac02|ac03
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/diagnostic_registry.h"

using namespace mg::mgl;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
    }
}

struct Listed {
    const char* code;
    const char* oldMessage;  // the MG-735 wording of variant 0 (planted fault)
};
const std::vector<Listed>& listed() {
    static const std::vector<Listed> v = {
        {"mgl.harm.cadence_mismatch", "cadence goal 'authentic' at harmony bar 4 but iv -> i is a plagal cadence"},
        {"mgl.jsonschema.const", "value must be 1"},
        {"mgl.jsonschema.enum", "value must be one of [\"close\",\"open\",\"drop2\",\"drop3\",\"spread\"]"},
        {"mgl.jsonschema.pattern", "value does not match ^[A-Za-z][A-Za-z0-9_]*$"},
        {"mgl.lex.invalid_escape", "invalid unicode escape"},
        {"mgl.lex.non_ascii", "non-ASCII character outside a string or comment"},
        {"mgl.lex.unterminated_string", "string literal is not closed on this line"},
        {"mgl.lex.word_too_long", "word is 65 characters; limit is 64"},
        {"mgl.parse.bad_enum", "unknown voicing 'wide'"},
        {"mgl.sem.unknown_scale", "unknown scale 'lydian_sharp9'"},
        {"mgl.time.ppq_indivisible", "a 1/8 beat is not a whole number of ticks at PPQ 25"},
        {"mgl.tx.schema.version", "mgl_patch must be 1"},
        {"mgl.arr.too_many_tracks", "no free MIDI channel for track 'M15' (and any later melodic track without CHANNEL)"},
    };
    return v;
}

std::optional<Diagnostic> first(const std::vector<Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return d;
    return std::nullopt;
}

bool names(const std::string& message, const std::string& offending) { return message.find(offending) != std::string::npos; }

int ac02() {
    for (const auto& l : listed()) {
        const DiagnosticSeed* seed = nullptr;
        for (const auto& s : diagnosticSeeds())
            if (s.code == l.code) { seed = &s; break; }
        expect(seed != nullptr, std::string("no census seed for ") + l.code);
        if (!seed) continue;
        int scored = 0;
        for (int v = 0; v < kCensusMinInstances; ++v) {
            const SeedInstance in = seedInstance(*seed, v);
            if (in.offending.empty()) continue;
            ++scored;
            const auto d = first(runSeedInstance(in), l.code);
            expect(d.has_value(), std::string(l.code) + " #" + std::to_string(v) + ": not produced");
            if (d)
                expect(names(d->message, in.offending),
                       std::string(l.code) + " #" + std::to_string(v) + ": message '" + d->message + "' does not name '" + in.offending + "'");
            if (v == 0)  // planted fault: the MG-735 message fails the same check
                expect(!names(l.oldMessage, in.offending), std::string(l.code) + ": planted MG-735 message was not caught");
        }
        expect(scored > 0, std::string(l.code) + ": no scored variant");
    }
    return g_failures;
}

int ac03() {
    const DiagnosticSeed* seed = nullptr;
    for (const auto& s : diagnosticSeeds())
        if (s.code == "mgl.compile.no_effect") { seed = &s; break; }
    expect(seed != nullptr, "no census seed for mgl.compile.no_effect");
    if (!seed) return g_failures;
    for (int v = 0; v < 3; ++v) {
        auto ds = runSeedInstance(seedInstance(*seed, v));
        expect(first(ds, "mgl.compile.no_effect").has_value(), "mgl.compile.no_effect not emitted for variant " + std::to_string(v));
        std::vector<Diagnostic> planted;  // planted fault: the emission removed
        for (auto& d : ds)
            if (d.code != "mgl.compile.no_effect") planted.push_back(d);
        expect(!first(planted, "mgl.compile.no_effect").has_value(), "planted removal not caught");
    }
    return g_failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_diag_messages_mg2695_check, int argc, char** argv) {
    const char* which = argc > 1 ? argv[1] : "";
    if (std::strcmp(which, "ac02") == 0) ac02();
    else if (std::strcmp(which, "ac03") == 0) ac03();
    else {
        std::fprintf(stderr, "usage: mgl_diag_messages_mg2695_check ac02|ac03\n");
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mgl_diag_messages_mg2695_check %s: OK\n", which);
    return 0;
}
