#pragma once
// MG-3657 (owner decision 195): the song factory post-step. One model reply becomes a numbered attempt folder of a song
// folder: the product chart check (MG-3593), the MIDI from the MG-3571 expansion and writer (the bytes of `midigenesis
// midi-export --dialect`), the factory judge and likeness (analysis/factory_judge.h), and the accept/coverage binding read
// from MG-3652/MG-3647 outputs. Every change after the reply is a line of the song's hash-chained events.jsonl
// (mg.factory.event/1), and checkSong refuses a song whose files differ from their last recorded hashes. No model call,
// network or child process. Qt-free. Spec: specs/3657-mg-3657-factory-post/.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::orch::factory {

inline constexpr const char* kPostSchema = "mg.factory.post/1";
inline constexpr const char* kEventSchema = "mg.factory.event/1";
inline constexpr const char* kCheckSchema = "mg.factory.check/1";
inline constexpr const char* kEventsFile = "events.jsonl";
// A likeness exemption (override of factory.likeness.riff) applies only up to this riff likeness (owner decision 200).
inline constexpr double kOverrideRiffCap = 0.90;

// The tool author of events the product writes itself ("tool:midigenesis@<version>").
std::string toolAuthor();
// person:NAME | tool:NAME@VERSION | agent:SESSION
bool validAuthor(const std::string& author);

struct PostOptions {
    std::string reply;    // the reply file
    std::string songDir;  // the song folder (created when missing)
    std::string number;   // empty: the song folder's name
    chart::Dialect dialect = chart::Dialect::Funk;
    std::string kind = "first";        // first | join | repair | hand | rebuild
    std::optional<int> parentAttempt;  // later kinds; default: the newest attempt
    std::string author;                // empty: toolAuthor()
    std::string reason;
    std::string ownerOrder;            // repair and hand attempts (Music F-6)
    std::string credit = "MG Chart";   // the MIDI's credit text, as midi-export
    std::string rules = "judge-strict";  // MG-3670: judge-400 | judge-strict
    std::vector<std::string> catalogues;  // fingerprint files or folders
    std::string parentChart, binding, coverage;  // accept and coverage (a song made from a parent)
    std::vector<std::pair<std::string, std::string>> pins;  // NAME, FILE: extra inputs pinned by sha256
};
struct PostResult {
    int attempt = 0;
    bool ready = false;
    Json record;  // mg.factory.post/1
};
// Errors: factory.usage, factory.io, factory.holdout_path, factory.attempt_exists, factory.busy,
// factory.record_mismatch / factory.event_chain_broken (the song folder was already inconsistent).
Result<PostResult> postReply(const PostOptions& options);

struct EventOptions {
    std::string songDir;
    std::string kind;  // join | repair | hand | rebuild | override | render | deliver
    int attempt = 0;
    std::string author, reason;
    std::string rule;                    // override: the code it waives
    std::string ownerOrder;              // repair: required
    std::string fromVersion, toVersion;  // rebuild: required
    std::vector<std::string> files;      // paths relative to the song folder
    Json extra;                          // optional object merged into the event (MG-3658 delivery fields)
};
// Appends one event. before = the file's last recorded hash ("" when new), after = its sha256 on disk ("" when gone).
// The song folder must check clean apart from the named files. Errors as postReply.
Result<Json> appendEvent(const EventOptions& options);

Result<std::vector<Json>> readEvents(const std::string& songDir);  // factory.event_chain_broken, factory.io

// The song's state from its events: {state ready|held|delivered|empty, attempt, reasons, overrides}.
Result<Json> songState(const std::string& songDir);

// mg.factory.check/1: {schema, ok, state, attempt, reasons, overrides, problems [{code, path, recorded, actual}]}.
// ok false with code factory.record_mismatch or factory.event_chain_broken in problems. `ignore` lists paths whose
// change is about to be recorded.
Result<Json> checkSong(const std::string& songDir, const std::vector<std::string>& ignore = {});

