#pragma once
// Claude Code CLI experiment backend, Qt-free part (MG-1205..1209, group A). The CLI backend runs experiment cells
// through Claude Code in print mode (`claude -p --output-format stream-json`) instead of the Claude Messages API. Owner
// rulings 2026-12-11 ~17:40 EST via the PM ("yea approved as recommended"): the CLI is used only by experiment lanes
// started explicitly with --backend cli, never by the in-app path (Q2); CLI cells are a separate arm and record the CLI
// version (Q5); Claude Code's stored credentials are never read, copied or logged (Q6); research v2's isolation flags
// are used and recorded on every cell (Q8). Nothing here starts a program or contacts anything; the Qt service layer
// (include/midigenesis/qt/claude_cli.h) starts the child process. Tests use a fake claude executable and are mocks.
#include <map>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

// MG-4848: the words when a second Ctrl+C came before a song (code cli.ended_now)
inline constexpr const char* kCliEndedBeforeStart = "the run was ended before Claude Code was started; nothing was sent";

// ---------------- MG-1205: flag table and help-text flag check ----------------

enum class CliFlagClass { Required, Optional, Forbidden };
std::string cliFlagClassName(CliFlagClass c);  // required | optional | forbidden

struct CliFlag {
    std::string name;  // long form, e.g. "--model"; "--print" also matches the short form "-p,"
    CliFlagClass cls = CliFlagClass::Required;
    std::string purpose;
};

// The flags the backend uses: 16 required (print mode, stream-json, isolation per research amendment v2), optional
// --max-turns and --effort (passed only when the installed help lists them) and the forbidden --bare (never passed: it
// forces API-key authentication). Table order is stable.
const std::vector<CliFlag>& cliBackendFlags();

struct CliFlagRow {
    std::string flag;
    CliFlagClass cls = CliFlagClass::Required;
    bool present = false;
    std::string purpose;
};

struct CliFlagReport {
    std::vector<CliFlagRow> rows;              // table order
    std::vector<std::string> missingRequired;  // names of absent required flags
    bool ok = false;                           // true exactly when missingRequired is empty
    bool mock = false;                         // the help text came from the fake claude executable
    std::string versionText;                   // the `--version` text the report was made with (may be empty)
    // True when the flag is in the table, present and not forbidden.
    bool mayPass(std::string_view flag) const;
};

// True when `flag` appears in `helpText` as a whole option token: preceded by the start of a line, a space or a comma
// and followed by the end of the line, a space, a comma, '=', '<' or '['. CRLF and LF line endings read the same.
bool cliHelpListsFlag(std::string_view helpText, std::string_view flag);
// Checks every flag of cliBackendFlags() against a help text. Starts nothing, contacts nothing.
CliFlagReport checkCliHelp(std::string_view helpText, bool mock, std::string versionText = {});
// Schema mg.claude_cli.flag_report/1 (specs/1205-mg-1205-cli-fake-and-flags/contracts/flag-report.md).
Json flagReportJson(const CliFlagReport& report);

// ---------------- MG-1206: command line and child environment (the invoker's Qt-free part) ----------------

// Which optional flags the installed CLI lists (from CliFlagReport::mayPass).
struct CliOptionalSupport {
    bool maxTurns = false;
    bool effort = false;
    // MG-3915: the effort levels the CLI's help lists after --effort, e.g. "(low, medium, high, xhigh, max)"; empty when
    // the help names none. Only the factory reads it (it refuses an arm level the CLI does not list).
    std::vector<std::string> effortLevels;
    // MG-4116: whether a help text was read and checked (from this read or a stored help of the same program file), the
    // required flags it does not list (table order), and why the help could not be read (empty when it was).
    bool helpRead = false;
    std::vector<std::string> missingRequired;
    std::string helpProblem;
    // MG-4116 (reader's fault 2): the SHA-256 of the program file the help came from. The report counts for that file only:
    // qt::runClaudeCli refuses to start any other file with it.
    std::string programSha256;
    // The caller says openly that it asked for no help (mg_real_run without --cli-help, unit tests of the command line).
    // Without this mark and without a help read, buildCliArgs refuses: a forgotten check is never taken for a passed one.
    bool helpNotAsked = false;
};
CliOptionalSupport cliOptionalSupport(const CliFlagReport& report);  // helpRead true, missingRequired from the report
// MG-4116: the required flags that only a call giving Claude Code tools passes.
inline const std::vector<std::string>& cliToolOnlyFlags() {
    static const std::vector<std::string> f = {"--mcp-config", "--allowedTools"};
    return f;
}
// MG-4116 (lead ruling 2026-12-23): the cli.flags_missing refusal (kind PolicyRefused) of a call, or nothing when every
// required flag it passes is confirmed. With a help read: the missing required flags, tool-only ones left out when the
// call uses no tools. With no help read: every required flag the call passes, as not confirmed. Flags in table order.
std::optional<ProviderFailure> cliFlagsRefusal(const CliOptionalSupport& support, bool usesTools);
// MG-4116: the same refusal for a program file that is not the one the help came from (Claude Code updated itself).
ProviderFailure cliProgramChangedRefusal(bool usesTools);
// MG-3915: the levels listed for --effort: the first parenthesised, comma-separated list on the --effort line or the
// line after it ("--effort <level>   Effort level for the current session" / "(low, medium, high, xhigh, max)").
// Only the five known levels are kept, in help order. Starts nothing, contacts nothing.
std::vector<std::string> cliEffortLevels(std::string_view helpText);

