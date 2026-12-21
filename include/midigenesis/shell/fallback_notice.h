#pragma once
// MG-1696 AC-1: the studio's per-section announcement of an engine fallback (MG-636). Qt-free, network-free.
// One line per gen::ComposeReport::fallbacks entry, in the report's order (contract:
// specs/1696-mg-1696-studio-window-musician-present-part-1-of-4/contracts/fallback-notice.md):
//   "Section <s>, track <t>: <requested> was asked for, <used> played instead."
//   "Section <s>, track <t>: <requested> was asked for; no engine could write it, so it is left silent."
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"

namespace mg::shell {

std::string fallbackNoticeLine(const gen::ComposeReport::Fallback& f);
std::vector<std::string> fallbackNoticeLines(const gen::ComposeReport& report);

}  // namespace mg::shell
