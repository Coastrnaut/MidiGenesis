// MG-1044 (Round 8 F46 KIT-03): the kit attempt record as read from a run folder's attempts.jsonl (written by MG-1043
// `kit run`): one line per status change, the last line of an attempt is its terminal state. Lineage fields (`unit`,
// `retry_of`, `replicate`), the closed status set, the typed `refusal_code`, the evidence redaction and the run folder's
// index.csv. Internal names are kitrec-prefixed in spirit: everything lives in mgevidence::kit::rec.
#pragma once

#include "../kit.h"
#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace mgevidence::kit::rec {

// The closed terminal status set (FR-002): the funding-note seven, then the kit-run values and `incomplete`.
const std::set<std::string>& terminalStatuses();
// Journal states that precede the terminal line (not terminal statuses).
bool isJournalState(const std::string& s);  // planned, started

struct Line {
    long long number = 0;  // 1-based line number in attempts.jsonl
    mg::Json doc;
};

struct Attempt {
    std::string id;
    std::vector<Line> lines;  // in file order
    mg::Json merged;          // every field of every line, later lines override earlier ones
    std::string status;       // the last line's status; "incomplete" when the last line is a journal state
    bool terminal = false;    // the last line has a terminal status
    std::string unit, retryOf;
    long long firstLine = 0;
};

struct Ledger {
    fs::path dir;
    std::vector<Attempt> attempts;  // first-appearance order
    std::map<std::string, std::size_t> byId;
    mg::Json invalidLines = mg::Json::array();  // {line, attempt_id|null, reason}
    const Attempt* find(const std::string& id) const;
};

// Reads DIR/attempts.jsonl (a missing file is an empty ledger). An invalid or truncated line is reported by line number
// and its attempt (when the id can be read from the text) is treated `incomplete`; the file is never rewritten. A
// status outside the closed set and the journal states is refused: exit 5 evidence.kit.status_unknown.
Ledger readLedger(const fs::path& dir);

// The unit of an attempt: its `unit` field, or its attempt id when the line carries none (an MG-1043 attempt is its own
// unit). `retry_of` is "" for a first attempt.
std::string unitOf(const mg::Json& merged, const std::string& id);

// Evidence redaction (research R4): words that secretLike() flags, user home paths (C:\Users\<name>, /home/<name>,
// /Users/<name>) and the machine host name become `<redacted>`; the text is cut to 300 characters.
std::string redact(const std::string& text);

// index.csv: header `path,bytes,sha256`, one row per accepted artifact, path relative to the run folder.
struct IndexRow {
    std::string path;
    std::int64_t bytes = 0;
    std::string sha256;
    long long line = 0;
};
std::vector<IndexRow> readIndex(const fs::path& file);  // missing file: empty
// A path that is absolute, has a drive letter or root, a backslash, or a `..` segment escapes the root.
bool escapesRoot(const std::string& rel);
// MG-1506: where a file or folder really lies, links followed. Nothing is opened for reading. Refused with exit 7 when the
// place has a sealed name in it or, with `root`, when it lies outside that real place (path_escape). `what` names the entry
// in the message; the real place is never named.
fs::path realPlace(const fs::path& file, const std::string& what, const std::optional<fs::path>& root = std::nullopt);
inline constexpr const char* kIndexHeader = "path,bytes,sha256";

// The sorted listing of a folder (`relpath\tbytes\tsha256\n` per file) and its sha256.
std::string listingSha256(const fs::path& dir);

[[noreturn]] void refuse7(const std::string& code, const std::string& message);
[[noreturn]] void fail5(const std::string& code, const std::string& message);
std::string need(const Args& a, const std::string& name);

std::vector<Command> recordCommands();  // lineage, verify, sanitize, recover, curate, replay, fidelity

}  // namespace mgevidence::kit::rec
