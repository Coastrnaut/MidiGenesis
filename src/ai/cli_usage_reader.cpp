// MG-3662: see include/midigenesis/ai/cli_usage_reader.h.
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/platform.h"

#include <cctype>
#include <charconv>
#include <ctime>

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
    bool badSession = false, badWeek = false, sawSession = false, sawWeek = false;  // the first line of each counts
    std::size_t pos = 0;
    while (pos <= report.size()) {
        const auto nl = report.find('\n', pos);
        const std::string_view line = trimmed(report.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos));
        if (const Figure s = figureAfter(line, "Current session:"); s.matched && !sawSession) {
            sawSession = true;
            session = s.value;
            badSession = !s.value;
        } else if (const Figure w = figureAfter(line, "Current week (all models):"); w.matched && !sawWeek) {
            sawWeek = true;
            week = w.value;
            badWeek = !w.value;
        }
        if (nl == std::string_view::npos) break;
        pos = nl + 1;
    }
    // MG-3769 (owner decision 322): a report with a weekly figure and no session line at all is valid (plans without a
    // five-hour window); a session line that is present but unreadable, or a missing or unreadable weekly figure, fails.
    const bool sessionLine = sawSession;
    if (!week || badWeek || badSession) {
        return Error{kFailed, "the usage figures were not found in Claude Code's usage report"};
    }
    if ((sessionLine && (*session < 0 || *session > 100)) || *week < 0 || *week > 100) {
        return Error{kFailed, "a usage figure in Claude Code's usage report is outside 0..100"};
    }
    UsageReading r;
    r.fiveHourPercent = sessionLine ? *session : 0;
    r.fiveHourReported = sessionLine;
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
                   const std::vector<std::string>& apiKeyNames, const std::string& rawFile) {
    JsonObject o{{"schema", Json(std::string(kUsageLogSchema))}, {"at", Json(at)}, {"source", Json(std::string(kUsageReaderSource))}};
    if (r) {
        o["ok"] = Json(true);
        o["five_hour_percent"] = r.value().fiveHourReported ? Json(r.value().fiveHourPercent) : Json();
        if (!r.value().fiveHourReported) o["five_hour_reported"] = Json(false);  // MG-3769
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
        if (!rawFile.empty()) o["raw_file"] = Json(rawFile);  // MG-3773
    }
    if (delivered) o["delivered"] = Json(*delivered);
    return Json(std::move(o));
}

namespace {
bool tokenChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; }
bool emailLocalChar(char c) { return tokenChar(c) || c == '.' || c == '+'; }
bool domainChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '.'; }
}  // namespace

std::string maskUsageReport(std::string_view report) {
    const bool cut = report.size() > kUsageRawCapBytes;
    const std::string_view text = cut ? report.substr(0, kUsageRawCapBytes) : report;
    std::string out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        // An e-mail address: local part, '@', a domain holding a dot.
        if (emailLocalChar(text[i])) {
            std::size_t j = i;
            while (j < text.size() && emailLocalChar(text[j])) ++j;
            if (j < text.size() && text[j] == '@') {
                std::size_t k = j + 1;
                while (k < text.size() && domainChar(text[k])) ++k;
                const std::string_view domain = text.substr(j + 1, k - j - 1);
                if (domain.find('.') != std::string_view::npos && domain.front() != '.' && domain.back() != '.') {
                    out += "[email]";
                    i = k;
                    continue;
                }
            }
        }
        // A token-shaped run.
        if (tokenChar(text[i])) {
            std::size_t j = i;
            bool letter = false, digit = false;
            while (j < text.size() && tokenChar(text[j])) {
                letter = letter || std::isalpha(static_cast<unsigned char>(text[j]));
                digit = digit || std::isdigit(static_cast<unsigned char>(text[j]));
                ++j;
            }
            const std::string_view run = text.substr(i, j - i);
            if (run.rfind("sk-", 0) == 0 || (run.size() >= 24 && letter && digit)) {
                out += "[token]";
            } else {
                out += run;
            }
            i = j;
            continue;
        }
        out += text[i++];
    }
    if (cut) out += "\n[cut at 64 KiB]\n";
    return out;
}

std::string usageRawFileName(std::int64_t at) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(at));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%dT%H%M%SZ", &tm);
    return std::string("usage-raw-") + buf + ".txt";
}

}  // namespace mg::ai
