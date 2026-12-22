// MG-3662: the usage reader's Qt-free parts (parser, arguments, due rule, log entry). Planted report texts only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/cli_usage_reader.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

bool failed(const Result<UsageReading>& r) { return !r && r.error().code == "cli.usage.reader_failed"; }
bool suspected(const Result<UsageReading>& r) { return !r && r.error().code == "cli.usage.reader_model_reply_suspected"; }

// MG-3908: the classification of output with no weekly line.
void classifyCases() {
    const std::string prose = "I can help you check your usage. The /usage command shows how much of your plan you have used.\n";
    EXPECT(suspected(parseUsageReport(prose, 1)));
    EXPECT(suspected(parseUsageReport("Sure! Here is a summary of /usage:\n- you have used some of your plan\n", 1)));
    EXPECT(failed(parseUsageReport("", 1)));                      // empty: a plain failure
    EXPECT(failed(parseUsageReport("  \r\n\n\t\n", 1)));          // blank
    EXPECT(failed(parseUsageReport("Usage\nnot yet\n", 1)));      // the report heading, no figures (MG-3773 transient)
    EXPECT(failed(parseUsageReport("usage report busy: another read is in progress", 1)));
    EXPECT(failed(parseUsageReport("Usage: try again\n", 1)));
    EXPECT(failed(parseUsageReport("Current session: 5%\n", 1)));  // a label, no weekly line
    EXPECT(failed(parseUsageReport("  Current week (Opus): 12%\n", 1)));
    EXPECT(suspected(parseUsageReport("Usages vary by plan.\n", 1)));  // "usage" must be the whole first word
    // A weekly line that is present but unreadable is a broken report, not a model reply.
    EXPECT(failed(parseUsageReport("Here you go\nCurrent week (all models): lots\n", 1)));
    // The two good forms: week only (as printed by `claude -p /usage` on 2.1.353) and session and week.
    auto w = parseUsageReport("Current week (all models): 0% used \xC2\xB7 day 5 of 7 \xC2\xB7 resets Dec 24, 4pm\n", 3);
    EXPECT(w && !w.value().fiveHourReported && w.value().weeklyPercent == 0);
    auto sw = parseUsageReport("Current session: 12% used\nCurrent week (all models): 34% used\n", 3);
    EXPECT(sw && sw.value().fiveHourReported && sw.value().fiveHourPercent == 12 && sw.value().weeklyPercent == 34);
    // The log line: auth mode on every line, possible_send on a suspected reply only.
    const Json s = usageLogEntry(parseUsageReport(prose, 4), 4, std::nullopt, {}, "usage-raw-x.txt");
    EXPECT(s["possible_send"].isBool() && s["possible_send"].asBool(false) && s["auth_mode"].asString() == "subscription" &&
           s["code"].asString() == "cli.usage.reader_model_reply_suspected" && s["raw_file"].asString() == "usage-raw-x.txt");
    EXPECT(s.dump().find("I can help") == std::string::npos);  // never the text
    const Json f = usageLogEntry(parseUsageReport("", 4), 4, std::nullopt);
    EXPECT(!f.contains("possible_send") && f["auth_mode"].asString() == "subscription");
    const Json k = usageLogEntry(Result<UsageReading>(Error{"cli.usage.api_key_set", "x"}), 4, std::nullopt, {"ANTHROPIC_API_KEY"});
    EXPECT(k["auth_mode"].asString() == "api_key_set" && !k.contains("possible_send"));
    EXPECT(usageLogEntry(sw, 4, std::nullopt)["auth_mode"].asString() == "subscription");
    // Research (MG-3908): each line carries its UTC time and the exit code (null when there was none).
    const Json t = usageLogEntry(sw, 1797735600, std::nullopt, {}, std::string(), 0);
    EXPECT(t["at_utc"].asString() == "2026-12-20T03:00:00Z" && t["exit_code"].asInt(-1) == 0);
    EXPECT(usageLogEntry(parseUsageReport("", 4), 4, std::nullopt, {}, std::string(), 3)["exit_code"].asInt(-1) == 3);
    EXPECT(k["exit_code"].isNull());
}

void parseCases() {
    const std::string ok = "Usage\nCurrent session: 40% used\nresets 3pm\nCurrent week (all models): 50% used\n";
    auto r = parseUsageReport(ok, 1000);
    EXPECT(r);
    if (r) {
        EXPECT(r.value().fiveHourPercent == 40 && r.value().weeklyPercent == 50);
        EXPECT(r.value().readAt == 1000 && r.value().source == "claude /usage");
        EXPECT(validateUsageReading(r.value()));
    }
    auto crlf = parseUsageReport("Current week (all models): 79%\r\nCurrent session: 41.5%\r\n", 5);
    EXPECT(crlf && crlf.value().fiveHourPercent == 41.5 && crlf.value().weeklyPercent == 79);
    EXPECT(failed(parseUsageReport("Current session: 40%\n", 1)));                                       // week missing
    EXPECT(failed(parseUsageReport("Current session: 141%\nCurrent week (all models): 5%\n", 1)));      // out of range
    EXPECT(failed(parseUsageReport("Current session: -3%\nCurrent week (all models): 5%\n", 1)));
    EXPECT(failed(parseUsageReport("Current session: lots\nCurrent week (all models): 5%\n", 1)));      // not a number
    EXPECT(failed(parseUsageReport("", 1)));
    // MG-3908: text with no usage label at all is a suspected model reply (never retried), the conservative reading.
    EXPECT(suspected(parseUsageReport("Error: not logged in\n", 1)));
    EXPECT(r && r.value().fiveHourReported);
    // MG-3769 (owner decision 322): a weekly-only report (no session line at all) is a valid reading without a five-hour
    // figure; a session line that is present but unreadable still fails, and so does a report without a weekly figure.
    auto weekly = parseUsageReport("Usage\nCurrent week (all models): 30% used\nCurrent week (Opus): 12%\n", 9);
    EXPECT(weekly && !weekly.value().fiveHourReported && weekly.value().weeklyPercent == 30 && validateUsageReading(weekly.value()));
    EXPECT(failed(parseUsageReport("Current session: soon\nCurrent week (all models): 30%\n", 1)));  // session line malformed
    EXPECT(failed(parseUsageReport("Current session: lots\nCurrent session: 5%\nCurrent week (all models): 5%\n", 1)));
    EXPECT(failed(parseUsageReport("Usage\nCurrent week (Opus): 12%\n", 1)));  // no all-models weekly figure
    const Json wl = usageLogEntry(weekly, 9, std::nullopt);
    EXPECT(wl["five_hour_reported"].isBool() && !wl["five_hour_reported"].asBool(true) && wl["five_hour_percent"].isNull() &&
           wl["weekly_percent"].asDouble(-1) == 30);
}

