#pragma once
// MG-1147 (Round 8, GEN adapter c, G7): one receipt row per GEN tool call, delivered or refused, appended in call order
// to the run's tool-result log (contracts specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/contracts/
// gen-receipt-row.md; MG-1134 stand-in, see the plan's divergence note). Rows hold hashes, sizes, the canonical
// arguments the model chose and the retained output prefix; never a key, credential, header or transcript. Pure C++20,
// no Qt.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/fullsong_records.h"

namespace mg::orch {

// Bytes of a delivered output kept in its row (the retention rule; replay compares hashes, never the kept bytes).
constexpr std::size_t kGenReceiptKeepBytes = kToolResultKeepBytes;
// The tool-result log file of a run folder.
constexpr const char* kGenToolResultLog = kToolResultLog;

struct GenReceipt {
    int order = 0;  // 1-based call order in the run
    std::string cell, window;
    int attempt = 0;       // 0 = initial, 1..2 = repairs
    int requestIndex = 0;  // provider call within the attempt that asked for the tool (1..3)
    std::string tool, callId, schemaSha256, handlerDigest;
    std::uint64_t seed = 0;
    std::string snapshotSha256;
    std::string argsJson;  // canonical arguments (replay input)
    std::string argsSha256;
    std::string outcome;      // delivered | refused
    std::string refusalCode;  // refused only
    std::string outputSha256; // delivered only
    std::int64_t outputBytes = 0;
    std::string outputKept;
};

Json receiptToJson(const GenReceipt& r);
// gen.receipt_invalid when a field is missing or the outcome rules (refused: code, no output hash; delivered: hash, no
// code) do not hold.
Result<GenReceipt> receiptFromJson(const Json& j);
// Appends one JSON line (kind gen_receipt) to `log`.
Status appendReceipt(const std::filesystem::path& log, const GenReceipt& r);
// Every gen_receipt row of `log`, in file order (rows of other kinds are skipped). gen.receipt_log_unreadable.
Result<std::vector<GenReceipt>> readReceipts(const std::filesystem::path& log);
// gen.receipt_count naming the first window whose receipt count differs from its tool-call count; nullopt = consistent.
std::optional<std::string> checkReceiptCounts(const std::vector<GenReceipt>& rows, const std::vector<std::pair<std::string, int>>& windowToolCalls);

}  // namespace mg::orch
