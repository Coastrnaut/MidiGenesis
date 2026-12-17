// MG-3662: the usage reader's Qt-free parts (parser, arguments, due rule, log entry). Planted report texts only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>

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
    EXPECT(failed(parseUsageReport("Error: not logged in\n", 1)));
}

void argsCase() {
    const auto a = usageReportArgs();
    EXPECT(std::find(a.begin(), a.end(), "--bare") == a.end());
    EXPECT(a.size() >= 2 && a[0] == "-p" && a[1] == "/usage");
    for (const char* f : {"--setting-sources", "--settings", "--tools", "--strict-mcp-config", "--no-session-persistence"})
        EXPECT(std::find(a.begin(), a.end(), f) != a.end());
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
}
}  // namespace

MG_TEST_MAIN_ARGS(cli_usage_reader_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which != "all") {
        std::printf("usage: cli_usage_reader_check all\n");
        return 2;
    }
    parseCases();
    argsCase();
    dueCase();
    logCase();
    if (g_fail) return 1;
    std::printf("cli_usage_reader_check: OK (all)\n");
    return 0;
}
