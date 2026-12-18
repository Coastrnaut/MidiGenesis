#pragma once
// MG-3707: the damaging-edit gate of a range profile (research-lakh.md section 9) and its record mg.range_gate/1.
// Qt-free and offline. It reads MG-3706's variant lists and MG-3703's scored tables of each check set and computes only
// profile composites (it never re-analyses MIDI). Amendment 11: the record's `verdict` is the section 9 result; the
// listening agreement is a separate field ("not run", "pass", "fail"). Amendment 14: one record per lock in the gate
// resource analysis.gate.range-<genre> ({"records": [...]}, lock order), each naming the profile sha256 and its date.
// Amendment 15: the candidate range-<genre>-c16 is gated in the same run with the same sets, as a second record.

#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/range_profile.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

// The composite of one scored file under a range profile (FR-002): the mean of the term fits, a term whose value is
// unknown or missing at 0; a file the table does not hold scores 0 on every term. nullopt only when `sha` is empty.
double rangeCompositeOfFile(const WeightProfile& profile, const MetricsTable& table, const std::string& sha);
// True when every term of the file is known and on the good side of its bound (C10 "inside every bound").
bool rangeInsideEveryBound(const WeightProfile& profile, const MetricsTable& table, const std::string& sha);

struct GateSet {
    std::string name;  // funk200 | industrial96 | lakh0 (any name in the core; the CLI requires the three)
    MetricsTable scored;
    std::vector<VariantListRow> variants;
    std::string scoredSha256, variantsSha256;
};

struct GateInput {
    WeightProfile profile;  // a range profile (sides, bounds, widths, sha256)
    std::string profileResource;  // the embedded resource id the record locks (empty: analysis.profile.<name>)
    std::vector<GateSet> sets;
    std::string agreement = "not run";  // amendment 11: "not run", "pass" or "fail"
    Json agreementDetail;               // the agreement report when run (aggregates only), else null
    Json coverage;                      // the coverage block (FR-012) when run, else null
    std::string dateUtc;                // the lock date written when the verdict passes (required, never the clock)
};

// The section 9 operators: per set and seed, the C0 noise floor (largest |composite(C0) - composite(source)| and
// |composite(C0, seed) - composite(C0, first seed)|, at least 1e-6), then per operator over eligible variants whose
// original (the C0 variant) is in the table:
//  - destructive C1, C2, C5, C7, C8: raised = composite rises above the floor; fail when raised / eligible > 0.05;
//  - velocity C3, C4, C9: fail when any |difference| exceeds the floor;
//  - jitter C6: fail when fewer than 95% stay within the floor;
//  - typicality C10: only originals inside every bound are judged; fail when any rises; the others are counted.
// Returns the mg.range_gate/1 record (sorted keys, LF, 6-decimal shares). Refusals: range.table when a set has no
// eligible variant, studio.usage.range when the date or a set is missing, range.not_range for a non-range profile.
Result<std::string> rangeGateRecord(const GateInput& in);

// Appends a record to a gate resource text (empty: a new {"schema": "mg.range_gate/1", "records": [...]}); a single
// record document is converted to the list form first. Refuses range.pins when the same profile sha256 already has a
// passing record (a re-run for a new agreement result replaces it through `replace`).
Result<std::string> rangeGateAppend(const std::string& resourceText, const std::string& recordText, bool replace = false);

}  // namespace mg::analysis
