#pragma once
// MG-3656: the song factory batch runner over Create (owner decision 195: "make create fully implement the song
// factory"). Qt-free and network-free: it reads the factory arm and the pool, keeps the run folder, and sends each cell's
// Create request through a route (an interface; the routes live with their hosts: the scripted mock here, the Claude Code
// CLI route in midigenesis_ws, the API route of MG-3655). Every cell's record is written before its send and again before
// anything is shown; nothing is resent, switched or replaced by offline generation. The CLI usage reading is re-read
// before every CLI send and must be fresh (the product guard's rule): without an automatic reader (MG-3662) a run pauses
// at each stale reading, so it never runs unattended. Contract: specs/3656-mg-3656-factory-batch/contracts/factory.md.
//
// "Arm" here is the factory arm label (route x prompt sheet x model x CLI version); MG-3651's experiment arm keeps the
// ledger meaning (one plan template over items). Songs of two factory arm labels are two experiment arms there.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <tuple>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai::factory {

inline constexpr const char* kArmSchema = "mg.factory.arm/1";
// The batch runner's own cell list (lead decision: renamed from mg.factory.pool/1, which is MG-3653's brief pool).
inline constexpr const char* kCellsSchema = "mg.factory.cells/1";
inline constexpr const char* kMockSchema = "mg.factory.mock/1";
inline constexpr const char* kRunSchema = "mg.factory.run/1";
inline constexpr std::int64_t kHeartbeatSeconds = 30;   // MG-3669: the runner refreshes runner.lock and status.tsv
inline constexpr std::int64_t kLockStartSeconds = 90;    // MG-5245: no song starts, and a renewal needs the claim, from this age on
inline constexpr std::int64_t kTakeoverSeconds = 120;   // MG-3669: a heartbeat older than this frees the lock
inline constexpr std::int64_t kDefaultStallSeconds = 600;
inline constexpr std::int64_t kNoOutputSeconds = 300;   // MG-4200: a send that has written nothing for this long is named
// MG-3669: liveness of a lock holder on this host (test seam; default: platform::processStartTime(pid) == startTime).
struct Liveness {
    std::function<bool(long long pid, const std::string& startTime)> alive;
    std::string host;  // default: this host's name
};
inline constexpr const char* kRecoverySchema = "mg.factory.recovery/1";  // MG-3675: recovery is a new file
// MG-1373: a small receipt per attempt with a valid reply, written after the reply and before the record is rewritten, so
// a runner that ends between the two leaves a reply that can be checked and kept when the folder is opened again.
inline constexpr const char* kReplyReceiptSchema = "mg.factory.reply_receipt/1";
inline constexpr const char* kReplyReceiptFile = "reply-receipt.json";
// MG-1373 amendment 001: the attempt's `joined` part as the record would hold it (seams, checks, notes), saved before the
// receipt, which names its sha256 (joined_part_sha256). A recovered joined reply is read with it (withAcceptedJoin).
inline constexpr const char* kJoinedPartFile = "joined-part.json";
// The parts of the record that the receipt also carries (hashes, flags, versions, counts; never a text or a credential).
inline constexpr const char* kReceiptParts[] = {"send_identity", "bench",          "continuation",  "turns",         "safety_stop",
                                                "model_alias",   "model_resolved", "model_counted", "model_boundary"};
// MG-4885: the reply texts the runner kept in an attempt folder: reply.txt, then reply-N.txt by N (gaps allowed); only files that
// exist and can be read.
std::vector<std::string> keptReplyFiles(const std::filesystem::path& attemptDir);
// " Kept: reply-1.txt, reply-3.txt. This answer may be incomplete." (unmatched: that it is not used); "" without a file.
std::string keptFilesSentence(const std::vector<std::string>& kept, bool unmatched = false);
// MG-4885: the next action of a song whose send may have left and whose outcome is not known (MG-4725's owner-pending words):
// the common sentence, "Kept: ... This answer may be incomplete." when kept is not empty (or, when unmatched, the sentence that
// a refused receipt's files are not used), then the rerun step and its cost.
std::string uncertainNextAction(int cell, const std::vector<std::string>& kept, bool unmatched = false);
inline constexpr std::int64_t kConsentMaxAgeSeconds = 86400;            // MG-3675 FR-003 default
inline constexpr const char* kAttemptSchema = "mg.factory.attempt/1";  // eng-r8-assessment §3 (was mg.factory.cell/1)
inline constexpr const char* kSheetCreateV1 = "create-v1";  // MG-3589's built-in Create request (MG-3654 adds others)
// MG-3909: the run folder's resolved model of an alias arm, its boundaries, and the no-send model catalogue.
inline constexpr const char* kModelResolvedSchema = "mg.factory.model_resolved/1";
inline constexpr const char* kModelResolvedFile = "model-resolved.json";
inline constexpr const char* kModelsSchema = "mg.factory.models/1";
inline constexpr const char* kModelChangedCode = "factory.model.resolved_changed";
inline constexpr const char* kModelRecordUnreadableCode = "factory.model.record_unreadable";
inline constexpr const char* kModelRecordUnsavedCode = "factory.model.record_unsaved";
inline constexpr int kMaxJobs = 16;      // owner decision 200 parity (MG-3668): funk ran 12, industrial peaked at 25
inline constexpr int kDefaultJobs = 8;

struct Arm {
    std::string route;            // cli | api | mock
    std::string sheet = kSheetCreateV1;
    // MG-3654 amendment 006: a pinned mg.factory.sheet/1 sheet instead of create-v1: `sheet` names a built-in, legacy or harness
    // sheet ("id@version") or a sheet file (relative to the arm file), and sheet_sha256 pins its sheetHash. The host
    // resolves, checks and assembles it (ai never reads orchestration); "" with create-v1.
    std::string sheetSha256;
    std::string model;            // pinned model id (mock: a label); MG-3909: a cli arm may name opus, sonnet or haiku
    std::string modelAlias;       // MG-3909: the alias when `model` is one (cli arms only; pinned as model_alias), else ""
    std::string effort;           // "" or low | medium | high | xhigh | max
    int maxTokens = 8192;         // 1..128000
    double pauseLimit = 95.0;     // five-hour pause limit, 1..95 (cli)
    // MG-4573: `"usage_points_per_song"` (0.1..100), the planned usage points one song takes, used until a song of the
    // run folder that came in full has given a figure (until then a larger figure of the folder counts, MG-5323); absent: no planned estimate. Pinned in the label and plan hash.
    std::optional<double> usagePointsPerSong;
    std::string cliVersion;       // cli: `claude --version` text, recorded per cell
    // MG-3912 (owner decision 364): `"allow_continuation": true`; a song may use extra replies past the output limit. Only
    // for the cli route; part of the label only when set.
    bool allowContinuation = false;
    // MG-4251: `"join_checks": [names of kJoinChecks, in that order]`; a sign of one of them holds a joined song. Only with
    // allow_continuation; part of the label only when set. Empty: signs are recorded and hold nothing.
    std::vector<std::string> joinChecks;
    int wallLimitS = 3600;        // MG-3668: per-call wall limit, 60..14400 s; the call and all it started are ended
    std::string mockPath;         // mock: the mg.factory.mock/1 file (relative to the arm file)
    std::string mockSha256;       // filled by readArm
    // MG-3654 amendment 007: the sent-brief carrier (mg.factory.sent-briefs/1, relative to the arm file) and its pinned
    // sha256; both empty when the arm assembles from pool fields.
    std::string sentBriefsPath;
    std::string sentBriefsSha256;
    Json json;                    // the canonical arm as pinned (mock path replaced by its sha256)
    std::string label;            // sha256 of json.dump()
    std::filesystem::path baseDir;  // the arm file's folder (the mock script is read from there)
};

struct Cell {
    int number = 0;     // 1..9999, unique
    std::string title;  // unique, not empty
    std::string brief;  // the Create sentence, 1..4000 characters
    std::int64_t seed = 0;
    // MG-3654 amendment 006: with a sheet arm, the host's assembled user text and system text ("" = the create-v1
    // request of `brief`, no system text).
    std::string request;
    std::string system;
    // MG-3686: the existing title this brief is written for, {title, chart_sha256?, midi_sha256?}; null when unanchored.
    // A label, not a gate: the run record carries it and the provenance record compares it.
    Json anchor;
};

// Errors: factory.arm (and io.*). The mock file is read and hashed when route is mock.
Result<Arm> readArm(const std::filesystem::path& file);
Result<Arm> parseArm(const Json& j, const std::filesystem::path& baseDir);
// MG-3912 FR-027: what a person should know before a cli arm with effort max and without allow_continuation is approved; ""
// for every other arm. Only shown: it changes no request, no plan and no default.
std::string continuationWarning(const Arm& arm);
// MG-4397: what starting again, a rerun and a new plan send and cost. Shown wherever a person reads a plan before the approval; it
// is no part of the plan, the requests or the approval.
inline constexpr const char* kRestartCostText =
    "If you start this batch again, only songs that were not tried yet are sent; a finished, held, refused, failed or uncertain "
    "song is not sent again by itself. If you rerun a song, or make the batch again as a new plan, songs are sent again and cost "
    "again; an uncertain song may already have cost once. This approval covers reruns as long as it holds; a new plan needs its "
    "own.";
