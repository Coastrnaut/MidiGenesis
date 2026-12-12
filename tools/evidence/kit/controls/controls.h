// MG-1103 (Round 8 REV10 S-10, group G10): the 0 USD negative and positive controls N1-N4, P1, P2 (P3 parked) and the
// comparison of product and oracle values with research's expectation files (contract:
// specs/1103-mg-1103-negative-positive-controls/contracts/cli.md).
//   kit controls generate --briefs DIR --seed N --out DIR [--expect DIR] [--expect-commit REV]
//   kit controls compare  --controls DIR --expect DIR --product DIR --oracle DIR --out FILE
// Product side only: nothing here includes tests/oracles/** or links an mg_oracle_* target
// (evidence.r8_kit_ctl_boundary); the oracle runs as its own process on the generated folder (research R4). The
// generator never writes or derives an expected value (FR-005). Qt-free, network-free, deterministic (FR-010).
#pragma once

#include "../records/record.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence::kit::ctl {

inline constexpr const char* kManifestSchema = "mg.kit.controls/1";
inline constexpr const char* kBriefSchema = "mg.kit.control_brief/1";
inline constexpr const char* kExpectSchema = "mg.kit.control_expect/1";
inline constexpr const char* kP2Schema = "mg.kit.control_p2/1";
inline constexpr const char* kCompareSchema = "mg.kit.control_compare/1";
// The MG-1059 scoped regeneration operation P1 runs through once it is registered (research R5).
inline constexpr const char* kP1Operation = "scoped_regeneration";
inline constexpr int kMaxDerangementTries = 64;

// The seeded derangement of research R1: for try t = 0..63, Fisher-Yates over n items with mg.kit.order/1
// (OrderGen(seed, t), the MG-1043 armOrder shuffle); the first permutation without a fixed point is taken and `tries`
// is t + 1. n < 2 is derangement_impossible; no derangement in 64 tries is derangement_failed (both exit 7).
struct Derangement {
    std::vector<std::size_t> permutation;  // item i is paired with item permutation[i]
    int tries = 0;
};
Derangement derange(std::uint64_t seed, std::size_t n);

using rec::fail5;
using rec::need;
using rec::refuse7;

void runGenerate(const Args& a, mg::Json& result);
void runCompare(const Args& a, mg::Json& result);

std::vector<Command> controlCommands();  // kit controls

}  // namespace mgevidence::kit::ctl
