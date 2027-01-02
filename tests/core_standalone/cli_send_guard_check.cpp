// MG-3588 Qt-free check: the studio Claude Code CLI send guard (contracts/cli-send-guard.md) and the append-only proof
// budget record. One named case per contract row plus the boundaries of tasks.md T004. Starts no program, never a model.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/proof_budget.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg::ai;

constexpr std::int64_t kNow = 1800000000;

SendFacts allowed() {
    SendFacts f;
    f.consent = CliConsentRecord{true, false, "2.1.0 (Claude Code)", "claude-opus-5-5"};
    f.cliVersion = "2.1.0 (Claude Code)";
    f.args = {"-p", "--model", "claude-opus-5-5", "--output-format", "stream-json"};
    f.userTextBytes = 1000;
    f.settings.model = "claude-opus-5-5";
    f.reading = UsageReading{40.0, 30.0, kNow - 30, "entered"};
    f.now = kNow;
    f.proofRows = std::vector<ProofBudgetRow>{};
    return f;
}

void expect(const SendFacts& f, const std::string& code, const std::string& name) {
    const GuardDecision d = decideSend(f);
    check(d.code == code && d.allow == (code == "allow"), name + ": expected " + code + ", got " + d.code);
}

std::vector<ProofBudgetRow> rows(ProofRun p, int n) {
    std::vector<ProofBudgetRow> r;
    for (int i = 0; i < n; ++i) r.push_back(ProofBudgetRow{p, "proj", i + 1, kNow - 1000 + i});
    return r;
}
}  // namespace