// ---------------- MG-3658 delivery ----------------
inline constexpr const char* kDeliverySchema = "mg.factory.delivery/1";
// The harness file-name rule: < > : " / \ | ? * and control characters become spaces, whitespace collapsed, spaces and
// dots stripped from both ends, cut at `limit` characters and stripped again.
std::string cleanName(const std::string& text, std::size_t limit);

struct DeliverOptions {
    std::string songDir, album;
    std::string idea;     // empty: the dialect name
    std::string author;   // empty: toolAuthor()
    std::string index;    // catalogue index.csv to append to (optional)
    std::string indexRoot;  // empty: the index's folder
    std::string label, workflow, model, arm;
    std::string prints;   // print store (optional)
    std::string prompt;   // the prompt file; its sha256 must equal the post's "pin:prompt" (copied as prompt.txt)
};
struct DeliverResult {
    std::string state;   // delivered | unchanged
    std::string folder;  // the album folder
    Json record;         // mg.factory.delivery/1 (the existing one when unchanged)
};
// Errors: factory.deliver.held, factory.record_mismatch, factory.event_chain_broken, factory.folder_foreign,
// factory.prints.duplicate, factory.index.bad, factory.io, factory.holdout_path, factory.usage, factory.busy.
Result<DeliverResult> deliverSong(const DeliverOptions& options);

// ---------------- MG-3663 listening notes ----------------
// Words a note never uses: metrics are guards and read-back, never a quality claim (whole words, case-insensitive).
inline constexpr const char* kBannedNoteWords[] = {"good", "great", "catchy", "beautiful", "sounds", "strong", "best", "quality", "excellent"};
// The notes of the latest attempt, from post.json, its chart (rebuilt in memory) and the events; byte-stable. A held song
// starts with "HELD BACK:". `midiName` names the delivered MIDI in the file lines (empty: "the .mid").
// Errors: factory.notes.unbuilt, factory.io, factory.event_chain_broken.
Result<std::string> notesText(const std::string& songDir, const std::string& midiName = {});
// The banned words found in generated text (empty when clean); titles and section names are skipped by the caller.
std::vector<std::string> bannedWordsIn(const std::string& text);
// Writes a new file once; never replaces one (factory.attempt_exists when the name is taken, factory.io).
Status writeNewFile(const std::string& path, const std::string& bytes);

// ---------------- MG-3664 listen-first picks ----------------
inline constexpr const char* kPicksSchema = "mg.factory.picks/1";
inline constexpr const char* kPicksFolder = "0 Play first";
struct PickOptions {
    std::string album;
    int count = 20;
    bool m3u = false;
    bool milestones = false;  // run only at 20, 40, 80, 120, 160, 200 delivered songs, above the last pick
};
struct PickResult {
    bool due = true;  // false: --milestones and not due (nothing written)
    Json record;      // mg.factory.picks/1
};
// Errors: factory.pick.empty, factory.io, factory.holdout_path, factory.usage.
Result<PickResult> pickFirst(const PickOptions& options);

// ---------------- MG-3652 binding record ----------------
inline constexpr const char* kBindingSchema = "mg.binding/1";
struct BindingCheckOptions {
    std::string chartSha256, midiSha256;   // the bytes in hand (required)
    std::string rulesStamp;                // compared when not empty
    std::string constantsSha256;           // compared when not empty
    std::string coverageSha256;            // compared when not empty (a receipt in hand)
    bool requireCoverage = false;
    std::string verdictSha256;             // compared when not empty
};
struct BindingCheck {
    bool bound = false;
    std::string code;     // empty when bound
    std::string message;
    std::string label;    // credit label of a bound record
    std::string outcome;  // verdict outcome
};
// Checks run in order: schema, label, chart, midi, verdict, strict, stamp, constants, coverage. Codes: binding.schema,
// binding.label_invalid, binding.chart_mismatch, binding.midi_mismatch, binding.verdict_mismatch, binding.not_strict,
// binding.stamp_mismatch, binding.constants_changed, binding.receipt_missing, binding.receipt_mismatch.
BindingCheck checkBinding(const Json& binding, const BindingCheckOptions& options);

// sha256 of a file as hex, or "" when the file does not exist. factory.io on a read failure.
Result<std::string> fileSha256(const std::string& path);

}  // namespace mg::orch::factory