// Errors: factory.pool (a bad cell list), factory.pool_schema (any schema other than mg.factory.cells/1; an MG-3653
// brief pool is converted by the factory commands before this, never guessed here).
Result<std::vector<Cell>> parsePool(const Json& j);
Result<std::vector<Cell>> readPool(const std::filesystem::path& file, std::string* sha256Out = nullptr);
// The folder of one attempt of a cell: RUN/cells/NNN/attempt-K (MG-3661: the studio panel reads its record).
std::filesystem::path attemptFolder(const std::filesystem::path& runDir, int cell, int attempt);
// MG-3912: the text of an attempt that the runner chose for the song: joined.txt when the record says joined, else reply.txt.
// Every step after the run reads it here. Errors: factory.joined_unresolved, factory.joined_missing, factory.joined_mismatch,
// factory.reply_mismatch, cli.io.
struct SongText {
    std::string text, sha256;
    std::string file;                // joined.txt or reply.txt
    std::string lastReplySha256;     // the raw last reply (reply.txt)
    std::string rule;                // the continuation's rule, "" without a continuation
    bool severalReplies = false;     // joined, or continued by Claude Code: never a first pass
    std::vector<std::string> warnings;  // one per seam inside a line or at a line end: its line in joined.txt, and who accepted it
};
bool severalReplies(const Json& attemptRecord);
Result<SongText> songText(const std::filesystem::path& attemptDir, const Json& attemptRecord);

// The exact outbound user text of a cell (MG-3589 Create request for its brief: one user turn, no system prompt).
Result<std::string> cellRequestText(const Cell& c);

// ---- join_turns (also used by Create, N=1) --------------------------------------------------------------------------
struct Seam {
    std::string kind;  // repeat | line_end | cut_line | inside_line (MG-4182: joinContinued decided a seam inside a line)
    std::string note;  // what happened, e.g. "3 repeated lines taken out"
    int line = 0;      // repeat, joinContinued: the seam's line in the joined text, from 1
    std::string removed = {};  // repeat: the lines that were taken out
    std::string reading = {};  // inside_line (MG-4182): as_sent | with_break
    std::string reason = {};   // inside_line: why that reading; "; number at the seam" when a digit stands on both sides
    std::string before = {};   // inside_line: up to 60 characters before the seam
    std::string after = {};    // inside_line: up to 60 characters after the seam
};
// MG-4250: the rule that reads the BAR lines at a seam. 2: bars count as the chart reader counts them. 3: a cut right after a PAT
// line is a seam of that part too. A record keeps the number it was judged by; one without a number was judged by an earlier rule.
// Raise it with every change of what the rule takes or holds.
inline constexpr int kBarRuleVersion = 3;
struct Join {
    bool resolved = true;     // false: a seam the rule cannot decide (the cell is held, factory.seam_unresolved)
    bool joined = false;      // true when two or more text turns were joined (turns with no text are left out)
    std::string text;         // the joined text (empty when not resolved)
    std::vector<Seam> seams;
    std::string unresolvedNote;
    bool barRule = false;       // joinContinued: joined, and the BAR numbers say nothing against it
    int barRuleVersion = 0;     // joinContinued: the version of the BAR rule that judged the text, taken or held; 0: not judged
    std::string rule;           // one_text | last_alone | restart (MG-4199) | joined | one_reading (MG-4182) | undecided
    std::vector<int> setAside;  // joinContinued: numbers (from 1) of the replies whose text is not used
    std::vector<int> seamLines;  // joinTurns (MG-3912 FR-030): each seam's line in the joined text, from 1
};
// MG-4251: signs that a line was lost or doubled at a seam. They find about half of such losses: no sign never means that the
// song is complete. The names are also the values of the arm's join_checks.
inline constexpr int kJoinChecksVersion = 1;
inline constexpr const char* kJoinChecks[] = {"part_length", "unplaced_part", "drum_rows", "empty_bar", "line_twice"};
struct JoinSign {
    std::string check;  // one of kJoinChecks
    int line = 0;       // in the joined text, from 1
    std::string note;   // a sentence for a person
};
struct JoinSigns {
    bool checked = false;  // false: the text does not read in the dialect (without one, in either), so nothing was looked for
    std::vector<JoinSign> signs;
};
// Reads a resolved join with the chart reader (contracts/join-checks.md of MG-4251). Changes nothing.
JoinSigns joinSigns(const Join& j, std::string_view dialect);
// The texts of the assistant messages of a stream-json run that carry text, in order.
std::vector<std::string> assistantTurnTexts(std::string_view streamJson);
// Joins the turns by the factory seam rule. A turn with no text (empty or blank) is not a seam and is left out; with one
// text turn left the reply is delivered unchanged (joined false).
Join joinTurns(const std::vector<std::string>& turns);
// MG-3912 FR-030: "" when the joined text reads as a chart of the dialect (funk | industrial | mixed: either; unknown: not read);
// otherwise the reader's first error line and reason, and whether that line is at a seam or away from every seam.
std::string joinedChartProblem(const Join& j, std::string_view dialect);
// MG-3912: a person's acceptance of a join that the runner may not make by itself. `acceptance.json` beside the attempt names the
// person and the sha256 of joined.txt; the attempt's record.json never changes. withAcceptedJoin gives the record as later steps
// read it: `joined` resolved, with `accepted_by`. Errors of acceptJoin: factory.accept_join.
// MG-1373 amendment 001: a record that still says sending, but whose reply a recovery has checked and kept, is given as a finished one.
struct JoinOffer {
    std::string text, sha256;
    std::vector<Seam> seams;  // each note shows its line with the seam marked
    std::string why = {};     // MG-4251: the note of a song that a join check holds
};
Result<JoinOffer> offerJoin(const std::filesystem::path& runDir, int cell);
Status acceptJoin(const std::filesystem::path& runDir, int cell, const std::string& joinedSha256, const std::string& author, std::int64_t now);
Json withAcceptedJoin(const std::filesystem::path& attemptDir, Json attemptRecord);

// ---- MG-4119: Claude's safety check ----------------------------------------------------------------------------------
inline constexpr const char* kRetryAcceptanceSchema = "mg.factory.retry_acceptance/1";
// A song from Claude Code's own second try after a safety stop (class safety_retried) counts only after a person accepts
// it: acceptance.json beside the attempt (the record never changes). Refused (factory.accept_retry) with a wrong class,
// a sha256 that is not reply.txt's, or an acceptance that exists; nothing is written then.
Status acceptRetry(const std::filesystem::path& runDir, int cell, const std::string& replySha256, const std::string& author, std::int64_t now);
// "" when the cell's last attempt is no safety stop; else the code it was recorded under: cli.safety_stop,
// factory.safety_retried, or an older code (cli.model_swap, cli.error_result, factory.cli_continued) whose stream.jsonl
// shows a safety stop or Claude Code's retry line and replies of one model only (contract rule 4). Reads only.
std::string safetyStopOf(const std::filesystem::path& runDir, int cell);
// MG-4833: as safetyStopOf, but factory.safety_stop_unknown when the record, or the stream it is decided by, cannot be read.
Result<std::string> knownSafetyStop(const std::filesystem::path& runDir, int cell);
// "" when the attempt (as withAcceptedJoin gives it) is a finished answer that may be filed as a song: class ok and replied, or
// class safety_retried that a person accepted. Every other class, also one that is not known yet, is named with its reason.
std::string unfinishedAnswer(const Json& attempt);
// The mark of an answer that came after a safety stop, for the song's record: {stops, retries, category, accepted_by}; null without one.
Json safetyMark(const Json& attempt);
inline constexpr const char* kSafetyStopNext =
    "Claude's safety check stopped this request; it was not sent again. Write the brief differently in a new plan, or leave this song out.";

// ---- MG-3912: an answer that Claude Code continued by itself --------------------------------------------------------
struct StreamReply {  // one reply of the model; its lines in the stream share one message id
    std::string id;
    std::string text;                         // all its text blocks
    std::string stopReason;                   // "" when the stream does not give it
    std::optional<std::int64_t> outputTokens;  // only with a stop reason: before it the stream holds a first count
    bool cutOff = false;                      // a message that Claude Code wrote by itself followed
};
struct StreamFacts {
    bool synthetic = false;  // Claude Code wrote a user message by itself
    std::string model;       // the model of the replies, "" when not given
    bool outputLimitError = false;  // it ended with an error that names the output token maximum, and no other model answered
    std::string errorText;          // the words of that error; they come from Claude Code and are no reply
    std::optional<std::int64_t> numTurns, outputTokens;  // from the result line
    std::vector<StreamReply> replies;
    // MG-4119: Claude's safety check. Retry lines are Claude Code's own tries after a stop; they mark no cut.
    int refusalRetries = 0;
    bool safetyStop = false;  // the result is an error with stop_reason "refusal"
    std::string safetyCategory, safetyTerminalReason;
    std::optional<std::int64_t> safetyStops;
    bool otherModel = false;  // an assistant message of a model other than the first one (not <synthetic>)
    bool refusalEvent = false;  // the system event model_refusal_no_fallback
    bool textBeforeRetry = false;  // model text (not thinking) came before Claude Code's first retry line
    std::vector<CliRepeatLine> repeatLines;  // MG-4369: Claude Code's own repeats (`system/api_retry` lines)
    bool stopReasonInferred = false;  // MG-4619: a result line came, and no stop reason on it or on the last reply
};
// MG-4119: the safety_stop block of an attempt record (stopped, category, stop_reason, terminal_reason, safety_stops,
// retries); null when the stream shows no stop and no retry line.
Json safetyStopJson(const StreamFacts& f);
StreamFacts streamFacts(std::string_view streamJson);
// What shows that the answer was continued (synthetic_message, num_turns, output_tokens, message_ids, reply_stop_reason);
// empty for a one-reply answer.
std::vector<std::string> continuationSigns(const StreamFacts& f, const StructuredResponse& r, int maxTokens);
// The song in the replies of a continued answer, without a guess: the one text there is; or the last text alone when it
// starts the song again and is whole; or a join where the next text repeats the end of the one before, or the one before
// ends with a line end and the next begins with a chart line. After a join the BAR numbers of each PAT must go up, and no bar may
// be missing at a seam (but a copied PAT may start later). Anything else is not resolved; the note shows the seam.
Join joinContinued(const std::vector<StreamReply>& replies, std::string_view dialect = {});
// MG-4182: the MIDI bytes of a chart text as `midi-export` makes them (from its "SONG " line up to the first "\n```" fence;
// credit "MG Chart"; no SOUND programs); nullopt for a dialect other than funk, industrial or mixed (funk first, then
// industrial), on any reader error or a fatal reading, or when the MIDI is empty.
std::optional<std::string> chartMidi(std::string_view text, std::string_view dialect);
// All texts put together exactly as they came, for a person to judge; each seam's note shows its line.
Join joinExactly(const std::vector<StreamReply>& replies);

