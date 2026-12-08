// MG-973 (Round 7 HB): the planted claim-table root, the C++ counterpart of tests/r6/paper/claims/claims_common.py: a
// synthetic experiments file, inventory, an LF byte copy of the repository's claim-table rules, frozen.json with the
// rules sha256 computed here (sha256 of the LF text, as freeze.rules_sha256), result and manifest files whose entry
// hashes are the sha256 of each entry's text (hb::entryTexts, the freeze.entry_texts rule), a runner for
// `mg_evidence claims ...` and an independent reference Holm. RULE and INVENTORY are copied verbatim.
#pragma once

#include "hb_evidence.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace hb::claims {

extern const char* const kRule;     // holm_p < 0.05 and hl_shift(a - b) > 0
extern const char* const kRules;    // docs/lab/engineering/rounds/round6/claim-table-rules.md
extern const char* const kResults;  // docs/lab/engineering/rounds/round6/results
// claims C01 (R1-R4) and C02 (R1-R2), column (e) the gap type
const std::vector<std::pair<std::string, std::vector<std::string>>>& inventory();
std::vector<std::string> inventoryTypes();  // C01's then C02's types, in order

struct Spec {
    int n;
    std::string weight;
    std::string family;  // "none" for none
    std::vector<std::string> moves;
    std::string rule;  // "" for no support predicate
};
struct Result {
    std::string outcome;
    std::string p;       // number spelling, "" for null
    std::string reason;  // extra "reason", "" for none
};

// Plants the root; returns "" or what failed. rulesText replaces the repository rules (LF) when given.
std::string plant(const fs::path& root, const fs::path& source, const std::vector<Spec>& specs,
                  const std::map<int, Result>& results, const std::optional<std::string>& rulesText = std::nullopt);
std::string rulesSha256(const fs::path& root);  // sha256 of the LF text of the rules file, "" when absent
void freezeRules(const fs::path& root);
std::map<std::string, std::string> resultHashes(const fs::path& root);
// C01-R1 newly backed, C01-R2 contrary beside a holding support, C01-R3 all null, C01-R4 support failing after Holm,
// C02-R1 not_run only, plus an entry whose moves name C09-R9 (not in the inventory).
std::string rulesScenario(const fs::path& root, const fs::path& source);
// `mg_evidence claims <args>` (timeout 120 s).
EvidenceRun run(const Bins& bins, const std::vector<std::string>& args);
struct Both {
    std::string error;  // "" when both commands exited 0 and both files parsed
    mgh::JsonValue ft;
    mgh::JsonValue t;
};
Both writeBoth(const Bins& bins, const fs::path& root, const fs::path& out);
// Reference Holm step-down (Holm 1979), written independently of the product: order by (p, index), running maximum
// of min(1, (m - rank) * p).
std::vector<double> refHolm(const std::vector<double>& ps);
fs::path fresh(const fs::path& tmp, const std::string& name);  // an empty folder tmp/name
double num(const mgh::JsonValue* v);  // number value (NaN when absent or not a number)
// Python `==` on parsed JSON: numbers by value (1 == 1.0), objects by key set, lists in order.
bool same(const mgh::JsonValue& a, const mgh::JsonValue& b);
bool same(const mgh::JsonValue* a, const std::string& json);  // a parsed and compared with the JSON literal

}  // namespace hb::claims
