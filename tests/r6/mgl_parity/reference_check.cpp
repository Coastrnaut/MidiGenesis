// MG-831 (plan item 255, RP-178 F4-04): the published model reference (tests/resources/generated/reference/mgl/model-reference.md, the reference people
// and MCP clients get) equals the generated one, states that pickup notes are written with PATCH on bar 0 (and the
// mgl.compile.pickup_empty warning), and its pickup_melody example as printed in the doc compiles with a note before the
// first downbeat. mg_core only (Qt-free), offline.
//
// Usage: mg_core_tests r6_model_reference_pickup REPO_ROOT
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"

namespace {

using namespace mg;
int failures = 0;
void fail(const std::string& what) {
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n", what.c_str());
}

std::string lf(std::string s) {
    std::erase(s, '\r');
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_model_reference_pickup, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_model_reference_pickup REPO_ROOT\n");
        return 2;
    }
    std::ifstream f(std::string(argv[1]) + "/tests/resources/generated/reference/mgl/model-reference.md", std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    const std::string doc = lf(ss.str());
    if (doc.empty()) fail("tests/resources/generated/reference/mgl/model-reference.md missing or empty");
    if (doc != lf(mgl::modelReferenceLintClean())) fail("tests/resources/generated/reference/mgl/model-reference.md differs from `midigenesis mgl examples` output");
    if (doc.find("mgl.compile.pickup_empty") == std::string::npos) fail("rules do not mention mgl.compile.pickup_empty");
    if (doc.find("PICKUP") == std::string::npos || doc.find("BAR 0") == std::string::npos) fail("rules do not state PATCH on bar 0 for pickups");

    const auto head = doc.find("### pickup_melody");
    const auto open = head == std::string::npos ? head : doc.find("```mgl\n", head);
    const auto close = open == std::string::npos ? open : doc.find("```", open + 7);
    if (close == std::string::npos) {
        fail("pickup_melody example block not found");
    } else {
        const std::string block = doc.substr(open + 7, close - open - 7);
        if (block.find("PATCH TRACK MELODY BAR 0") == std::string::npos) fail("pickup_melody has no PATCH TRACK MELODY BAR 0");
        if (block.find("AT BAR 0 BEAT") == std::string::npos) fail("pickup_melody writes no NOTE AT BAR 0");
        auto p = mgl::parseText(block);
        if (!p.ok() || !p.document->pickup) {
            fail("pickup_melody block does not parse or has no PICKUP");
        } else {
            auto c = mgl::compile(*p.document);
            if (!c.ok()) {
                fail("pickup_melody block does not compile");
            } else {
                const Rational v = p.document->pickup->value();
                const Tick downbeat = c.composition->timeMap.ppq() * 4 * v.num / v.den;
                Tick first = -1;
                for (const auto& t : c.composition->tracks)
                    for (const auto& n : t.notes)
                        if (first < 0 || n.start < first) first = n.start;
                if (first < 0 || first >= downbeat)
                    fail("pickup_melody block: first note at tick " + std::to_string(first) + ", downbeat at " + std::to_string(downbeat));
            }
        }
    }
    if (failures) {
        std::fprintf(stderr, "r6_model_reference_pickup: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_model_reference_pickup: OK\n");
    return 0;
}