MG_TEST_MAIN(cli_send_guard_check) {
    // ---- contract rows, in table order ----
    expect(allowed(), "allow", "allow");
    {
        auto f = allowed();
        f.consent.present = false;
        expect(f, "consent.required", "no consent");
        f = allowed();
        f.consent.withdrawn = true;
        expect(f, "consent.required", "withdrawn consent");
        f = allowed();
        f.cliVersion = "2.2.0 (Claude Code)";
        expect(f, "consent.required", "other CLI version");
        // Claude Code answers --version with "2.1.0 (Claude Code)"; a consent or arm naming the bare token still matches.
        f = allowed();
        f.consent.cliVersion = "2.1.0";
        expect(f, "allow", "bare consent version matches the --version answer");
        f = allowed();
        f.consent.cliVersion = "2.0.9";
        expect(f, "consent.required", "bare consent version of another release");
        f = allowed();
        f.settings.model = "claude-sonnet-5";
        expect(f, "consent.required", "other model");
    }
    {  // the shared version-token helper (factory arms, consents and the studio route compare through it)
        check(cliVersionToken("2.1.332 (Claude Code)") == "2.1.332", "token of the --version answer");
        check(cliVersionToken("  2.1.332\r\n") == "2.1.332", "token of a bare version with spacing");
        check(cliVersionToken("2.1.332") == "2.1.332", "bare version unchanged");
        check(cliVersionToken("0.0.0-fake (Claude Code fake)") == "0.0.0-fake", "fake version token");
        check(cliVersionToken("Claude Code") == "Claude Code", "text without a leading version unchanged");
        check(cliVersionToken("").empty(), "empty stays empty");
        check(sameCliVersion("2.1.332", "2.1.332 (Claude Code)"), "arm 2.1.332 matches the --version answer");
        check(sameCliVersion("2.1.332 (Claude Code)", "2.1.332"), "match is symmetric");
        check(!sameCliVersion("2.1.332", "2.1.333 (Claude Code)"), "another release is refused");
        check(!sameCliVersion("2.1.33", "2.1.332"), "a prefix is not a match");
    }
    {
        auto f = allowed();
        f.apiKeyVariables = {"ANTHROPIC_API_KEY"};
        const auto d = decideSend(f);
        check(d.code == "cli.api_key_source", "api key variable refused");
        check(d.message.find("ANTHROPIC_API_KEY") != std::string::npos, "api key refusal names the variable");
    }
    {
        auto f = allowed();
        f.args.push_back("--bare");
        expect(f, "cli.flag_forbidden", "--bare refused");
        f = allowed();
        f.args.push_back("--bare=true");
        expect(f, "cli.flag_forbidden", "--bare=... refused");
    }
    {
        auto f = allowed();
        f.userTextBytes = 400001;
        expect(f, "cli.request_too_large", "over 400,000 bytes");
        f.userTextBytes = 400000;
        expect(f, "allow", "exactly 400,000 bytes");
        f.settings.sizeLimitBytes = 1000;
        f.userTextBytes = 1001;
        expect(f, "cli.request_too_large", "over a lower configured limit");
    }
    {
        auto f = allowed();
        f.settings.proofRun = ProofRun::D;
        f.proofRows = std::nullopt;
        expect(f, "cli.proof.budget_unknown", "proof budget unreadable");
        f.settings.proofRun = ProofRun::None;
        expect(f, "allow", "no proof run ignores the budget record");
    }
    {
        // Each proof share boundary: the last send of the share is allowed, the next refused.
        for (ProofRun p : {ProofRun::D, ProofRun::B, ProofRun::E, ProofRun::C}) {
            auto f = allowed();
            f.settings.proofRun = p;
            f.proofRows = rows(p, proofShare(p) - 1);
            expect(f, "allow", "proof " + proofRunName(p) + " last send allowed");
            f.proofRows = rows(p, proofShare(p));
            expect(f, "cli.proof.budget_spent", "proof " + proofRunName(p) + " share spent");
        }
        check(proofShare(ProofRun::D) + proofShare(ProofRun::B) + proofShare(ProofRun::E) + proofShare(ProofRun::C) == 24,
              "shares sum to 24");
        // Other proofs' rows do not use D's share, but all count against the total of 24.
        auto f = allowed();
        f.settings.proofRun = ProofRun::D;
        f.proofRows = rows(ProofRun::C, 10);
        expect(f, "allow", "C rows leave D's share");
        auto r = rows(ProofRun::C, 10);
        for (auto x : rows(ProofRun::B, 6)) r.push_back(x);
        for (auto x : rows(ProofRun::E, 4)) r.push_back(x);
        for (auto x : rows(ProofRun::C, 4)) r.push_back(x);  // more C than its share (planted): total 24
        f.proofRows = r;
        expect(f, "cli.proof.budget_spent", "total of 24 spent");
        const auto left = callsLeft(f.settings, 0, *f.proofRows);
        check(left.proof && *left.proof == 0 && !left.personal, "calls left: proof 0, no personal cap");
    }
    {
        auto f = allowed();
        check(!f.settings.personalCallCap, "no personal cap by default");
        f.personalCallsStarted = 100000;
        expect(f, "allow", "no cap by default, many calls");
        f.settings.personalCallCap = 3;
        f.personalCallsStarted = 2;
        expect(f, "allow", "under the personal cap");
        f.personalCallsStarted = 3;
        expect(f, "cli.calls.cap", "personal cap reached");
    }
    {
        auto f = allowed();
        f.reading = std::nullopt;
        expect(f, "cli.usage.unknown", "no reading");
        f = allowed();
        f.reading->readAt = kNow - 600;
        expect(f, "allow", "reading 600 s old");
        f.reading->readAt = kNow - 601;
        expect(f, "cli.usage.unknown", "reading 601 s old");
        f = allowed();
        f.lastSendStartedAt = kNow - 10;  // the reading (kNow - 30) was taken before the last send started
        expect(f, "cli.usage.unknown", "reading invalidated by a send start");
        f.reading->readAt = kNow - 5;
        expect(f, "allow", "new reading after the send");
        f = allowed();
        f.reading->source.clear();
        expect(f, "cli.usage.unknown", "reading without a source");
        f = allowed();
        f.reading->weeklyPercent = 101;
        expect(f, "cli.usage.unknown", "reading out of range");
    }
    {
        auto f = allowed();
        // MG-3907 (owner amendment 2026-12-22): the weekly stop is 100%; 78, 79, 95, 99 and 99.9 send.
        for (const double w : {78.0, 79.0, 95.0, 99.0, 99.9}) {
            f.reading->weeklyPercent = w;
            expect(f, "allow", "weekly " + std::to_string(w) + " allowed");
        }
        f.reading->weeklyPercent = 100.0;
        const auto d = decideSend(f);
        check(d.code == "cli.usage.weekly_stop" && d.setsSessionStop && d.message.find("100% stop") != std::string::npos,
              "weekly 100.0 stops the session and names the 100% stop");
        // Session stop: later sends are refused with the same code until a valid reading below 100.
        f.sessionStopped = true;
        f.reading = std::nullopt;
        const auto s = decideSend(f);
        check(s.code == "cli.usage.weekly_stop" && s.message.find("below 100%") != std::string::npos,
              "stopped session without a reading names the 100% limit");
        f.reading = UsageReading{10, 100, kNow - 10, "entered"};
        expect(f, "cli.usage.weekly_stop", "stopped session with weekly 100");
        f.reading = UsageReading{10, 99, kNow - 10, "entered"};
        const auto c = decideSend(f);
        check(c.allow && c.clearsSessionStop, "a reading below 100 (99) clears the stop");
        // MG-3929 FR-017: the reply's rate-limit statuses. A rejected weekly window stops at 80%; a rejected five-hour
        // window pauses; extra usage stops whatever the figures say, also with a reading that is not fresh.
        f.sessionStopped = false;
        f.reading = UsageReading{10, 80, kNow - 10, "entered"};
        expect(f, "allow", "weekly 80 allowed (allowed_warning goes by the percentage)");
        f.reading->weeklyRejected = true;
        const auto wr = decideSend(f);
        check(wr.code == "cli.usage.weekly_stop" && wr.setsSessionStop, "weekly rejected at 80 stops");
        f.reading->weeklyRejected = false;
        f.reading->fiveHourRejected = true;
        const auto fr = decideSend(f);
        check(fr.code == "cli.usage.five_hour_pause" && !fr.setsSessionStop, "five-hour rejected pauses, never the weekly stop");
        f.reading = UsageReading{10, 1, kNow - 5000, "entered"};
        f.reading->usingOverage = true;
        const auto xr = decideSend(f);
        check(xr.code == "cli.usage.extra_usage" && xr.setsSessionStop && xr.message.find("cost money") != std::string::npos,
              "extra usage stops the session");
        f.reading->extraUsageNote = "the note X cannot be read";  // MG-4198: the pause names the file
        const auto xn = decideSend(f);
        check(xn.code == "cli.usage.extra_usage" && xn.setsSessionStop && xn.message.find("the note X cannot be read") != std::string::npos &&
                  xn.message.find("cost money") != std::string::npos && xn.message.find("Claude Code reported") == std::string::npos,
              "an extra-usage note that cannot be read is named: " + xn.message);
    }
    {
        auto f = allowed();
        f.reading->fiveHourPercent = 95.0;
        expect(f, "cli.usage.five_hour_pause", "five-hour exactly 95 pauses");
        f.reading->fiveHourPercent = 94.9;
        expect(f, "allow", "five-hour 94.9 allowed");
        f.settings.pauseLimitPercent = 80;
        f.reading->fiveHourPercent = 80;
        expect(f, "cli.usage.five_hour_pause", "five-hour exactly the configured 80 pauses");
    }
    {
        // Order: an earlier row wins when several apply.
        auto f = allowed();
        f.consent.present = false;
        f.apiKeyVariables = {"ANTHROPIC_API_KEY"};
        f.reading = std::nullopt;
        expect(f, "consent.required", "order: consent before api key");
        f = allowed();
        f.apiKeyVariables = {"ANTHROPIC_API_KEY"};
        f.args.push_back("--bare");
        expect(f, "cli.api_key_source", "order: api key before --bare");
        f = allowed();
        f.settings.proofRun = ProofRun::D;
        f.proofRows = rows(ProofRun::D, 4);
        f.settings.personalCallCap = 1;
        f.personalCallsStarted = 5;
        expect(f, "cli.proof.budget_spent", "order: proof budget before personal cap");
        f = allowed();
        f.settings.personalCallCap = 1;
        f.personalCallsStarted = 1;
        f.reading = std::nullopt;
        expect(f, "cli.calls.cap", "order: personal cap before usage");
        f = allowed();
        f.reading->weeklyPercent = 100;  // MG-3907: the weekly stop is 100%
        f.reading->fiveHourPercent = 99;
        expect(f, "cli.usage.weekly_stop", "order: weekly before five-hour");
    }
    {
        // Settings validation.
        CliRouteSettings s;
        check(s.pauseLimitPercent == 95.0 && s.proofRun == ProofRun::None && s.sizeLimitBytes == 400000, "defaults");
        check(validateCliRouteSettings(s).ok(), "defaults valid");
        s.pauseLimitPercent = 96;
        check(!validateCliRouteSettings(s) && validateCliRouteSettings(s).error().code == "cli.settings.pause_limit", "pause 96 refused");
        s.pauseLimitPercent = 50;
        check(validateCliRouteSettings(s).ok(), "pause 50 allowed");
        s.personalCallCap = 0;
        check(!validateCliRouteSettings(s), "cap 0 refused");
        s.personalCallCap = 1;
        s.sizeLimitBytes = 400001;
        check(!validateCliRouteSettings(s), "size 400001 refused");
    }
    {
        // Proof budget record: append-only rows, missing and unreadable files.
        namespace fs = std::filesystem;
        const fs::path dir = fs::temp_directory_path() / ("mg-proof-budget-" + std::to_string(kNow) + "-" + std::to_string(std::rand()));
        fs::remove_all(dir);
        const fs::path file = dir / "proof-budget.jsonl";
        check(!readProofBudget(file, false), "missing record unreadable");
        check(readProofBudget(file, true).ok() && readProofBudget(file, true).value().empty(), "missing record as empty when allowed");
        check(initProofBudget(file).ok() && readProofBudget(file, false).ok(), "init creates an empty record");
        check(!appendProofBudgetRow(file, ProofBudgetRow{ProofRun::None, "p", 1, kNow}), "none never writes");
        check(appendProofBudgetRow(file, ProofBudgetRow{ProofRun::D, "p1", 1, kNow}).ok(), "append D");
        check(appendProofBudgetRow(file, ProofBudgetRow{ProofRun::C, "p2", 1, kNow + 1}).ok(), "append C");
        check(initProofBudget(file).ok(), "init leaves an existing record");
        auto r = readProofBudget(file, false);
        check(r.ok() && r.value().size() == 2 && r.value()[0].proof == ProofRun::D && r.value()[1].projectId == "p2", "rows read back");
        {
            std::ofstream out(file, std::ios::binary | std::ios::app);
            out << "not json\n";
        }
        auto bad = readProofBudget(file, false);
        check(!bad && bad.error().code == "proof.budget_unreadable", "a damaged line makes the record unreadable");
        check(!bad && bad.error().message.find("line 3 of proof-budget.jsonl is damaged") == 0 &&
                  bad.error().message.find("Put back the whole file") != std::string::npos && bad.error().message.find("none") == std::string::npos,
              "the message names the line and what to do, and no way around the limit");
        check(!appendProofBudgetRow(file, ProofBudgetRow{ProofRun::B, "p", 2, kNow}).ok(), "damage refuses the booking");

        // MG-4775: a row cut off at every byte is one used send everywhere, never free, and the next row can be read.
        const auto put = [&](const std::string& text) { std::ofstream(file, std::ios::binary | std::ios::trunc) << text; };
        const auto get = [&] {
            std::ifstream in(file, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        };
        const std::string first = proofBudgetRowLine(ProofBudgetRow{ProofRun::D, "p1", 1, kNow}) + "\n";
        const std::string row = proofBudgetRowLine(ProofBudgetRow{ProofRun::C, "s\\ong \"\xC3\xA9\"\n", 12, kNow});
        const ProofBudgetRow next{ProofRun::D, "p3", 3, kNow + 3};
        for (std::size_t n = 1; n <= row.size(); ++n) {
            const bool whole = n == row.size();
            const std::string cut = first + row.substr(0, n), at = " at byte " + std::to_string(n);
            put(cut);
            auto read = readProofBudget(file, false);
            check(read.ok() && read.value().size() == 2 && read.value()[1].cutOff == !whole, "cut row counted" + at);
            if (!read.ok()) continue;
            check(proofUse(read.value(), ProofRun::D).share == (whole ? 1 : 2) && proofUse(read.value(), ProofRun::B).share == (whole ? 0 : 1) &&
                      proofUse(read.value(), ProofRun::C).share == 1 && proofUse(read.value(), ProofRun::C).total == 2, "cut row in every share" + at);
            check(appendProofBudgetRow(file, next).ok() && get() == cut + "\n" + proofBudgetRowLine(next) + "\n", "next row on its own line" + at);
            read = readProofBudget(file, false);
            check(read.ok() && read.value().size() == 3 && read.value()[1].cutOff == !whole && read.value()[2].projectId == "p3", "still counted later" + at);
        }
        // Empty bytes that a disk fault left: after a whole row, after a cut row, and alone.
        put(first + row.substr(0, 20) + std::string(8, '\0'));
        check(readProofBudget(file, false).ok() && readProofBudget(file, false).value()[1].cutOff, "cut row with empty bytes");
        put(first + std::string(8, '\0'));
        check(readProofBudget(file, false).ok() && readProofBudget(file, false).value().size() == 2, "only empty bytes count as one send");
        // Damage: a row glued to a half row, a row of another kind, text after a whole row.
        for (const std::string& text : {row.substr(0, 30) + row, std::string("{\"call_number\":x"), row + "x", std::string("[]"), std::string("{}")}) {
            put(first + text + "\n" + first);
            auto damaged = readProofBudget(file, false);
            check(!damaged.ok() && damaged.error().message.rfind("line 2 of", 0) == 0, "damage refused: " + text);
        }
        // The booking checks again: the share, the total, a cut row as the last send, and a missing record.
        put(first + first + first + first);
        auto spent = appendProofBudgetRow(file, next);
        check(!spent.ok() && spent.error().code == "proof.budget_spent" && get() == first + first + first + first, "share spent at the booking");
        put(first + first + first + first.substr(0, 9));
        check(!appendProofBudgetRow(file, next).ok(), "a cut row is never a free send");
        std::string many;
        for (int i = 0; i < 23; ++i) many += proofBudgetRowLine(ProofBudgetRow{i < 4 ? ProofRun::D : i < 10 ? ProofRun::B : i < 14 ? ProofRun::E : ProofRun::C, "p", i, kNow}) + "\n";
        put(many + first.substr(0, 9));
        check(appendProofBudgetRow(file, ProofBudgetRow{ProofRun::C, "p", 24, kNow}).error().code == "proof.budget_spent", "23 rows and a cut row are 24");
        put(many);
        check(appendProofBudgetRow(file, ProofBudgetRow{ProofRun::C, "p", 24, kNow}).ok(), "the 24th send");
        fs::remove(file);
        check(!appendProofBudgetRow(file, next).ok() && !fs::exists(file), "a missing record is not made anew");
        // The count: a record that was made is never made anew, and an older copy gives no send back.
        {
            const fs::path rec = dir / "counted" / "proof-budget.jsonl", count = dir / "settings" / "proof-budget-count.jsonl";
            fs::create_directories(rec.parent_path());
            const auto read = [&] { return readProofBudget(rec, false, count); };
            const auto bytes = [](const fs::path& p) {
                std::ifstream in(p, std::ios::binary);
                return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            };
            check(initProofBudget(rec, count).ok() && read().ok() && fs::exists(count), "count: made with the record");
            check(appendProofBudgetRow(rec, next, count).ok(), "count: first booking");
            const std::string older = bytes(rec);
            check(appendProofBudgetRow(rec, next, count).ok() && read().ok() && read().value().size() == 2, "count: second booking");
            const std::string whole = bytes(rec);
            const auto isOlder = [&](const mg::Status& s) { return !s.ok() && s.error().code == "proof.budget_unreadable" && s.error().message.find("shows fewer proof sends (1) than were counted (2)") != std::string::npos; };
            std::ofstream(rec, std::ios::binary | std::ios::trunc) << older;
            check(!read().ok() && isOlder(appendProofBudgetRow(rec, next, count)) && bytes(rec) == older, "count: an older copy refuses");
            check(initProofBudget(rec, count).ok() && !read().ok(), "count: choosing the proof run again doesn't accept the older copy");
            fs::remove(rec);
            for (int i = 0; i < 2; ++i) {
                const auto again = initProofBudget(rec, count);
                check(!again.ok() && again.error().message.find("proof-budget.jsonl is missing") == 0 && !fs::exists(rec), "count: a deleted record is not made anew");
                std::ofstream(count, std::ios::binary | std::ios::trunc) << "{\"rows\":2,\"sch";  // a cut-off count still says that the record was made
            }
            std::ofstream(rec, std::ios::binary | std::ios::trunc) << whole;
            check(appendProofBudgetRow(rec, next, count).ok() && read().ok() && read().value().size() == 3, "count: the whole record put back goes on");
            check(bytes(count).find("\n{\"rows\":3,\"schema\":\"mg.proof_budget_count/1\"}\n") != std::string::npos, "count: goes on after a cut-off line");
            // A record from before the count: counted when a proof run is chosen; without either file the settings' word decides.
            fs::remove(count);
            check(initProofBudget(rec, count).ok() && bytes(count) == "{\"rows\":3,\"schema\":\"mg.proof_budget_count/1\"}\n", "count: made for an older record");
            fs::remove(count);
            fs::remove(rec);
            check(!initProofBudget(rec, count, true).ok() && !fs::exists(rec) && !fs::exists(count), "count: the settings say the record was made");
            check(initProofBudget(rec, count, false).ok() && fs::exists(rec), "count: the first time");
        }
        SendFacts broken = allowed();
        broken.settings.proofRun = ProofRun::D;
        broken.proofRows.reset();
        broken.proofRecordProblem = "line 2 of proof-budget.jsonl is damaged";
        const auto refused = decideSend(broken);
        check(refused.code == "cli.proof.budget_unknown" && refused.message == "line 2 of proof-budget.jsonl is damaged; nothing was started", "the refusal says what is wrong");
        fs::remove_all(dir);
    }
    {  // MG-4672 (ruling 666): a usage reading starts Claude Code, so without a question set it is refused, not allowed
        const auto refusedNow = [] { const auto e = UsageConsent::refusal(); return e && e->code == "consent.required"; };
        check(refusedNow(), "no question set: refused");
        {
            const UsageConsent given([] { return std::optional<mg::Error>(); });
            check(!UsageConsent::refusal(), "the question says yes: not refused");
            const UsageConsent empty{UsageConsent::Ask()};
            check(refusedNow(), "an empty question: refused, the outer yes doesn't count");
        }
        check(refusedNow(), "after the reading: refused again");
    }
    if (failures == 0) std::printf("cli_send_guard_check: OK\n");
    return failures == 0 ? 0 : 1;
}
