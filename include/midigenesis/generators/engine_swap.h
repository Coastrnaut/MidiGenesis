#pragma once
// MG-4274: which engine really played. When the asked engine cannot write a part in a section, another engine writes it or it
// stays silent (MG-636). Every caller that answers with "success" says so with this one list
// (contract: specs/4274-mg-4274-engine-that-played/contracts/engine-swaps.md). After a plan compile use mgl::engineSwaps
// (mgl/compiler.h), after an edit TxReceipt::engineSwaps, after composeSong engineSwaps(report) below. Qt-free.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::gen {

struct ComposeReport;

struct EngineSwap {
    std::string track, section;
    int fromBar = 0, toBar = 0;  // counted from 1, both included; 0 = not known
    std::string asked;           // the engine named by the plan, the request or the edit
    std::string played;          // the engine that wrote the notes; empty = the section is silent
    std::string code, reason;    // the asked engine's error
    bool operator==(const EngineSwap&) const = default;
};

// "BASS in section A (bars 1-4): bass_walking could not write it ([code] reason), so tresillo_bass played" or "..., so it is silent".
std::string engineSwapText(const EngineSwap& s);
// MG-4278, for a message of the window: that sentence and a full stop for each of the first `most` swaps (0 = all), then "And 2 more.";
// empty without a swap.
inline constexpr std::size_t kNoticeSwaps = 3;
std::string engineSwapNotice(const std::vector<EngineSwap>& swaps, std::size_t most = kNoticeSwaps);
// MG-4278, for an answer in lines of text: `before` and that sentence, one line for each swap.
std::string engineSwapLines(const std::vector<EngineSwap>& swaps, const std::string& before = "engine: ");
// MG-4278, for one line about a track: every engine that wrote it, once each in the order of the sections, then "silent" when nobody could
// write one of them ("af_ground_bass,bass_root_fifth"); empty when the asked engine wrote all of it.
std::string enginesPlayed(const ComposeReport& report, const std::string& track);
// Says in `answer` how many swaps there are ("engine_swap_count", also 0) and lists them ("engine_swaps", absent when there is none; with
// `most` > 0 only the first `most`). 0 is a statement: call it only where the swaps were looked for.
void addEngineSwaps(Json& answer, const std::vector<EngineSwap>& swaps, std::size_t most = 0);
// For results whose bytes are pinned, frozen or read by a registered experiment: the list alone, and nothing without a swap.
void addEngineSwapList(Json& record, const std::vector<EngineSwap>& swaps, std::size_t most = 0);
// MG-4278, for a receiver that may see statistics of the song only: the number, and entries without code, reason and message, because a
// reason can hold a pitch.
void addEngineSwapNames(Json& answer, const std::vector<EngineSwap>& swaps);
std::vector<EngineSwap> engineSwapsFromJson(const Json& list);  // reads an "engine_swaps" value again
std::vector<EngineSwap> engineSwaps(const ComposeReport& report);
// The bars from..to of `track` (empty = every track) were written again: what `list` said about them goes, and what `fresh` says about
// them comes in, both cut at from and to. When the same engine played again for the same reason, the entry stays whole.
void writeOverEngineSwaps(std::vector<EngineSwap>& list, const std::string& track, int from, int to, const std::vector<EngineSwap>& fresh);

}  // namespace mg::gen
