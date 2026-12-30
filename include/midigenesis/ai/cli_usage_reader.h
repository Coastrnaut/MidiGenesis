#pragma once
// MG-3662: the automatic usage reader of the Claude Code route. Qt-free and pure: the report command's fixed arguments,
// the parser of its two usage lines, the "is a reading due" rule and the usage-log entry. It starts nothing and reads
// nothing; the studio route runs the command (src/qt/cli_studio_route.cpp) and keeps only the figures.
#include <array>
#include <cstddef>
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
// MG-3929: the report scans all local session history and often needs more than 90 s; a run waiting for another run's
// read waits the limit plus the failure hold plus 30 s, so it outlasts a full read and its hold.
inline constexpr std::int64_t kUsageReadTimeoutSeconds = 300;
inline constexpr std::int64_t kUsageFailureHoldSeconds = 60;    // no new read of the login after a failed read
inline constexpr std::int64_t kUsageLockWaitSeconds = kUsageReadTimeoutSeconds + kUsageFailureHoldSeconds + 30;  // 390 s
inline constexpr std::int64_t kUsageReadIntervalSeconds = 300;  // during a run (the runner, MG-3656)

// MG-3908: exactly `-p /usage` (Claude Code's local usage report, not a model send, so the send path's isolation flags
// do not apply; with them Claude Code 2.1.353 sent "/usage" to the model as a prompt). Never --bare.
std::vector<std::string> usageReportArgs();

// Reads "Current session: N%" and "Current week (all models): N%" (N whole or decimal, 0..100; CRLF or LF; other lines
// ignored). cli.usage.reader_failed when a line is missing or a figure is not a number or outside 0..100. MG-3908:
// cli.usage.reader_model_reply_suspected when there is no "Current week (all models):" line, the text is not blank and no
// line is a usage label ("Current session...", "Current week...", or a first word "usage"): a possible model send. The reading's
// source is kUsageReaderSource and its time `now`.
Result<UsageReading> parseUsageReport(std::string_view report, std::int64_t now);

// True when there is no reading or the newest one is older than kCliReadingMaxAgeSeconds at `now`.
bool readingDue(const std::optional<UsageReading>& last, std::int64_t now);

// During a run the person started: true when there is no reading or the newest one is at least
// kUsageReadIntervalSeconds old at `now` (FR-007). The batch runner asks before each step.
bool runReadingDue(const std::optional<UsageReading>& last, std::int64_t now);

// One usage-log line: {schema, at, ok, five_hour_percent, weekly_percent, source[, delivered]} for a reading, or
// {schema, at, ok:false, code, reason, source[, api_key_variables][, delivered]} for a failure. Never the report text.
// MG-3908: every line has auth_mode ("subscription", or "api_key_set" when apiKeyNames is not empty); a
// cli.usage.reader_model_reply_suspected line has possible_send: true.
// MG-3773: a failure whose report text was kept names the file (`raw_file`, the file name only).
Json usageLogEntry(const Result<UsageReading>& r, std::int64_t at, std::optional<std::int64_t> delivered,
                   const std::vector<std::string>& apiKeyNames = {}, const std::string& rawFile = std::string(),
                   std::optional<int> exitCode = std::nullopt);
// MG-3908 (research): every line also has at_utc ("YYYY-MM-DDTHH:MM:SSZ") and exit_code (the program's exit code, or
// null when it was not started or did not end normally). A usage read is never a song cell or a send: it has no cell
// record, attempt or start-order entry, only its own usage-log line.

// MG-3773: the text kept when a report cannot be read: at most kUsageRawCapBytes (then "\n[cut at 64 KiB]\n"), with
// every e-mail address replaced by "[email]" and every token-shaped string by "[token]" (a run of 24 or more letters,
// digits, '_' or '-' holding both letters and digits, or any such run starting "sk-").
inline constexpr std::size_t kUsageRawCapBytes = 65536;
// MG-3773: the factory reader's retries after a failed read (cli.usage.reader_failed): 3 s, 30 s, then 60 s (about 93 s in
// all), so a short window in which Claude Code's report shows no figures is ridden out; every try is a usage-log line.
inline constexpr std::array<int, 3> kUsageRetryWaitsMs = {3000, 30000, 60000};
std::string maskUsageReport(std::string_view report);
// "usage-raw-YYYYMMDDTHHMMSSZ.txt" for the reading time (UTC).
std::string usageRawFileName(std::int64_t at);

