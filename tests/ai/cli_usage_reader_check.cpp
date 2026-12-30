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
// MG-3929 AC-4: Claude Code's own heading lines without figures are a reader failure ("figures missing"), retried;
// other unlabelled text stays a suspected model reply. The recorded shape, rewritten with no personal data.
void headingCases() {
    const std::string shape =
        "You are currently using your subscription to power your Claude Code usage\n\nWhat's contributing to your usage?\n"
        "Approximate \xC2\xB7 sessions on this machine only\nLast 24h \xC2\xB7 120 requests \xC2\xB7 9 sessions\n"
        "  60%  Long sessions that stay open for many hours\n";
    auto r = parseUsageReport(shape, 1);
    EXPECT(failed(r) && r.error().message.rfind("figures missing", 0) == 0);
    EXPECT(failed(parseUsageReport("What's contributing to your usage?\r\n", 1)));
    EXPECT(suspected(parseUsageReport("You are welcome! Your usage looks fine.\n", 1)));
    EXPECT(suspected(parseUsageReport("  60%  Long sessions that stay open\nLast 24h: 120 requests\n", 1)));
    static_assert(kUsageReadTimeoutSeconds == 300 && kUsageLockWaitSeconds == 390 && kUsageShareMaxAgeSeconds == 300 &&
                      kUsageFailureHoldSeconds == 60,
                  "the waiting times of the usage reader");
}

UsageReading reading(double week, std::int64_t at, const char* source = kUsageReaderSource) {
    UsageReading u;
    u.weeklyPercent = week;
    u.fiveHourReported = false;
    u.readAt = at;
    u.source = source;
    return u;
}

// MG-3929 AC-2/AC-3: the shared file: valid within 300 s of its source time, for its own login only; damaged, stale,
// future-dated and other-login files are ignored; no key text or path is stored.
void sharedCases() {
    const std::string key = usageLoginKey("D:/logins/second/.claude-b");
    EXPECT(key.size() == 64 && key != usageLoginKey("") && key == usageLoginKey("D:/logins/second/.claude-b"));
    SharedUsage s;
    s.reading = reading(42, 1000);
    const std::string text = sharedUsageText(s, key);
    EXPECT(text.find("someone") == std::string::npos && text.find(".claude-b") == std::string::npos);
    auto ok = parseSharedUsage(text, key, 1300);
    EXPECT(ok && ok->reading && ok->reading->weeklyPercent == 42 && ok->reading->readAt == 1000 && ok->reading->shared &&
           !ok->reading->fiveHourReported);
    // MG-3910 FR-015: a five-hour rejection that came without a weekly figure is kept as unknown, in the file and in the log line.
    SharedUsage alone;
    alone.reading = reading(0, 1000, kUsageStreamSource);
    alone.reading->weeklyReported = false;
    EXPECT(!validateUsageReading(*alone.reading) && !parseSharedUsage(sharedUsageText(alone, key), key, 1100)->reading);  // nothing known: no reading
    alone.reading->fiveHourRejected = true;
    const std::string unknown = sharedUsageText(alone, key);
    EXPECT(unknown.find("\"weekly_percent\":null") != std::string::npos && unknown.find("\"weekly_reported\":false") != std::string::npos);
    auto back = parseSharedUsage(unknown, key, 1100);
    EXPECT(back && back->reading && back->reading->fiveHourRejected && !back->reading->weeklyReported && validateUsageReading(*back->reading));
    const Json line = usageLogEntry(*alone.reading, 9, std::nullopt);
    EXPECT(line["weekly_percent"].isNull() && !line["weekly_reported"].asBool(true));
    EXPECT(text.find("weekly_reported") == std::string::npos);  // with a figure the file is as before
    auto stale = parseSharedUsage(text, key, 1301);
    EXPECT(stale && !stale->reading);
    auto future = parseSharedUsage(text, key, 900);
    EXPECT(future && !future->reading);
    EXPECT(!parseSharedUsage(text, usageLoginKey(""), 1100));                // another login
    EXPECT(!parseSharedUsage(text.substr(0, text.size() / 2), key, 1100));  // damaged
    EXPECT(!parseSharedUsage("", key, 1100));
    SharedUsage bad;
    bad.reading = reading(140, 1000);
    auto b = parseSharedUsage(sharedUsageText(bad, key), key, 1100);
    EXPECT(b && !b->reading);  // a figure outside 0..100 is never used
    // A report without figures: its time and reason, never a figure; held for 60 s.
    SharedUsage f;
    f.failedAt = 2000;
    f.failureReason = "figures missing";
    const std::string ft = sharedUsageText(f, key);
    EXPECT(ft.find("weekly_percent") == std::string::npos);
    auto held = parseSharedUsage(ft, key, 2060);
    EXPECT(held && !held->reading && held->failedAt == 2000);
    auto free = parseSharedUsage(ft, key, 2061);
    EXPECT(free && free->failedAt == 0);
    // MG-3929 FR-016: a file of the first schema (with its limit_reached) is ignored, so it never ends a run.
    std::string old1 = text;
    old1.replace(old1.find("mg.cli_usage_shared/3"), 21, "mg.cli_usage_shared/1");
    EXPECT(!parseSharedUsage(old1, key, 1100));
    // FR-014: extra usage is kept for 24 h from its time, and a newer reading never clears it.
    SharedUsage x;
    x.extraUsageAt = 5000;
    auto xs = mergeSharedReading(parseSharedUsage(sharedUsageText(x, key), key, 5100), reading(10, 5100), "allowed");
    EXPECT(xs.extraUsageAt == 5000 && xs.reading && xs.reading->weeklyPercent == 10);
    auto xh = parseSharedUsage(sharedUsageText(xs, key), key, 5000 + kUsageExtraUsageHoldSeconds);
    EXPECT(xh && xh->extraUsageAt == 5000);
    auto xf = parseSharedUsage(sharedUsageText(xs, key), key, 5001 + kUsageExtraUsageHoldSeconds);
    EXPECT(xf && xf->extraUsageAt == 0);
    // The failed-read number is kept past the 60 s hold (time does not decide it), with its value at the last good read.
    SharedUsage c;
    c.failedAt = 2000;
    c.failedReads = 3;
    c.failedReadsAtSuccess = 1;
    auto cs = parseSharedUsage(sharedUsageText(c, key), key, 9000);
    EXPECT(cs && cs->failedAt == 0 && cs->failedReads == 3 && cs->failedReadsAtSuccess == 1);
    auto cm = mergeSharedReading(cs, reading(5, 9000), "allowed");
    EXPECT(cm.failedReads == 3 && cm.failedReadsAtSuccess == 1);  // a reply's figure leaves the count to the reads
    // Research point 4: a /2 file without the number (as an earlier build of this drop wrote it) counts no failure.
    std::string noCount = sharedUsageText(c, key);
    noCount.replace(noCount.find("\"failed_reads\""), 14, "\"unused_field\"");
    auto nc = parseSharedUsage(noCount, key, 9000);
    EXPECT(nc && nc->failedReads == 0 && nc->failedReadsAtSuccess == 0);
    // A rejection is written and read back.
    SharedUsage w;
    w.reading = reading(80, 1000);
    w.reading->weeklyRejected = true;
    auto wr = parseSharedUsage(sharedUsageText(w, key), key, 1100);
    EXPECT(wr && wr->reading && wr->reading->weeklyRejected && !wr->reading->fiveHourRejected);
}

