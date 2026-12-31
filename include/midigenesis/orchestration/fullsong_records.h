#pragma once
// MG-1134: the records of one fullsong run (contract specs/1134-mg-1134-fullsong-records-resume/data-model.md).
//   tool-results.jsonl  one row per tool call; MG-1147's gen_receipt rows go through the same writer
//   records/            raw window records, merged song, one lineage record per exported note, manifest (read by MG-1149)
//   usage.tsv           one row per request: the bound reserved before the send and the reported usage (read by MG-1153)
//   fullsong-summary    one row per planned cell of a batch, with file checks and rates per route
// The builders take plain inputs and give the same bytes for the same inputs. Pure C++20, no Qt, no network.
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/full_song_workflow.h"

namespace mg::orch {

// Bytes of a delivered tool result kept in its log row (the retention rule; the row always has the full hash and size).
inline constexpr std::size_t kToolResultKeepBytes = 4096;
inline constexpr const char* kToolResultLog = "tool-results.jsonl";
inline constexpr const char* kRecordsFolder = "records";
inline constexpr const char* kUsageFile = "usage.tsv";
inline constexpr const char* kUsageHeader =
    "request_id\tlane\tbound_version\te_micro_usd\tinput\tcache_read\tcache_write_5m\tcache_write_1h\toutput\tsize_tier\t"
    "service_tier\tpriority_tier\tbatch_tier\tfees";
// The worst case of real_validation's wire guard: (estimated input + 400) tokens at the higher of the input and
// cache-write rates, plus the output limit at the output rate.
inline constexpr const char* kUsageBoundVersion = "wire-worst/1";
inline constexpr std::int64_t kLongContextTokens = 200000;

// <experiment>/<unit>/s<seed>/<arm>
std::string fullsongCellId(const std::string& experiment, const std::string& unit, std::uint64_t seed, const std::string& arm);
// At most maxBytes of `text`, cut on a UTF-8 character boundary.
std::string keepPrefix(const std::string& text, std::size_t maxBytes = kToolResultKeepBytes);
// Appends `bytes` to `path` and flushes. real.record_write when the file cannot be written.
Status appendBytes(const std::filesystem::path& path, const std::string& bytes);
// The only writer of the tool-result log: one JSON object per line, in call order.
Status appendToolResultRow(const std::filesystem::path& log, const Json& row);
// An existing file or folder `x.ext` is renamed to the first free `x-<n>.ext` (n >= 1); nothing is overwritten or
// deleted. No-op when it does not exist.
Status rotateExisting(const std::filesystem::path& path);

struct RecordNote {
    std::string role;
    Tick on = 0, off = 0;
    int pitch = 0, velocity = 0;
    bool operator==(const RecordNote&) const = default;
    auto operator<=>(const RecordNote&) const = default;
};
Json recordNoteToJson(const RecordNote& n);  // [role, on, off, pitch, velocity]
std::vector<RecordNote> recordNotesFromJson(const Json& list);

// Role names of the song's tracks: the track part of the window key, made unique with -2, -3.
struct TrackRoles {
    std::map<std::string, std::string> byTrack;  // track name -> role
    std::string roleOf(const std::string& track) const;
};
TrackRoles trackRoles(const Composition& song, const std::vector<StudyWindow>& windows);

// The notes a tool result offers: every note object (pitch, start, duration, optional velocity and track) of the
// result's `add` or `notes` list, at the top level or under `patch`. Empty for any other result.
std::vector<RecordNote> toolResultNotes(const std::string& output, const TrackRoles& roles, const std::string& windowTrack);

struct ToolCallSite {
    int order = 0;  // 1-based in the run
    std::string cell, window, windowTrack;
    int attempt = 0;
    std::string tool, handlerDigest;
};
Json toolResultRow(const ToolCallSite& site, const Json& args, bool ok, const std::string& output, const TrackRoles& roles);
// Every row of the log in file order, of either kind. real.tool_log_unreadable names the first bad line.
Result<std::vector<Json>> readToolResultRows(const std::filesystem::path& log);

// One provider request of a window, as the request path saw it.
struct RequestRecord {
    std::string window;  // window key
    std::string requestId, textSha256, stopReason, failureCode;
    bool success = false, fromCheckpoint = false;
    // MG-3313: whether the provider reported usage. The token counts are read only when it is true; a request whose
    // usage is unknown is written as usage not reported with no counts (null), never as zero.
    bool usageReported = false;
    std::int64_t inputTokens = 0, outputTokens = 0, wallMs = 0;
};

// The default of `requests` below: the caller has no request log. An empty log, on the other hand, says that nothing was sent.
inline const std::vector<RequestRecord> kNoRequestLog;

// Window class of data-model.md "Window class". MG-3020: not_sent only when no request of the window left; stopped_after_sending
// when one had left before a stop refused the next one; unknown when that can't be told.
std::string windowClass(const WindowReport& w, const std::vector<RequestRecord>& requests = kNoRequestLog);
bool windowAccepted(const WindowReport& w);
// MG-3020 (contracts/window-state.md of specs/3020-...): whether a window was accepted, attempted or never attempted. It was
// attempted as soon as one request of it was sent, in this process or an earlier one, also when a later one was refused.
// Why a never-attempted window was not sent, the first that fits: time_stop, budget (the shared budget), cancel, halt (the
// run's own stops, a song that stopped, a window whose turn never came), before_sending. The offline engine sends nothing:
// its window was attempted when its turn came.
// An engine window for bars in which its track has nothing to play. It is no part of the song: never missing, never listed.
bool nothingPlanned(const WindowReport& w);
// Unknown: without a request log, for a part of the AI service whose attempt ended in a refusal before sending and doesn't
// say how many requests had left before (WindowAttempt::requestsSent).
enum class WindowAttemptState { Accepted, Attempted, NeverAttempted, Unknown };
std::string_view windowAttemptStateName(WindowAttemptState s);  // accepted | attempted | never_attempted | unknown
struct WindowState {
    WindowAttemptState state = WindowAttemptState::Attempted;
    std::string notSentReason;  // never attempted only
};
WindowState windowAttemptState(const WindowReport& w, const std::vector<RequestRecord>& requests = kNoRequestLog, const TimeStop* timeStop = nullptr);
// Every entry: window, index, route, status, class, attempts, tool_calls, stopped_at_tool_limit, notes_added (as before),
// attempt_state and, never attempted, not_sent_reason. Accepted and attempted windows have source_response: a provider
// window's request ({"source": "provider", "recorded": true, request_id, text_sha256, stop_reason, failure_code}: the one
// whose answer was merged, else the last one sent; {"source": "provider", "recorded": false} when `requests` has none), an
// offline window {"source": "offline_engine"}. nothing_planned: true only when it holds.
Json windowOutcomesJson(const std::vector<WindowReport>& windows, const std::vector<RequestRecord>& requests = kNoRequestLog,
                        const TimeStop* timeStop = nullptr);

struct RunIdentity {
    std::string runLabel, binaryIdentity, actualRunLabel, actualBinaryIdentity;
};

struct RecordsInput {
    std::string cellId, arm, model;
    RunIdentity identity;
    std::vector<WindowReport> windows;    // every window of the song, plan order
    Composition song;                     // the final draft
    bool songCommitted = false;           // false: no song.mid, no lineage records
    std::vector<Json> toolRows;           // the run's tool-result log
    std::vector<RequestRecord> requests;  // in send order
};

struct LineageNote {
    std::string noteId, origin, causeRef;
    std::vector<std::string> transforms;
    int multiplicityIndex = 0;
    int channel = 0;
    std::string track;
    RecordNote note;  // as exported
};
// One entry per exported note, in track then file order. Origins: model_direct, model_selected_tool,
// native_autonomous, or the status unattributed (empty cause).
std::vector<LineageNote> buildLineage(const RecordsInput& in);

struct RecordsResult {
    std::string manifest;  // manifest.json text
    std::string manifestSha256;
    std::int64_t unattributedNotes = 0;
};
// Writes every file of `dir` (created; an existing folder is renamed first). `keptPath`/`keptSha256` name the kept song.
Result<RecordsResult> writeFullsongRecords(const std::filesystem::path& dir, const RecordsInput& in, const std::string& keptPath,
                                           const std::string& keptSha256);

// One usage.tsv row (with its newline). Unreported values are "-".
std::string usageRow(const std::string& requestId, const std::string& lane, std::int64_t boundMicroUsd, const ai::TokenUsage& usage);

struct SummaryCell {
    std::string cell, route;
    std::filesystem::path folder;
};
// cell<TAB>route<TAB>run folder per line; '#' comments and empty lines skipped. real.cell_list_invalid names the line.
Result<std::vector<SummaryCell>> parseCellList(const std::string& text, const std::filesystem::path& base);
// Schema mg.fullsong_summary/1. Reads the listed folders only. With songsRoot the kept song is checked too.
Json fullsongSummary(const std::vector<SummaryCell>& cells, const std::optional<std::filesystem::path>& songsRoot);

}  // namespace mg::orch