// ---- MG-3929: one shared recent reading per login ----
// Runs of one login (one Claude Code settings folder) share the newest valid reading, from a /usage read or from a
// reply's own rate-limit event, in one file beside the turn lock. It holds the figures, their source time and source,
// a sha256 of the login key, and the last report without figures (time and reason, never a figure); no key, token,
// path or account name. Only a real read or a finished reply writes it.
// MG-4108: /3 adds the start record, the folder limit's due time and the folder stop; /2 files are still read (their
// reading and counters) and become /3 at the next write; /1 files are ignored (MG-3929 FR-016).
inline constexpr const char* kUsageSharedSchema = "mg.cli_usage_shared/3";
inline constexpr const char* kUsageSharedSchemaV2 = "mg.cli_usage_shared/2";
inline constexpr std::int64_t kUsageExtraUsageHoldSeconds = 24 * 3600;     // FR-014: extra usage holds the login
// MG-4108: /3 has a file name of its own. A program of the /2 drop reads only the old name and would take a /3 file for
// none, read and overwrite it, erasing the folder stop; with its own name the older program never sees it, and this
// program never reads or writes the old name (lanes of both versions keep separate counts: README).
// MG-4198: the /3 record of each login is kept in a file of its own (usageStateFileName); this one file per share folder
// held one login, so a second login's write replaced the first login's stop and counts. It is only read now: taken over
// once by the login it names while that login has no file of its own, never written, renamed or removed.
inline constexpr const char* kUsageSharedFileNameV3 = "midigenesis-claude-usage-shared-v3.json";
// MG-4198: "midigenesis-claude-usage-state-v4-<first 16 hex digits of the login key>.json": no account name, address or
// path, only the hash of the settings folder (usageLoginKey).
std::string usageStateFileName(const std::string& loginKey);
// MG-4198: the login's state file (or, before a takeover, the v3 file) exists but cannot be read as this login's record;
// no usage read starts and the file is left for a person to check.
inline constexpr const char* kUsageStateUnreadableCode = "cli.usage.state_unreadable";
// MG-4858 (ruling 294): the login's record is missing, or was made anew, although earlier calls were made: a hold in it may be
// lost, so nothing is sent until a reading succeeded.
inline constexpr const char* kUsageStateMissingCode = "cli.usage.state_missing";
inline constexpr const char* kUsageSharedFileNameV2 = "midigenesis-claude-usage-shared.json";  // the /2 drop's; never touched
inline constexpr const char* kUsageStreamSource = "claude stream rate_limit_event";
inline constexpr std::int64_t kUsageShareMaxAgeSeconds = 300;   // from the source time, also after a send
struct SharedUsage {
    std::optional<UsageReading> reading;  // readAt = source time; source kUsageReaderSource or kUsageStreamSource
    std::string status;                   // the stream event's status ("allowed", ...); empty for a /usage reading
    std::int64_t failedAt = 0;            // the last report without figures (0: none)
    // MG-3929 (lead, agent-guard's finding): a running number of failed reads of this login, written under the lock
    // and kept past the hold, and its value at the last good read; a run is charged one try for every failure since
    // its start (or its last reading), also for one it never saw during its hold. Time does not decide it.
    std::int64_t failedReads = 0;
    std::int64_t failedReadsAtSuccess = 0;
    std::int64_t extraUsageAt = 0;        // FR-014: a reply said isUsingOverage true (0: none); held kUsageExtraUsageHoldSeconds
    // MG-4198: in memory only: extraUsageAt stands for a note beside the state file that cannot be read (its time is this
    // look's); such a time is never written into the state file, so the hold ends when a person removes the note.
    std::string extraUsageNote;
    std::string failureReason;
    // MG-4108: the folder limit. nextReadDue: set with a failure when the failures in a row reach
    // kUsageFolderLimitFailures (that failure's time + kUsageFolderLimitWaitSeconds; 0: none), cleared by a good read.
    std::int64_t nextReadDue = 0;
    std::int64_t startSeq = 0;  // read starts written so far; the next start is number startSeq + 1
    struct Start {
        std::int64_t n = 0, at = 0, lane = 0, pid = 0;  // "read n started at `at`" by that lane and process
    };
    std::optional<Start> openStart;  // a read that has started and not yet ended
    struct Stop {
        std::int64_t at = 0, lane = 0;
    };
    std::optional<Stop> modelReplyStop;  // the first suspected model reply; no expiry, cleared only by a person
    // MG-4858 (ruling 332): a limit that Claude Code refused a send for. It ends at its own reset time, or when a reading made by
    // the program from `from` on shows its window below 100%. Typed figures never end it.
    struct Limit {
        std::int64_t from = 0;   // the first second whose readings count: after the refusal and the takeover (0: no limit)
        std::int64_t until = 0;  // the reset time (0: not known, so only a reading ends it)
        bool holds(std::int64_t now) const { return from > 0 && (until == 0 || until > now); }
    };
    struct Refused {
        Limit weekly, fiveHour;
    };
    Refused refused;
    bool readAnew = false;  // MG-4858: the record before this one was lost; no send before a successful reading
    // MG-4108 (research check of 9cf024f13f): in memory only, never written. The fields whose time lay more than 60 s
    // ahead of the reader's clock and were set to that clock (a stop is never dropped for being "in the future"; only a
    // permission, an allowed reading, may be). The route writes such a file back once, so a clamped time runs out.
    std::vector<std::string> clamped;
};