// MG-4108: the folder limit, the start record and the folder stop (data-model.md, every row of the decision).
void folderCases() {
    const std::string key = usageLoginKey("");
    const std::int64_t t = 1'800'000'000, lim = 300;
    // A /2 file (MG-3929) is still read: its reading and counters, no start record, due time or stop.
    SharedUsage v2;
    v2.reading = reading(20, t);
    v2.failedReads = 5;
    v2.failedReadsAtSuccess = 2;
    std::string v2t = sharedUsageText(v2, key);
    v2t.replace(v2t.find("mg.cli_usage_shared/3"), 21, kUsageSharedSchemaV2);
    auto p2 = parseSharedUsage(v2t, key, t + 10);
    EXPECT(p2 && p2->reading && p2->failedReads == 5 && p2->startSeq == 0 && !p2->openStart && p2->nextReadDue == 0 && !p2->modelReplyStop);
    // Round trip of the new fields; no path or account text.
    SharedUsage a;
    a.failedReads = 9;
    a.failedReadsAtSuccess = 1;
    a.startSeq = 9;
    a.nextReadDue = t + 1800;
    a.openStart = SharedUsage::Start{10, t, 3, 4242};
    a.modelReplyStop = SharedUsage::Stop{t - 5, 2};
    auto ar = parseSharedUsage(sharedUsageText(a, key), key, t);
    EXPECT(ar && ar->startSeq == 9 && ar->nextReadDue == t + 1800 && ar->openStart && ar->openStart->n == 10 &&
           ar->openStart->pid == 4242 && ar->modelReplyStop && ar->modelReplyStop->lane == 2);
    // The stop never expires (also 24 h later); a due time far ahead counts as one wait from now; a start record dated
    // ahead of this clock is waited on from now (research check of 9cf024f13f: a stop is never dropped as "future").
    auto late = parseSharedUsage(sharedUsageText(a, key), key, t + 86400);
    EXPECT(late && late->modelReplyStop);
    SharedUsage far;
    far.nextReadDue = t + 99999;
    far.openStart = SharedUsage::Start{1, t + 120, 1, 1};
    auto fr = parseSharedUsage(sharedUsageText(far, key), key, t);
    EXPECT(fr && fr->nextReadDue == t + kUsageFolderLimitWaitSeconds && fr->openStart && fr->openStart->at == t &&
           fr->clamped == std::vector<std::string>({"next_read_due", "open_start"}));
    EXPECT(sharedUsageText(*fr, key).find("clamped") == std::string::npos);  // in memory only
    // Notes that say stop, dated far ahead, are kept from now; an allowed reading there is dropped; within 60 s nothing
    // is changed.
    SharedUsage stops;
    stops.extraUsageAt = t + 5000;
    stops.failedAt = t + 5000;
    stops.failureReason = "planted";
    UsageReading rej = reading(10, t + 5000);
    rej.fiveHourRejected = true;
    stops.reading = rej;
    auto ahead = parseSharedUsage(sharedUsageText(stops, key), key, t, 60);
    EXPECT(ahead && ahead->extraUsageAt == t && ahead->failedAt == t && ahead->reading && ahead->reading->fiveHourRejected &&
           ahead->reading->readAt == t && ahead->clamped.size() == 3);
    SharedUsage allowFuture;
    allowFuture.reading = reading(10, t + 5000);
    auto af = parseSharedUsage(sharedUsageText(allowFuture, key), key, t);
    EXPECT(af && !af->reading && af->clamped.empty());
    SharedUsage near;
    near.extraUsageAt = t + 50;
    near.failedAt = t + 50;
    auto nr = parseSharedUsage(sharedUsageText(near, key), key, t, 60);
    EXPECT(nr && nr->extraUsageAt == t + 50 && nr->failedAt == t + 50 && nr->clamped.empty());
    // No reading older than an open start record is used.
    SharedUsage older;
    older.reading = reading(10, t - 20);
    older.openStart = SharedUsage::Start{1, t - 10, 1, 1};
    auto ol = parseSharedUsage(sharedUsageText(older, key), key, t);
    EXPECT(ol && !ol->reading);

    // Eight failures in a row: the eighth sets the due time 30 minutes later; a failure after the wait sets the next.
    SharedUsage f;
    for (int i = 0; i < 7; ++i) recordFailedUsageRead(f, t + i * 61, "x");
    EXPECT(usageFailuresInRow(f) == 7 && f.nextReadDue == 0);
    recordFailedUsageRead(f, t + 500, "x");
    EXPECT(usageFailuresInRow(f) == 8 && f.nextReadDue == t + 500 + 1800);
    recordFailedUsageRead(f, t + 2400, "x");
    EXPECT(usageFailuresInRow(f) == 9 && f.nextReadDue == t + 2400 + 1800);
    // A reply's reading never resets the count (mergeSharedReading leaves the counters).
    auto mr = mergeSharedReading(f, reading(30, t + 2401), "allowed");
    EXPECT(mr.failedReads == 9 && mr.failedReadsAtSuccess == 0);

    // The decision table, in its order.
    const auto at = [&](SharedUsage x) { return std::optional<SharedUsage>(x); };
    EXPECT(decideUsageStep(std::nullopt, 0, t, lim) == UsageStep::Read);
    SharedUsage u;
    u.reading = reading(10, t);
    u.modelReplyStop = SharedUsage::Stop{t, 1};
    EXPECT(decideUsageStep(at(u), 0, t, lim) == UsageStep::Use);  // a valid reading is still used during the stop
    SharedUsage st;
    st.modelReplyStop = SharedUsage::Stop{t - 86400, 1};
    st.failedReads = 1;
    EXPECT(decideUsageStep(at(st), 0, t, lim) == UsageStep::Stopped);
    SharedUsage ch;
    ch.failedReads = 2;
    EXPECT(decideUsageStep(at(ch), 1, t, lim) == UsageStep::Charge);
    EXPECT(decideUsageStep(at(ch), 2, t, lim) == UsageStep::Read);
    SharedUsage op;
    op.openStart = SharedUsage::Start{1, t - lim - 30, 1, 1};
    EXPECT(decideUsageStep(at(op), 0, t, lim) == UsageStep::Wait);
    EXPECT(decideUsageStep(at(op), 0, t + 1, lim) == UsageStep::CountDead);
    SharedUsage fl = f;  // 9 in a row, due at t + 4200 (its 60 s hold long over, as the parse gives it)
    fl.failedAt = 0;
    EXPECT(decideUsageStep(at(fl), fl.failedReads, t + 4199, lim) == UsageStep::FolderLimit);
    EXPECT(decideUsageStep(at(fl), fl.failedReads, t + 4200, lim) == UsageStep::Read);  // the hold ended long before
    SharedUsage ho;
    ho.failedReads = 1;
    ho.failedAt = t;
    EXPECT(decideUsageStep(at(ho), 1, t, lim) == UsageStep::Wait);
    // Seven in a row is below the limit: the hold only.
    SharedUsage seven;
    for (int i = 0; i < 7; ++i) recordFailedUsageRead(seven, t, "x");
    seven.failedAt = 0;
    EXPECT(decideUsageStep(at(seven), 7, t, lim) == UsageStep::Read);
    // The pause texts name the reason, the count, the due time (UTC and EST) and an action.
    const std::string lt = usageFolderLimitText(fl, t + 4000);
    EXPECT(lt.find("9 failed usage reads in a row") != std::string::npos && lt.find(" UTC (") != std::string::npos &&
           lt.find(" EST)") != std::string::npos && lt.find("factory usage --run DIR") != std::string::npos);
    const std::string stt = usageFolderStopText(st);
    EXPECT(stt.find("model reply") != std::string::npos && stt.find("--clear-suspected") != std::string::npos &&
           stt.find("1 failed usage read in a row") != std::string::npos);
    EXPECT(usageTimeText(86400) == "1970-01-02 00:00:00 UTC (19:00 EST)");
}

