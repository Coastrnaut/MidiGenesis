#pragma once
// MG-3659 (owner decisions 195 and 200; lead safety review eng-r8-p2 §4): the per-song factory record, Qt-free.
// A song folder holds record.json (mg.factory.song/1, written once, before the first send) and events.jsonl
// (mg.factory.event/1, one hash-chained JSON line per event, append only, flushed per append), beside the song's
// files. Every send, result and later change (join, repair, revise, hand edit, rebuild, re-render, step, override,
// decision, state) is an event naming its author, reason, time and the before and after sha256 of each file it
// touched. checkRecord proves the files on disk are the ones the log describes. No secret is ever written.
// Contract: specs/3659-mg-3659-factory-record/contracts/cli.md and data-model.md.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kSongSchema = "mg.factory.song/1";
inline constexpr const char* kEventSchema = "mg.factory.event/1";
inline constexpr const char* kRecordFile = "record.json";
inline constexpr const char* kEventsFile = "events.jsonl";
inline constexpr const char* kAbsent = "absent";

// FR-002 / clarified required fields; factory.record_schema or factory.record_secret.
Status validateHeader(const Json& header);
// Writes record.json once (adds `created` when absent, then its sha256). factory.record_exists when a record is there.
// Returns the header sha256.
Result<std::string> writeHeader(const std::string& dir, Json header);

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
// FR-003/FR-004: appends one event (before from the last recorded after, after from the disk) and flushes it.
// Errors: factory.record_schema, factory.record_secret, factory.record_chain (the log is broken, a send is already
// open, or a result has no open send), io.* .
Result<Json> appendEvent(const std::string& dir, const EventInput& in);

struct RecordProblem {
    std::string code;
    std::string detail;
};
struct RecordCheck {
    std::vector<RecordProblem> problems;
    std::string state;  // planned | uncertain | replied | failed | delivered | held | unreadable
    int events = 0;
    std::string head;   // sha256 of the last event (or of the header)
};
// FR-006/FR-007. study: also refuse purpose other than study and mock true (factory.record_not_study).
RecordCheck checkRecord(const std::string& dir, bool study = false);

// FR-008: the first secret-looking string in a JSON value ("" when none); sha256 fields are exempt.
std::string findSecret(const Json& value);
// FR-009: "" when the relative path is allowed, else the reason.
std::string pathProblem(std::string_view rel);
// UTC "YYYY-MM-DDTHH:MM:SSZ" to EST "YYYY-MM-DDTHH:MM:SS-05:00"; "" when malformed.
std::string estOf(std::string_view utc);
std::string utcNow();

}  // namespace mg::factory
