// MG-3662: see include/midigenesis/ai/cli_usage_reader.h.
#include "midigenesis/ai/cli_usage_reader.h"

#include <charconv>

namespace mg::ai {

namespace {
constexpr const char* kFailed = "cli.usage.reader_failed";

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    return s;
}

// The figure after `label` on a line starting with it: "<label> 41%..." -> 41. nullopt when the line does not start with
// the label; a std::string error text when it does but the figure is not a percent in 0..100.
struct Figure {
    bool matched = false;
    std::optional<double> value;
};
Figure figureAfter(std::string_view line, std::string_view label) {
    Figure f;
    if (line.substr(0, label.size()) != label) return f;
    f.matched = true;
    std::string_view rest = trimmed(line.substr(label.size()));
    const auto pct = rest.find('%');
    if (pct == std::string_view::npos) return f;
    const std::string_view num = trimmed(rest.substr(0, pct));
    double v = 0;
    const auto [end, ec] = std::from_chars(num.data(), num.data() + num.size(), v);
    if (ec != std::errc() || end != num.data() + num.size() || num.empty()) return f;
    f.value = v;
    return f;
}
}  // namespace

std::vector<std::string> usageReportArgs() {
    return {"-p",       "/usage",           "--setting-sources",       "project,local", "--settings",
            "{\"disableAllHooks\":true}",  "--tools",                 "",              "--strict-mcp-config",
            "--no-session-persistence"};
}

Result<UsageReading> parseUsageReport(std::string_view report, std::int64_t now) {
    std::optional<double> session, week;
    bool badSession = false, badWeek = false;
    std::size_t pos = 0;
    while (pos <= report.size()) {
        const auto nl = report.find('\n', pos);
        const std::string_view line = trimmed(report.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos));
        if (const Figure s = figureAfter(line, "Current session:"); s.matched && !session) {
            session = s.value;
            badSession = !s.value;
        } else if (const Figure w = figureAfter(line, "Current week (all models):"); w.matched && !week) {
            week = w.value;
            badWeek = !w.value;
        }
        if (nl == std::string_view::npos) break;
        pos = nl + 1;
    }
    if (!session || !week || badSession || badWeek) {
        return Error{kFailed, "the usage figures were not found in Claude Code's usage report"};
    }
    if (*session < 0 || *session > 100 || *week < 0 || *week > 100) {
        return Error{kFailed, "a usage figure in Claude Code's usage report is outside 0..100"};
    }
    UsageReading r;
    r.fiveHourPercent = *session;
    r.weeklyPercent = *week;
    r.readAt = now;
    r.source = kUsageReaderSource;
    return r;
}

bool readingDue(const std::optional<UsageReading>& last, std::int64_t now) {
    return !last || now - last->readAt > kCliReadingMaxAgeSeconds;
}

bool runReadingDue(const std::optional<UsageReading>& last, std::int64_t now) {
    return !last || now - last->readAt >= kUsageReadIntervalSeconds;
}

Json usageLogEntry(const Result<UsageReading>& r, std::int64_t at, std::optional<std::int64_t> delivered,
                   const std::vector<std::string>& apiKeyNames) {
    JsonObject o{{"schema", Json(std::string(kUsageLogSchema))}, {"at", Json(at)}, {"source", Json(std::string(kUsageReaderSource))}};
    if (r) {
        o["ok"] = Json(true);
        o["five_hour_percent"] = Json(r.value().fiveHourPercent);
        o["weekly_percent"] = Json(r.value().weeklyPercent);
    } else {
        o["ok"] = Json(false);
        o["code"] = Json(r.error().code);
        o["reason"] = Json(r.error().message);
        if (!apiKeyNames.empty()) {
            JsonArray names;
            for (const auto& n : apiKeyNames) names.push_back(Json(n));
            o["api_key_variables"] = Json(std::move(names));
        }
    }
    if (delivered) o["delivered"] = Json(*delivered);
    return Json(std::move(o));
}

}  // namespace mg::ai
