// MG-1045 (Round 8 F46 KIT-04/05): the kit's independent paired checks and the blind listening packet.
//   kit check    product-side note tuples, lock set, P, D_lock, E, round trip and fault flags (rev10 S-1..S-3)
//   kit compare  product JSON against oracle JSON, field by field (computes nothing)
//   kit paired   the exact paired report of two arms over every planned unit (all-attempt denominator)
//   kit packet   the blind listening folder (neutral X/Y labels, key outside, leak scan)
// Product side only: no source here includes tests/oracles/** or links an mg_oracle_* target
// (evidence.r8_kit_ver_boundary). Qt-free, network-free, deterministic.
#pragma once

#include "../records/record.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence::kit::ver {

using rec::fail5;
using rec::need;
using rec::refuse7;

// A JSON file read for a kit verify command: exit 3 evidence.io.read when it cannot be read, exit 5
// evidence.kit.json_invalid when it is not JSON.
mg::Json loadJson(const fs::path& p, const std::string& what);

Command checkCommand();
Command compareCommand();
Command pairedCommand();
Command packetCommand();

std::vector<Command> verifyCommands();  // check, compare, paired, packet

}  // namespace mgevidence::kit::ver
