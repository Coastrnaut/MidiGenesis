// MG-3588: the Qt-free send guard of the studio's Claude Code CLI route (see the header and
// specs/3588-mg-3588-studio-cli-backend/contracts/cli-send-guard.md).
#include "midigenesis/ai/cli_send_guard.h"

#include <algorithm>
#include <utility>

#include "midigenesis/ai/claude_cli.h"

namespace mg::ai {

namespace {
const UsageConsent*& usageConsentNow() {
    thread_local const UsageConsent* now = nullptr;
    return now;
}
}  // namespace

UsageConsent::UsageConsent(Ask ask) : ask_(std::move(ask)), before_(usageConsentNow()) { usageConsentNow() = this; }
UsageConsent::~UsageConsent() { usageConsentNow() = before_; }
std::optional<Error> UsageConsent::refusal() {
    const UsageConsent* now = usageConsentNow();
    if (now && now->ask_) return now->ask_();
    return Error{"consent.required", "allow Claude Code for this project first; nothing was started"};  // as decideSend says it
}

std::string proofRunName(ProofRun p) {
    switch (p) {
        case ProofRun::D: return "D";
        case ProofRun::B: return "B";
        case ProofRun::E: return "E";
        case ProofRun::C: return "C";
        case ProofRun::None: break;
    }
    return "none";
}

std::optional<ProofRun> parseProofRun(std::string_view text) {
    if (text == "none") return ProofRun::None;
    if (text == "D") return ProofRun::D;
    if (text == "B") return ProofRun::B;
    if (text == "E") return ProofRun::E;
    if (text == "C") return ProofRun::C;
    return std::nullopt;
}

int proofShare(ProofRun p) {
    switch (p) {
        case ProofRun::D: return 4;
        case ProofRun::B: return 6;
        case ProofRun::E: return 4;
        case ProofRun::C: return 10;
        case ProofRun::None: break;
    }
    return 0;
}

Status validateCliRouteSettings(const CliRouteSettings& s) {
    if (!(s.pauseLimitPercent >= 1.0 && s.pauseLimitPercent <= kCliDefaultPauseLimitPercent))
        return Error{"cli.settings.pause_limit", "the five-hour pause limit must be between 1% and 95%; a higher limit is not allowed"};
    if (s.personalCallCap && *s.personalCallCap < 1)
        return Error{"cli.settings.call_cap", "a personal call cap must be at least 1 (or no cap)"};
    if (s.sizeLimitBytes < 1 || s.sizeLimitBytes > kCliMaxRequestBytes)
        return Error{"cli.settings.size_limit", "the request size limit must be between 1 and 400,000 bytes"};
    return Unit{};
}

std::string extraUsageText(const UsageReading& r) {
    return r.extraUsageNote.empty() ? "Claude Code reported that this login is using extra usage, so further sends could cost money"
                                    : "further sends could cost money: " + r.extraUsageNote;
}

Status validateUsageReading(const UsageReading& r) {
    auto pct = [](double v) { return v >= 0.0 && v <= 100.0; };
    if (!pct(r.fiveHourPercent) || !pct(r.weeklyPercent))
        return Error{"cli.usage.invalid", "usage readings are percentages from 0 to 100"};
    if (!r.weeklyReported && !r.weeklyRejected && !r.fiveHourRejected && !r.usingOverage)  // MG-3910: unknown never counts as 0%
        return Error{"cli.usage.invalid", "the weekly usage is unknown"};
    if (r.source.empty()) return Error{"cli.usage.invalid", "a usage reading needs its source (entered or a reader's name)"};
    if (r.readAt <= 0) return Error{"cli.usage.invalid", "a usage reading needs the time it was taken"};
    return Unit{};
}

bool readingFresh(const UsageReading& r, std::int64_t now, std::optional<std::int64_t> lastSendStartedAt) {
    if (!validateUsageReading(r)) return false;
    if (now - r.readAt > kCliReadingMaxAgeSeconds) return false;
    if (r.readAt - now > 60) return false;  // a clock in the future is not a reading of now
    if (lastSendStartedAt && r.readAt <= *lastSendStartedAt) return false;
    return true;
}

bool readingFreshBySequence(const UsageReading& r, std::int64_t now, std::int64_t sendsStarted) {
    if (!validateUsageReading(r)) return false;
    if (now - r.readAt > kCliReadingMaxAgeSeconds) return false;
    if (r.readAt - now > 60) return false;
    return r.sendsSeen >= 0 && r.sendsSeen == sendsStarted;
}

ProofUse proofUse(const std::vector<ProofBudgetRow>& rows, ProofRun run) {
    ProofUse u;
    u.total = static_cast<int>(rows.size());
    for (const auto& r : rows)
        if (r.cutOff || r.proof == run) ++u.share;
    return u;
}

CallsLeft callsLeft(const CliRouteSettings& s, std::int64_t personalCallsStarted, const std::vector<ProofBudgetRow>& rows) {
    CallsLeft c;
    if (s.personalCallCap) c.personal = std::max<std::int64_t>(0, *s.personalCallCap - personalCallsStarted);
    if (s.proofRun != ProofRun::None) {
        const ProofUse used = proofUse(rows, s.proofRun);
        c.proof = std::max(0, std::min(proofShare(s.proofRun) - used.share, kProofBudgetTotal - used.total));
    }
    return c;
}

namespace {
GuardDecision refuse(std::string code, std::string message) {
    GuardDecision d;
    d.code = std::move(code);
    d.message = std::move(message);
    return d;
}
bool hasBare(const std::vector<std::string>& args) {
    return std::any_of(args.begin(), args.end(), [](const std::string& a) { return a == "--bare" || a.rfind("--bare=", 0) == 0; });
}
std::string pct(double v) {
    std::string s = std::to_string(v);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s + "%";
}
}  // namespace

std::optional<GuardDecision> proofSpentRefusal(const std::vector<ProofBudgetRow>& rows, ProofRun run) {
    const ProofUse used = proofUse(rows, run);
    if (used.share < proofShare(run) && used.total < kProofBudgetTotal) return std::nullopt;
    auto d = refuse("cli.proof.budget_spent", "proof " + proofRunName(run) + " has used " + std::to_string(used.share) + " of its " +
                                                  std::to_string(proofShare(run)) + " sends (" + std::to_string(used.total) +
                                                  " of 24 in all); nothing was started");
    d.proofSendsUsed = used.share;
    d.proofTotalUsed = used.total;
    return d;
}

GuardDecision decideSend(const SendFacts& f) {
    if (!f.consent.present || f.consent.withdrawn)
        return refuse("consent.required", "allow Claude Code for this project first; nothing was started");
    if (!sameCliVersion(f.consent.cliVersion, f.cliVersion) || f.consent.model != f.settings.model)
        return refuse("consent.required",
                      "consent was given for another Claude Code version or model; allow this version and model first; nothing was started");
    if (!f.apiKeyVariables.empty()) {
        std::string names;
        for (const auto& n : f.apiKeyVariables) names += (names.empty() ? "" : ", ") + n;
        return refuse("cli.api_key_source", "an API-key variable is set (" + names +
                                                "); Claude Code would not use the subscription, so nothing was started");
    }
    if (hasBare(f.args)) return refuse("cli.flag_forbidden", "the command line contains --bare, which is never used; nothing was started");
    if (f.userTextBytes > f.settings.sizeLimitBytes)
        return refuse("cli.request_too_large", "the request has " + std::to_string(f.userTextBytes) + " bytes, over the limit of " +
                                                   std::to_string(f.settings.sizeLimitBytes) + "; nothing was started");
    GuardDecision used;
    if (f.settings.proofRun != ProofRun::None) {
        if (!f.proofRows)
            return refuse("cli.proof.budget_unknown",
                          (f.proofRecordProblem.empty() ? std::string("the proof budget record is missing or cannot be read") : f.proofRecordProblem) +
                              "; nothing was started");
        if (auto spent = proofSpentRefusal(*f.proofRows, f.settings.proofRun)) return *spent;
        const ProofUse u = proofUse(*f.proofRows, f.settings.proofRun);
        used.proofSendsUsed = u.share;
        used.proofTotalUsed = u.total;
    }
    if (f.settings.personalCallCap && f.personalCallsStarted >= *f.settings.personalCallCap)
        return refuse("cli.calls.cap", "your call cap of " + std::to_string(*f.settings.personalCallCap) + " is reached; nothing was started");
    // MG-3929 FR-014/FR-017: extra usage stops Claude Code sends for the session, whatever the figures say.
    if (f.reading && f.reading->usingOverage) {
        auto d = refuse("cli.usage.extra_usage", extraUsageText(*f.reading) + "; Claude Code sends stop for this session");
        d.setsSessionStop = true;
        return d;
    }
    const bool fresh = f.reading && readingFresh(*f.reading, f.now, f.lastSendStartedAt);
    if (f.sessionStopped && !fresh) {
        auto d = refuse("cli.usage.weekly_stop",
                        "Claude Code sends are stopped for this session by the 100% weekly limit (the account has nothing left); enter a new "
                        "reading below 100% to continue");
        d.setsSessionStop = true;
        return d;
    }
    if (!fresh)
        return refuse("cli.usage.unknown",
                      "enter the current five-hour and weekly usage (a reading is valid for 10 minutes and not after a send); nothing was started");
    const UsageReading& r = *f.reading;
    if (r.weeklyRejected) {  // MG-3929 FR-017: the weekly window's status is rejected
        auto d = refuse("cli.usage.weekly_stop", "Claude Code rejected the send for the weekly limit (" + r.source +
                                                     "); Claude Code sends stop for this session");
        d.setsSessionStop = true;
        return d;
    }
    if (r.weeklyPercent >= kCliWeeklyStopPercent) {
        auto d = refuse("cli.usage.weekly_stop", "weekly usage is " + pct(r.weeklyPercent) + " (" + r.source +
                                                     "), at or above the 100% stop; Claude Code sends stop for this session");
        d.setsSessionStop = true;
        return d;
    }
    // A valid reading below the weekly stop clears an earlier session stop.
    const bool clears = f.sessionStopped;
    if (r.fiveHourRejected) {  // MG-3929 FR-017: the five-hour window is rejected: pause until its reset
        auto d = refuse("cli.usage.five_hour_pause", "Claude Code rejected the send for the five-hour limit (" + r.source +
                                                         "); send again after the five-hour reset");
        d.clearsSessionStop = clears;
        return d;
    }
    if (r.fiveHourReported && r.fiveHourPercent >= f.settings.pauseLimitPercent) {  // MG-3769: none reported, none to pause on
        auto d = refuse("cli.usage.five_hour_pause", "five-hour usage is " + pct(r.fiveHourPercent) + " (" + r.source +
                                                         "), at or above the pause limit of " + pct(f.settings.pauseLimitPercent) +
                                                         "; send again after a new reading below it");
        d.clearsSessionStop = clears;
        return d;
    }
    GuardDecision ok = used;
    ok.allow = true;
    ok.code = "allow";
    ok.message = "ready to send";
    ok.clearsSessionStop = clears;
    return ok;
}

}  // namespace mg::ai
