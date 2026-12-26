#pragma once
// MG-3664 (owner decision 200, parity gap G-5): listen-first picks. From a run folder of MG-3659 song records, choose
// up to N delivered songs that differ most from each other (rule farthest-point/1 over recorded facts) and write
// copies of their MIDI with a READ ME, an m3u8 playlist and picks.json (mg.factory.picks/1) into "0 Play first".
// Earlier picks move to "earlier picks/K"; nothing is deleted. Qt-free, deterministic, no clock, no network.
// Contract: specs/3664-mg-3664-factory-play-first/contracts/pick.md and data-model.md.
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kPicksSchema = "mg.factory.picks/1";
inline constexpr const char* kPicksRule = "farthest-point/1";
inline constexpr const char* kPlayFirstDir = "0 Play first";
inline constexpr const char* kEarlierPicksDir = "earlier picks";
inline constexpr int kDefaultPickCount = 20;

// The picks.json content, or factory.pick_count / factory.pick_out_repo / factory.pick_empty / io.write.
// `note` gets a remark when the files are in place but the disk did not confirm their folder.
Result<Json> pickPlayFirst(const std::string& runDir, int count = kDefaultPickCount, std::string* note = nullptr);

// The file-name form of a title: letters, digits, spaces, '-' and '_' kept, others '_', at most 60, "untitled" if empty.
std::string pickFileTitle(const std::string& title);

}  // namespace mg::factory