// MG-3929 AC-6: the newest figure by source time counts, also when lower (a manual reset keeps the reset time); an
// older one never replaces a newer one; at the same time the higher counts.
void mergeCases() {
    SharedUsage s;
    s.reading = reading(69, 1000);
    auto m = mergeSharedReading(s, reading(1, 1100), "allowed");
    EXPECT(m.reading->weeklyPercent == 1 && m.reading->readAt == 1100);   // lower and newer: counts
    auto o = mergeSharedReading(m, reading(50, 1050), "allowed");
    EXPECT(o.reading->weeklyPercent == 1 && o.reading->readAt == 1100);   // older: never replaces
    auto t = mergeSharedReading(o, reading(3, 1100), "allowed");
    EXPECT(t.reading->weeklyPercent == 3);                                // same time: the higher
    auto t2 = mergeSharedReading(t, reading(2, 1100), "allowed");
    EXPECT(t2.reading->weeklyPercent == 3);
    auto first = mergeSharedReading(std::nullopt, reading(7, 5), "");
    EXPECT(first.reading && first.reading->weeklyPercent == 7 && !first.reading->shared);
}

// MG-4573 (ruling 356): a report takes a while, and a reply's event (weekly figure only) can come meanwhile. The report's five-hour figure
// stays known; the larger weekly figure counts. Everything else in the file that is newer, or a refusal, still binds.
void ownReportCases() {
    UsageReading own = reading(20, 1000);
    own.fiveHourReported = true;
    own.fiveHourPercent = 93;
    const auto higher = ownReportBeside(own, reading(47, 1040, kUsageStreamSource));
    EXPECT(higher.fiveHourReported && higher.fiveHourPercent == 93 && higher.weeklyPercent == 47 && higher.readAt == 1000 && !higher.shared &&
           higher.source == std::string(kUsageReaderSource));
    EXPECT(ownReportBeside(own, reading(5, 1040, kUsageStreamSource)).weeklyPercent == 20);
    UsageReading full = reading(30, 1040);
    full.fiveHourReported = true;
    full.fiveHourPercent = 94;
    const auto newer = ownReportBeside(own, full);  // a newer full report counts
    EXPECT(newer.fiveHourPercent == 94 && newer.weeklyPercent == 30 && newer.shared);
    EXPECT(ownReportBeside(full, own).fiveHourPercent == 94 && !ownReportBeside(full, own).shared);  // an older one never
    for (const bool week : {true, false}) {  // a refusal binds, newer or not
        UsageReading no = reading(30, 900, kUsageStreamSource);
        (week ? no.weeklyRejected : no.fiveHourRejected) = true;
        const auto held = ownReportBeside(own, no);
        EXPECT(held.shared && held.weeklyRejected == week && held.fiveHourRejected == !week);
    }
    const auto plain = ownReportBeside(reading(20, 1000), reading(47, 1040, kUsageStreamSource));  // a login whose report has no five-hour figure
    EXPECT(plain.shared && plain.weeklyPercent == 47 && !plain.fiveHourReported);
}

