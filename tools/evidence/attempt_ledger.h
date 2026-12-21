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
    // MG-1325: the no-network claim, written by the tool, never chosen by the operator: "observed_none" (an egress
    // capture with every counter 0; captureSha256 is its SHA-256) or "declared_none" (no capture). Empty: no claim, and
    // the line keeps the format it had before.
    std::string network, captureSha256;
};

// MG-3800: version 2 names the attempt the capture observed; version 1 named none and is refused.
inline constexpr const char* kCaptureSchema = "mg.evidence.egress_capture/2";
struct CaptureNames {
    std::string run, stage, cell;  // `run` is the name of the run folder, without its path
    long long attempt = 0;
};
// MG-3800: throws 7 `evidence.attempt_ledger.capture_used` when the capture of `e` is on a line of another attempt (another
// stage, cell or attempt number), and `.capture_mismatch` when its names differ from `e` or from the folder `runDir`.
void checkCapture(const std::vector<Event>& events, const Event& e, const CaptureNames& names, const fs::path& runDir);
// MG-1325: cells with a spend_refusal event at two different attempts (a provider halt twice), in ledger order.
std::vector<std::string> doubleHalts(const std::vector<Event>& events);

struct Ledger {
    std::string bytes;          // the file as read ("" when absent)
    std::vector<Event> events;  // in file order
};

// Reads and checks the ledger of `runDir`; throws EvidenceError 7 `evidence.attempt_ledger.damaged` when a line is not
// an event object or the file does not end with a line break, 3 when it cannot be read.
Ledger read(const fs::path& runDir);
// Throws 2 `evidence.usage.argument` for a field outside its bounds.
void validate(const Event& e);
// Throws 7 `evidence.attempt_ledger.duplicate` (same cell, attempt and status), `.order` (attempt below the cell's
// highest written attempt) or `.double_halt` (MG-1325: an attempt above the second halted one of a cell).
void checkAppend(const std::vector<Event>& events, const Event& e);
std::string line(const Event& e);  // compact JSON, keys in schema order, LF
// Writes the old bytes followed by the new lines (atomic replace); throws 3 when the file cannot be written.
void append(const fs::path& runDir, const Ledger& old, const std::string& newLines);

}  // namespace mgevidence::ledger
