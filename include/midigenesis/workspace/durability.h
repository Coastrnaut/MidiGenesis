#pragma once
// Durability policy and save status (MG-337). Contract: specs/337-mg-337-durability-policy/contracts/durability.md;
// decision: docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Durability and backup").
// - assessDurability classifies the effective (read-back) engine settings of a workspace connection: durable = WAL
//   journal + synchronous FULL or EXTRA + foreign keys on; fallback = rollback journal (DELETE) + synchronous FULL or
//   EXTRA + foreign keys on, only when the caller explicitly chose the fallback; read_only = any mode on a read-only
//   open (it never writes); refused = anything else (ws.store.durability for the journal mode, ws.store.pragma for
//   synchronous or foreign keys). There is no silent fallback.
// - Each writable open ensures the latest "durability.verified" event records its report (appending one when the
//   modes differ or none exists; payload without the database path).
// - SaveTracker is the save-status model: "saved" is reachable only from a successful commit result; a failure is
//   sticky until a later commit succeeds, and while failed critical persistence is unavailable (billable provider
//   work must pause). Thread-safe.
// No hardware or power-cut durability is claimed: a verified mode is a process-level guarantee only.
// Part of mg_core: no Qt, no network, no filesystem.
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

inline constexpr std::string_view kDurabilityEventKind = "durability.verified";
inline constexpr std::string_view kNetworkLocationWarning = "network_location";
inline constexpr std::string_view kSyncFolderWarning = "sync_folder";  // MG-1309: in a synced cloud folder; listed after network_location

enum class DurabilityClass { Durable, Fallback, ReadOnly, Refused };
std::string_view durabilityClassName(DurabilityClass c);  // durable | fallback | read_only | refused

struct EffectiveModes {
    std::string sqliteVersion;
    std::string journalMode;  // lowercase, as reported by the engine
    int synchronous = 0;      // 0 OFF, 1 NORMAL, 2 FULL, 3 EXTRA
    bool foreignKeys = false;
    bool readOnly = false;
};

struct DurabilityRequest {
    bool readOnly = false;
    bool allowRollbackFallback = false;  // explicit opt-in; default off
    bool networkPath = false;
    bool syncFolder = false;  // MG-1309: mg::locationRisk of the full path names a synced folder
};

struct DurabilityReport {
    EffectiveModes modes;
    DurabilityClass cls = DurabilityClass::Refused;
    std::vector<std::string> warnings;  // e.g. network_location
    std::optional<Error> refusal;       // set iff cls == Refused
};

DurabilityReport assessDurability(const EffectiveModes& modes, const DurabilityRequest& request);
// True for UNC paths: "\\server\share", "//server/share", "\\?\UNC\server\share". Pure text check; never probes a host.
bool isNetworkPath(std::string_view utf8Path);
// Canonical JSON (sorted keys): actor, class, engine, foreign_keys, journal_mode, synchronous, warnings. No path.
std::string durabilityEventPayload(const DurabilityReport& report);

enum class SaveState { Clean, Pending, Saving, Saved, Failed };
std::string_view saveStateName(SaveState s);  // clean | pending | saving | saved | failed

struct SaveView {
    SaveState state = SaveState::Clean;
    bool saving = false;                 // a save is in progress (also while a sticky failure is shown)
    std::optional<RevisionToken> token;  // last committed version
    std::optional<Error> error;          // sticky failure
    std::uint64_t failures = 0;
    std::uint64_t commits = 0;
    // MG-2447: true when the last Saved state came from a read-back that proved a version whose acknowledgement was
    // lost (resolveLostSave, save_resolution.h); cleared by the next committed(). In memory only.
    bool confirmedByReadBack = false;
    // MG-1835: the caller's clock time (ms) of the last confirmed save and its delay from the oldest edit it stored. Set only
    // by confirmedAt(); kept through later pending, saving, failed and committed() until the next confirmedAt(). Empty when
    // no clock is set. In memory only; never stored and never in the badge text.
    std::optional<std::int64_t> confirmedAtMs, confirmDelayMs;
};

class SaveTracker {
public:
    void markPending();
    void beginSave();
    // The only transition to Saved. `token` is the new head when the mutation created a revision.
    void committed(std::optional<RevisionToken> token = std::nullopt);
    void failed(const Error& error);  // sticky until the next committed()
    // MG-342: the pending change was dropped without a store (no change, or refused by the workspace): back to saved
    // (when a commit was recorded) or clean. No commit is counted; a sticky failure stays failed.
    void discardPending();
    // MG-343: a later successful write of another kind (a checkpoint) cleared the failure it had reported itself: back to
    // pending (when a change is still unsaved), saved or clean. Never reaches saved while a change is pending.
    void clearFailure();
    // MG-2447: a read-back proved that the save which failed actually stored `token` (its acknowledgement was lost).
    // Only from Failed: Saved with `token`, error cleared, commits + 1, failures unchanged, confirmedByReadBack set.
    // In any other state it does nothing.
    void confirmedFromReadBack(RevisionToken token);
    // MG-1835: records when the save that just reached Saved was confirmed (delay = max(0, atMs - oldestEditMs)). Only in
    // state Saved; in any other state it does nothing.
    void confirmedAt(std::int64_t atMs, std::int64_t oldestEditMs);
    template <class T>
    void finish(const Result<T>& result) {
        if (!result.ok()) return failed(result.error());
        if constexpr (requires { result.value().token; }) committed(result.value().token);
        else committed();
    }
    SaveView view() const;
    bool criticalPersistenceAvailable() const;

private:
    mutable std::mutex mutex_;
    SaveView view_;
    bool pending_ = false;  // MG-343: markPending() seen since the last committed()/discardPending()
};

}  // namespace mg::ws
