#pragma once
// MG-924..MG-926 (Round 7, group G5a): the MG-725 theory fixture generator, ported from scripts/experiments/validity.py
// (`theory generate`, `write-v2`, `check`, `write-manifest`, `check-definitions`). Constructed, labelled music-theory
// passages whose labels come from construction and from the frozen definitions only.
//
// Independence (research review I1, CTest governance.r7_generator_independence): this module and its sources include
// and link only core headers (json, random, sha256) and this header; never the product theory checker, the key
// estimator, or the cadence and voice-leading code. The detector used to accept a draw is the frozen definitions'
// exhaustive procedure as written in validity.py, not a product checker.
//
// Qt-free, offline, deterministic: every draw comes from mg::RandomStream with the validity.py seeds; the bytes do not
// depend on the thread count.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::theory::fixtures {

// Relative path (under the split folder or the fixture root) -> file bytes, in byte order (Python `sorted`).
using FileMap = std::map<std::string, std::string>;

struct Generated {
    FileMap files;
    // Plan group -> relative paths in plan order (each item's own paths sorted), as validity.py `generate`.
    std::map<std::string, std::vector<std::string>> groups;
};

// The canonical JSON bytes validity.py writes: compact `dumps` (sorted keys, `,`/`:` separators, final LF) and the
// manifest form (`indent=1`, final LF).
std::string dumpsCompact(const Json& value);
std::string dumpsIndent1(const Json& value);

// sha256 of the sorted lines "<path> <sha256>\n" (validity.py set_hash).
std::string setHash(const std::map<std::string, std::string>& pathToSha256);

// MG-924: the version 1 split ("dev" or "test"), with the definitions sha256 every label carries. threads in [1, 4];
// the output is the same for every thread count. Errors: theory.fixtures.split (unknown split),
// theory.fixtures.internal (a search past its restart limit or a worked example that disagrees with its text).
Result<Generated> generateV1(const std::string& split, const std::string& definitionsSha256, int threads = 4);

}  // namespace mg::theory::fixtures
