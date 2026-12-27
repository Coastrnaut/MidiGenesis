// MG-1336: `mg_evidence spend-reconcile` (specs/1336-mg-1336-privacy-provider-spend-ledger-operator-interact/contracts/
// spend-reconcile.md). Offline and read-only except --out: joins a lane spend ledger (mg.budget_journal/1, read through
// mg::ai::journalRequestDetails, no lock, no quarantine write), the MG-1153 usage file, a dated tariff
// (mg.spend_tariff/1), the registered accounting policy, the operator's provider-total file and an independent lane
// manifest, and writes one canonical report (mg.spend_reconcile/1). Never reserves, sends, resends, retries or switches
// a provider or key, and opens no connection.
#pragma once

#include "cli.h"

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/spend_tariff.h"
#include "midigenesis/core/json.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace mgevidence {

// mg.spend_accounting_policy/1: cached "billed_rates" | "uncached"; batch "discounted" | "undiscounted"; unanswered
// requests are always held at their worst case ("worst_case_held").
struct SpendPolicy {
    std::string name;
    std::string cached;
    std::string batch;
};

// mg.spend_provider_total/1: per lane, the total a person read on the provider's own page (unit_micros 1 or 10000).
struct ProviderTotals {
    std::string readUtc;
    std::int64_t unitMicros = 1;
    std::map<std::string, std::int64_t> lanes;
};

// mg.spend_lane_manifest/1: per lane, the request ids the lane driver recorded from its own attempts. "dispatched" means
// sent and not refused; "refused" refused by the provider before billing; "replayed" served from recorded answers.
struct LaneManifest {
    std::set<std::string> dispatched, refused, replayed;
};

// One row of the usage file (MG-1153 columns); `reported` is false when every usage field is '-'.
struct SpendUsageRow {
    std::string id, lane;
    bool reported = false;
    mg::ai::SpendUsage usage;
};

struct SpendInputs {
    mg::ai::JournalDetails journal;
    std::map<std::string, SpendUsageRow> usage;  // by request_id
    mg::ai::SpendTariff tariff;
    SpendPolicy policy;
    std::string policySha256;
    ProviderTotals provider;
    std::map<std::string, LaneManifest> manifest;     // by lane
    std::map<std::string, std::string> inputSha256;   // journal, usage, tariff, policy, provider_total, manifest
};

struct SpendFinding {
    std::string code, lane, request;  // request empty for a lane or run finding; lane empty for a run finding
};

struct SpendReport {
    mg::Json report;  // mg.spend_reconcile/1
    bool reconciled = false;
    std::vector<SpendFinding> findings;  // sorted by lane, request, code
};

// Strict parsers; each throws EvidenceError(kExitRefused, "spend_reconcile.<file>_invalid", ...) naming the field.
SpendPolicy parseSpendPolicy(std::string_view text);
ProviderTotals parseProviderTotals(std::string_view text);
std::map<std::string, LaneManifest> parseLaneManifest(std::string_view text);
// The token-bound usage-row rules (MG-1153 steps 6-7): the 14 columns in order, one unique request id per row, all
// usage fields '-' (not reported) or none; spend_reconcile.usage_invalid naming row and column.
std::map<std::string, SpendUsageRow> parseSpendUsage(std::string_view text);

// Pure: no file, no clock, no environment. Throws EvidenceError(kExitRefused, "spend_reconcile.overflow", ...) naming
// the request on arithmetic overflow, and spend_reconcile.usage_invalid when a usage row's lane differs from the
// ledger's pot of the same request.
SpendReport reconcileSpend(const SpendInputs& in);

Command spendReconcileCommand();

}  // namespace mgevidence
