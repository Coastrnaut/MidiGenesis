// MG-1543 backlog.cap_0181.ac01_engine_seed_sensitivity_reported: for every built-in pitched engine, two seeds give
// different notes or the engine's seed note says it is seed-independent (or that the effect is unknown because the
// engine refuses the catalogue fixture) (specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2; MG-1538
// merged here). Checks:
//   1. each pitched engine: the note matches its declared policy and the MG-1262 measurement (FR-001 texts);
//   2. no pitched engine that gives the same notes for seeds 1 and 2 has an empty note (the AC-1 failure);
//   3. planted: a lead engine that ignores the seed, policy open, gets "seed-independent (measured: ...)";
//   4. drums-only engines are not pitched.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: seed_note_check.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
}  // namespace

MG_TEST_MAIN(seed_note_check) {
    const GeneratorRegistry& reg = GeneratorRegistry::builtin();
    int pitched = 0, independent = 0, unknown = 0;
    for (const auto& s : reg.list()) {
        if (!isPitchedEngine(s)) continue;
        ++pitched;
        const std::string note = seedIndependenceNote(reg, s);
        if (s.seedPolicy == SeedPolicy::Independent) {
            CHECK(startsWith(note, "seed-independent (declared): "));
            ++independent;
            continue;
        }
        const auto measured = measureSeedSensitivity(reg, s.id, catalogFixtureInput(s));
        if (!measured) {
            CHECK(startsWith(note, "seed effect unknown"));
            ++unknown;
        } else if (!*measured) {
            if (note.empty()) std::fprintf(stderr, "%s ignores the seed and has no note\n", s.id.c_str());
            CHECK(startsWith(note, "seed-independent (measured"));
            ++independent;
        } else if (s.seedPolicy == SeedPolicy::Limited) {
            CHECK(startsWith(note, "seed-limited (declared): "));
        } else {
            CHECK(note.empty());
        }
    }
    CHECK(pitched > 0);

    // 3. planted seed-ignoring lead engine.
    GeneratorRegistry toy;
    StrategyInfo info;
    info.id = "toy_fixed_line";
    info.name = "Fixed line";
    info.category = "melody";
    info.roles = {TrackRole::Lead};
    info.description = "Always the same four notes (test only).";
    info.provenance = "test fixture";
    CHECK(toy.add(info, [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                  std::vector<Note> v;
                  const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
                  for (int k = 0; k < 4; ++k) v.push_back({0, in.ctx.barTick(in.startBar) + k * beat, beat, 62 + 2 * k, 90});
                  return v;
              }).ok());
    auto toyInfo = toy.info("toy_fixed_line");
    CHECK(toyInfo.ok());
    CHECK(startsWith(seedIndependenceNote(toy, toyInfo.value()), "seed-independent (measured"));

    // 4. drums only.
    StrategyInfo drums = info;
    drums.roles = {TrackRole::Drums};
    CHECK(!isPitchedEngine(drums));

    std::printf("seed notes: %d pitched engines, %d seed-independent, %d unknown\n", pitched, independent, unknown);
    std::printf("seed_note_check: OK\n");
    return 0;
}
