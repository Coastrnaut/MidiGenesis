// MG-3662: see include/midigenesis/ai/cli_usage_reader.h.
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <ctime>

namespace mg::ai {

namespace {
constexpr const char* kFailed = "cli.usage.reader_failed";
constexpr const char* kModelReplySuspected = "cli.usage.reader_model_reply_suspected";  // MG-3908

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

// MG-3908: exactly `-p /usage`. On Claude Code 2.1.353 the send path's isolation flags after `-p /usage` made Claude
// Code send "/usage" to the model as a prompt; the plain form prints the local report, which is not a model send.
std::vector<std::string> usageReportArgs() { return {"-p", "/usage"}; }

namespace {
// MG-3908: a usage label line: after leading spaces it starts with "Current session" or "Current week", or its first
// word is "usage" (any case, then the end of the line, a space or ':'), as Claude Code's report heading and its
// transient no-figure states are.
bool usageLabelLine(std::string_view line) {
    // MG-3929: Claude Code's own report headings (seen in a real report with no figure lines) also count.
    if (line.rfind("You are currently using your subscription to power your Claude Code usage", 0) == 0 ||
        line.rfind("What's contributing to your usage?", 0) == 0)
        return true;
    if (line.rfind("Current session", 0) == 0 || line.rfind("Current week", 0) == 0) return true;
    if (line.size() < 5) return false;
    for (std::size_t i = 0; i < 5; ++i)
        if (std::tolower(static_cast<unsigned char>(line[i])) != "usage"[i]) return false;
    return line.size() == 5 || line[5] == ' ' || line[5] == ':' || line[5] == '\t';
}
}  // namespace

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
    if (!sawWeek) {
        // MG-3908: no weekly line at all. Text with no usage label line looks like a model reply: the usage command may
        // have been sent to the model as a prompt. Empty output stays a plain reader failure.
        bool blank = true, labelled = false;
        std::size_t p = 0;
        while (p <= report.size()) {
            const auto nl = report.find('\n', p);
            const std::string_view line = trimmed(report.substr(p, nl == std::string_view::npos ? std::string_view::npos : nl - p));
            blank = blank && line.find_first_not_of(" \t\r\f\v") == std::string_view::npos;
            labelled = labelled || usageLabelLine(line);
            if (nl == std::string_view::npos) break;
            p = nl + 1;
        }
        if (!blank && !labelled)
            return Error{kModelReplySuspected,
                         "Claude Code answered the usage command with text that looks like a model reply, so the command may "
                         "have been sent to the model as a prompt"};
    }
    if (!week || badWeek || badSession) {
        return Error{kFailed, "figures missing: the usage figures were not found in Claude Code's usage report"};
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
                   const std::vector<std::string>& apiKeyNames, const std::string& rawFile, std::optional<int> exitCode) {
    JsonObject o{{"schema", Json(std::string(kUsageLogSchema))}, {"at", Json(at)}, {"source", Json(std::string(kUsageReaderSource))}};
    // MG-3908: every line names the auth mode of the read.
    o["auth_mode"] = Json(std::string(apiKeyNames.empty() ? "subscription" : "api_key_set"));
    {  // MG-3908 (research): the read's own time in UTC and its exit code
        const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(at));
        char buf[32];
        std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
        o["at_utc"] = Json(std::string(buf));
        o["exit_code"] = exitCode ? Json(static_cast<std::int64_t>(*exitCode)) : Json();
    }
    if (r) {
        o["ok"] = Json(true);
        o["five_hour_percent"] = r.value().fiveHourReported ? Json(r.value().fiveHourPercent) : Json();
        if (!r.value().fiveHourReported) o["five_hour_reported"] = Json(false);  // MG-3769
        o["weekly_percent"] = r.value().weeklyReported ? Json(r.value().weeklyPercent) : Json();
        if (!r.value().weeklyReported) o["weekly_reported"] = Json(false);  // MG-3910
    } else {
        o["ok"] = Json(false);
        o["code"] = Json(r.error().code);
        o["reason"] = Json(r.error().message);
        if (r.error().code == kModelReplySuspected) o["possible_send"] = Json(true);  // MG-3908: counted by the person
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

// ---- MG-3929 ----
std::string usageLoginKey(const std::string& configDir) {
    return sha256Hex("claude-config:" + (configDir.empty() ? std::string("default") : configDir));
}

// MG-4198
std::string usageStateFileName(const std::string& loginKey) {
    return "midigenesis-claude-usage-state-v4-" + loginKey.substr(0, 16) + ".json";
}

namespace {
bool percentOk(double v) { return v >= 0 && v <= 100; }
// "YYYY-MM-DDTHH:MM:SS[.fff]Z" -> seconds since 1970 (UTC); nullopt otherwise.
std::optional<std::int64_t> utcSeconds(const std::string& t) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    if (t.size() < 20 || t.back() != 'Z' || std::sscanf(t.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &se) != 6) return std::nullopt;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60) return std::nullopt;
    // days from civil (Howard Hinnant)
    y -= mo <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const std::int64_t days = static_cast<std::int64_t>(era) * 146097 + static_cast<std::int64_t>(doe) - 719468;
    return days * 86400 + h * 3600 + mi * 60 + se;
}
}  // namespace

namespace {
std::int64_t windowSeconds(bool weekly) { return weekly ? 7 * 86400 : 5 * 3600; }

// MG-4858: a reading made by the program ends a limit when it shows the window below 100%, or when it names no figure for the window
// and the whole window has passed since.
void endLimits(SharedUsage& s, const UsageReading& r) {
    const auto look = [&r](SharedUsage::Limit& l, bool weekly, bool rejected, bool reported, double percent) {
        if (l.from <= 0 || rejected || r.readAt < l.from) return;
        if (reported ? percent < 100 : r.readAt >= l.from + windowSeconds(weekly)) l = {};
    };
    look(s.refused.weekly, true, r.weeklyRejected, r.weeklyReported, r.weeklyPercent);
    look(s.refused.fiveHour, false, r.fiveHourRejected, r.fiveHourReported, r.fiveHourPercent);
}

// The limits a reading names. The record of an earlier version has one reset time: with both limits refused, whose time it is can't be told.
void noteRefusals(SharedUsage& s, const UsageReading& r, std::int64_t latest) {
    const std::int64_t at = std::min(r.readAt, latest);
    const bool both = r.weeklyRejected && r.fiveHourRejected;
    if (r.weeklyRejected) noteRefusedLimit(s, true, at, both && r.shared && r.fiveHourResetsAt == 0 ? 0 : r.resetsAt);
    if (r.fiveHourRejected) noteRefusedLimit(s, false, at, both ? r.fiveHourResetsAt : r.resetsAt);
}
}  // namespace

void noteRefusedLimit(SharedUsage& s, bool weekly, std::int64_t at, std::int64_t resetsAt) {
    SharedUsage::Limit& l = weekly ? s.refused.weekly : s.refused.fiveHour;
    // A known time replaces an unknown one: it is that of the same window or of a later one.
    l.until = resetsAt > 0 ? std::max(l.until, std::min(resetsAt, at + windowSeconds(weekly))) : 0;
    l.from = std::max(l.from, at + 1);
}

SharedUsage::Refused refusedInReply(const StreamUsage& reply, std::int64_t now) {
    SharedUsage s;
    if (reply.weeklyRejected) noteRefusedLimit(s, true, reply.weeklyRejectedAt > 0 ? reply.weeklyRejectedAt : now, reply.weeklyResetsAt);
    if (reply.fiveHourRejected) noteRefusedLimit(s, false, reply.eventAt > 0 ? reply.eventAt : now, reply.fiveHourResetsAt);
    return s.refused;
}

void addRefusedLimits(SharedUsage& s, const SharedUsage::Refused& more) {
    for (const auto window : {&SharedUsage::Refused::weekly, &SharedUsage::Refused::fiveHour}) {
        SharedUsage::Limit& a = s.refused.*window;
        const SharedUsage::Limit& b = more.*window;
        if (b.from <= 0) continue;
        a.until = b.until > 0 ? std::max(a.until, b.until) : 0;
        a.from = std::max(a.from, b.from);
    }
    if (s.reading) endLimits(s, *s.reading);
}

void dropFiguresBeforeLimits(SharedUsage& s, std::int64_t now) {
    if (!s.reading || s.reading->weeklyRejected || s.reading->fiveHourRejected) return;
    for (const SharedUsage::Limit& l : {s.refused.weekly, s.refused.fiveHour})
        if (s.reading && l.holds(now) && s.reading->readAt < l.from) s.reading.reset();
}

std::optional<SharedUsage> parseSharedUsage(std::string_view text, const std::string& loginKey, std::int64_t now,
                                            std::int64_t holdSeconds) {
    auto pj = Json::parse(text);
    if (!pj.ok()) return std::nullopt;
    const Json j = pj.value();
    if (!j.isObject() || (j["schema"].asString() != kUsageSharedSchema && j["schema"].asString() != kUsageSharedSchemaV2) ||
        j["login_sha256"].asString() != loginKey)
        return std::nullopt;
    SharedUsage s;
    if (j["reading"].isObject()) {
        const Json& r = j["reading"];
        UsageReading u;
        u.readAt = r["read_at"].asInt(0);
        u.weeklyReported = r["weekly_reported"].asBool(true);  // MG-3910; an earlier version ignores such a reading and reads for itself
        u.weeklyPercent = u.weeklyReported ? r["weekly_percent"].asDouble(-1) : 0;
        u.fiveHourReported = r["five_hour_reported"].asBool(false);
        u.fiveHourPercent = u.fiveHourReported ? r["five_hour_percent"].asDouble(-1) : 0;
        u.source = r["source"].asString();
        u.weeklyRejected = r["weekly_rejected"].asBool(false);
        u.fiveHourRejected = r["five_hour_rejected"].asBool(false);
        u.resetsAt = r["resets_at"].asInt(0);
        u.shared = true;
        s.status = r["status"].asString();
        const bool okSource = u.source == kUsageReaderSource || u.source == kUsageStreamSource;
        const bool valid = okSource && r["read_at"].isInt() && u.readAt > 0 && percentOk(u.weeklyPercent) &&
                           (u.weeklyReported || u.weeklyRejected || u.fiveHourRejected) &&
                           (!u.fiveHourReported || percentOk(u.fiveHourPercent));
        if (valid && !j["refused"].isObject()) noteRefusals(s, u, now);  // the record of an earlier version
        if (valid && u.readAt - now <= 60 && now - u.readAt <= kUsageShareMaxAgeSeconds) {
            s.reading = u;
        } else if (valid && u.readAt - now > 60 && (u.weeklyRejected || u.fiveHourRejected)) {
            u.readAt = now;  // a rejection dated ahead of this clock still stops; an allowed reading there is dropped
            s.reading = u;
            s.clamped.push_back("reading");
        }
    }
    s.failedReads = std::max<std::int64_t>(0, j["failed_reads"].asInt(0));
    s.failedReadsAtSuccess = std::min(s.failedReads, std::max<std::int64_t>(0, j["failed_reads_at_success"].asInt(0)));
    // FR-014: extra usage holds every run of the login for 24 h; no reading clears it.
    const std::int64_t x = j["extra_usage_at"].asInt(0);
    if (x > 0 && x - now <= 60 && now - x <= kUsageExtraUsageHoldSeconds) s.extraUsageAt = x;
    if (x > 0 && x - now > 60) {
        s.extraUsageAt = now;  // extra usage dated ahead of this clock: held from now, never dropped
        s.clamped.push_back("extra_usage_at");
    }
    const std::int64_t f = j["failed_at"].asInt(0);
    if (f > 0 && f - now <= 60 && now - f <= holdSeconds) {
        s.failedAt = f;  // a failure a little ahead of this clock (another lane's clock) still holds
        s.failureReason = j["failure_reason"].asString();
    } else if (f > 0 && f - now > 60) {
        s.failedAt = now;
        s.failureReason = j["failure_reason"].asString();
        s.clamped.push_back("failed_at");
    }
    // MG-4108 (absent in a /2 file). A due time further ahead than one wait (a broken clock) counts as one wait from now,
    // so a damaged file never blocks the login for ever; the route writes it back once so it runs out. A stop dated ahead of this clock is kept from now.
    s.startSeq = std::max<std::int64_t>(0, j["start_seq"].asInt(0));
    const std::int64_t due = j["next_read_due"].asInt(0);
    if (due > 0 && due - now > kUsageFolderLimitWaitSeconds + 60) {
        s.nextReadDue = now + kUsageFolderLimitWaitSeconds;
        s.clamped.push_back("next_read_due");
    } else if (due > 0) {
        s.nextReadDue = due;
    }
    if (j["open_start"].isObject()) {
        const Json& o = j["open_start"];
        SharedUsage::Start st{o["n"].asInt(0), o["at"].asInt(0), o["lane"].asInt(0), o["pid"].asInt(0)};
        if (st.at > 0 && st.at - now <= 60) {
            s.openStart = st;
        } else if (st.at > 0) {
            st.at = now;  // a start record dated ahead of this clock is waited on from now, then counted
            s.openStart = st;
            s.clamped.push_back("open_start");
        }
    }
    if (j["model_reply_stop"].isObject()) {
        const Json& o = j["model_reply_stop"];
        s.modelReplyStop = SharedUsage::Stop{std::max<std::int64_t>(1, o["at"].asInt(1)), o["lane"].asInt(0)};
    }
    s.readAnew = j["read_anew"].asBool(false);
    if (j["refused"].isObject()) {
        for (const bool weekly : {true, false}) {
            const Json& o = j["refused"][weekly ? "weekly" : "five_hour"];
            if (o.isNull()) continue;
            SharedUsage::Limit& l = weekly ? s.refused.weekly : s.refused.fiveHour;
            l.from = o["from"].asInt(0);
            l.until = std::max<std::int64_t>(0, o["until"].asInt(0));
            if (l.from <= 0 || l.from - now > 60) {  // damaged, or ahead of this clock: held from now
                l.from = now;
                s.clamped.push_back("refused");
            }
            if (l.until > 0) l.until = std::min(l.until, l.from + windowSeconds(weekly));  // never longer than the window itself
        }
    }
    dropFiguresBeforeLimits(s, now);
    // FR-009: no lane uses a reading older than an open start record (that read was started because none was valid).
    if (s.reading && s.openStart && s.reading->readAt < s.openStart->at) s.reading.reset();
    return s;
}

// ---- MG-4108 ----
std::int64_t usageFailuresInRow(const SharedUsage& s) { return std::max<std::int64_t>(0, s.failedReads - s.failedReadsAtSuccess); }

void recordFailedUsageRead(SharedUsage& s, std::int64_t at, const std::string& reason) {
    s.failedReads += 1;
    s.failedAt = at;
    s.failureReason = reason;
    if (usageFailuresInRow(s) >= kUsageFolderLimitFailures) s.nextReadDue = at + kUsageFolderLimitWaitSeconds;
}

SharedUsage stricterUsage(SharedUsage own, const SharedUsage& old) {
    if (old.reading && (old.reading->weeklyRejected || old.reading->fiveHourRejected))
        own = mergeSharedReading(own, *old.reading, old.status);
    const std::int64_t inRow = std::max(usageFailuresInRow(own), usageFailuresInRow(old));
    own.failedReads = std::max(own.failedReads, old.failedReads);
    own.failedReadsAtSuccess = own.failedReads - inRow;
    if (old.failedAt > own.failedAt) {
        own.failedAt = old.failedAt;
        own.failureReason = old.failureReason;
    }
    own.nextReadDue = std::max(own.nextReadDue, old.nextReadDue);
    own.startSeq = std::max(own.startSeq, old.startSeq);
    if (old.modelReplyStop && (!own.modelReplyStop || old.modelReplyStop->at < own.modelReplyStop->at)) own.modelReplyStop = old.modelReplyStop;
    if (old.extraUsageAt > own.extraUsageAt) {
        own.extraUsageAt = old.extraUsageAt;
        own.extraUsageNote = old.extraUsageNote;
    }
    own.readAnew = own.readAnew || old.readAnew;
    for (const auto window : {&SharedUsage::Refused::weekly, &SharedUsage::Refused::fiveHour}) {
        SharedUsage::Limit& a = own.refused.*window;
        const SharedUsage::Limit& b = old.refused.*window;
        if (b.from <= 0) continue;
        a.until = a.from > 0 && (a.until == 0 || b.until == 0) ? 0 : std::max(a.until, b.until);
        a.from = std::max(a.from, b.from);
    }
    return own;
}

std::optional<Error> refusedLimit(const SharedUsage& s, std::int64_t now) {
    const bool weekly = s.refused.weekly.holds(now);
    if (!weekly && !s.refused.fiveHour.holds(now)) return std::nullopt;
    const std::int64_t until = weekly ? s.refused.weekly.until : s.refused.fiveHour.until;
    return Error{weekly ? "cli.usage.weekly_stop" : "cli.usage.five_hour_pause",
                 std::string("Claude Code refused a send because the ") + (weekly ? "weekly" : "five-hour") + " limit is used up. " +
                     (until > 0 ? "It is reset at " + usageTimeText(until) + ". Nothing is sent before that, unless Claude Code's own report shows less than 100% earlier"
                                : std::string("The reset time is not known. Nothing is sent until Claude Code's own report shows less than 100%")) +
                     ". Figures you type in do not change this. To read the report, press Send in the send window or use --auto-usage. Nothing was started"};
}

UsageStep decideUsageStep(const std::optional<SharedUsage>& s, std::int64_t charged, std::int64_t now, std::int64_t readLimitSeconds) {
    if (!s) return UsageStep::Read;
    if (s->reading || s->extraUsageAt > 0) return UsageStep::Use;
    if (s->modelReplyStop) return UsageStep::Stopped;
    if (s->failedReads > std::max(charged, s->failedReadsAtSuccess)) return UsageStep::Charge;
    if (s->openStart) return now - s->openStart->at <= readLimitSeconds + kUsageStartGraceSeconds ? UsageStep::Wait : UsageStep::CountDead;
    if (usageFailuresInRow(*s) >= kUsageFolderLimitFailures && now < s->nextReadDue) return UsageStep::FolderLimit;
    if (s->failedAt > 0) return UsageStep::Wait;
    return UsageStep::Read;
}

std::string usageTimeText(std::int64_t t) {
    char utc[32], est[16];
    const std::tm a = platform::utcCalendar(static_cast<std::time_t>(t));
    std::strftime(utc, sizeof utc, "%Y-%m-%d %H:%M:%S", &a);
    const std::tm b = platform::utcCalendar(static_cast<std::time_t>(t - 5 * 3600));  // EST (UTC-5)
    std::strftime(est, sizeof est, "%H:%M", &b);
    return std::string(utc) + " UTC (" + est + " EST)";
}

std::string usageFailuresText(const SharedUsage& s) {
    return std::to_string(usageFailuresInRow(s)) + " failed usage read" + (usageFailuresInRow(s) == 1 ? "" : "s") +
           " in a row for this login (after " + std::to_string(kUsageFolderLimitFailures) + " no read starts for 30 minutes)";
}

std::string usageFolderLimitText(const SharedUsage& s, std::int64_t now) {
    return usageFailuresText(s) + ", so no usage read starts until " + usageTimeText(s.nextReadDue) + " (in " +
           std::to_string((std::max<std::int64_t>(0, s.nextReadDue - now) + 59) / 60) +
           " min), then one single read; nothing is sent meanwhile. A person can wait" + usageOrTypeIt(s);
}

std::string usageOrTypeIt(const SharedUsage& s) {
    if (s.readAnew) return "; figures typed in are not enough, because the record of this login's usage was lost";
    return ", or enter a reading with `midigenesis_ws factory usage --run DIR --five-hour P --weekly P`";
}

std::string usageFolderStopText(const SharedUsage& s) {
    return "a usage read of this login answered at " + usageTimeText(s.modelReplyStop ? s.modelReplyStop->at : 0) + " (lane " +
           std::to_string(s.modelReplyStop ? s.modelReplyStop->lane : 0) +
           ") with text that looks like a model reply, so every usage read of this login is stopped until a person clears it "
           "(" + usageFailuresText(s) + "; no read is due before then). A person can check usage-log.jsonl for the possible "
           "send, then run `midigenesis_ws factory usage --clear-suspected`";
}

std::string sharedUsageText(const SharedUsage& s, const std::string& loginKey) {
    Json j(JsonObject{{"schema", Json(std::string(kUsageSharedSchema))}, {"login_sha256", Json(loginKey)}});
    if (s.reading) {
        const UsageReading& u = *s.reading;
        Json r(JsonObject{{"read_at", Json(u.readAt)}, {"weekly_percent", u.weeklyReported ? Json(u.weeklyPercent) : Json()},
                          {"five_hour_reported", Json(u.fiveHourReported)},
                          {"five_hour_percent", u.fiveHourReported ? Json(u.fiveHourPercent) : Json()},
                          {"source", Json(u.source)}, {"weekly_rejected", Json(u.weeklyRejected)},
                          {"five_hour_rejected", Json(u.fiveHourRejected)}});
        if (!u.weeklyReported) r["weekly_reported"] = Json(false);
        if (u.resetsAt > 0) r["resets_at"] = Json(u.resetsAt);
        if (!s.status.empty()) r["status"] = Json(s.status);
        j["reading"] = r;
    }
    if (s.failedReads > 0) {
        j["failed_reads"] = Json(s.failedReads);
        j["failed_reads_at_success"] = Json(s.failedReadsAtSuccess);
    }
    if (s.startSeq > 0) j["start_seq"] = Json(s.startSeq);
    if (s.nextReadDue > 0) j["next_read_due"] = Json(s.nextReadDue);
    if (s.openStart)
        j["open_start"] = Json(JsonObject{{"n", Json(s.openStart->n)}, {"at", Json(s.openStart->at)},
                                          {"lane", Json(s.openStart->lane)}, {"pid", Json(s.openStart->pid)}});
    if (s.modelReplyStop) j["model_reply_stop"] = Json(JsonObject{{"at", Json(s.modelReplyStop->at)}, {"lane", Json(s.modelReplyStop->lane)}});
    if (s.readAnew) j["read_anew"] = Json(true);
    if (s.refused.weekly.from > 0) j["refused"]["weekly"] = Json(JsonObject{{"from", Json(s.refused.weekly.from)}, {"until", Json(s.refused.weekly.until)}});
    if (s.refused.fiveHour.from > 0) j["refused"]["five_hour"] = Json(JsonObject{{"from", Json(s.refused.fiveHour.from)}, {"until", Json(s.refused.fiveHour.until)}});
    if (s.extraUsageAt > 0 && s.extraUsageNote.empty()) j["extra_usage_at"] = Json(s.extraUsageAt);
    if (s.failedAt > 0) {
        j["failed_at"] = Json(s.failedAt);
        j["failure_reason"] = Json(s.failureReason);
    }
    return j.dump() + "\n";
}

SharedUsage mergeSharedReading(const std::optional<SharedUsage>& old, const UsageReading& incoming, const std::string& status) {
    SharedUsage out = old.value_or(SharedUsage{});
    UsageReading in = incoming;
    in.shared = false;
    noteRefusals(out, incoming, in.readAt);
    endLimits(out, in);
    if (out.reading) {
        endLimits(out, *out.reading);  // it can be newer than the refusal that comes in
        const UsageReading& o = *out.reading;
        if (o.readAt > in.readAt) return out;                                       // an older figure never replaces
        // Same time: the higher counts, and a rejection is never lost to a higher allowed figure.
        const bool inRejected = in.weeklyRejected || in.fiveHourRejected;
        if (o.readAt == in.readAt && !inRejected && (o.weeklyRejected || o.fiveHourRejected || o.weeklyPercent > in.weeklyPercent))
            return out;
    }
    out.reading = in;
    out.status = status;
    return out;
}

UsageReading ownReportBeside(const UsageReading& own, const UsageReading& inFile) {
    const bool refusal = inFile.weeklyRejected || inFile.fiveHourRejected;
    const bool ownRefusal = own.weeklyRejected || own.fiveHourRejected;
    if (inFile.readAt <= own.readAt && (ownRefusal || !refusal)) return own;
    if (own.fiveHourReported && !inFile.fiveHourReported && !refusal) {
        UsageReading u = own;
        if (inFile.weeklyReported && (!u.weeklyReported || inFile.weeklyPercent > u.weeklyPercent)) {
            u.weeklyPercent = inFile.weeklyPercent;
            u.weeklyReported = true;
        }
        return u;
    }
    UsageReading u = inFile;
    u.shared = true;
    return u;
}

std::optional<StreamUsage> readingFromStream(std::string_view raw) {
    std::optional<StreamUsage> out;
    std::size_t pos = 0;
    while (pos < raw.size()) {
        const auto nl = raw.find('\n', pos);
        const std::string_view line = raw.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos);
        pos = nl == std::string_view::npos ? raw.size() : nl + 1;
        if (line.find("rate_limit_event") == std::string_view::npos) continue;
        auto pj = Json::parse(line);
        if (!pj.ok()) continue;
        const Json j = pj.value();
        if (!j.isObject() || j["type"].asString() != "rate_limit_event" || !j["rate_limit_info"].isObject()) continue;
        if (!out) out = StreamUsage{};
        const Json& info = j["rate_limit_info"];
        const auto at = utcSeconds(j["written_at"].asString());
        if (at) out->eventAt = *at;
        // FR-014: extra usage in any event, also one without a weekly window; never cleared by a later one.
        if (info["isUsingOverage"].isBool() && info["isUsingOverage"].asBool(false)) out->usingOverage = true;
        const bool hasWeek = info["unifiedWindows"].isObject() && info["unifiedWindows"]["seven_day"].isObject();
        const Json week = hasWeek ? info["unifiedWindows"]["seven_day"] : Json();
        const std::string windowStatus = hasWeek && week["status"].isString() ? week["status"].asString() : std::string();
        const std::string eventStatus = info["status"].isString() ? info["status"].asString() : std::string();
        const std::string type = info["rateLimitType"].isString() ? info["rateLimitType"].asString() : std::string();
        if (eventStatus == "rejected" || windowStatus == "rejected") {  // MG-4047: the last rejection, whatever else holds
            out->rejected = true;
            out->rejectedType = type;
            out->rejectedResetsAt = info["resetsAt"].isNumber() ? static_cast<std::int64_t>(info["resetsAt"].asDouble(0)) : 0;
        }
        // MG-4858: noted before anything below can skip the event.
        const bool weeklyRejected = windowStatus == "rejected" || (eventStatus == "rejected" && type == "seven_day");
        if (weeklyRejected) {
            const Json reset = hasWeek && week["resetsAt"].isNumber() ? week["resetsAt"] : type == "seven_day" ? info["resetsAt"] : Json();
            out->weeklyRejected = true;
            out->weeklyRejectedAt = at.value_or(0);
            out->weeklyResetsAt = reset.isNumber() ? static_cast<std::int64_t>(reset.asDouble(0)) : 0;
        }
        if (eventStatus == "rejected" && type == "five_hour") {
            out->fiveHourRejected = true;  // the five-hour pause until its reset, never the weekly stop
            out->fiveHourResetsAt = info["resetsAt"].isNumber() ? static_cast<std::int64_t>(info["resetsAt"].asDouble(0)) : 0;
        }
        const auto known = [](const std::string& v) { return v == "allowed" || v == "allowed_warning" || v == "rejected"; };
        const std::string status = !windowStatus.empty() ? windowStatus : eventStatus;
        if (!known(status) || (!eventStatus.empty() && !known(eventStatus))) {
            out->unknownStatus = true;  // FR-009: no reading, never shared, the run does not end
            continue;
        }
        // seven_day_opus, seven_day_sonnet: one model family only. The login's weekly figure counts as usual; MG-4047 stops that
        // model's run from the refused reply itself (rejected, rejectedType).
        if (eventStatus == "rejected" && !weeklyRejected && type != "five_hour" && type != "seven_day_opus" && type != "seven_day_sonnet") {
            out->unknownStatus = true;  // rejected with no readable type: no reading; a normal read follows
            continue;
        }
        if (!hasWeek || !week["utilization"].isNumber() || !at) continue;
        double u = week["utilization"].asDouble(-1);
        if (!std::isfinite(u) || u < 0) continue;  // malformed
        if (u > 1) u = 1;                          // FR-015: above 1 counts as 100%
        UsageReading r;
        r.weeklyPercent = u * 100;
        r.fiveHourReported = false;
        r.fiveHourPercent = 0;
        r.readAt = *at;
        r.source = kUsageStreamSource;
        r.weeklyRejected = weeklyRejected;
        if (weeklyRejected) r.resetsAt = out->weeklyResetsAt;
        out->reading = r;
        out->status = status;
    }
    if (out) {
        if (out->unknownStatus) {
            out->reading.reset();
            out->status.clear();
        } else if (out->reading) {
            out->reading->fiveHourRejected = out->fiveHourRejected;
            out->reading->fiveHourResetsAt = out->fiveHourResetsAt;
            if (out->fiveHourRejected && !out->reading->weeklyRejected) out->reading->resetsAt = out->fiveHourResetsAt;
        }
        if (out->reading) out->reading->usingOverage = out->usingOverage;
    }
    return out;
}

}  // namespace mg::ai