void argsCase() {
    // MG-3908: exactly `-p /usage`; the send path's isolation flags made Claude Code 2.1.353 send "/usage" to the model.
    const auto a = usageReportArgs();
    EXPECT(a == (std::vector<std::string>{"-p", "/usage"}));
    EXPECT(std::find(a.begin(), a.end(), "--bare") == a.end());
}

void dueCase() {
    EXPECT(readingDue(std::nullopt, 100));
    UsageReading r{10, 10, 1000, "claude /usage"};
    EXPECT(!readingDue(r, 1000 + 600));
    EXPECT(readingDue(r, 1000 + 601));
    EXPECT(runReadingDue(std::nullopt, 100));
    EXPECT(!runReadingDue(r, 1000 + 299));
    EXPECT(runReadingDue(r, 1000 + 300));
}

void logCase() {
    const std::string report = "Current session: 40%\nCurrent week (all models): 50%\nACCOUNT-SECRET-LINE\n";
    const Json ok = usageLogEntry(parseUsageReport(report, 7), 7, 12);
    const std::string s = ok.dump();
    EXPECT(s.find("mg.cli_usage_reading/1") != std::string::npos);
    EXPECT(s.find("\"delivered\":12") != std::string::npos || s.find("\"delivered\": 12") != std::string::npos);
    EXPECT(s.find("ACCOUNT-SECRET-LINE") == std::string::npos);  // never the report text
    const Json bad = usageLogEntry(Result<UsageReading>(Error{"cli.usage.api_key_set", "x"}), 8, std::nullopt, {"ANTHROPIC_API_KEY"});
    const std::string b = bad.dump();
    EXPECT(b.find("cli.usage.api_key_set") != std::string::npos && b.find("ANTHROPIC_API_KEY") != std::string::npos);
    EXPECT(b.find("delivered") == std::string::npos);
    EXPECT(!bad.contains("raw_file"));
    // MG-3773: a failure whose report text was kept names the file.
    const Json kept = usageLogEntry(Result<UsageReading>(Error{"cli.usage.reader_failed", "x"}), 9, std::nullopt, {},
                                    "usage-raw-20261220T030000Z.txt");
    EXPECT(kept["raw_file"].asString() == "usage-raw-20261220T030000Z.txt");
}

// MG-3773 AC-3: the kept report text is masked and capped.
void maskCase() {
    const std::string planted =
        "Current session: 12%\nCurrent week (all models): 30%\nSigned in as jane.doe+f200@example.co.uk (Max plan)\n"
        "token sk-ant-oat01-AbCdEf123 and abcdEFGH1234ijklMNOP5678qrst end\nshort-id abc123 and model claude-opus-4-1\n";
    const std::string m = maskUsageReport(planted);
    EXPECT(m.find("jane.doe") == std::string::npos && m.find("example.co.uk") == std::string::npos);
    EXPECT(m.find("sk-ant") == std::string::npos && m.find("abcdEFGH1234") == std::string::npos);
    EXPECT(m.find("[email]") != std::string::npos && m.find("[token]") != std::string::npos);
    EXPECT(m.find("Current session: 12%") != std::string::npos && m.find("Current week (all models): 30%") != std::string::npos);
    EXPECT(m.find("abc123") != std::string::npos && m.find("claude-opus-4-1") != std::string::npos);  // short runs stay
    const std::string big(kUsageRawCapBytes + 100, 'x');
    const std::string cut = maskUsageReport(big);
    EXPECT(cut.size() == kUsageRawCapBytes + std::string("\n[cut at 64 KiB]\n").size() && cut.find("[cut at 64 KiB]") != std::string::npos);
    EXPECT(maskUsageReport("").empty());
    EXPECT(usageRawFileName(1797735600) == "usage-raw-20261220T030000Z.txt");
}
}  // namespace

MG_TEST_MAIN_ARGS(cli_usage_reader_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which != "all") {
        std::printf("usage: cli_usage_reader_check all\n");
        return 2;
    }
    parseCases();
    classifyCases();
    argsCase();
    dueCase();
    logCase();
    maskCase();
    if (g_fail) return 1;
    std::printf("cli_usage_reader_check: OK (all)\n");
    return 0;
}