// ---- routes -------------------------------------------------------------------------------------------------------
struct SendOutcome {
    StructuredResponse response;
    std::vector<std::string> turns;   // per assistant turn texts when the route can see them (else empty)
    std::string rawStream;            // the raw stream when the route has one (saved as stream.jsonl)
    Json identity;                    // route facts of this send (CLI version, auth mode, flags sha256, mock ...)
    std::optional<double> costUsdEq;  // MG-3656 amendment 002: the route's reported cost of this send (CLI total_cost_usd)
    // MG-3719: set by a route that knows whether its program started (the CLI route); unset: a model or reported usage
    std::optional<bool> reachedModel;
    std::optional<StreamFacts> facts;  // MG-3912: set by the CLI route; unset: read from rawStream
    bool streamUnsaved = false;        // MG-3930: the route could not store its stream.jsonl
    Json limit;  // MG-4047: the usage limit that ended the send (cliLimitJson); null when none did
    std::string errorKey;  // MG-4047: names an error that no rule knows (cliErrorKey); "" when the route gives none
};
class RouteSender {
public:
    virtual ~RouteSender() = default;
    // One send; never retries, never resends, never throws. attemptDir is the attempt folder (the route may write its
    // transcript there).
    virtual SendOutcome send(const StructuredRequest& req, const std::filesystem::path& attemptDir) = 0;
    std::function<void(int number)> onContinuation;  // MG-3930: the route calls it for each continuation, while the call runs
    // MG-4200: the route calls it with false once when nothing has come for kNoOutputSeconds since the start, and with true once at the
    // first output after that. A route that does not see its output while it arrives never calls it.
    std::function<void(bool outputCame)> onNoOutput;
    // MG-4574: the planned argv_sha256 of the cell being sent (set by the runner before each send; "" = none planned). A route
    // that builds a command line refuses with factory.argv_mismatch, before the program starts, when its line hashes otherwise.
    std::string plannedArgvSha256;
    // MG-4562: why the run stops, asked by the runner right before send() and by a route that starts a program right before the
    // start (it waits for nothing). An error: start nothing and give it back as the refusal of the send.
    std::function<std::optional<Error>()> lastLook;
};
class Route {
public:
    virtual ~Route() = default;
    virtual std::string name() const = 0;         // cli | api | mock
    virtual bool isMock() const = 0;
    virtual bool usesSubscriptionGuard() const = 0;  // cli: the usage reading and consent apply
    virtual Json identity() const = 0;            // recorded in the pin and every record
    // MG-4227: why this route may send nothing now (the studio's stored network mode), asked before every send and before
    // the usage reading of that send: the batch then pauses with this error and touches no further song. Default: never.
    virtual std::optional<Error> sendHold() const { return std::nullopt; }
    // MG-4462: the login's stored usage hold (extra usage, an unreadable usage state), asked by the runner before each song
    // when RunOptions::usageHold is unset; the Claude Code route asks it again right before its program starts. Default: none.
    virtual std::optional<Error> usageHold() const { return std::nullopt; }
    // One sender per worker thread (providers are not shared between threads).
    virtual std::unique_ptr<RouteSender> makeSender() = 0;
};
// Resolves the arm's route in a host; a host without the route returns factory.route_unavailable.
using RouteResolver = std::function<Result<std::unique_ptr<Route>>(const Arm&, const std::filesystem::path& runDir)>;

// The scripted mock route (mg.factory.mock/1). Every response and record is a mock.
Result<std::unique_ptr<Route>> makeMockRoute(const Arm& arm);

// ---- run folder and runner ----------------------------------------------------------------------------------------
// MG-3910: the poll interval and the longest wait of --wait-for-reset (defaults and accepted ranges).
inline constexpr int kResetPollMinutes = 10, kResetPollMinutesLow = 5, kResetPollMinutesHigh = 120;
inline constexpr int kResetMaxWaitHours = 168, kResetMaxWaitHoursLow = 1, kResetMaxWaitHoursHigh = 192;

// MG-4852: Stop and Pause of the window that started the run. They hold from the moment they are set, whether or not the STOP or
// PAUSE file could be written. The runner looks at them, as at the files, before it checks a song and again right before it starts it.
struct RunControl {
    std::atomic<bool> stop{false};
    std::atomic<bool> pause{false};
    std::atomic<int> going{0};  // written by the runner: songs started and not yet ended; they can still cost
};

struct RunOptions {
    std::filesystem::path runDir;
    std::shared_ptr<RunControl> control;  // MG-4852; none: the files alone
    int jobs = kDefaultJobs;              // 1..16
    std::optional<int> capCells;          // sends in this invocation
    int songsSentBefore = 0;              // MG-4810: by the caller since its start (factory interleave), named when the run halts
    bool dryRun = false;
    std::optional<int> rerunCell;         // factory rerun --cell N
    bool payAgain = false;                // MG-1373: the person has said yes to a rerun although this song's reply is stored (storedReply)
    bool acceptUncertain = false;         // MG-4409, MG-5423: ... although this song, or a part of it, may already have been paid for (checkSecondPayment); --pay-again gives both
    int pilot = 0;                        // plan: the first N cells are the pilot
    std::string poolSchema = kCellsSchema;  // plan: the schema of the pool file (pinned as pool_schema)
    int planVersion = 1;                  // plan: the pool's plan_version (MG-4574: 2 hashes the command lines); a planned folder keeps its own
    std::string purpose = "dev";          // plan: study | pilot | smoke | dev | conformance (pinned; §3 study.purpose)
    std::function<std::int64_t()> clock;  // seconds since the epoch (test seam; default: system clock)
    std::function<std::int64_t()> steadyClock;  // seconds on a clock that is never set back (test seam; default: steady_clock)
    std::function<void(const std::string& line)> print;  // one line per finished attempt, after its record
    // What the songs wait for: MG-5245 (since 5 s), MG-5323 (the first song, at once); "": the wait is over.
    std::function<void(const std::string& line)> onWaiting;
    // MG-3668: the usage source asked before every send on a subscription route (default: the typed-in usage.json, one
    // start per reading; MG-3662's automatic reader gives a fresh reading per start). The guard rules are unchanged.
    std::function<std::optional<UsageReading>()> usage;
    // MG-4573 (ruling 356): a full reading: as `usage`, but a shared reading without a five-hour figure or read before
    // notBefore (seconds) is not used, so a usage report is started. Unset: no full reading can be had.
    std::function<std::optional<UsageReading>(std::int64_t notBefore)> usageFull;
    // MG-3929: a finished reply's own rate-limit event as the after-send reading (also written to the login's shared
    // reading), so no usage read follows each send; nullopt (no usable event) falls back to `usage`.
    std::function<std::optional<UsageReading>(const std::string& rawStream)> usageFromReply;
    // MG-3929 amendment 001, MG-4462: a refusal here holds the run before the send (the login's stored extra-usage hold, or a
    // state file that cannot be read), with typed-in figures and with `usage` alike. Unset: the route's own hold (Route::usageHold).
    std::function<std::optional<Error>()> usageHold;
    // MG-3669: heartbeat interval in seconds (test seam) and the liveness used for the lock.
    int heartbeatSeconds = static_cast<int>(kHeartbeatSeconds);
    Liveness liveness;
    // Owner decision 207: a detached runner is unattended (target 80% delivered), any other run attended (95%).
    bool attended = true;
    // MG-3675: the consent age limit (the running program's sha256 compared with consent is programSha256 below), the
    // quiet folder (QUIET or gate.lock there hold every start) and its poll interval, and a test-only write seam (the
    // Nth record.json write fails; 0 off).
    std::int64_t consentMaxAgeSeconds = kConsentMaxAgeSeconds;
    // MG-4365: the shared consent file whose record of withdrawals the run obeys; empty: the person's own, as on the command line.
    std::filesystem::path consentStore;
    std::filesystem::path quietDir;
    int quietPollMs = 30000;
    int failWriteAt = 0;
    bool failReceiptWrite = false;  // test seam: the reply receipt write fails (MG-1373 FR-010)
    // MG-4562 test seam: called as soon as an ended song gives a reason to stop the run, before that song waits for the start
    // lock (the unsaved file's name, the refusal's code, "record.json", "usage_after", "model" or "model-resolved.json").
    std::function<void(const std::string& why)> onStopComing;
    // MG-5223, for tests only: called with ("reply", cell) right after a send has returned, and with ("waits", 0) when a job begins
    // to wait for the song of another job that is being closed. MG-5006: ("status", 0) comes when status.json holds the end of the run and
    // events.log not yet. closingLineMs: after this wait one line is printed.
    std::function<void(const char* step, int cell)> onStep;
    int closingLineMs = 60000;
    bool failStartEvent = false;    // test seam: the `start` event append fails (MG-4707 FR-005)
    // MG-3679: a study is planned only with both hashes (study.unpinned); they are pinned in run.json as `study`.
    std::string protocolSha256;
    std::string pinLockSha256;
    // MG-3679 envelope label and builds: the dialect (funk | industrial | mixed | unknown, from an MG-3653 pool's
    // profiles or --dialect) and the sha256 of the running program file ("unknown" when it cannot be read).
    std::string dialect = "unknown";
    std::string planDialect;  // MG-4210: --dialect as it was given; "" = not given. A new plan keeps it; the plan's dialect wins over `dialect`
    std::string programSha256 = "unknown";
    // MG-3690: send only this cell, and only when it has no attempt yet (an interleave drives one position at a time).
    std::optional<int> onlyCell;
    bool faultsOnly = false;  // MG-5006: sends nothing; it only stops for untoldFaults (an interleave asks every run first)
    // MG-4047: no send before this time (seconds since the epoch): an interleave passes on the session limit that another
    // of its runs met. 0: none; the run folder's own records are always read (sessionLimitUntil).
    std::int64_t holdUntil = 0;
    std::string lastErrorKey;  // MG-4047: the unknown error of the cell before, passed on by an interleave (RunResult.errorKey)
    // MG-3690: the interleave pin of this run ({name, order_seed, order_sha256, positions [{cell, position}]}), pinned in
    // run.json so consent covers it; null for a plain run (a later plain run keeps a planned pin).
    Json interleave;
    // MG-3656 amendment 002: the USD-eq cap ({usd_eq, cell_worst_usd_eq}; null when no option was given) and whether this
    // call may re-pin it (factory plan only).
    Json caps;
    bool replanCaps = false;
    Json takenFrom;  // MG-5386, factory plan only: UnsentPlan::takenFrom; a planned folder keeps its own
    // MG-3690 amendment 001: the caller named --purpose (an interleaved folder refuses another purpose).
    bool purposeGiven = false;
    // MG-3771: the gate record of the running build (--gate-ref); "" = not gated. Recorded in every attempt's build block.
    std::string gateRef;
    // MG-3910 (--wait-for-reset): a reached usage limit is waited for instead of ending the run. Needs `usage` (the reader)
    // and a subscription route. The runner stays paused (cli.usage.weekly_full or cli.usage.five_hour_pause), asks `usage`
    // every resetPollSeconds, and goes on with the unsent cells after a drop, once plan and consent were checked again.
    // Any poll without a valid reading, STOP, PAUSE, a takeover or resetMaxWaitSeconds ends the wait. resetTickMs: how
    // often the files and the clock are looked at (test seam).
    bool waitForReset = false;
    std::int64_t resetPollSeconds = kResetPollMinutes * 60;
    std::int64_t resetMaxWaitSeconds = kResetMaxWaitHours * 3600;
    int resetTickMs = 1000;
};
// MG-4562: a booked song that was not started, because the run was told to stop in between; nothing was sent.
inline constexpr const char* kRunStoppingCode = "factory.run_stopping";
// MG-3771: run-id.json, written once when a new run folder is planned; its run_id is copied into every attempt record.
inline constexpr const char* kRunIdSchema = "mg.factory.run_id/1";
inline constexpr const char* kRunIdFile = "run-id.json";