inline constexpr std::size_t kCliMaxSystemPromptBytes = 24000;  // Windows command line limit is 32,767 characters

struct CliInvocation {
    std::string model;                      // full id, starts with "claude-"; an alias only with allowModelAlias
    std::string systemPrompt;               // <= kCliMaxSystemPromptBytes; empty = not passed
    int maxTurns = 0;                       // 0 = none; passed only when support.maxTurns
    std::string effort;                     // "" or low | medium | high | xhigh | max; passed only when support.effort
    std::vector<std::string> allowedTools;  // mcp__<server>__<tool>
    std::string mcpConfigPath;              // empty = no --mcp-config
    CliOptionalSupport support;
    // MG-3909: the factory CLI route may pass one of the aliases opus, sonnet, haiku (isCliModelAlias); every other caller
    // keeps the full-id rule (cli.model_invalid for an alias).
    bool allowModelAlias = false;
};

// MG-3909: true for exactly "opus", "sonnet" and "haiku", the Claude Code model aliases the factory may name.
bool isCliModelAlias(std::string_view model);

struct CliArgs {
    std::vector<std::string> args;  // the command line after the program name
    std::string maxTurnsControl;    // passed | not_controlled_by_cli | not_requested
    std::string effortControl;      // passed | not_controlled_by_cli | not_requested
};

// Builds the command line in the fixed order of specs/1206-mg-1206-cli-invoker/contracts/command-line.md. Refuses
// (failure kind InvalidRequest or PolicyRefused, nothing started): cli.bare_refused, cli.model_invalid,
// cli.effort_invalid, cli.prompt_too_long, cli.tool_name_invalid, cli.flags_missing (MG-4116: a flag this line passes is not
// confirmed by the program's help, or no help was read and support.helpNotAsked is not set). Never emits --bare, --max-budget-usd,
// --fallback-model or the permission-bypass flags.
struct CliArgsResult {
    std::optional<CliArgs> args;
    ProviderFailure failure;  // kind None when args is set
};
CliArgsResult buildCliArgs(const CliInvocation& inv);
// MG-4574: SHA-256 (64 lower-case hex) over the arguments joined by NUL: the `argv_sha256` of every cell record, of the plan
// and of the last look before the program starts.
std::string cliArgvSha256(const std::vector<std::string>& args);

// MG-3768: Claude Code loads its built-in plugins (<name>@builtin) even with --setting-sources project,local, and a
// loaded plugin voids the cell (rule "plugins"). The child's inline --settings switches every name below off; nothing is
// written to a settings file and `claude plugin` is never run. A new CLI version can add names: such a cell is still
// voided until its names are added here (specs/3768-mg-3768-cli-builtin-plugins-off/contracts/settings-text.md).
struct CliBuiltinPlugin {
    std::string name;       // without the "@builtin" suffix
    std::string firstSeen;  // the Claude Code version the name was first observed on
};
// Ordered by firstSeen, then name.
const std::vector<CliBuiltinPlugin>& cliBuiltinPlugins();
// The --settings value of every headless child: {"disableAllHooks":true,"enabledPlugins":{"<name>@builtin":false,...}}.
const std::string& cliSettingsJson();
// MG-3719: the one rule for the bytes a CLI call transmits: the --system-prompt value, a blank line, then standard input;
// standard input alone when there is no system text. No trimming. Used by the invoker's transmit check, the factory
// route's expected bytes and the studio preview, so the three can never drift apart.
std::string cliTransmittedText(const std::string& system, const std::string& stdinText);

