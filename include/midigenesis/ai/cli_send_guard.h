#pragma once
// MG-3588: the send guard of the studio's Claude Code CLI route (owner amendment 2026-12-13: "the studio may use Claude
// Code CLI headless mode as an opt-in backend that is always announced"). Qt-free and pure: it decides whether one send
// may start, in the fixed order of specs/3588-mg-3588-studio-cli-backend/contracts/cli-send-guard.md. It starts nothing,
// reads nothing and never infers a usage reading. The studio calls it at Send and again immediately before the program
// is launched; only `allow` both times starts the program.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ai {

// Proof runs (Codex ruling 9ede3ea1b item 2): one durable 24-send proof budget split D 4, B 6, E 4, C 10.
enum class ProofRun { None, D, B, E, C };
std::string proofRunName(ProofRun p);                         // none | D | B | E | C
std::optional<ProofRun> parseProofRun(std::string_view text); // the names above
int proofShare(ProofRun p);                                   // D 4, B 6, E 4, C 10, None 0
inline constexpr int kProofBudgetTotal = 24;

inline constexpr double kCliDefaultPauseLimitPercent = 95.0;   // owner decision 91
inline constexpr double kCliWeeklyStopPercent = 100.0;         // MG-3907: owner amendment 2026-12-22 (was 79, 2026-12-13)
inline constexpr std::int64_t kCliReadingMaxAgeSeconds = 600;  // Codex ruling 9ede3ea1b item 1
inline constexpr std::int64_t kCliMaxRequestBytes = 400000;    // spec 3588 FR-017

struct CliRouteSettings {
    std::string model;                                    // pinned full id, claude-...
    std::string effort;                                   // "" or low | medium | high | xhigh | max
    double pauseLimitPercent = kCliDefaultPauseLimitPercent;  // 1..95
    std::optional<int> personalCallCap;                   // none by default, or >= 1
    ProofRun proofRun = ProofRun::None;
    std::int64_t sizeLimitBytes = kCliMaxRequestBytes;    // 1..400000
};
// cli.settings.pause_limit (outside 1..95), cli.settings.call_cap (< 1), cli.settings.size_limit (outside 1..400000).
Status validateCliRouteSettings(const CliRouteSettings& s);

// A usage reading. Times are seconds since the Unix epoch.
struct UsageReading {
    double fiveHourPercent = 0;  // 0..100
    double weeklyPercent = 0;    // 0..100
    std::int64_t readAt = 0;
    std::string source;          // "entered" or the reader's name
    std::int64_t sendsSeen = -1; // MG-3675: sends started when the reading was taken (-1 unknown)
    // MG-3769 (owner decision 322): false when the usage report has no five-hour (session) figure at all, as on plans
    // whose report shows only weekly figures; fiveHourPercent is then 0 and means nothing, and the five-hour pause does
    // not apply (the 100% weekly stop still does).
    bool fiveHourReported = true;
    // MG-3910 FR-015: false when there is no weekly figure (a rejection or extra usage that came alone); weeklyPercent is then 0 and
    // means nothing. Such a reading only holds or stops a run; without a rejection or extra usage it is not valid.
    bool weeklyReported = true;
    // MG-3773: set only on a reader failure handed to the factory runner (the reading's time is 0, so it is never
    // valid): why there is no reading, naming the kept report file; the runner puts it in its pause message.
    std::string failureNote;
    // MG-3929: true when the reading came from the login's shared recent reading (written by another read or by a
    // reply's rate-limit event); readAt is then its source time and it is valid for kUsageShareMaxAgeSeconds only.
    bool shared = false;
    // MG-3929 (rate-limit statuses, Agent SDK SDKRateLimitEvent): "allowed" and "allowed_warning" go by the percentage;
    // "rejected" for the weekly window is the weekly stop, for the five-hour window the five-hour pause until resetsAt.
    bool weeklyRejected = false;
    bool fiveHourRejected = false;
    std::int64_t resetsAt = 0;  // the rejected window's reset (seconds since the epoch; 0 unknown); both rejected: the weekly one
    std::int64_t fiveHourResetsAt = 0;  // MG-4858: the five-hour window's own reset, from a reply; in memory only
    // MG-3929 FR-014: a reply's event said isUsingOverage true: further sends could cost money; the run stops
    // (cli.usage.extra_usage). The reading's figures may be absent then; this is checked before anything else.
    bool usingOverage = false;
    // MG-4198: set with usingOverage when it comes from a note beside the usage state file that cannot be read: which file
    // it is and what a person can do. In memory only.
    std::string extraUsageNote;
    // MG-3910: set with failureNote when the reader must not be asked again (a suspected model reply, an API-key variable).
    bool neverAskAgain = false;
    // MG-3910: set with failureNote when the reader knows when its next read can start (the folder limit of MG-4108; 0 unknown).
    std::int64_t askAgainAt = 0;
};
// MG-4198: why cli.usage.extra_usage stops the sends: Claude Code's own report, or the note that cannot be read.
std::string extraUsageText(const UsageReading& r);
// cli.usage.invalid when a percentage is outside 0..100, the weekly figure is unknown and nothing holds the run, the source is empty
// or the time is not set.
Status validateUsageReading(const UsageReading& r);

