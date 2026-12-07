// Recorded studio inputs of a run folder (MG-909, row O10) as the entry analyses read them (Round 7 M1, MG-930
// T003): the listing recorded/index.jsonl, a recorded file's bytes only when the listing names it under the run id
// with a matching sha256 (refusal order recorded.no_manifest, recorded.unlisted, recorded.other_run, recorded.missing,
// recorded.hash_mismatch, as run_experiment.read_recorded), and the call-log difference of run_experiment.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::entries {

inline constexpr const char* kRecordedIndex = "recorded/index.jsonl";

struct RecordedRead {
    std::optional<std::string> bytes;  // the file's bytes when listed and intact
    std::string reason;                // the refusal reason otherwise
    std::string path;                  // the listed path (or the asked call as recorded/call-NNNN.json)
};

class RecordedInputs {
public:
    RecordedInputs(fs::path runDir, std::string runId);

    bool hasListing() const { return listing_.has_value(); }
    const std::vector<mg::Json>& lines() const;          // empty without a listing
    // The last listing line of a call number (the last attempt seq), or null.
    const mg::Json* lineOfCall(std::int64_t call) const;
    RecordedRead readPath(const std::string& path) const;
    RecordedRead readCall(std::int64_t call) const;
    // The envelope of a call: the parsed stdout (nullopt for empty or malformed stdout) or the refusal; the listed exit
    // ("timeout" as a string) in `exit`.
    struct Envelope {
        std::optional<mg::Json> envelope;
        mg::Json exit;          // integer, "timeout", or null when refused
        std::string refused;    // the MG-909 reason when the read was refused
        std::string path;
    };
    Envelope envelopeOfCall(std::int64_t call) const;

private:
    fs::path runDir_;
    std::string runId_;
    std::optional<std::vector<mg::Json>> listing_;
};

// run_experiment.call_log_difference: null when `expected` calls ({program, config, argv}) match the listing in
// order, else {position, kind: extra|missing|reordered|changed, expected, actual}.
mg::Json callLogDifference(const std::vector<mg::Json>& expected, const std::vector<mg::Json>& listing);

// The technical-failure attempt record of a refused recorded read.
mg::Json technicalFailure(const std::string& path, const std::string& reason);

}  // namespace mgevidence::entries
