#pragma once
// MG-3662: the automatic usage reader of the Claude Code route. Qt-free and pure: the report command's fixed arguments,
// the parser of its two usage lines, the "is a reading due" rule and the usage-log entry. It starts nothing and reads
// nothing; the studio route runs the command (src/qt/cli_studio_route.cpp) and keeps only the figures.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kUsageReaderSource = "claude /usage";
inline constexpr const char* kUsageLogSchema = "mg.cli_usage_reading/1";
inline constexpr std::int64_t kUsageReadTimeoutSeconds = 90;
inline constexpr std::int64_t kUsageReadIntervalSeconds = 300;  // during a run (the runner, MG-3656)

// `-p /usage` with the route's isolation flags (project and local setting sources, hooks disabled, no tools, strict MCP
// configuration, no session persistence). Never --bare.
std::vector<std::string> usageReportArgs();

// Reads "Current session: N%" and "Current week (all models): N%" (N whole or decimal, 0..100; CRLF or LF; other lines
// ignored). cli.usage.reader_failed when a line is missing or a figure is not a number or outside 0..100. The reading's
// source is kUsageReaderSource and its time `now`.
Result<UsageReading> parseUsageReport(std::string_view report, std::int64_t now);

// True when there is no reading or the newest one is older than kCliReadingMaxAgeSeconds at `now`.
bool readingDue(const std::optional<UsageReading>& last, std::int64_t now);

// During a run the person started: true when there is no reading or the newest one is at least
// kUsageReadIntervalSeconds old at `now` (FR-007). The batch runner asks before each step.
bool runReadingDue(const std::optional<UsageReading>& last, std::int64_t now);

// One usage-log line: {schema, at, ok, five_hour_percent, weekly_percent, source[, delivered]} for a reading, or
// {schema, at, ok:false, code, reason, source[, api_key_variables][, delivered]} for a failure. Never the report text.
Json usageLogEntry(const Result<UsageReading>& r, std::int64_t at, std::optional<std::int64_t> delivered,
                   const std::vector<std::string>& apiKeyNames = {});

}  // namespace mg::ai