struct RunResult {
    std::string state;   // planned | done | paused | stopped | incomplete
    std::string code;    // reason code (factory.usage_stale, factory.spend_refusal, ...), "" when done
    std::string message;
    int sends = 0;       // sends started in this invocation
    int songsSent = 0;   // MG-4810: those of them that left (a song refused before its start is not one)
    int exitCode = 0;    // 0 done, 3 incomplete, 4 paused, 5 stopped
    std::string cell1Text;  // plan / dry run: the exact outbound bytes of the first cell
    std::string cell1System;  // MG-3719: plan / dry run: the first cell's system text ("" when it has none)
    std::string planSha256; // sha256 of run.json: what consent approves (owner decision 201)
    std::string modelLimit; // MG-4047: the model family whose limit stopped the run (code factory.model_limit)
    std::string errorKey;   // MG-4047: the unknown error with which the last cell ended; "" when it ended otherwise
};

// MG-4210 FR-010: keeps the dialect that a run was given when its plan names none; later runs use it, another one is refused.
inline constexpr const char* kRunDialectFile = "dialect.json";  // {schema: mg.factory.run_dialect/1, dialect, kept_at_utc}

// Plans (when new) or checks the pin of a run folder. Errors: factory.mixed, study.unpinned (MG-3679), io.*.
// MG-3690 amendment 001: purposeGiven (the caller named --purpose) on an interleaved folder with another planned purpose
// is refused with factory.purpose_changed.
// MG-4210: dialect (funk | industrial | mixed; "" = not given) is written into a new plan. Another one than the plan's is refused with
// factory.dialect_changed, and so is one that factory plan (replanCaps) gives for an older plan without a dialect.
// pilot: the first N cells are the pilot (0 = none); the rest wait for factory release (FR-017).
Result<Json> planRun(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256,
                     const std::filesystem::path& runDir, int pilot = 0, const std::string& purpose = "dev",
                     const std::string& poolSchema = kCellsSchema, const std::string& protocolSha256 = "",
                     const std::string& pinLockSha256 = "", const Json& interleave = Json(), const Json& caps = Json(),
                     bool replanCaps = false, bool purposeGiven = false, const std::string& dialect = "",
                     int planVersion = 1, const Json& takenFrom = Json());
// MG-3656 amendment 002: the caps object for --cap-usd-eq X --cell-worst-usd-eq W, or factory.cap_usd (both needed; finite,
// > 0, <= 100000, W <= X).
Result<Json> usdCaps(const std::string& capUsdEq, const std::string& cellWorstUsdEq);
// MG-3656 amendment 002: the run folder's spend so far: an attempt counts its cost_usd_eq only with a settled budget
// receipt, every other attempt (unsettled, typed-in, no receipt, no cost, still sending) counts at the worst case.
struct Spend {
    double usdEq = 0;
    int atReported = 0;
    int atWorst = 0;
};
// MG-4833: an attempt folder without a readable record.json counts at the worst case too (its send was started).
Spend spendSoFar(const std::filesystem::path& runDir, double cellWorstUsdEq);
// ---- MG-4833: the files of a run folder that guard money or an approval are never guessed ----------------------------
// The USD-eq cap that run.json pins; 0 and 0 without one. factory.cap_unreadable: a cap that is no amount above 0, or none
// although the approval beside it names one.
struct PlannedCaps {
    double capUsdEq = 0;
    double cellWorstUsdEq = 0;
};
Result<PlannedCaps> plannedCaps(const std::filesystem::path& runDir, const Json& plan);
// The attempts of a run whose record is missing or cannot be read, or whose session limit has no readable reset time.
struct LostRecord {
    int cell = 0;     // 0: the folder of all cells (attempt 0) or events.log (attempt 1)
    int attempt = 0;  // 0: the folder of a cell
    std::filesystem::path file;
    std::string sentence;  // names the file and what is the matter
};
std::vector<LostRecord> lostRecords(const std::filesystem::path& runDir);
// Why a stored attempt record doesn't tell how its song ended, "" when it does. Such a record is treated like none.
std::string outcomeProblem(const Json& record);
// The same, and also why its cost or the limit that it met can't be told from it.
std::string recordProblem(const Json& record);
// What a person reads when a run folder holds something but no readable plan (run.json).
std::string planLostText(const std::filesystem::path& runDir);
// MG-4833: "look in <folder> first: ...", said before a new plan is advised for a song whose record is lost.
std::string lookFirstText(std::filesystem::path attemptFolder);
// The runner writes a "start" line with the song and the attempt into events.log before each send. These are the (cell, attempt)
// pairs that the log names and whose attempt folder is gone: they were sent, whatever the folder shows. When the log can't be read,
// or a damaged line may be a start line and no known attempt explains it, every planned song without a trace counts as attempt 1.
// Start lines beyond these songs are pairs with cell 0. A song folder that can't be read counts with each attempt that the log names.
std::vector<std::pair<int, int>> startedWithoutFolder(const std::filesystem::path& runDir);
// The last attempt of a song, by its folders and by events.log; 0 only for a song that was never started.
int lastStartedAttempt(const std::filesystem::path& runDir, int cell);
std::vector<int> lastStartedAttempts(const std::filesystem::path& runDir, const std::vector<int>& cells);
// MG-5245: the last attempt of a song that was really seen, as a folder or as its line in events.log. `sure` false: the log or the song's
// folder can't be read, so there may be others.
struct AttemptsSeen {
    int last = 0;
    bool sure = true;
};
AttemptsSeen attemptsSeen(const std::filesystem::path& runDir, int cell);
// Ruling 349: events.log is missing, but runner.epoch or an attempt folder shows that the run was started.
bool startedLogGone(const std::filesystem::path& runDir);
// A song was sent and nothing says which one: the log is gone or can't be read, or an unexplained start line names no song.
bool startsUnknown(const std::filesystem::path& runDir);
// MG-5375: the songs of a plan, each in one group. unsent: over all its attempts, none was ever started or is uncertain, and the records of
// the run are complete, so it can go into a new plan. sent: an attempt surely started and its end is recorded. uncertain: everything else.
struct SongGroups {
    std::vector<int> unsent, uncertain, sent;
    bool inUse = false;  // another run holds the folder, or that can't be told: no list
    std::vector<int> taken;  // MG-5386: another plan has them now. A taken song that was started here all the same is in sent or uncertain
    std::string takenText;   // "songs 2-3 are in the plan ... now"
    std::string takenStarted;  // "; song 3 was sent from this folder all the same; its answer is in ...", "" when there is none
    bool noteUnreadable = false;
};
// Reads the records only; the caller sees to it that no other run starts meanwhile. ownRun: asked by the run that is going, whose end
// isn't in events.log yet.
SongGroups songGroupsNow(const std::filesystem::path& runDir, bool ownRun);
// The same while no other run can start in the folder. `owner`: the token of the run that asks and holds runner.lock; "" for a command that
// holds no lock. Leaves nothing in the folder.
SongGroups songGroups(const std::filesystem::path& runDir, std::int64_t now, const Liveness& live = {}, const std::string& owner = "");
// The record says that this attempt was refused before the program or the request started, and nothing in it speaks against that.
bool surelyNeverStarted(const Json& record);
std::string songRanges(const std::vector<int>& songs);  // "2-4, 7"
// MG-5386: factory plan --unsent-from. The new plan pins `taken_from` {run, plan_sha256, songs}: where its songs come from. Its approval
// first writes the note taken-over.json into the old folder and only then stores itself, so at no moment both folders can send a song.
inline constexpr const char* kTakenOverFile = "taken-over.json";  // {schema, plans [{run, run_id, plan_sha256, songs, at, at_utc}]}
inline constexpr const char* kTakenOverCopy = "taken-over.copy.json";  // the same bytes, written last: with it the take-over is complete
inline constexpr const char* kTakenOverSchema = "mg.factory.taken_over/1";
// The same words in the plan's output, the guide and the spec.
inline constexpr const char* kTakeOverLimits =
    "Only the old run folder was looked at; songs that were sent from another one can't be seen here. "
    "Don't copy run folders or put a backup of one back: a copy of the old or the new folder can send the same songs again, and you pay twice. "
    "Don't lose the new folder: the old one never sends these songs again. "
    "End every run of the old folder first, also one that hangs: it could still send its next song. "
    "Don't approve or run the old folder with a MidiGenesis from before this command: it doesn't know which songs were taken.";
