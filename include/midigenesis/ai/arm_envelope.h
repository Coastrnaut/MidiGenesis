#pragma once
// MG-3679: the common arm evidence envelope (mg.arm.envelope/1), one per arm folder, written by the factory runner
// (MG-3656) and the experiment arm driver (MG-3651, through `midigenesis envelope write`). It holds research's nine label
// fields, the treatment type, the intended cells and one outcome per cell, parent and output hashes, scope, parameters,
// the builds that made and scored the items, controls, coverage, the verdict and its reasons, and its own sha256 so a hand
// edit is caught. Facts and hashes only: no prompt or reply text, credentials, absolute paths or user names. Writing an
// envelope changes no score, record or send. Qt-free and network-free. Contract:
// specs/3679-mg-3679-arm-evidence-envelope/contracts/envelope.md.
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::envelope {

inline constexpr const char* kSchema = "mg.arm.envelope/1";
inline constexpr const char* kFileName = "envelope.json";
inline constexpr int kDeterministicControls = 3;  // R9-11: 3 unchanged and 3 same-seed per fixture and build

// The nine label fields (R9-10, research's label), in this order.
const std::vector<std::string>& labelFields();

struct Problem {
    std::string code;    // envelope.* | study.* | controls.*
    std::string detail;
};

// Fills a draft: schema, state (complete | open), study_eligible, verdict.reasons from the controls (merged with the
// draft's own reasons), written_at and envelope_sha256. A draft holding schema, state, study_eligible, written_at or
// envelope_sha256 is refused (envelope.override); the completed envelope must pass checkEnvelope.
Result<Json> completeDraft(const Json& draft, std::int64_t now);

// sha256 of the canonical JSON of the envelope without envelope_sha256.
std::string envelopeHash(const Json& envelope);

// envelope.schema, envelope.override, envelope.edited, envelope.reconcile; empty when the envelope is valid.
std::vector<Problem> checkEnvelope(const Json& envelope);
// The flags of a valid envelope: controls.disagreement, controls.incomplete (as listed in verdict.reasons).
std::vector<std::string> flags(const Json& envelope);
// The study check: checkEnvelope plus study.purpose, study.unpinned, study.label, study.controls.
std::vector<Problem> checkStudy(const Json& envelope);

// The controls' reasons (R9-11): controls.disagreement when repeats of one (kind, fixture, build) differ;
// controls.incomplete when a deterministic treatment (morph, conformance) has fewer than 3 unchanged and 3 same_seed
// controls for any (fixture, build) of its cells. gen needs none.
std::vector<std::string> controlReasons(const Json& envelope);

// Envelopes pool only with one treatment and one label: envelope.treatment_mixed, envelope.label_mixed (and each one's
// own check problems). Returns the pooled summary {treatment, label, envelopes [sha256], cells, delivered}.
Result<Json> pool(const std::vector<Json>& envelopes);

// Atomic write of dir/envelope.json (the envelope must pass checkEnvelope). Errors: the check's first code, io.*.
Status writeEnvelope(const std::filesystem::path& dir, const Json& envelope);
Result<Json> readEnvelope(const std::filesystem::path& file);

// A build entry {id, program_sha256}: id = engine version + "@" + source commit of this program.
Json thisBuild(const std::string& programSha256);
// The sha256 of a program file, or "unknown" when it cannot be read.
std::string programSha256(const std::filesystem::path& program);

}  // namespace mg::envelope
