#pragma once
// MG-1147 (Round 8, GEN adapter c, G6): the scripted GEN mock of the tools study's T arm on the F16 form (16 windows)
// and its completeness verdict (contract specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/contracts/
// mock-f16-verdict.md). Per window and attempt one tool loop over a scripted mock (never a transport) with N = 3 provider
// calls (two loop calls plus the MG-1101 final turn); every tool call goes through the GenDispatcher (receipts, no
// cache). gen_f16: call one read-only tool, then answer a patch whose basis is the sha256 of the tool output, so a wrong
// output is rejected. gen_f16_fail_window: window K answers an invalid patch on the initial attempt and both repairs.
// Complete only at 16/16. Pure C++20, no Qt.
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/gen_replay.h"

namespace mg::orch {

struct GenF16Window {
    std::string id;        // <track>:<section>:<index>
    std::string snapshot;  // validated snapshot bytes (JSON)
};
// 16 synthetic windows (4 tracks x 4 sections) of one cell; deterministic per cell id (MG-1133 F16 stand-in).
std::vector<GenF16Window> genF16SyntheticWindows(const std::string& cellId);
// The read-only tools of the mock T arm, replayable from the snapshot bytes (window_pitches, window_span).
std::vector<GenReplayTool> genF16Tools();

struct GenF16Options {
    std::string script = "gen_f16";  // gen_f16 | gen_f16_fail_window
    int failWindow = 0;              // 1-based window number for gen_f16_fail_window
    int finalTurnWindow = 0;         // test only: this window keeps calling tools until the MG-1101 final turn answers
    std::string cellId = "mock.gen-t";
    std::uint64_t seed = 1;
    std::size_t inputCeilingBytes = 262144;  // MG-1145 request-byte bound
    std::size_t resultBoundBytes = 16384;    // MG-1145 result bound
    std::size_t plantedDefinitionBytes = 0;  // test only: added to every tool description (worst-case request)
    std::string dropReceiptWindow;           // test only: one receipt of this window is not written
    GenDispatchHooks hooks;                  // test only
    std::function<int()> sendsReal;          // the transport spy (unset = 0)
};

struct GenF16Run {
    Json result;  // {gen_f16: verdict, windows: [{id, tool_calls, attempts, accepted, model_written}]}
    std::vector<GenReceipt> receipts;
    bool complete = false;
    std::string failure;  // "" | gen.input_ceiling | gen.receipt_count: ... | incomplete k/16
};
// Writes <runDir>/gen-snapshots and <runDir>/tool-results.jsonl; result.json is the caller's.
GenF16Run runGenF16Mock(const std::vector<GenF16Window>& windows, const std::filesystem::path& runDir, const GenF16Options& options);

}  // namespace mg::orch
