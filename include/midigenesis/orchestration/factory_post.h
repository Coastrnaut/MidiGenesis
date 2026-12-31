#pragma once
// MG-3657 (owner decision 195): the song factory post-step. One model reply becomes a numbered attempt folder of a song
// folder: the product chart check (MG-3593), the MIDI from the MG-3571 expansion and writer (the bytes of `midigenesis
// midi-export --dialect`), the factory judge and likeness (analysis/factory_judge.h), and the accept/coverage binding read
// from MG-3652/MG-3647 outputs. The song folder is an MG-3659 record (record.json, events.jsonl; orchestration/
// factory_record.h): the post-step appends its step, join/repair/hand_edit/rebuild and held-state events through that API,
// and deliver appends the delivered state; MG-3659 checkRecord refuses a song whose files differ from the log. No model call,
// network or child process. Qt-free. Spec: specs/3657-mg-3657-factory-post/.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/factory_prompt.h"

namespace mg::orch::factory {

inline constexpr const char* kPostSchema = "mg.factory.post/1";
inline constexpr const char* kCheckSchema = "mg.factory.check/1";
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
    // MG-3678: the render setup's kit key map (mg.kit.keymap/1). The record carries sound {status pass|fail|pending,
    // keymap_sha256, silent, unknown, lanes}; a silent note holds the song (factory.sound_silent). Without a key map, or
    // with an unknown note, sound is pending (never pass); requireSound then holds it (factory.sound_pending).
    std::string keymap;
    bool requireSound = false;
    // MG-4847: name the rule that finds a track's lane in the key map (sound.lane_rules). Off in a re-proof of a record that has no
    // such mark, so that the mark itself is no difference.
    bool laneRulesMark = true;
    // MG-3688: take the key map from the pinned genre table for this dialect's genre (not with keymap). The record carries
    // selection {genre, table_version, dialect, weights, weights_version, judge_profile, keymap, keymap_sha256}; a genre
    // without a pinned key map (funk) is refused (factory.genre_no_keymap), never posted with another genre's map.
    bool genreKeymap = false;
    // MG-3680: set by a re-proof to the archived record's joined_reply (the runner's attempt record beside the reply is
    // not part of the archive); unset: read from the record beside the reply, as MG-3681 does.
    std::optional<bool> joinedReply;
    // MG-4204: the tempo and metre asked for, set by a re-proof from the archived record's remark (felt 0: the archive knew
    // of none). Unset: read from the request (the pin named "prompt", else request.txt beside the reply or, for a reply in
    // an attempt-N folder, one folder up). A compound song that starts at the felt number gets the remark
    // factory.tempo.felt in the record's optional list `remarks`; a remark never holds a song and changes no note.
    std::optional<mg::factory::AskedTempo> asked;
    // MG-4253: read drum rows as before that feature (chart::ReadOptions::wholeDrumRows): a row that stops inside a bar
    // holds the song. Set by a re-proof of a record made with that reading. A joined reply is always read so.
    bool wholeDrumRows = false;
    // MG-4187: check without its notes (chart::CheckOptions::marks), as the check rules /3 to /9 did. Set by a re-proof of a
    // record made under those rules, so the record is re-proved by its own rules.
    bool checkMarks = true;
    // MG-4221: check and read as before it (chart::CheckOptions::hits, chart::ReadOptions::hitsLine), as the check rules /3 to
    // /15 did. Set by a re-proof of a record made under those rules.
    bool checkHits = true;
    // MG-4577: write the places of the judge's findings and their mark (judge::kPlacesRules). Off in a re-proof of a record that
    // has no mark, so a song from before that feature shows no difference.
    bool judgePlaces = true;
    // MG-3689: an mg.edit.trace/1 file (MG-3649) for this chart; another schema is factory.post_trace. For a version 2
    // record the chart event carries trace {state none|pending|recorded, sha256}; version 1 events are unchanged.
    std::string trace;
};
struct PostResult {
    int attempt = 0;
    bool ready = false;
    Json record;  // mg.factory.post/1
    std::vector<std::string> warnings;  // MG-3912: seams inside a line or at a line end that no person has accepted
};
// MG-3680: the post-step computation in memory. From the reply bytes, the options' inputs (pins, catalogues, parent chart,
// binding, coverage receipt; read and hashed here) and the attempt numbers, it gives the mg.factory.post/1 record and the
// attempt's files as bytes (reply.txt, chart.mgchart, song.mid and fingerprint.json when built, post.json last). Nothing
// is written. postReply writes exactly these files; the re-proof (factory_reprove.h) compares the record with an archive.
struct ComputedAttempt {
    Json record;
    std::vector<std::pair<std::string, std::string>> files;  // name, bytes (in write order)
    std::string midiSha;                                      // empty when no MIDI was built
};
Result<ComputedAttempt> computeAttempt(const PostOptions& options, const std::string& replyBytes, int attempt,
                                       std::optional<int> parentAttempt, const std::string& number);

// Errors: factory.usage, factory.io, factory.holdout_path, factory.attempt_exists, factory.record_missing, and the MG-3659
// record codes (factory.record_mismatch, factory.record_unrecorded, factory.record_chain, ...) when the folder is inconsistent.
Result<PostResult> postReply(const PostOptions& options);

// The song's state: {state ready|held|delivered|empty, attempt, reasons, overrides}, from the newest attempt's post.json and
// the MG-3659 record's override and state events (data.attempt names the attempt they apply to).
Result<Json> songState(const std::string& songDir);

// mg.factory.check/1: {schema, ok, record_state, events, problems [{code, detail}], state, attempt, reasons, overrides};
// the problems are MG-3659 checkRecord's (factory.record_mismatch, factory.record_unrecorded, factory.record_chain, ...).
Result<Json> checkSong(const std::string& songDir);

// ---------------- MG-3658 delivery ----------------
inline constexpr const char* kDeliverySchema = "mg.factory.delivery/1";
// The harness file-name rule: < > : " / \ | ? * and control characters become spaces, whitespace collapsed, spaces and
// dots stripped from both ends, cut at `limit` characters and stripped again.
std::string cleanName(const std::string& text, std::size_t limit);

struct DeliverOptions {
    std::string songDir, album;
    std::string run;      // the arm's run folder: song, album, index and prints must lie inside it (owner decision 208)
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
    std::vector<std::string> putBack;  // MG-4777, unchanged only: "print", "index row", "delivered event" that were missing
};
// Errors: factory.deliver.held, factory.record_mismatch, factory.event_chain_broken, factory.folder_foreign,
// factory.prints.duplicate, factory.index.bad, factory.io, factory.holdout_path, factory.usage, factory.busy.
Result<DeliverResult> deliverSong(const DeliverOptions& options);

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
