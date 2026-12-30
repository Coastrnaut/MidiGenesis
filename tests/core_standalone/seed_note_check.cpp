// MG-1543 backlog.cap_0181.ac01_engine_seed_sensitivity_reported: for every built-in pitched engine, two seeds give
// different notes or the engine's seed note says it is seed-independent (or that the effect is unknown because the
// engine refuses the catalogue fixture) (specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2; MG-1538
// merged here). Checks:
//   1. each pitched engine: the note matches its declared policy and the MG-1262 measurement (FR-001 texts);
//   2. no pitched engine that gives the same notes for seeds 1 and 2 has an empty note (the AC-1 failure);
//   3. planted: a lead engine that ignores the seed, policy open, gets "seed-independent (measured: ...)";
//   4. drums-only engines are not pitched;
//   5. MG-1557 (CAP-0181 AC1 failure case "Seed changes only rhythm; pitches identical"): a planted lead engine whose
//      seed shifts note starts and keeps every pitch gets "seed leaves the pitches unchanged (measured: ...)"; a test-local
//      copy of the earlier rule (whole notes only) gives it the empty note, so the old code is caught;
//   6. MG-1557: the same words for an engine whose seed changes only the loudness, and for one that changes only the length.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: seed_note_check.
#include "mg_test_main.h"

#include <algorithm>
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
const std::string kPitchesNote = "seed leaves the pitches unchanged (measured";
// The rule before MG-1557 (planted copy): only the whole notes are compared, so a rhythm-only engine gets no note.
std::string oldRuleNote(const GeneratorRegistry& reg, const StrategyInfo& s) {
    if (s.seedPolicy == SeedPolicy::Independent) return "seed-independent (declared): " + s.seedPolicyReason;
    const auto measured = measureSeedSensitivity(reg, s.id, catalogFixtureInput(s));
    if (!measured) return "seed effect unknown (the engine refuses the catalogue fixture)";
    if (!*measured) return "seed-independent (measured: seeds 1 and 2 give the same notes on the catalogue fixture)";
    return std::string();
}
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
        } else if (measurePitchSensitivity(reg, s.id, catalogFixtureInput(s)) == std::optional<bool>(false)) {
            // MG-1557 (SC-002): the seed moves only timing, length or velocity; each such engine is listed.
            std::printf("rhythm-only seed: %s\n", s.id.c_str());
            CHECK(startsWith(note, kPitchesNote));
            CHECK(s.seedPolicy != SeedPolicy::Limited || note.find("; declared seed-limited: ") != std::string::npos);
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

    // 5. planted rhythm-only lead engine (MG-1557): pitches 62, 64, 66, 68 always; each start moves by 0..3 ticks.
    CHECK(toy.add([] {
                  StrategyInfo r;
                  r.id = "toy_rhythm_only";
                  r.name = "Rhythm only";
                  r.category = "melody";
                  r.roles = {TrackRole::Lead};
                  r.description = "The seed moves the starts, never the pitches (test only).";
                  r.provenance = "test fixture";
                  return r;
              }(), [](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
                  std::vector<Note> v;
                  const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
                  for (int k = 0; k < 4; ++k) {
                      const Tick shift = static_cast<Tick>(rng.range(0, 3));
                      v.push_back({0, in.ctx.barTick(in.startBar) + k * beat + shift, beat - 3, 62 + 2 * k, 90});
                  }
                  return v;
              }).ok());
    auto rhythmInfo = toy.info("toy_rhythm_only");
    CHECK(rhythmInfo.ok());
    // An unlucky equal draw of seeds 1 and 2 must not pass silently: the notes differ first.
    CHECK(measureSeedSensitivity(toy, "toy_rhythm_only", catalogFixtureInput(rhythmInfo.value())) == std::optional<bool>(true));
    CHECK(measurePitchSensitivity(toy, "toy_rhythm_only", catalogFixtureInput(rhythmInfo.value())) == std::optional<bool>(false));
    const std::string rhythmNote = seedIndependenceNote(toy, rhythmInfo.value());
    std::printf("toy_rhythm_only: %s\n", rhythmNote.c_str());
    CHECK(startsWith(rhythmNote, kPitchesNote));
    CHECK(oldRuleNote(toy, rhythmInfo.value()).empty());  // the planted copy of the earlier rule misses it
    // The seed-ignoring engine keeps its earlier note word for word (FR-002).
    CHECK(seedIndependenceNote(toy, toyInfo.value()) == oldRuleNote(toy, toyInfo.value()));

    // 6. MG-1557: a seed that changes only the loudness, or only the length, is told in the same words.
    for (const bool loudness : {true, false}) {
        StrategyInfo e = info;
        e.id = loudness ? "toy_loudness_only" : "toy_length_only";
        e.name = loudness ? "Loudness only" : "Length only";
        CHECK(toy.add(e, [loudness](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
                      std::vector<Note> v;
                      const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
                      for (int k = 0; k < 8; ++k) {
                          const int draw = static_cast<int>(rng.range(0, 20));
                          v.push_back({0, in.ctx.barTick(in.startBar) + k * beat, loudness ? beat : beat - draw, 62 + k, loudness ? 80 + draw : 90});
                      }
                      return v;
                  }).ok());
        const auto added = toy.info(e.id);
        CHECK(added.ok());
        CHECK(measureSeedSensitivity(toy, e.id, catalogFixtureInput(added.value())) == std::optional<bool>(true));
        CHECK(startsWith(seedIndependenceNote(toy, added.value()), kPitchesNote));
    }

    // 4. drums only.
    StrategyInfo drums = info;
    drums.roles = {TrackRole::Drums};
    CHECK(!isPitchedEngine(drums));

    std::printf("seed notes: %d pitched engines, %d seed-independent, %d unknown\n", pitched, independent, unknown);
    std::printf("seed_note_check: OK\n");
    return 0;
}
