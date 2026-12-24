// MG-1334 (contract: specs/1334-mg-1334-privacy-provider-spend-ledger-operator-create/contracts/spend-stream.md): one
// spend stream per concurrent paid lane. A stream is the folder <streams>/<lane>/ holding its stream record
// (stream.json, mg.evidence.spend_stream/1: lane, key label, ledger file name, run lock name), its cap file (cap.json,
// mg.evidence.stream_cap/1: the approved cap and the approval words, written once) and its own ledger (ledger.jsonl,
// mg.budget_journal/1, created empty with a cap equal to the cap file). A key label is fenced to one stream of a
// streams folder; each stream has its own machine-wide run lock (mg::platform::NamedProcessLock). Key labels only: no
// key, credential or account e-mail is ever read, stored or logged. Nothing here sends to a provider or authorizes spend.
#pragma once

#include "files.h"

#include "midigenesis/core/platform.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace mgevidence {

inline constexpr const char* kSpendStreamSchema = "mg.evidence.spend_stream/1";
inline constexpr const char* kStreamCapSchema = "mg.evidence.stream_cap/1";
inline constexpr const char* kStreamLedgerFile = "ledger.jsonl";

struct StreamRecord {
    std::string lane, key, ledger, runLock, createdUtc;
};
struct StreamCap {
    std::int64_t capMicros = 0;
    double capUsd = 0;
    std::string approval, createdUtc;
};

// 1..32 characters of a-z, 0-9 and '-' (safe as a folder and a lock name).
bool validLaneName(const std::string& lane);
// MidiGenesisSpendStream-<lane>
std::string streamLockName(const std::string& lane);
// The stream record and the cap file of `streamDir`, checked field by field (data-model.md); nullopt with *error set on
// any other shape. Never repaired.
std::optional<StreamRecord> readStream(const fs::path& streamDir, std::string* error);
std::optional<StreamCap> readStreamCap(const fs::path& streamDir, std::string* error);

// The run lock of `run` and `run-all` (FR-007, FR-011). A profile that names a stream ("stream": "<lane>") gets that
// stream's lock, taken without waiting: refused evidence.refused.stream_busy when another run holds it,
// evidence.refused.stream_lock_unavailable when the system cannot create it. With `heldByParent` (run --stream-held yes,
// started by run-all) the lock must instead be held by another process: refused evidence.refused.stream_lock_not_held
// when it is free; nothing is taken then (nullptr). Returns nullptr when the profile names no stream (the old route), is
// missing or unreadable, or lies in a sealed folder (it is then not read; the preflight refuses it). Throws EvidenceError.
std::unique_ptr<mg::platform::NamedProcessLock> takeStreamLock(const std::optional<fs::path>& profile, bool heldByParent);

}  // namespace mgevidence