using EnvMap = std::map<std::string, std::string>;
// Spec 1206 FR-005: the name (compared without case) contains API_KEY, AUTH_TOKEN, OAUTH_TOKEN, SECRET, PASSWORD or
// ACCESS_KEY, starts with ANTHROPIC_ or AWS_, or is CLAUDE_CODE_USE_BEDROCK, CLAUDE_CODE_USE_VERTEX,
// CLAUDE_CODE_USE_FOUNDRY or GOOGLE_APPLICATION_CREDENTIALS. Such a variable never reaches the child.
bool isCredentialVariable(std::string_view name);
// The fixed isolation variables of every CLI run (research amendment v2 section 3, owner Q8).
const EnvMap& cliIsolationVariables();
// The child environment: allow-listed variables of `parent` (Windows names compared without case), the isolation
// variables, CLAUDE_CODE_MAX_OUTPUT_TOKENS when maxOutputTokens > 0, and `extra` entries that are neither credential
// variables nor isolation names. Values of the parent are never logged by the callers (names only).
EnvMap buildCliEnvironment(const EnvMap& parent, const EnvMap& extra, int maxOutputTokens);
// MG-4369: Claude Code repeats a failed request by itself (up to 10 times by its default). Every child asks for no repeat:
// CLAUDE_CODE_MAX_RETRIES=0. It is no isolation variable (research's ruling: the isolation list keeps its four names) but a
// reserved name, set after `extra`, so no caller or parent value reaches Claude Code. Only 0 (owner's rule); what 0 does is
// asked for, not confirmed (limit_confirmed false) until an approved real start has shown it.
inline constexpr const char* kCliMaxRetriesVariable = "CLAUDE_CODE_MAX_RETRIES";
const EnvMap& cliRepeatVariables();
// The names (never values) of the reserved repeat variables that `parent` or `extra` held and that were not passed on,
// whatever their value (0 included). Names compared without case.
std::vector<std::string> cliRepeatVariablesNotPassed(const EnvMap& parent, const EnvMap& extra);

// ---------------- MG-1207: stream-json parser ----------------

// What the caller allowed for one cell (spec 1207 FR-003/FR-004). An empty model skips the model check (tests only).
struct CliExpectations {
    std::string model;
    // MG-3909: with model empty and this set (opus | sonnet | haiku), the init model must start with "claude-<alias>-" and
    // every assistant message model must equal the init model (cli.model_swap otherwise).
    std::string modelAlias;
    std::vector<std::string> allowedTools;       // exact names; init tools must be a subset
    std::vector<std::string> allowedMcpServers;  // init MCP server names must be a subset
};

inline constexpr std::size_t kCliMaxStreamBytes = std::size_t{64} << 20;

// MG-4047: the usage limit that ended a reply with an error result: from the reply's rejected rate-limit event (the shared
// reader readingFromStream of MG-3929), else from Claude Code's own words. Never from the model's text.
// Wordings: https://code.claude.com/docs/en/errors, section "Usage limits" (read 2026-12-22).
struct CliLimit {
    std::string kind;       // "" none | session | weekly | model | credit | unknown
    std::string source;     // event: a rejected rate-limit event | text: the words of the error result
    std::string words;      // the known words that were found there
    std::string model;      // kind model: the model family in lower case, for example opus
    std::string resetText;  // the reset time as Claude Code wrote it ("3:45pm"); it names no time zone
    std::int64_t resetsAt = 0;  // seconds since the epoch, only when Claude Code gave them; 0 unknown
};
// `pinnedModel` lets a limit of a model family that the page does not list be recognised (a model name with "fable" in it: fable).
CliLimit cliLimitFromText(std::string_view errorText, std::string_view pinnedModel);
// True for a throttle of the server that is no usage limit ("not your usage limit", "Request rejected (429)").
bool cliServerThrottle(std::string_view errorText);
// The event's rateLimitType decides the kind; the words may add the reset time as text. A type that is not known leaves the
// kind to the words, else it is unknown.
CliLimit cliLimitFromEvent(const std::string& rateLimitType, std::int64_t resetsAt, const CliLimit& words);
// True when the login has ended or is refused ("Not logged in", "Failed to authenticate", "Your account is on hold").
bool cliLoginEnded(std::string_view errorText);
// True when the servers have no room ("Repeated 529 Overloaded errors", "Opus is experiencing high load").
bool cliOverloaded(std::string_view errorText);
// The sha256 of an error's words with every word that holds a digit left out, so that the same error with another request
// id or time has the same key. It tells whether two errors are the same; the words themselves are not kept.
std::string cliErrorKey(std::string_view errorText);
Json cliLimitJson(const CliLimit& limit);  // {kind, source, words, model, reset_text, resets_at (null when unknown)}
CliLimit cliLimitFromJson(const Json& limit);  // the way back; kind "" when it is no such object
// MG-4745: "the weekly usage limit", "a spend or credit limit", "the usage limit of the model family opus", "the usage limit".
std::string cliLimitName(const CliLimit& limit);
// The failure of a send that this limit ended: kind spend limit, code cli.<kind>_limit (cli.usage_limit when unknown), not retryable.
ProviderFailure cliLimitFailure(const CliLimit& limit);