// ---- MG-4108: the usage-read limit of the whole share folder ----
inline constexpr std::int64_t kUsageFolderLimitFailures = 8;       // failed reads in a row before the wait
inline constexpr std::int64_t kUsageFolderLimitWaitSeconds = 1800;  // no read for 30 minutes, then one single read
inline constexpr std::int64_t kUsageStartGraceSeconds = 30;        // an open start record older than the read limit + this is dead
inline constexpr const char* kUsageFolderLimitCode = "cli.usage.folder_limit";
inline constexpr const char* kUsageStartUnwritableCode = "cli.usage.start_record_unwritable";
inline constexpr const char* kUsageModelReplySuspectedCode = "cli.usage.reader_model_reply_suspected";
// failedReads - failedReadsAtSuccess, never below 0 (only a good usage read moves failedReadsAtSuccess).
std::int64_t usageFailuresInRow(const SharedUsage& s);
// One failed read at `at`: the count rises by one, the hold starts and, from the eighth in a row, the next read is due
// 30 minutes later.
void recordFailedUsageRead(SharedUsage& s, std::int64_t at, const std::string& reason);
// MG-4858: one record from two of the same login; of each field the stricter value counts (specs/4858-.../data-model.md). `old` is
// the record in the temporary folder: of its figures only a refused limit is taken, never an allowed one.
SharedUsage stricterUsage(SharedUsage own, const SharedUsage& old);
// What a lane does next, in this order: Use a valid reading (or extra usage); Stopped by the folder stop; Charge a
// failure this run has not yet counted (MG-3929); Wait while a start record is open (at most the read limit + 30 s
// old); CountDead an older open record (it becomes one failure); FolderLimit while 8 or more failures in a row and the
// due time is ahead; Wait during the 60 s hold; else Read (after writing a start record).
enum class UsageStep { Use, Stopped, Charge, Wait, CountDead, FolderLimit, Read };
UsageStep decideUsageStep(const std::optional<SharedUsage>& s, std::int64_t charged, std::int64_t now, std::int64_t readLimitSeconds);
// "2026-12-22 21:30:00 UTC (16:30 EST)"
std::string usageTimeText(std::int64_t t);
// The pause texts: the reason, the failures in a row, when the next read is due (or that a person must clear the
// stop) and what a person can do (contracts/folder-limit.md).
std::string usageFolderLimitText(const SharedUsage& s, std::int64_t now);
// Notes that Claude Code refused a send at `at` for one window (its reset time; 0: not known).
void noteRefusedLimit(SharedUsage& s, bool weekly, std::int64_t at, std::int64_t resetsAt);
// The refusal while a refused limit holds: cli.usage.weekly_stop or cli.usage.five_hour_pause, with the time. nullopt: none.
std::optional<Error> refusedLimit(const SharedUsage& s, std::int64_t now);
// What follows "a person can wait": typed figures help, except after the record was lost (MG-4858).
std::string usageOrTypeIt(const SharedUsage& s);
std::string usageFolderStopText(const SharedUsage& s);
std::string usageFailuresText(const SharedUsage& s);
// sha256 hex of "claude-config:" + the settings folder given to Claude Code (CLAUDE_CONFIG_DIR), or of
// "claude-config:default" when none is given.
std::string usageLoginKey(const std::string& configDir);
// nullopt for damaged text, another schema or another login. The reading is dropped when its source time is in the
// future (more than 60 s), older than kUsageShareMaxAgeSeconds at `now`, or its figures are outside 0..100; the failure
// is kept only while it is at most kUsageFailureHoldSeconds old and not in the future.
// holdSeconds: how long a recorded failure holds the login (kUsageFailureHoldSeconds; a test may shorten it).
std::optional<SharedUsage> parseSharedUsage(std::string_view text, const std::string& loginKey, std::int64_t now,
                                            std::int64_t holdSeconds = kUsageFailureHoldSeconds);