// The approval of a folder with a note: a name that programs from before the note don't read, so none of them can send with it.
inline constexpr const char* kApprovalAfterTakeOver = "consent-after-take-over.json";
// Where this folder's approval is stored: consent.json, or the name above while the note or its copy is there. Every reader asks this.
std::filesystem::path approvalFile(const std::filesystem::path& runDir);
std::string fullPlace(const std::filesystem::path& runDir);  // the full path as notes and approvals name it
bool isPlace(const std::string& named, const std::filesystem::path& runDir);
// Moves the old approval to the first free consent.before-taken-over-N.json. On a disk that can't rename without replacing (oldDisk: as if on
// one, for tests) it is copied, the copy is read again, and only then the old one is removed. The caller keeps other runs out.
Status moveApprovalAside(const std::filesystem::path& runDir, bool oldDisk = false);
struct TakenOver {
    struct Plan {
        std::string run, runId, planSha256;
        std::vector<int> songs;
    };
    std::vector<Plan> plans;  // empty: no note
    bool unreadable = false;  // the note doesn't read, or only its copy is left: nobody knows which songs are taken
    Json note;                // as it was read
};
TakenOver takenOver(const std::filesystem::path& runDir);
std::string takenText(const TakenOver& note);  // "songs 2-3 are in the plan ... now"; "" without a note
std::string unreadableNoteText(const std::filesystem::path& runDir, const std::string& ending);  // for a note that was unreadable; reads nothing
// Is this the plan in that folder? The run id and the place; the place doesn't count when nothing lies there any more (it was moved).
bool isPlanOf(const TakenOver::Plan& plan, const std::filesystem::path& runDir);
// "" or a sentence: the plan's folder is gone, or the plan was never approved.
std::string planHint(const TakenOver::Plan& plan);
// May this folder send these songs? factory.songs_taken_over or factory.taken_over_unreadable, with `ending` behind the reason.
Status checkTakenOver(const std::filesystem::path& runDir, const std::vector<int>& songs, const std::string& ending = "; nothing was sent");
// The other side: a folder whose plan took songs over sends them only in the place that its approval names, and only while the old folder lies
// where the approval says, names this plan and hasn't started them itself. factory.take_over_lost.
Status checkTakeOverStands(const std::filesystem::path& runDir, const std::vector<int>& songs, const std::string& ending = "; nothing was sent");
struct UnsentPlan {
    Json takenFrom;  // for RunOptions::takenFrom
    std::vector<int> uncertain;
};
// The surely unsent songs of oldRun for a new plan in newRun with the same song list. `route`: the new arm's; mock takes nothing from a real
// one. Writes nothing. Errors: factory.unsent_from.
Result<UnsentPlan> planUnsentFrom(const std::filesystem::path& oldRun, const std::filesystem::path& newRun, const std::string& poolSha256,
                                  const std::vector<Cell>& cells, const std::string& route, std::int64_t now, const Liveness& live = {});
// The songs of the list that belong to this folder's plan: all, unless the plan (or the one to be made) took them over.
std::vector<Cell> onlyPlanned(const std::filesystem::path& runDir, const std::vector<Cell>& cells, const Json& takenFrom = Json());
// While no run can start in the old folder: writes the note for the plan in newRun, then moves the old approval aside (programs from before
// MG-5386 don't know the note), then writes the note's copy. Called only by writeConsent, at every approval, right before it is stored. When all
// is in place nothing changes. approvedBefore: only then may the old folder be gone. An error (factory.unsent_from): this plan may not be approved.
Status takeOver(const std::filesystem::path& newRun, const Json& pin, bool approvedBefore, std::int64_t now, const Liveness& live = {});
// What helps when the planned command line has changed: which songs to plan again, and which not.
std::string wayOnText(const SongGroups& songs, bool study);
// The lost records that the approval of this plan does not list.
std::vector<LostRecord> undecidedRecords(const std::filesystem::path& runDir, const std::string& planSha256);
// factory.record_unreadable for the first lost record that the approval of this plan does not list.
Status checkRecords(const std::filesystem::path& runDir, const std::string& planSha256);
// The person's approval lists the lost records it goes on without: consent.json, key lost_records.
inline constexpr const char* kLostRecordsKey = "lost_records";
Json lostRecordsAccepted(const std::filesystem::path& runDir);
// Who released the pilot; "" when nobody did. factory.release_unreadable: release.json is there but does not say who and when.
Result<std::string> releasedBy(const std::filesystem::path& runDir);
// MG-4573: the five-hour usage points one song of this arm takes: the largest settled share of one song in this run folder
// (its reading after it minus its reading before it, above 0, divided by the songs going; unsettled songs and other arms left
// out). While none of these songs came in full, the arm's usage_points_per_song when that is larger (MG-5323). Else none. Not an upper limit: one song may use more. from: "records", "arm" or
// "none"; songs: the songs that gave a figure.
// 2026-12-25 (ruling 327): five-hour points only. Each song's rise is divided by the average number of this folder's songs going
// while it ran; a song counts only with a before reading at or before its start (at most kUsageBeforeMaxAgeSeconds older), an
// after reading at or after its end and a length above 0.
inline constexpr std::int64_t kUsageBeforeMaxAgeSeconds = 300;
struct UsageEstimate {
    std::optional<double> fiveHour;
    std::string from = "none";
    int songs = 0;
    int full = 0;  // MG-5323: those of `songs` whose answer came in full; a failed or cut-off song can have used a part only
    int fullNoFigure = 0;  // MG-5323: songs that came in full and after which the login still showed no five-hour figure
};
UsageEstimate usageEstimate(const std::filesystem::path& runDir, const Arm& arm);
// MG-5323: is the use of one whole song known (the plan names it, or a song that came in full showed it)? Until then a batch makes one song
// at a time, unless fullNoFigure and the reading say that the login has no five-hour figure (ruling 531).
bool usageKnown(const UsageEstimate& e, const Arm& arm);
// MG-4573: the headroom refusal before a send: when the five-hour figure plus the estimate for this song and every song still
// going reaches the arm's pause limit. The weekly window has no headroom check (ruling 327: a song starts below 100%).
// code "" when the song may start. waitOwn (code ""): the song fits alone but not beside the songs still going, so the run waits
// for one of its own songs to end and checks again. wholeLimit: the estimate alone reaches the limit; no reset can make room.
struct HeadroomRefusal {
    std::string state, code, message;
    bool waitOwn = false;
    bool wholeLimit = false;
};
// mayWait false (a song that is booked already, MG-5245): it never waits for another song, so that case is a refusal too.
HeadroomRefusal usageHeadroom(const UsageReading& r, const UsageEstimate& e, const Arm& arm, int going, int nextCell, bool mayWait = true);
// MG-3679: the arm envelope of a run folder (mg.arm.envelope/1, ai/arm_envelope.h), written as envelope.json at the end of
// every run or rerun invocation (never by plan or a dry run). routeIdentity: the route's identity (flags, CLI version).
Status writeRunEnvelope(const Arm& arm, const RunOptions& opt, const Json& routeIdentity, std::int64_t now);
// Records the release of a pilot run (release.json: author, time). Errors: factory.run, factory.release.
Status releaseRun(const std::filesystem::path& runDir, const std::string& author, std::int64_t now);
// Runs (plan first). Refusals (Error): factory.mixed, consent.required, factory.rerun, factory.jobs, factory.route_mismatch
// (a real route other than the arm's; MG-3681 follow-up).
Result<RunResult> runFactory(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256,
                             const RouteResolver& resolve, const RunOptions& opt);