struct CliConsentRecord {
    bool present = false;
    bool withdrawn = false;
    std::string cliVersion;
    std::string model;
};

struct ProofBudgetRow {
    ProofRun proof = ProofRun::None;
    std::string projectId;
    std::int64_t callNumber = 0;
    std::int64_t startedAt = 0;
    bool cutOff = false;  // MG-4775: a line whose writing was cut off: one used send in the total and in every proof's share
};

// MG-4775: the one rule for used proof sends (the guard, the preview, the booking and the proof D report).
struct ProofUse {
    int share = 0;  // sends counted for this proof
    int total = 0;  // all sends
};
ProofUse proofUse(const std::vector<ProofBudgetRow>& rows, ProofRun run);

struct SendFacts {
    CliConsentRecord consent;
    std::string cliVersion;                     // the version of the program about to run
    std::vector<std::string> apiKeyVariables;   // names only (MG-1209 apiKeyVariables)
    std::vector<std::string> args;              // the built command line
    std::int64_t userTextBytes = 0;             // system + user text
    CliRouteSettings settings;
    std::optional<UsageReading> reading;
    std::optional<std::int64_t> lastSendStartedAt;
    std::optional<std::vector<ProofBudgetRow>> proofRows;  // nullopt: the record is missing or unreadable
    std::string proofRecordProblem;             // MG-4775: then what is wrong and what the person can do
    std::int64_t personalCallsStarted = 0;
    std::int64_t now = 0;
    bool sessionStopped = false;                // set by an earlier weekly stop
};

struct GuardDecision {
    bool allow = false;
    std::string code;          // "allow" or the refusal code
    std::string message;       // plain English, names only
    bool setsSessionStop = false;   // cli.usage.weekly_stop, cli.usage.extra_usage
    bool clearsSessionStop = false; // a valid reading under 100% while the session was stopped
    int proofSendsUsed = 0;    // rows of the chosen proof run
    int proofTotalUsed = 0;    // all rows
};
// MG-4775: cli.proof.budget_spent when the proof's share or the total is used up, else nothing.
std::optional<GuardDecision> proofSpentRefusal(const std::vector<ProofBudgetRow>& rows, ProofRun run);

// The contract's table order: consent.required, cli.api_key_source, cli.flag_forbidden, cli.request_too_large,
// cli.proof.budget_unknown, cli.proof.budget_spent, cli.calls.cap, cli.usage.extra_usage (MG-3929, before the
// reading's age), cli.usage.unknown, cli.usage.weekly_stop (100%, or the weekly window rejected),
// cli.usage.five_hour_pause, allow. A session stopped by the weekly limit stays stopped until a valid reading below 100% (MG-3907).
GuardDecision decideSend(const SendFacts& f);

// True when the reading is valid at `now`: not older than 600 s, not in the future by more than 60 s, and taken after
// the start of the last send.
bool readingFresh(const UsageReading& r, std::int64_t now, std::optional<std::int64_t> lastSendStartedAt);
// MG-3675 FR-010: valid, not older than 600 s, and no send started since it was taken (sendsSeen == sendsStarted).
bool readingFreshBySequence(const UsageReading& r, std::int64_t now, std::int64_t sendsStarted);

// MG-4672: a usage reading starts Claude Code, so the reader asks for the person's consent itself, right before each start: also after
// its own waits and between its tries. Who reads the usage for a batch or a song sets the question for the time of the reading; it
// belongs to the thread, because a reading runs on the thread that asks for it. No question set, or an empty one: refused.
class UsageConsent {
public:
    using Ask = std::function<std::optional<Error>()>;  // the refusal, when there is no consent now
    explicit UsageConsent(Ask ask);
    ~UsageConsent();
    UsageConsent(const UsageConsent&) = delete;
    UsageConsent& operator=(const UsageConsent&) = delete;
    static std::optional<Error> refusal();  // asks the question of this thread

private:
    Ask ask_;
    const UsageConsent* before_;
};

// Calls left for the preview: under the personal cap (nullopt: no cap) and under the proof share (nullopt: no proof run).
struct CallsLeft {
    std::optional<std::int64_t> personal;
    std::optional<int> proof;
};
CallsLeft callsLeft(const CliRouteSettings& s, std::int64_t personalCallsStarted, const std::vector<ProofBudgetRow>& rows);

}  // namespace mg::ai
