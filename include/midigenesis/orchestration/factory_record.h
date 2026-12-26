#pragma once
// MG-3659 (owner decisions 195 and 200; lead safety review eng-r8-p2 §4): the per-song factory record, Qt-free.
// A song folder holds record.json (mg.factory.song/1, written once, before the first send) and events.jsonl
// (mg.factory.event/1, one hash-chained JSON line per event, append only, flushed per append), beside the song's
// files. Every send, result and later change (join, repair, revise, hand edit, rebuild, re-render, step, override,
// decision, state) is an event naming its author, reason, time and the before and after sha256 of each file it
// touched. checkRecord proves the files on disk are the ones the log describes. No secret is ever written.
// Contract: specs/3659-mg-3659-factory-record/contracts/cli.md and data-model.md.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kSongSchema = "mg.factory.song/1";
// MG-3689: version 2 adds build.binary_sha256, build.gated (+ gate_ref), protocol_sha256, the MG-3690 order stamp,
// purpose conformance and route none; ok results may name the served model the route reported; the post-step's chart
// event carries a trace state. Version 1 is read and written exactly as before.
// Contract: specs/3689-mg-3689-factory-song-record-v2/contracts/cli.md and data-model.md.
inline constexpr const char* kSongSchemaV2 = "mg.factory.song/2";
inline bool isSongSchema(std::string_view s) { return s == kSongSchema || s == kSongSchemaV2; }
inline constexpr const char* kEventSchema = "mg.factory.event/1";
inline constexpr const char* kRecordFile = "record.json";
inline constexpr const char* kEventsFile = "events.jsonl";
inline constexpr const char* kAbsent = "absent";
inline constexpr const char* kDecisionsFile = "decisions.jsonl";  // MG-3672: a run folder's decision log

// FR-002 / clarified required fields; factory.record_schema or factory.record_secret.
Status validateHeader(const Json& header);
// Writes record.json once (adds `created` when absent, then its sha256). factory.record_exists when a record is there.
// Returns the header sha256. MG-4757: a record.json that another program puts there meanwhile is never replaced, and a
// failed write leaves none. `save` holds test switches only. `written` gets the text of the file.
Result<std::string> writeHeader(const std::string& dir, Json header, const platform::SaveOptions& save = {}, std::string* written = nullptr);

struct EventInput {
    std::string kind;
    std::string authorKind;  // person | tool | agent
    std::string author;
    std::string authorVersion;  // required for tool
    std::string session;        // required for agent
    std::string reason;
    std::vector<std::string> files;  // relative to the song folder
    Json data = Json::object();
    std::optional<std::string> utc;  // tests: a fixed time "YYYY-MM-DDTHH:MM:SSZ"
};
// MG-4757: adding an entry to a log. One lock per log file is held from the read to the
// write; the lock of a program that ended is free. A product caller sets at most `unfinishedLeft`.
struct RecordAppendOptions {
    int waitMs = 5000;                          // how long to wait for the lock; then factory.record_busy
    bool* unfinishedLeft = nullptr;             // set to true when this entry failed and part of it is still in the log
    std::function<void()> beforeWriteForTest;   // called between the read and the last look at the log's length
    std::function<void()> afterCheckForTest;    // called between that look and the write
    platform::AppendFault failAtForTest = platform::AppendFault::None;
    bool cutFailsForTest = false;               // the unfinished line cannot be removed
};
// FR-003/FR-004: appends one event (before from the last recorded after, after from the disk) and flushes it.
// Errors: factory.record_schema, factory.record_secret, factory.record_chain (the log is broken, a send is already
// open, or a result has no open send), io.* , factory.record_busy (MG-4757: another program is writing, or the log has
// another length than was read). On every error the log keeps its earlier bytes; a line that was written in part is removed,
// and when that fails the message names the file. A log that was broken before is refused and never changed.
Result<Json> appendEvent(const std::string& dir, const EventInput& in, const RecordAppendOptions& options = {});

// MG-4758: the clean-up of a record that could not be finished. Removes, under the event log's lock, the files of `own` that
// still have the bytes the caller wrote, newest first. Removes nothing (`kept`) when the event log is not exactly the
// caller's, because then another program has added to the record, or when the lock cannot be had. `left`: names of own files
// that are still there. Never removes the folder.
struct OwnRecordFile {
    std::string name;
    std::string sha256;
};
struct OwnFilesRemoved {
    enum class Kept { No, Busy, ForeignEntry };
    Kept kept = Kept::No;
    std::vector<std::string> left;
};
OwnFilesRemoved removeOwnRecordFiles(const std::string& dir, const std::vector<OwnRecordFile>& own);