// The person's typed-in reading (usage.json) and consent (consent.json).
// MG-3770: fiveHourReported false (a weekly-only reading, MG-3769 FR-013) writes five_hour_percent null and
// five_hour_reported false; true writes exactly the fields written before. MG-3910: weeklyReported the same for the weekly figure.
Status writeUsage(const std::filesystem::path& runDir, double fiveHour, double weekly, std::int64_t now, bool fiveHourReported = true,
                  bool weeklyReported = true);
// Owner decision 201 ("Approve the plan once"): consent names the sha256 of the recorded plan (run.json: the arm, every
// cell's brief and request hash, N and the pilot). Errors: factory.run, consent.mismatch.
// MG-4574 (lead decision under decision 449): a plan of version 2 (`plan_version` 2, from a pool that names plan_version 2)
// hashes its pinned command lines too; a plan without a version (a pool from before) hashes exactly as before MG-4574, and
// its pinned command lines are checked at each send (factory.argv_mismatch) instead.
inline constexpr int kPlanVersionArgv = 2;
std::string planSha256(const Json& pin);
Status writeConsent(const std::filesystem::path& runDir, const std::string& planSha, std::int64_t now,
                    const std::string& binarySha256 = "unknown", const std::filesystem::path& consentStore = {});
// MG-3911: the Claude Code config folder (CLAUDE_CONFIG_DIR) names the login a run uses. Only its path is handled, as text:
// nothing here opens, lists or looks up the folder. cliConfigDir: this process's folder, "" when not set or empty; a
// relative path is factory.config_dir_invalid. writeConsent records it for a cli arm (claude_config_dir, only when set).
Result<std::string> cliConfigDir();
std::string consentConfigDir(const std::filesystem::path& runDir);  // the recorded folder, "" when none
// "" when `current` is the folder the consent names (both not set included), else the message of factory.config_dir_changed.
std::string configDirDiffers(const Json& consent, const std::string& current);
// The start check of a run folder: factory.config_dir_invalid or factory.config_dir_changed; ok for an arm that is not a
// cli arm and for a run with no consent yet (consent.required is another check).
Status checkConfigDir(const std::filesystem::path& runDir, const Arm& arm);
// MG-3675 FR-003: "" when the consent still covers a send, else the reason: plan, cli_version, age or binary.
std::string consentStale(const Json& consent, const std::string& planSha, const std::string& cliVersion,
                         const std::string& binarySha256, std::int64_t now, std::int64_t maxAgeSeconds);
// MG-4365: "" when nothing took the approval back since it was given, else `withdrawn`, `withdrawn_unclear` (the
// approval's own note or an entry of the record is missing or damaged) or `withdrawals_unreadable`. The record of withdrawals is read at every call.
std::string consentTakenBack(const Json& consent, const std::filesystem::path& runDir, const std::filesystem::path& consentStore);
// The reason of consent.stale in words, for the message.
std::string consentStaleText(const std::string& reason);
// MG-3675 FR-010: sends started in the run folder (attempt records).
std::int64_t startedSends(const std::filesystem::path& runDir);
// PAUSE / STOP files.
Status setFlag(const std::filesystem::path& runDir, const std::string& name, bool on);

// MG-3668: the class of an attempt's outcome and its next action (contracts/classes.md of spec 3668).
struct Outcome {
    std::string cls;         // ok | refused_by_model | truncated | continued | limit_reached (MG-3912) | spend | rate_limit | malformed | timeout |
                             // offline | offline_stopped (MG-4227) | other
    std::string state;       // replied | held | refused | failed | uncertain
    std::string runEffect;   // "" | stop | pause
    std::string nextAction;  // one line for the person
};
// MG-4227, MG-4279: true for the refusals of the stored network mode, net.offline and net.local_only. They pause a batch.
bool networkHolds(const std::string& code);
// heldContinuation: Claude Code continued the answer and the arm does not allow it (MG-3912). reachedModel: the request had
// been given to the model's program, so a call that the network mode ended may be charged (MG-4227).
// MG-4619 FR-010: `stopNotReported`, Claude Code reported no stop reason (StreamFacts::stopReasonInferred).
Outcome classify(const StructuredResponse& r, int cell, bool heldContinuation = false, bool reachedModel = false, bool stopNotReported = false);
// MG-4047: the reset time of a session limit that an attempt of this run met, while it is still ahead of `now`; else 0.
// Only a time that Claude Code gave in seconds counts, and only within kSessionLimitMaxSeconds of the attempt's end.
// An attempt on another login than this process's (MG-3911) does not count.
inline constexpr std::int64_t kSessionLimitMaxSeconds = 6 * 3600;  // a session window is five hours long
std::int64_t sessionLimitUntil(const std::filesystem::path& runDir, std::int64_t now);

// Latest state per cell: pending | sending (uncertain) | replied | held | refused | failed | incomplete (MG-3386: a reply on record
// whose reply.txt is missing or changed).
// ---- MG-4745: a song that a usage limit stopped (contracts/limit-advice.md of spec 4745) ----------------------------
struct UsageLimit {
    CliLimit limit;
    int answers = -1;                // the answers of the model before the limit; -1: not known
    std::vector<std::string> files;  // the files that hold their texts
    std::string recordedAs;          // "" when the record names the limit, else the older code it was recorded under
};
bool usageLimitCode(const std::string& code);         // cli.session_limit | weekly | model | credit | cli.usage_limit
CliLimit limitOfCode(const std::string& code);        // only the kind; kind "" for another code
// The limit that ended this attempt, or none. A record under an older code is decided by today's stream reader over its stored
// stream.jsonl, with the arm of run.json. Reads only.
std::optional<UsageLimit> usageLimitOf(const std::filesystem::path& attemptDir, const Json& record, const Json& arm);
// What the person does now: wait (or add credit), what came, what a second send costs. It names no rerun command.
std::string limitAdvice(const UsageLimit& limit, bool othersWait, std::int64_t now);
std::string usageLimitNote(const UsageLimit& limit, int cell);  // "" unless recordedAs is set
// MG-5423: what was already paid for, for the refusal of a rerun; folder: where the texts lie, seen from the run folder.
std::string paidPartMessage(const UsageLimit& limit, int cell, const std::string& folder);
std::string limitOpenCells(int count);                          // the closing message's part about these cells
std::string estTime(std::int64_t t);                            // "YYYY-MM-DD HH:MM EST" (US Eastern standard time, UTC-5)

struct CellState {
    int number = 0;
    std::string title;
    int attempt = 0;
    std::string state;
    std::string code;
    std::string cls;         // MG-3668
    std::string nextAction;
    bool notSentAgain = false;  // MG-4833: a send without a readable record: no rerun in this plan, only a new plan
    std::optional<UsageLimit> usageLimit;  // MG-4745: a usage limit stopped the last attempt; nextAction is then its advice
    bool safetyStop = false;  // MG-4119: the last attempt's record holds a safety_stop block
    bool insideLine = false;  // MG-4182: the last attempt's join holds a seam decided inside a line
    Json repeats;             // MG-4369: the last attempt's repeats block; null when not measured (older records)
    std::string repeatsNote;  // MG-4369: the plain words when Claude Code repeated the request in spite of the 0, else ""
    std::int64_t barRuleVersion = 0;  // MG-4250 FR-016: the version of the BAR rule that judged the last attempt; 0: the record names none
    bool joinNotAccepted = false;  // MG-4250 FR-014: the program joined it from several replies and no person has accepted that
};
// MG-5423: a rerun of this song needs the person's yes: a usage limit stopped it after an answer, or nobody can read whether one had come.
// The runner and the studio's page both ask this.
bool limitNeedsYes(const CellState& state);
// MG-4409 amendment 001: nobody knows how the last send ended, so it may be paid for: an uncertain song, and one recorded as failed because
// Claude Code's output can't be read to its end (cli.malformed), has no result (cli.uncertain) or ends with an unknown error. Its record
// keeps the state it was given. The runner and the studio's page both ask this.
bool endNotKnown(const CellState& state);
// MG-3772: runnerLive true (a live runner holds runner.lock) shows a last attempt still sending, with no recovery
// record, as state sending, class live, with no rerun advice; false (the default) reads it as uncertain, as before.
// MG-1333: checkReplies false opens no reply file (a changed or missing reply is then not named incomplete here).
Result<std::vector<CellState>> cellStates(const std::filesystem::path& runDir, bool runnerLive = false, bool checkReplies = true);

// MG-3526: the bench part of an attempt record (`bench`, mg.bench_cell/1): the cell's state (done | stopped | refused |
// not_run), its billed charge {billed_usd number|null, source}, the one call's cost estimate, its settings and whether a
// model answered. Added to mg.factory.attempt/1 records; no other field changes. A record without it is "old".
// Contract: specs/3526-mg-3526-cell-charge-settings/contracts/factory-cells.md.
inline constexpr const char* kBenchCellSchema = "mg.bench_cell/1";
// What the runner takes from Claude Code's cell record: the estimated cost, the usage limit and the key of an unknown error. The
// record is only read (a read with [] on a changeable object adds an empty key, and the runner saves this object).
struct CliCellFacts {
    std::optional<double> costUsdEq;
    Json limit;  // null: no limit was reached
    std::string errorKey;
};
CliCellFacts cliCellFacts(const Json& cell);
// The bench state of an attempt record state (replied, delivered, held, refused, failed, sending, uncertain) and class.
std::string benchState(const std::string& recordState, const std::string& cls);
// The bench part for one attempt. `reportedUsd` (MG-4261): the cost that the route reported for this one call, the same reading as
// the record's cost_usd_eq; nothing before the send or when none was reported, and then the estimate is null, never 0.
Json benchPart(const Arm& arm, const std::string& routeName, const std::string& cliVersion, const std::string& binarySha256,
               const std::string& recordState, const std::string& cls, const std::optional<double>& reportedUsd, bool reachedModel);