// MG-4369: one `system/api_retry` line of Claude Code (its own repeat of a failed request).
struct CliRepeatLine {
    std::int64_t attempt = 0;
    std::string error;                 // Claude Code's error word, e.g. "unknown", "rate_limit"
    std::optional<std::int64_t> status;  // the HTTP status, none when the line gave none
};
// MG-4369: a send ended by a break of the connection (spec FR-009: by structure only). shape "error_mark": Claude Code's own
// error mark without an HTTP status; "no_result": the stream began, no result line, the program ended non-zero by itself.
struct CliNetworkFault {
    std::string cameBack;  // "nothing" | "text" (model text came) | "usage" (only usage figures of the model came)
    std::string shape;     // "error_mark" | "no_result"
};

struct CliStreamRecord {
    StructuredResponse response;  // provider "claude-code-cli", kind Claude
    std::string sessionId, cliVersion, initModel, authSource;
    std::vector<std::string> initTools, mcpServers, plugins;
    std::vector<std::string> servedModels, auxModels;
    int hookEvents = 0, unknownEvents = 0, extraResults = 0, lines = 0;
    int numTurns = 0, permissionDenials = 0;
    bool sawInit = false, sawResult = false, isError = false;
    std::string resultSubtype;
    std::optional<double> costEstimateUsd;  // total_cost_usd: an estimate on a subscription, never booked (owner Q3)
    bool stopReasonInferred = false;
    std::string voidRule;  // "" or tools | plugins | mcp_servers | hook_event | no_init
    bool mock = false;
    CliLimit limit;  // MG-4047: kind "" when no usage limit ended the reply
    std::string errorKey;  // MG-4047: cliErrorKey of an error result that no rule knows (code cli.error_result); MG-5006 FR-011: also of an
                           // error during execution and of a call that wrote nothing; else ""
    std::string unknownErrorClass;  // MG-5006: the error class that made this reply cli.uncertain, because no rule knows it; else ""
    std::string limitBefore;  // MG-4745: no result line, and an answer came after the limit's sign: the end of the failure message, else ""
    // MG-4119: Claude's safety check. refusalRetries counts Claude Code's own retry lines (isSynthetic and
    // refusal_retry) in any stream; safetyStop is true when the result is an error with stop_reason "refusal".
    int refusalRetries = 0;
    bool safetyStop = false;
    std::string safetyCategory, safetyStopReason, safetyTerminalReason;  // category: api_refusal_category, else "unknown"
    std::optional<std::int64_t> safetyStops;                               // the result's safety_stops, when given
    // MG-4369: Claude Code's own repeats (`system/api_retry` lines; no longer unknown events) and a network fault.
    std::vector<CliRepeatLine> repeatLines;
    std::optional<CliNetworkFault> network;
    bool modelTextSeen = false, modelUsageSeen = false;  // what had come back from the model (not Claude Code's own lines)
    // MG-4369 (research ruling 262): an error class on Claude Code's own message that is not known here; such an ending is
    // uncertain, never a network fault by a guess
    std::string otherErrorClass;
};