struct RecordProblem {
    std::string code;
    std::string detail;
};
struct RecordCheck {
    std::vector<RecordProblem> problems;
    std::string state;  // planned | uncertain | replied | failed | delivered | held | unreadable
    int events = 0;
    std::string head;   // sha256 of the last event (or of the header)
    std::vector<RecordProblem> flags;  // MG-3689: hand edits and overrides in a non-study version 2 record
};
// FR-006/FR-007. study: also refuse purpose other than study and mock true (factory.record_not_study). For a version 2
// record study also refuses an ok result with no served model, a null protocol hash, a pending trace and any hand edit
// or override (MG-3689 FR-004, FR-007..FR-009).
RecordCheck checkRecord(const std::string& dir, bool study = false);

// MG-3672: run decisions. RUN/decisions.jsonl holds `decision` events chained from sha256("mg.factory.decisions/1").
// data {rule, value, ref?}; files empty; a reason is required. Errors as appendEvent.
Result<Json> appendDecision(const std::string& runDir, const EventInput& in, const RecordAppendOptions& options = {});
RecordCheck checkDecisions(const std::string& runDir);

// MG-3672: regenerate a song's MIDI from its recorded chart with the product's chart builder, and append a `rebuild`
// event. builder must equal chart::kTimingRules (factory.rebuild_builder). The record must check clean for chain and
// schema, the chart must be recorded and unchanged, and the MIDI unchanged since its last event (or absent and never
// recorded); else factory.record_*. A chart error is factory.rebuild_chart; so is a
// drum row that stops inside a bar unless songReplies() is One (MG-4253: text may be missing there). Nothing is written on any refusal; the MIDI
// is rewritten only when its bytes change.
struct RebuildInput {
    std::string chart;    // relative path
    std::string midi;     // relative path
    std::string dialect;  // funk | industrial
    std::string builder;
    std::string credit = "MG Chart";
    EventInput event;     // author and reason; kind, files and data are set here
};
// MG-3912: was the song imported from an attempt with more than one reply? The song record says so: `from_cell` in its
// header, or its result event. (The runner's own attempt record does not travel with the song.)
bool importedSeveralReplies(const std::string& dir);
// MG-4253: how many replies the song came from, as its record tells it. Several: imported so, posted so (joined_reply), or
// joined by hand (a `join` event). One: its first attempt was posted by a build that knew this and filled a drum row, which a
// post does only for one reply. Unknown: everything else; older records did not mark songs from several replies.
enum class SongReplies { Unknown, One, Several };
SongReplies songReplies(const std::string& dir);

struct RebuildResult {
    std::vector<std::string> filledRows;  // MG-4253: "CODE: line L: TEXT; pattern P, section S" for each drum row filled with rests
    std::vector<std::string> unplayed;    // MG-4188: "CODE: <count> <unit> on line(s) L" for the rebuilt chart, after filledRows
    bool changed = false;
    std::string after;  // sha256 of the MIDI
    Json event;
};
Result<RebuildResult> rebuildMidi(const std::string& dir, const RebuildInput& in);

// MG-3689 FR-005: the data of a version 2 `result` event built from a runner attempt record (mg.factory.attempt/1).
// header is the song's record.json; namedFiles maps each relative path the event will name to its sha256 on disk.
// Errors: factory.record_attempt (not an attempt record, or no finished answer: ai::factory::unfinishedAnswer),
// factory.record_attempt_mismatch (mock flag, cell,
// order or reply hash disagree), factory.record_schema (the record is not version 2).
// attemptFileSha256: the attempt file's bytes hash (empty: the hash of the canonical JSON).
Result<Json> resultFromAttempt(const Json& header, const Json& attempt, const std::vector<std::pair<std::string, std::string>>& namedFiles,
                               const std::string& attemptFileSha256 = "");

// FR-008: the first secret-looking string in a JSON value ("" when none); sha256 fields are exempt.
std::string findSecret(const Json& value);
// FR-009: "" when the relative path is allowed, else the reason.
std::string pathProblem(std::string_view rel);
// UTC "YYYY-MM-DDTHH:MM:SSZ" to EST "YYYY-MM-DDTHH:MM:SS-05:00"; "" when malformed.
std::string estOf(std::string_view utc);
std::string utcNow();

}  // namespace mg::factory