// Every planned cell of a run in cell order: {cell, title, attempt, old, bench}. A cell with no attempt is not_run; a
// record without a bench part is old (bench = {state} mapped from the record). MG-4164: the line of an answer after a
// safety stop adds group (see safetyGroupOf); other lines are unchanged. Errors factory.run, factory.cell_unreadable.
Result<std::vector<Json>> readRunCells(const std::filesystem::path& runDir);
// MG-4164: the comparison group of a cell's last attempt: "answered_after_safety_stop", "safety_stop_unknown" or "" (no
// group). Only answers have a group: a done attempt, or a safety_retried one that a person accepted. The record's
// safety_stop block or the bench mark decide first; else, for the Claude Code route ("cli"), stream.jsonl decides as in
// safetyStopOf, and a stream that is missing, empty, unreadable or over 64 MiB gives "safety_stop_unknown". Reads only.
inline constexpr const char* kGroupAnsweredAfterSafetyStop = "answered_after_safety_stop";
inline constexpr const char* kGroupSafetyStopUnknown = "safety_stop_unknown";
std::string safetyGroupOf(const std::filesystem::path& runDir, int cell, const std::string& route);
// Checks lines in that form. Errors: factory.cell_cut_line (empty text, a last line without its final newline, or a line
// that does not parse), factory.cell_incomplete (a bench line missing a field or with a wrong type, or a group of another
// value). Returns {lines, old, states:{done, stopped, refused, not_run}}; MG-4164: when a line has a group, also groups
// {answered_after_safety_stop, safety_stop_unknown} (with withCells: their cell numbers in file order, *_cells) and
// without_groups {lines, old, states} over the lines in neither group.
Result<Json> checkBenchCellsJsonl(std::string_view text, bool withCells = false);
// MG-3772: liveness by runnerAlive at `now` (0: the current time); adds runner_live.
Result<Json> runStatus(const std::filesystem::path& runDir, std::int64_t now = 0, const Liveness& live = {});

// Owner decision 207: a batch counts as working when at least 80% (unattended) or 95% (attended) of its cells finish
// with a delivered song (state replied). Reported per batch; read by the watch and the needs-a-person list.
constexpr int kTargetUnattendedPercent = 80;
constexpr int kTargetAttendedPercent = 95;
struct Completion {
    int delivered = 0;
    int joinedNotAccepted = 0;  // MG-4250 FR-014: of the delivered ones, those that only the program joined
    int cells = 0;
    double percent = 0.0;
    bool attended = true;
    int target = kTargetAttendedPercent;
    bool met = false;
};
Result<Completion> completion(const std::filesystem::path& runDir);
std::string completionLine(const Completion& c);  // "completion: delivered D of N (P%); target T% attended: met|below"
// followed by "; J of them were joined from several replies and not yet accepted by a person" only when J is not 0.

// ---- MG-3669: single runner, restart, events, status table, watch, stall alarm, needs-a-person list -------------------
// Takes runner.lock (FR-002). Returns the takeover note ({old_pid, reason not_alive|heartbeat_old}) or null.
// Errors: factory.runner_busy (a live runner holds it, or the lock cannot be read).
// MG-3675: the lock holds `owner` (a token unique to this take) and `epoch` (previous + 1); `ownerOut` receives the
// token. The lock is read back after writing; a mismatch is factory.runner_busy.
Result<Json> takeRunnerLock(const std::filesystem::path& runDir, std::int64_t now, const Liveness& live = {},
                            std::string* ownerOut = nullptr);
// MG-5245: ok while runner.lock names this owner token. factory.runner_superseded (another one), factory.runner_lost (no lock file),
// factory.lock_held (another program has it open), factory.lock_unreadable. It waits for a held file up to this thread's limit.
Status checkRunnerLock(const std::filesystem::path& runDir, const std::string& owner);
// Renews the lock: the codes above, or factory.lock_claimed (another runner is taking the lock). Only an own, readable lock is written. From
// kLockStartSeconds on (by the lock, or by the age that the caller knows) it excludes a takeover with the claim. While the file is held
// it starts again from the reading, so that nothing waits between reading and replacing.
Status heartbeatRunnerLock(const std::filesystem::path& runDir, std::int64_t now, const std::string& owner = "", std::int64_t age = 0);
void releaseRunnerLock(const std::filesystem::path& runDir, const std::string& owner = "");
// factory.runner_busy while runner.lock is held by a live runner or can't be read (MG-4833).
Status runnerBusy(const std::filesystem::path& runDir, std::int64_t now, const Liveness& live = {});
// Is runner.lock held by a live runner (this host: process and heartbeat; another host: heartbeat)? nullopt: no lock.
std::optional<bool> runnerAlive(const std::filesystem::path& runDir, std::int64_t now, const Liveness& live = {});
// FR-003: every last attempt left `sending` becomes uncertain (never resent). Returns the cells marked.
// MG-1373: empty when the attempt's saved reply may be adopted; else the first failed check: receipt_unreadable | run_id |
// cell | attempt | request_hash | reply_hash | joined_hash | route. Reads only.
std::string replyReceiptMismatch(const std::filesystem::path& runDir, int cell, int attempt, const Json& record);
// MG-1373 amendment 002: the reply file of the last attempt when its record never ended but the reply is stored and checks out (kept by
// a recovery, or ready to be kept at the next start); empty otherwise. Such a song is rerun only with RunOptions::payAgain. Reads only.
std::filesystem::path storedReply(const std::filesystem::path& runDir, int cell);
// A rerun that may pay a second time is refused until RunOptions::acceptUncertain says yes. MG-4409, factory.rerun_uncertain: the song's last
// send has no known end (endNotKnown). MG-5423, factory.rerun_paid_part: a usage limit stopped it after an answer that is paid
// for (limitNeedsYes). Fine for a song without a try, one with another known end, one whose answer is stored (storedReply:
// factory.reply_stored speaks for it) and one that a live runner is sending now (that rerun is refused as factory.runner_busy). now 0: the
// current time. Reads only.
Status checkSecondPayment(const std::filesystem::path& runDir, int cell, std::int64_t now = 0, const Liveness& live = {});
// For the song commands, after "the attempt did not end": the way on (factory rerun keeps the stored answer and sends nothing). Empty
// when this is not the last attempt or no stored answer checks out: then a rerun would send and pay. Reads only.
std::string storedAnswerHint(const std::filesystem::path& attemptDir);
std::vector<int> recoverSending(const std::filesystem::path& runDir, std::int64_t now);
// MG-5006: a song's answer that stops the batch: a wrong or unproven login or session, another model, or a failure that no rule knows.
struct BatchFault {
    int cell = 0, attempt = 0;
    std::string code;                // the failure's own code
    std::string found;               // its words
    std::string folder;              // cells/NNN/attempt-K
    std::vector<std::string> files;  // the kept texts of the answer, in that folder
    std::vector<std::string> texts;  // the same texts, only from storedStreamFault
    bool keyToo = false;             // the answer names an API key
    bool reached = true;             // false: nothing was started for this song
    bool unreadable = false;         // the stored output is there and can't be read
    bool earlier = false;            // the answer came in an earlier start; the run that starts now stops for it
    std::string untoldFile;          // the file (from the run folder) that can't be used, so that this stop comes at every start; "": none
    std::string nextAction;          // for the song's record
};
std::string batchFaultRunCode(const std::string& code);
std::string batchFaultMessage(const BatchFault& f);
// The program ended between the answer and the outcome: judges the stored stream.jsonl by the rules of the live answer, without a last
// line that was cut off. nullopt: no fault, or no whole line came. Reads only.
std::optional<BatchFault> storedStreamFault(const std::filesystem::path& runDir, int cell, int attempt);
// The faults for which no run has stopped yet, because the program ended first (each song's last attempt, by number). The next run stops
// for them before its first send. Reads only.
std::vector<BatchFault> untoldFaults(const std::filesystem::path& runDir);
// MG-3910: the `waiting` part of status.json while a live runner waits for a usage reset; null otherwise (not waiting, or
// the runner is gone).
Json resetWaiting(const std::filesystem::path& runDir, std::int64_t now, const Liveness& live = {});
// FR-004: one line UTC<TAB>kind<TAB>cell<TAB>attempt<TAB>state<TAB>code; thread safe.
bool appendEvent(const std::filesystem::path& runDir, std::int64_t now, const std::string& kind, int cell = 0,
                 int attempt = 0, const std::string& state = "", const std::string& code = "");
Status writeStatusTsv(const std::filesystem::path& runDir, bool runnerLive = false);  // MG-3772: true from the runner

struct WatchResult {
    std::string text;        // counts line, new event lines, STALL line
    bool ended = false;      // the watch ends (exit code below)
    int exitCode = 0;        // 0 done, 3 needs a person, 4 paused or waiting for release, 5 stopped, 6 stalled
    bool stalled = false;
    std::size_t offset = 0;  // events.log bytes printed so far
};
// One look at the run (FR-005, FR-006). Records a stall once (stall.json, a `stall` event); never acts on the run.
Result<WatchResult> watchOnce(const std::filesystem::path& runDir, std::int64_t now, std::int64_t stallSeconds,
                              std::size_t offset, bool stallPrinted = false, const Liveness& live = {});
