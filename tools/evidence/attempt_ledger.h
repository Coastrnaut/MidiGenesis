// MG-2092: the append-only attempt ledger of a stage run folder (`<run dir>/attempts-ledger.jsonl`, schema
// mg.evidence.attempt/1). Used by `mg_evidence attempt-ledger append|list` and by `lane-switch announce`.
#pragma once

#include "files.h"

#include <string>
#include <vector>

namespace mgevidence::ledger {

inline constexpr const char* kLedgerName = "attempts-ledger.jsonl";
inline constexpr const char* kEventSchema = "mg.evidence.attempt/1";

struct Event {
    std::string stage, cell;
    long long attempt = 0;
    std::string status, backend = "none", note, utc;
};

struct Ledger {
    std::string bytes;          // the file as read ("" when absent)
    std::vector<Event> events;  // in file order
};

// Reads and checks the ledger of `runDir`; throws EvidenceError 7 `evidence.attempt_ledger.damaged` when a line is not
// an event object or the file does not end with a line break, 3 when it cannot be read.
Ledger read(const fs::path& runDir);
// Throws 2 `evidence.usage.argument` for a field outside its bounds.
void validate(const Event& e);
// Throws 7 `evidence.attempt_ledger.duplicate` (same cell, attempt and status) or `.order` (attempt below the cell's
// highest written attempt).
void checkAppend(const std::vector<Event>& events, const Event& e);
std::string line(const Event& e);  // compact JSON, keys in schema order, LF
// Writes the old bytes followed by the new lines (atomic replace); throws 3 when the file cannot be written.
void append(const fs::path& runDir, const Ledger& old, const std::string& newLines);

}  // namespace mgevidence::ledger