std::string sharedUsageText(const SharedUsage& s, const std::string& loginKey);
// The newest figure by source time counts, also when it is lower (a manual reset keeps the same reset time); an older
// one never replaces a newer one; at the same time the higher counts. The failure part of `old` is kept. A refused limit in it is
// noted in `refused`, and one that it shows to be over is ended there (MG-4858).
SharedUsage mergeSharedReading(const std::optional<SharedUsage>& old, const UsageReading& incoming, const std::string& status);
// What a lane goes by when its own usage report has come and `inFile` is the login's shared reading by then: a newer reading or a refusal
// in the file binds it (shared). MG-4573 (ruling 356): a newer reading without a five-hour figure (a reply's event) never hides the figure
// of the report, or "unknown" would count as room; the larger weekly figure then counts.
UsageReading ownReportBeside(const UsageReading& own, const UsageReading& inFile);
// A reply stream's "rate_limit_event" lines (Agent SDK reference SDKRateLimitEvent / RateLimitInfo: status "allowed",
// "allowed_warning" or "rejected"; rateLimitType "five_hour", "seven_day", "seven_day_opus", "seven_day_sonnet" or
// "overage"; utilization 0..1). The stream's unifiedWindows.seven_day and isUsingOverage fields are not in the
// reference (seen in the recorded streams; source_documented false).
// - reading: the last event with a weekly utilization (0.01 = 1%; above 1 counts as 100; negative or not finite is
//   malformed): weeklyPercent = utilization * 100, no five-hour figure (fiveHourReported false, never 0%), readAt = the
//   line's written_at (UTC, "YYYY-MM-DDTHH:MM:SS[.fff]Z"), source kUsageStreamSource. "allowed" and "allowed_warning" go
//   by the percentage. "rejected" (the window's status, else the event's): weeklyRejected for the weekly window (the
//   window's own status, or the type seven_day), fiveHourRejected for a five_hour type (with resetsAt);
//   seven_day_opus and seven_day_sonnet limit one model family only and leave the reading by its percentage (MG-4047). A rejected event
//   with no readable type, or an unknown or missing status, makes unknownStatus true and the reply gives no reading.
// - usingOverage: isUsingOverage true in any event, also one without a weekly window.
// nullopt when the stream has no parseable rate-limit event at all.
struct StreamUsage {
    std::optional<UsageReading> reading;
    std::string status;          // the counted event's status
    bool unknownStatus = false;  // some event's status could not be read as documented: no reading, never shared
    bool usingOverage = false;
    bool fiveHourRejected = false;  // also from an event without a weekly window
    std::int64_t fiveHourResetsAt = 0;
    std::int64_t eventAt = 0;  // the last event's written_at
    // MG-4047: the last event whose status is "rejected", also with an unknown status elsewhere, no weekly window or
    // no written_at: its rateLimitType as given ("" when not given) and its resetsAt (0 unknown).
    bool rejected = false;
    std::string rejectedType;
    std::int64_t rejectedResetsAt = 0;
    // MG-4858 (ruling 332): the last refusal of the weekly window, also without a figure or with an unknown status elsewhere; its
    // written_at and reset time (0: not given).
    bool weeklyRejected = false;
    std::int64_t weeklyRejectedAt = 0, weeklyResetsAt = 0;
};
std::optional<StreamUsage> readingFromStream(std::string_view rawStream);
// MG-4858: the limits for which Claude Code refused this reply, with a figure or without; `now` for an event without a time.
SharedUsage::Refused refusedInReply(const StreamUsage& reply, std::int64_t now);
// Adds limits to a record. One that a newer reading in the record shows to be over is not added.
void addRefusedLimits(SharedUsage& s, const SharedUsage::Refused& more);
// Drops allowed figures from before a limit that holds: they send nothing; the usage is read anew.
void dropFiguresBeforeLimits(SharedUsage& s, std::int64_t now);

}  // namespace mg::ai