// FR-007: the needs-a-person list: [{kind, cell, what, next}]. Decides nothing.
Result<Json> attention(const std::filesystem::path& runDir, std::int64_t now, std::int64_t stallSeconds = kDefaultStallSeconds,
                       const Liveness& live = {});

// ---- MG-3909: model aliases ------------------------------------------------------------------------------------------
// The model changes that no consent.json stands for yet: from model-resolved.json and, for a change that could not be written there,
// from the attempt records.
Json pendingModelBoundaries(const std::filesystem::path& runDir);
// Why model-resolved.json does not count (it can't be read, or it is missing although an alias arm has answers), with its path; "" when
// it does. Until writeConsent has made it again from the attempt records, nothing is sent.
std::string modelRecordProblem(const std::filesystem::path& runDir);

// The no-send model catalogue (contracts/factory-models.md of spec 3909). Reads only the package file (and, for its
// version, the names and sizes in its versions folder or the package.json beside a cli.js); starts nothing.
inline constexpr std::uintmax_t kModelsScanCap = std::uintmax_t{512} << 20;
struct ModelCatalog {
    std::filesystem::path package;          // the file scanned ("" when none was found)
    bool readable = false;
    std::string version = "unknown";
    std::string versionSource = "unknown";  // versions_folder | versions_same_size | package_json | unknown
    std::vector<std::string> ids;           // sorted, unique
    std::string likelyOpus, likelySonnet, likelyHaiku;
    std::uintmax_t bytesRead = 0;
    std::vector<std::filesystem::path> filesRead;
    Json json() const;                      // mg.factory.models/1
    std::string text() const;               // the contract's lines
};
// The ids in `bytes` matching claude-(opus|sonnet|haiku)-[0-9-]+ (trailing hyphens trimmed), added to `out`.
void collectModelIds(std::string_view bytes, std::vector<std::string>& out);
// The highest version id of `family` (opus | sonnet | haiku) among ids without an 8-digit date part; "" when none.
std::string likelyModel(const std::vector<std::string>& ids, const std::string& family);
ModelCatalog scanCliPackage(const std::filesystem::path& package, std::uintmax_t cap = kModelsScanCap);
// PATH lookup by file existence only: the first claude.exe, claude or claude.cmd; an npm shim maps to its cli.js.
// `pathVar` is the PATH value (test seam); "" when nothing is found.
std::filesystem::path findCliPackage(const std::string& pathVar);

// ---- MG-3690: interleaved, order-seeded runs (specs/3690-mg-3690-factory-interleaved-order) ----------------------------
inline constexpr const char* kInterleaveSchema = "mg.factory.interleave/1";
inline constexpr const char* kOrderSchema = "mg.factory.order/1";
inline constexpr int kMinInterleaveRuns = 2;
inline constexpr int kMaxInterleaveRuns = 16;

struct InterleaveRun {
    std::string name;
    std::filesystem::path arm, pool, run;  // resolved against the plan file's folder
};
struct Interleave {
    std::int64_t orderSeed = 0;
    std::vector<InterleaveRun> runs;
    std::string sha256;  // of the plan file bytes
};
// Errors: factory.interleave (shape), io.*.
Result<Interleave> readInterleave(const std::filesystem::path& file);
Result<Interleave> parseInterleave(const Json& j, const std::filesystem::path& baseDir, const std::string& sha256);

struct OrderPosition {
    int position = 0;  // 1..N
    int run = 0;       // index into Interleave::runs
    int cell = 0;      // cell number
};
// One seeded permutation of the pairs in their canonical order (SplitMix64, Fisher-Yates from the last index down).
std::vector<OrderPosition> makeOrder(std::int64_t seed, const std::vector<std::pair<int, int>>& pairs);
// sha256 of the canonical JSON {order_seed, positions [{position, run (name), cell}]}.
std::string orderSha256(std::int64_t seed, const Json& positions);
// MG-3690 amendment 001: checks an explicit order against the runs' cells (names[r], cells[r]); every pair exactly once,
// positions 1..N in array order. Errors: factory.order.
Result<std::vector<OrderPosition>> explicitOrder(const Json& order, const std::vector<std::string>& names,
                                                 const std::vector<std::vector<int>>& cells);

struct LoadedRun {
    Arm arm;
    std::vector<Cell> cells;
    std::string poolSha256;
    std::string poolSchema = kCellsSchema;
    std::string dialect = "unknown";
    int planVersion = 1;  // MG-4574: the pool's plan_version (a pool from before: 1)
};
using RunLoader = std::function<Result<LoadedRun>(const InterleaveRun&)>;

struct InterleaveOptions {
    std::filesystem::path outDir;
    bool dryRun = false;
    std::optional<int> capCells;  // sends in this invocation, across all runs
    RunOptions base;              // clock, usage, print, liveness, heartbeat, attended, programSha256; purpose, study hashes
    // MG-3690 amendment 001: an explicit order ({schema mg.factory.order/1, positions [{position, run, cell}]}; null for
    // the seeded shuffle) and the sha256 of its file bytes.
    Json order;
    std::string orderFileSha256;
};
struct InterleaveResult {
    std::string state;  // planned | done | paused | stopped | incomplete
    std::string code;
    std::string message;
    int exitCode = 0;   // 0 done, 3 a cell open, 4 paused or cap, 5 stopped
    int sends = 0;
    int handled = 0;    // positions whose cell has an attempt
    int positions = 0;
    std::string orderSha256;
    std::vector<std::tuple<std::string, std::string, std::string, int>> plans;  // name, label, plan sha256, cells
};
// MG-4810: a halt between two songs is told with the songs already sent since the start: "nothing was sent" becomes "no further
// song was sent; N were sent before". With none sent the text stays.
std::string withSongsSent(std::string text, int songs);

// MG-4916: adds one line to outDir/progress.tsv (the folder is made when missing), whole also when another program writes it.
// The list only tells: a program that holds it delays the line by at most 2 seconds. false: the line is not there.
bool appendProgressLine(const std::filesystem::path& outDir, const std::string& line);
// Plans every run (interleave pin), writes or checks outDir/order.json, then (unless dryRun) sends one open position at a
// time through runFactory(onlyCell). Errors: factory.interleave, factory.order_changed, factory.out_repo, and any refusal
// of a run's plan or first send at its position (factory.mixed, consent.required, factory.route_unavailable, ...).
Result<InterleaveResult> runInterleave(const Interleave& plan, const RunLoader& load, const RouteResolver& resolve,
                                       const InterleaveOptions& opt);

// ---- MG-1378: per-song reported tokens (specs/1378-mg-1378-privacy-provider-spend-ledger-system-present) ---------------
// Read only: every planned cell of the run in cell order, from the usage block of each attempt record. An attempt whose usage
// is not reported (or that has no usage block, or whose record cannot be read) is missing for every field, whatever numbers
// it holds; missing values are never summed, averaged or shown as 0. Reasoning comes only from a record's
// usage.reasoning_tokens of a reported attempt, never derived. Errors: factory.run (not a factory run folder).
inline constexpr const char* kSongUsageSchema = "mg.factory.song_usage/1";
struct ReportedTokens {
    std::int64_t sum = 0;
    int attempts = 0;  // the attempts that gave this field
};
struct SongTokenUsage {
    int cell = 0;
    std::string title;
    int attempts = 0;  // attempt folders found
    int reported = 0;  // readable records whose usage.reported is true
    int missing = 0;   // attempts - reported
    std::optional<ReportedTokens> inputTokens, outputTokens, reasoningTokens;  // nullopt: no attempt gave the field
    int reasoningMissing = 0;  // attempts without a reasoning breakdown (reported or not)
    // Per reported attempt, rounded down; denominator = reported. A field is nullopt when not every reported attempt gave it.
    bool hasMean = false;
    std::optional<std::int64_t> meanInput, meanOutput;
    bool complete = true;      // every attempt reported its input and output (a song with no attempt is complete)
    std::vector<int> unreadable;  // attempt numbers whose record could not be read
};
Result<std::vector<SongTokenUsage>> songTokenUsage(const std::filesystem::path& runDir);
// {"schema": mg.factory.song_usage/1, "run": runName, "songs": [...]} (data-model.md of the spec); runName is a folder name.
Json songTokenUsageJson(const std::vector<SongTokenUsage>& songs, const std::string& runName);
// One line per song: cell N attempts A reported R missing M input S|- output S|- reasoning S|- (K of A) complete|incomplete
std::string songTokenUsageLine(const SongTokenUsage& s);

// ---- MG-1333: the end check of a paid block (specs/1333-mg-1333-privacy-provider-song-workspace-operator-create) ---------
// Read only: four checks over the files of a finished run folder (options, attempts, model_pin, artifacts) and the tally of
// every planned cell by its last attempt. Reply and joined files are read only to hash them; the report holds no brief,
// prompt or reply byte. It takes no lock and writes nothing. Errors: factory.run (no run.json of mg.factory.run/1),
// factory.runner_busy (a live runner holds runner.lock; the lock is only read). A failing check is a report with pass false.
inline constexpr const char* kEndCheckSchema = "mg.factory.endcheck/1";
Result<Json> blockEndCheck(const std::filesystem::path& runDir, std::int64_t now = 0, const Liveness& live = {});
// The guard before every hash: false when p lies outside runDir after normalising, or its path names "holdout" in any case.
bool endCheckPathAllowed(const std::filesystem::path& runDir, const std::filesystem::path& p);

}  // namespace mg::ai::factory