// MG-3929 AC-6/AC-7: the reply stream's rate-limit event (the recorded field shape, planted values).
void streamCases() {
    const std::string ev = R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","resetsAt":1798146000,"rateLimitType":"seven_day","unifiedWindows":{"seven_day":{"utilization":0.47,"resetsAt":1798146000,"status":"allowed"}}},"written_at":"2026-12-22T16:51:06.150Z"})";
    const std::string stream = "{\"type\":\"system\"}\n" + ev + "\n{\"type\":\"result\"}\n";
    auto r = readingFromStream(stream);
    EXPECT(r && r->reading && r->reading->weeklyPercent > 46.99 && r->reading->weeklyPercent < 47.01 &&
           !r->reading->fiveHourReported && r->reading->source == std::string(kUsageStreamSource) &&
           !r->reading->weeklyRejected && !r->reading->fiveHourRejected && !r->usingOverage && r->status == "allowed");
    EXPECT(r && r->reading && r->reading->readAt == 1797958266);  // 2026-12-22T16:51:06Z
    // The last valid event counts.
    std::string two = ev + "\n" + ev;
    two.replace(two.rfind("0.47"), 4, "0.52");
    auto r2 = readingFromStream(two);
    EXPECT(r2 && r2->reading && r2->reading->weeklyPercent > 51.99 && r2->reading->weeklyPercent < 52.01);
    // MG-3929 FR-009 (Agent SDK SDKRateLimitEvent statuses). Planted fault: `status != "allowed"` as the stop.
    const auto with = [&](const std::string& window, const std::string& event, const std::string& type, const char* util) {
        std::string e = ev;
        e.replace(e.find("\"status\":\"allowed\",\"resetsAt\""), 18, "\"status\":\"" + event + "\"");
        e.replace(e.find("\"rateLimitType\":\"seven_day\""), 27, "\"rateLimitType\":\"" + type + "\"");
        e.replace(e.find("\"status\":\"allowed\"}"), 19, "\"status\":\"" + window + "\"}");
        e.replace(e.find("0.47"), 4, util);
        return readingFromStream(e);
    };
    auto warn = with("allowed_warning", "allowed_warning", "seven_day", "0.80");  // warning at 80%: by the percentage
    EXPECT(warn && warn->reading && !warn->reading->weeklyRejected && !warn->reading->fiveHourRejected &&
           warn->reading->weeklyPercent > 79.99 && warn->reading->weeklyPercent < 80.01 && !warn->unknownStatus);
    auto week = with("rejected", "rejected", "seven_day", "0.80");  // weekly rejected at 80%: the weekly stop
    EXPECT(week && week->reading && week->reading->weeklyRejected && !week->reading->fiveHourRejected);
    auto wonly = with("allowed", "rejected", "seven_day", "0.80");  // the event's seven_day type counts too
    EXPECT(wonly && wonly->reading && wonly->reading->weeklyRejected);
    auto five = with("allowed", "rejected", "five_hour", "0.30");  // five-hour rejected: the pause, never the weekly stop
    EXPECT(five && five->reading && five->reading->fiveHourRejected && !five->reading->weeklyRejected &&
           five->reading->resetsAt == 1798146000);
    // MG-4858: the weekly window names no reset time, the event of the same window does.
    std::string own = ev;
    own.replace(own.find("\"status\":\"allowed\",\"resetsAt\""), 18, "\"status\":\"rejected\"");
    own.replace(own.rfind("\"resetsAt\":1798146000,"), 22, "");
    const auto named = readingFromStream(own);
    EXPECT(named && named->reading && named->reading->weeklyRejected && named->reading->resetsAt == 1798146000);
    auto notype = with("allowed", "rejected", "", "0.30");  // rejected with no readable type: no reading
    EXPECT(notype && !notype->reading && notype->unknownStatus);
    // MG-4047: the last rejection with its type and reset, also when no reading comes of it.
    EXPECT(notype->rejected && notype->rejectedType.empty() && notype->rejectedResetsAt == 1798146000);
    auto opus = with("allowed", "rejected", "seven_day_opus", "0.30");
    EXPECT(opus && opus->rejected && opus->rejectedType == "seven_day_opus" && opus->reading && !opus->reading->weeklyRejected &&
           !opus->unknownStatus);  // one model family: by the percentage here, MG-4047 stops that model's run
    EXPECT(five->rejected && five->rejectedType == "five_hour");
    EXPECT(warn && !warn->rejected);
    auto odd = with("maybe", "allowed", "seven_day", "0.30");  // an unknown status: no reading, never shared
    EXPECT(odd && !odd->reading && odd->unknownStatus);
    auto over = with("allowed", "allowed", "seven_day", "1.02");  // above 1 counts as 100%
    EXPECT(over && over->reading && over->reading->weeklyPercent == 100.0);
    auto neg = with("allowed", "allowed", "seven_day", "-0.1");  // negative: malformed
    EXPECT(neg && !neg->reading && !neg->unknownStatus);
    // FR-014: isUsingOverage in any event, also one without a weekly window, and never cleared by a later event.
    const std::string overage = R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","isUsingOverage":true},"written_at":"2026-12-22T16:51:07Z"})";
    auto x = readingFromStream(overage + "\n" + ev + "\n");
    EXPECT(x && x->usingOverage && x->reading && x->reading->usingOverage && x->eventAt == 1797958266);
    auto x2 = readingFromStream(overage + "\n");
    EXPECT(x2 && x2->usingOverage && !x2->reading);
    // Missing, malformed, or without a weekly window: no reading.
    EXPECT(!readingFromStream("{\"type\":\"result\"}\n"));
    EXPECT(!readingFromStream("{\"type\":\"rate_limit_event\",\"rate_limit_info\":\n"));
    auto nw = readingFromStream(R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","unifiedWindows":{"five_hour":{"utilization":0.2}}},"written_at":"2026-12-22T16:51:06Z"})");
    EXPECT(nw && !nw->reading && !nw->unknownStatus);
    auto ns = readingFromStream(R"({"type":"rate_limit_event","rate_limit_info":{"unifiedWindows":{"seven_day":{"utilization":0.2}}},"written_at":"2026-12-22T16:51:06Z"})");
    EXPECT(ns && !ns->reading && ns->unknownStatus);  // a missing status: no reading
    auto nt = readingFromStream(R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","unifiedWindows":{"seven_day":{"utilization":0.2}}}})");
    EXPECT(nt && !nt->reading);  // no time stamp
    // MG-4858 (ruling 332): a refusal counts without a figure, with an unknown status beside it, and without a time.
    const auto refusal = [](const std::string& type, const std::string& windows, const std::string& rest) {
        return readingFromStream(R"({"type":"rate_limit_event","rate_limit_info":{"status":"rejected","rateLimitType":")" + type + R"(","resetsAt":1798146000)" + windows +
                                 "}" + rest + "}\n");
    };
    const std::string written = R"(,"written_at":"2026-12-22T16:51:06Z")";
    for (const std::string& windows : {std::string(), std::string(R"(,"unifiedWindows":{"seven_day":{"utilization":0.2,"status":"odd"}})")}) {
        const auto w = refusal("seven_day", windows, written);
        EXPECT(w && w->weeklyRejected && !w->fiveHourRejected && !w->reading);
        const SharedUsage::Refused got = refusedInReply(*w, 5);
        EXPECT(got.weekly.from == 1797958267 && got.weekly.until == 1798146000 && got.fiveHour.from == 0);
        const auto f = refusal("five_hour", windows, written);
        // The reset time lies two days on: the five-hour limit holds no longer than its window from the refusal (FR-013).
        EXPECT(f && f->fiveHourRejected && !f->weeklyRejected && refusedInReply(*f, 5).fiveHour.until == 1797958266 + 5 * 3600);
    }
    const auto undated = refusal("seven_day", "", "");
    EXPECT(undated && undated->weeklyRejected && refusedInReply(*undated, 1797950000).weekly.from == 1797950001);
    EXPECT(refusedInReply(*r, 5).weekly.from == 0 && refusedInReply(*opus, 5).weekly.from == 0);
}
// MG-4858 FR-003: of two records of one login the stricter value of each field counts, whichever record it is in.
void stricterCases() {
    const std::int64_t t = 1800000000;
    const auto both = [](const SharedUsage& a, const SharedUsage& b, auto holds) {
        EXPECT(holds(stricterUsage(a, b)));
        EXPECT(holds(stricterUsage(b, a)));
    };
    const SharedUsage none;
    SharedUsage extra, laterExtra;
    extra.extraUsageAt = t - 100;
    laterExtra.extraUsageAt = t - 10;
    both(extra, none, [&](const SharedUsage& s) { return s.extraUsageAt == t - 100; });
    both(extra, laterExtra, [&](const SharedUsage& s) { return s.extraUsageAt == t - 10; });
    SharedUsage stop, earlierStop;
    stop.modelReplyStop = SharedUsage::Stop{t, 2};
    earlierStop.modelReplyStop = SharedUsage::Stop{t - 50, 1};
    both(stop, none, [&](const SharedUsage& s) { return s.modelReplyStop && s.modelReplyStop->at == t; });
    both(stop, earlierStop, [&](const SharedUsage& s) { return s.modelReplyStop && s.modelReplyStop->at == t - 50; });
    // 3 failed readings in a row (of 3) against 1 in a row (of 20): 3 in a row, and the running number never falls.
    SharedUsage three, twenty;
    three.failedReads = 3;
    twenty.failedReads = 20;
    twenty.failedReadsAtSuccess = 19;
    twenty.nextReadDue = t + 900;
    three.failedAt = t - 5;
    three.failureReason = "no answer";
    both(three, twenty, [&](const SharedUsage& s) {
        return usageFailuresInRow(s) == 3 && s.failedReads == 20 && s.nextReadDue == t + 900 && s.failedAt == t - 5 && s.failureReason == "no answer";
    });
    SharedUsage open;
    open.openStart = SharedUsage::Start{4, t - 3, 1, 1};
    EXPECT(!stricterUsage(none, open).openStart && stricterUsage(open, none).openStart);  // nobody would close the earlier version's start here
    SharedUsage anew;
    anew.readAnew = true;
    both(anew, none, [](const SharedUsage& s) { return s.readAnew; });
    // Figures: an allowed one in the old place is not taken, a refused limit is; our own stay.
    SharedUsage allowed, refused;
    UsageReading u;
    u.readAt = t - 20;
    u.weeklyPercent = 10;
    u.source = kUsageReaderSource;
    allowed.reading = u;
    u.weeklyRejected = true;
    refused.reading = u;
    EXPECT(!stricterUsage(none, allowed).reading);
    EXPECT(stricterUsage(allowed, none).reading && !stricterUsage(allowed, none).reading->weeklyRejected);
    both(refused, none, [](const SharedUsage& s) { return s.reading && s.reading->weeklyRejected; });
    both(refused, allowed, [](const SharedUsage& s) { return s.reading && s.reading->weeklyRejected; });  // the same time
    // Ruling 332: a refused limit ends at its own reset, or earlier by a reading that the program made after the refusal. It is stored,
    // also when its reading is too old to be used itself.
    const std::string login = usageLoginKey("");
    const auto stored = [&](const SharedUsage& s, std::int64_t at) { return parseSharedUsage(sharedUsageText(s, login), login, at).value_or(SharedUsage{}); };
    const auto codeAt = [](const SharedUsage& s, std::int64_t at) {
        const auto h = refusedLimit(s, at);
        return h ? h->code : std::string();
    };
    const auto figures = [&](double fiveHour, double week, std::int64_t at) {
        UsageReading r;
        r.fiveHourPercent = fiveHour;
        r.weeklyPercent = week;
        r.readAt = at;
        r.source = kUsageReaderSource;
        return r;
    };
    // The record of an earlier version: only the reading names the limit.
    const auto earlier = [&](bool week, bool five, std::int64_t readAt, std::int64_t resetsAt, std::int64_t at) {
        SharedUsage s;
        UsageReading r = u;
        r.readAt = readAt;
        r.weeklyRejected = week;
        r.fiveHourRejected = five;
        r.resetsAt = resetsAt;
        s.reading = r;
        return stored(s, at);
    };
    for (const bool weekly : {true, false}) {
        const std::string code = weekly ? "cli.usage.weekly_stop" : "cli.usage.five_hour_pause";
        const std::int64_t window = weekly ? 7 * 86400 : 5 * 3600;
        SharedUsage newer;
        newer.reading = figures(5, 5, t - 10);
        const SharedUsage limit = earlier(weekly, !weekly, t - 3600, t + 7200, t);
        EXPECT(!limit.reading);
        both(limit, newer, [&](const SharedUsage& s) {
            const SharedUsage again = stored(s, t);
            return codeAt(again, t + 7199) == code && codeAt(again, t + 7200).empty();
        });
        // Readings: one from before the refusal ends nothing, one at 100% neither; one below 100% after it does, for good.
        EXPECT(codeAt(mergeSharedReading(limit, figures(5, 5, t - 3600), ""), t) == code);
        EXPECT(codeAt(mergeSharedReading(limit, figures(100, 100, t), ""), t) == code);
        const SharedUsage over = mergeSharedReading(limit, figures(99, 99, t), "");
        EXPECT(codeAt(over, t).empty() && codeAt(stored(over, t), t).empty());
        // Only its own window counts.
        EXPECT(codeAt(mergeSharedReading(limit, weekly ? figures(5, 100, t) : figures(100, 5, t), ""), t) == code);
        UsageReading other = figures(5, 5, t);
        (weekly ? other.weeklyReported : other.fiveHourReported) = false;
        EXPECT(codeAt(mergeSharedReading(limit, other, ""), t) == code);
        // No reset time: held until a reading, however late. One that names no figure for the window ends it after the whole window.
        const SharedUsage open_ = earlier(weekly, !weekly, t - 3600, 0, t);
        EXPECT(codeAt(stored(open_, t + 30 * 86400), t + 30 * 86400) == code);
        EXPECT(refusedLimit(open_, t)->message.find("not known") != std::string::npos);
        EXPECT(codeAt(mergeSharedReading(open_, figures(5, 5, t), ""), t).empty());
        other.readAt = t - 3600 + window;
        EXPECT(codeAt(mergeSharedReading(open_, other, ""), t + window) == code);
        other.readAt += 1;
        EXPECT(codeAt(mergeSharedReading(open_, other, ""), t + window).empty());
        // A time too far ahead holds no longer than the window, and looking twice does not move the end.
        const SharedUsage far = earlier(weekly, !weekly, t - 3600, t + 90 * 86400, t);
        EXPECT(codeAt(far, t - 3600 + window - 1) == code && codeAt(far, t - 3600 + window).empty());
        SharedUsage damaged = far;
        (weekly ? damaged.refused.weekly : damaged.refused.fiveHour).until = t + 90 * 86400;
        const std::int64_t end = t - 3599 + window;
        EXPECT(codeAt(stored(damaged, end - 1), end - 1) == code && codeAt(stored(damaged, end), end).empty());
        // A refusal ahead of this clock counts from now, once written back.
        (weekly ? damaged.refused.weekly : damaged.refused.fiveHour).from = t + 86400;
        const SharedUsage back = stored(damaged, t);
        EXPECT(back.clamped.size() == 1 && back.clamped[0] == "refused" && codeAt(stored(back, t + window), t + window).empty());
        EXPECT(codeAt(earlier(weekly, !weekly, t - 3600, t - 60, t), t).empty());  // reset already
        // A refusal that comes in after a newer reading was stored holds nothing any more.
        UsageReading late = u;
        late.weeklyRejected = weekly;
        late.fiveHourRejected = !weekly;
        late.readAt = t - 60;
        late.resetsAt = t + 7200;
        EXPECT(codeAt(mergeSharedReading(newer, late, ""), t).empty());
        late.readAt = t;
        EXPECT(codeAt(mergeSharedReading(newer, late, ""), t) == code);
        // Allowed figures from before the limit was taken over are not used: the usage is read anew.
        SharedUsage before = limit;
        before.reading = figures(5, 5, t - 10);
        (weekly ? before.refused.weekly : before.refused.fiveHour).from = t;
        EXPECT(!stored(before, t).reading);
    }
    // Both refused in an earlier version's record: whose time it holds is unknown, so both wait for a reading.
    const SharedUsage twoLimits = earlier(true, true, t - 60, t + 600, t);
    EXPECT(codeAt(twoLimits, t + 3 * 86400) == "cli.usage.weekly_stop");
    EXPECT(codeAt(mergeSharedReading(twoLimits, figures(100, 5, t), ""), t + 3 * 86400) == "cli.usage.five_hour_pause");
    EXPECT(codeAt(mergeSharedReading(twoLimits, figures(5, 5, t), ""), t).empty());
    // Refused under this version, each keeps its own time.
    SharedUsage each;
    noteRefusedLimit(each, true, t, t + 3 * 86400);
    noteRefusedLimit(each, false, t, t + 600);
    EXPECT(codeAt(stored(each, t), t + 700) == "cli.usage.weekly_stop" && codeAt(each, t + 3 * 86400).empty());
    // Both refused in one reply of this version: a five-hour time that is not named does not make the weekly time unknown.
    UsageReading own = figures(100, 100, t);
    own.weeklyRejected = own.fiveHourRejected = true;
    own.resetsAt = t + 3 * 86400;
    const SharedUsage merged = mergeSharedReading(std::nullopt, own, "");
    EXPECT(merged.refused.weekly.until == t + 3 * 86400 && merged.refused.fiveHour.until == 0);
    // Limits added to a record: one that a newer reading shows to be over is not.
    SharedUsage::Refused more;
    more.weekly = {t, t + 600};
    SharedUsage target;
    addRefusedLimits(target, more);
    EXPECT(codeAt(target, t) == "cli.usage.weekly_stop");
    more.weekly = {t, 0};  // a time that is not known counts as later than any other
    addRefusedLimits(target, more);
    EXPECT(target.refused.weekly.until == 0);
    SharedUsage newerReading;
    newerReading.reading = figures(5, 5, t + 10);
    addRefusedLimits(newerReading, more);
    EXPECT(codeAt(newerReading, t + 10).empty());
    // The need for a new reading is stored.
    const auto again = parseSharedUsage(sharedUsageText(anew, "k"), "k", t, 60);
    EXPECT(again && again->readAnew);
    EXPECT(sharedUsageText(none, "k").find("read_anew") == std::string::npos);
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
    headingCases();
    sharedCases();
    mergeCases();
    ownReportCases();
    streamCases();
    folderCases();
    stricterCases();
    if (g_fail) return 1;
    std::printf("cli_usage_reader_check: OK (all)\n");
    return 0;
}