// Parses one run's standard output (spec 1207). Never throws, reads nothing, prints nothing; malformed-line text,
// thinking text and credentials never reach the result or the record.
// The model name under which Claude Code writes its own messages, for example an error (MG-3912). It is no model.
inline constexpr const char* kCliSyntheticModel = "<synthetic>";
CliStreamRecord parseCliStream(std::string_view stream, const CliExpectations& expect, bool mock);
// MG-4858: the usage limit that ended this reply, whatever tools its session offered; kind "" when none did.
CliLimit cliLimitOfReply(std::string_view stream);
// MG-3912: true for a user message that Claude Code wrote by itself (`"isSynthetic": true`), as it does when a reply
// reached the output limit and it asks the model to go on. MG-4119: false for its retry after Claude's safety check
// stopped a reply (`"refusal_retry": true`); that is no continuation (see cliRefusalRetryLine).
bool cliSyntheticUserLine(std::string_view line);
// MG-4119: true for Claude Code's own retry line after a safety stop (`"isSynthetic": true` and `"refusal_retry": true`).
bool cliRefusalRetryLine(std::string_view line);
// MG-4119: the plain words of a safety stop, shared by the reader, the factory and the studio.
inline constexpr const char* kCliSafetyStopWords =
    "Claude's safety check stopped this request; it was not sent again. Write the brief differently, or leave this song out.";
// Schema mg.claude_cli.stream_record/1 (specs/1207-mg-1207-cli-stream-parser/contracts/stream-record.md).
Json streamRecordJson(const CliStreamRecord& rec);
// MG-4119: the safety_stop block (stopped, category, stop_reason, terminal_reason, safety_stops, retries).
Json cliSafetyStopJson(const CliStreamRecord& rec);
// MG-4369: the `repeats` block of a record: limit_requested 0, limit_confirmed false, count, lines (attempt, error, status)
// and not_passed (names). Absent from a record = not measured. cliRepeatsPlanJson is the plan's part (the two limit fields).
Json cliRepeatsJson(const std::vector<CliRepeatLine>& lines, const std::vector<std::string>& notPassed);
Json cliRepeatsPlanJson();
// The repeat lines of a `repeats` block written by cliRepeatsJson (an absent or malformed block gives none).
std::vector<CliRepeatLine> cliRepeatLinesFromJson(const Json& repeats);
// The plain words for the person when Claude Code repeated the request in spite of the 0 ("" when it did not).
std::string cliRepeatsSentence(const std::vector<CliRepeatLine>& lines);
// MG-4369 FR-009 (B): the stream began (init seen), has no result line, and the program ended by itself with a non-zero exit
// (the caller knows: not its wall limit, not a cancellation, not Offline). Turns cli.uncertain into cli.network
// (shape no_result); any other record is left as it is. Returns true when it changed the record.
bool cliMarkNoResultBreak(CliStreamRecord& rec, int exitCode, bool endedByItself);
// The plain words of a network fault (shared by the reader, the factory and the studio).
std::string cliNetworkWords(const CliNetworkFault& n);
Json cliNetworkJson(const CliNetworkFault& n);

// ---------------- MG-1209: auth preflight ----------------

// Spec 1209 "API-key variable": a variable that would make Claude Code bill or route other than through the
// subscription (names compared without case). Never reads values.
bool isApiKeyVariable(std::string_view name);
// Sorted, de-duplicated (without case) API-key variable names present in `parent` or `extra`.
std::vector<std::string> apiKeyVariables(const EnvMap& parent, const EnvMap& extra);

inline constexpr const char* kCliAuthSubscription = "subscription (no API-key variables set)";

struct CliPreflight {
    bool ok = false;
    ProviderFailure failure;              // cli.api_key_env (policy refused) when not ok
    std::string authMode;                 // kCliAuthSubscription when ok
    std::vector<std::string> offending;   // variable names only
    std::string cliVersion, binarySha256;
    std::string logLine;                  // "claude-cli preflight: auth=...; cli_version=...; binary_sha256=...; api_key_variables=none"
};
// Qt-free; reads nothing but the given names. Owner Q6: never a value, never a credential file.
CliPreflight cliAuthPreflight(const EnvMap& parent, const EnvMap& extra, std::string cliVersion, std::string binarySha256);

// The version token of a Claude Code `--version` answer: "2.1.332 (Claude Code)" gives "2.1.332". The first
// whitespace-separated word when it starts with a digit; otherwise the trimmed text unchanged.
std::string cliVersionToken(std::string_view text);
// True when two recorded or reported Claude Code versions name the same version token.
bool sameCliVersion(std::string_view a, std::string_view b);

}  // namespace mg::ai
