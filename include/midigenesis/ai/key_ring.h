#pragma once
// Multi-key Claude key ring and announced key rollover (MG-871). Contract:
// specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/contracts/key-ring.md.
//
// Owner decision 2026-12-05: up to five Claude API keys of at most 200 USD each and an announced rollover to the next
// key. Owner decision 2026-12-07 (chore C32): the combined cap is 1000 USD over the key ring's own spent + reserved
// amounts only (the earlier 91.711733 USD opening balance stays recorded but is outside it), and every key-ring
// dispatch stops at 2026-12-12 23:59 EST (the keys expire on 2026-12-13). Pure C++20 in the composition core: no Qt, no network,
// no Windows calls. Key material never enters this module: keys are addressed by label only, and the secret store
// (src/qt, Windows Credential Manager) is reached through the KeyVault interface. The active key rolls over ONLY when
// it cannot cover a request's worst case within its own cap (before sending) or when a sent request meets a
// credit-exhausted refusal (FailureKind::SpendLimit). Rate limits, overload, timeouts, network and server failures
// never roll over. Nothing is ever resent automatically: one KeyRolloverProvider::send makes at most one inner call.
// Every rollover and every stop is announced (notice) and recorded once in the ledger and once in the journal sink.
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr std::size_t kMaxRingKeys = 5;
inline constexpr std::int64_t kDefaultKeyCapMicros = 200'000'000;  // 200 USD
inline constexpr std::int64_t kCombinedCapMicros = 1'000'000'000;  // 1000 USD, ring spent + reserved only (owner 2026-12-07)
// The 2026-12-05 combined cap. A saved ledger holding exactly this value was written under the old default and loads
// with kCombinedCapMicros (chore C32); any other saved value is kept as written.
inline constexpr std::int64_t kLegacyCombinedCapMicros = 491'711'733;
// Hard stop of every key-ring dispatch (owner 2026-12-07): 2026-12-12 23:59 EST = 2026-12-13 04:59 UTC. A request is
// refused before sending (keyring.hard_stop) when the session clock reads this instant or later.
inline constexpr const char* kKeyRingHardStopUtc = "2026-12-13T04:59:00.000Z";
inline constexpr const char* kKeyRingHardStopText = "2026-12-12 23:59 EST";
inline constexpr std::size_t kMaxRolloverRecords = 10'000;
inline constexpr const char* kKeyRingLedgerFormat = "mg.keyring_ledger/1";
inline constexpr const char* kKeyRolloverEvent = "provider.key_rollover";

// 1..32 characters of A-Z a-z 0-9 . _ -, not starting with "sk-" (a pasted key is never a label). keyring.bad_label.
Status validateKeyLabel(std::string_view label);

// Key shape check (Qt-free twin of mg::qt::validateApiKey, same codes): trimmed of surrounding white space, 20..512
// printable ASCII characters without spaces. Errors: cred.empty, cred.too_short, cred.too_long, cred.bad_chars. The
// messages never contain key text. Returns the trimmed key.
Result<std::string> validateKeySecret(std::string_view raw);

// True when `utcNow` ("YYYY-MM-DDTHH:MM:SS[.mmm]Z") is at or after kKeyRingHardStopUtc. Fails closed: text that is
// not in that form counts as reached.
bool keyRingHardStopReached(std::string_view utcNow);

// "12.345678 USD" (six decimals, never rounded up or down beyond the micro unit).
std::string formatMicrosUsd(std::int64_t micros);

struct RingKey {
    std::string label;
    std::int64_t capMicros = kDefaultKeyCapMicros;
    std::int64_t spentMicros = 0;
    std::int64_t reservedMicros = 0;  // uncertain requests keep their worst case here until resolved
    bool exhausted = false;           // credit-exhausted refusal seen; cleared only by clearExhausted (a person action)
    bool removed = false;             // removed keys keep their spend and never become active
    std::int64_t remainingMicros() const { return capMicros - spentMicros - reservedMicros; }
};

enum class RolloverReason { KeyCapReached, CreditExhausted, AllKeysExhausted, CombinedCap, KeyRemoved };
std::string rolloverReasonName(RolloverReason r);  // key_cap_reached | credit_exhausted | all_keys_exhausted | combined_cap | key_removed
std::optional<RolloverReason> rolloverReasonFromName(std::string_view n);
bool isStopReason(RolloverReason r);  // all_keys_exhausted, combined_cap

struct RolloverRecord {
    std::string at;    // UTC "YYYY-MM-DDTHH:MM:SS.mmmZ"
    std::string from;  // "" when no key was active
    std::string to;    // "" for a stop
    RolloverReason reason = RolloverReason::KeyCapReached;
    std::map<std::string, std::int64_t> spentMicros;  // label -> spent (removed keys included)
};
Json rolloverRecordJson(const RolloverRecord& r);
// Person-facing text: labels, reason and amounts only.
std::string rolloverNoticeText(const RolloverRecord& r);

struct KeyRingLedger {
    std::vector<RingKey> keys;  // ring order (the order keys were added)
    std::string active;         // "" = none
    std::int64_t combinedCapMicros = kCombinedCapMicros;
    std::vector<RolloverRecord> rollovers;

    const RingKey* find(std::string_view label) const;
    RingKey* find(std::string_view label);
    std::size_t liveKeys() const;
    std::int64_t combinedSpentMicros() const;     // every key, removed ones included
    std::int64_t combinedReservedMicros() const;
};

// Mutators. Errors: keyring.bad_label, keyring.too_many_keys, keyring.duplicate_label (removed labels included),
// keyring.unknown_label, keyring.cap_invalid (<= 0), keyring.cap_above_default (> 200 USD without ownerOverride),
// keyring.cap_below_spent (< spent + reserved). addKey makes the key active when none is.
Status addKey(KeyRingLedger& l, std::string_view label, std::int64_t capMicros = kDefaultKeyCapMicros, bool ownerOverride = false);
Status setCap(KeyRingLedger& l, std::string_view label, std::int64_t capMicros, bool ownerOverride = false);
Status clearExhausted(KeyRingLedger& l, std::string_view label);

// Serialised form mg.keyring_ledger/1 (closed objects; no key text exists to serialise).
Json ledgerToJson(const KeyRingLedger& l);
Result<KeyRingLedger> ledgerFromJson(const Json& j);  // keyring.ledger_corrupt
// A missing file is an empty ring. Errors: keyring.ledger_corrupt, keyring.ledger_read.
Result<KeyRingLedger> loadKeyRingLedger(const std::string& pathUtf8);
// Atomic: temp file in the same folder, then rename. Error: keyring.ledger_write.
Status saveKeyRingLedger(const std::string& pathUtf8, const KeyRingLedger& l);

// Person-facing view of the ring (MG-872 `studio keys list` and the keys panel): keys[] = {label, active, cap_usd,
// spent_usd, reserved_usd, remaining_usd, exhausted, removed, credential_present}, active, combined_cap_usd,
// combined_spent_usd, combined_reserved_usd, combined_remaining_usd, rollovers[] (rolloverRecordJson). Labels and
// amounts only. `has` may be empty (every credential_present false).
Json keyRingView(const KeyRingLedger& l, const std::function<bool(const std::string&)>& has);

// ---------------- decision (pure) ----------------
enum class RolloverTrigger { Preflight, CreditExhausted };
struct RolloverDecision {
    enum class Action { Stay, Rollover, Stop } action = Action::Stay;
    std::string to;  // Rollover only
    RolloverReason reason = RolloverReason::KeyCapReached;
};
using HasCredential = std::function<bool(const std::string& label)>;
// Preflight: combined spent + reserved + worst > combined cap -> Stop combined_cap; the active key usable and covering
// worst -> Stay; else the next usable key after the active one (ring order, wrapping once) covering worst -> Rollover
// key_cap_reached; none -> Stop all_keys_exhausted. CreditExhausted (the active key is treated as exhausted): the next
// usable key with any remaining cap -> Rollover credit_exhausted; none -> Stop all_keys_exhausted.
RolloverDecision decideRollover(const KeyRingLedger& l, RolloverTrigger trigger, std::int64_t worstMicros, const HasCredential& has);

// ---------------- secret store port ----------------
// Implemented in the Qt layer over the Windows Credential Manager (midigenesis/qt/key_ring_vault.h); tests use fakes.
class KeyVault {
public:
    virtual ~KeyVault() = default;
    virtual Status put(const std::string& label, const std::string& secret) = 0;  // validates the key shape first
    virtual Result<bool> remove(const std::string& label) = 0;                   // true if something was deleted
    virtual bool has(const std::string& label) const = 0;
    // True when the credential of `label` holds exactly `secret` (chore C34 duplicate check of `studio keys import`).
    // Compares without printing or keeping the stored key. Vaults that cannot read back answer false.
    virtual bool holdsSecret(const std::string& label, const std::string& secret) const {
        (void)label;
        (void)secret;
        return false;
    }
};

// ---------------- session ----------------
struct KeyRingNotice {
    std::string kind;  // rollover | stop | skipped_missing_credential | key_removed
    std::string text;  // labels, reasons and amounts only
};

class KeyRingSession {
public:
    using Persist = std::function<Status(const KeyRingLedger&)>;
    using JournalSink = std::function<Status(const RolloverRecord&)>;
    using NoticeSink = std::function<void(const KeyRingNotice&)>;
    using Clock = std::function<std::string()>;  // UTC text

    KeyRingSession(KeyRingLedger ledger, Persist persist, JournalSink journal = {}, NoticeSink notices = {}, Clock clock = {});

    void setCredentialCheck(HasCredential has);

    // Reserve lane v2 (owner 2026-12-10, parallel streams; unfrozen build only). Neither is set by default, and then the
    // session behaves exactly as before (one in-memory ledger, saved after every change).
    // Disk sync: every ledger change runs under `lock` (a cross-process lock, held for the whole read-modify-write) and
    // starts from `reload` (the ledger as it is on disk), so two processes charging one ledger lose no update and each
    // preflight sees the other's spent and reserved amounts. A lock that cannot be taken (null holder) refuses the change
    // (keyring.ledger_lock); an unreadable ledger refuses it (the load error). A reloaded ledger in which a key's spent
    // amount or the rollover log went backwards against what this session last wrote (a writer without the lock replaced
    // it with an older copy) refuses every further change (keyring.ledger_regressed; nothing is sent).
    using CrossLock = std::function<std::shared_ptr<void>()>;
    using Reload = std::function<Result<KeyRingLedger>()>;
    void setDiskSync(Reload reload, CrossLock lock);
    // Key subset (--keys): only these labels are ever used or rolled onto. The session keeps its own active key and never
    // writes the ledger's `active` (another stream's choice stays as it is); rollovers are still recorded in the log.
    // Errors: keyring.bad_label, keyring.unknown_label (not in the ring or removed), keyring.duplicate_label, keyring.bad_label
    // for an empty list.
    Status setKeySubset(const std::vector<std::string>& labels);
    std::vector<std::string> keySubset() const;

    KeyRingLedger snapshot() const;
    std::string activeLabel() const;
    std::vector<KeyRingNotice> notices() const;      // every notice of this session, in order
    std::vector<RolloverRecord> journal() const;     // every record handed to the journal sink, in order

    // Person actions (MG-872). Each persists before returning.
    Status add(const std::string& label, std::int64_t capMicros = kDefaultKeyCapMicros, bool ownerOverride = false);
    Status setKeyCap(const std::string& label, std::int64_t capMicros, bool ownerOverride = false);
    Status clearKeyExhausted(const std::string& label);
    // Deletes the credential first (vault), then marks the key removed (spend kept). When it was the active key, the
    // next usable key becomes active with an announced key_removed record.
    Status removeKey(const std::string& label, KeyVault& vault);

    // Request lifecycle (KeyRolloverProvider). preflight applies a rollover (announced, recorded) and reserves `worst`
    // on the resulting active key. Errors (nothing may be sent): keyring.combined_cap, keyring.all_keys_exhausted,
    // keyring.ledger_write.
    Result<std::string> preflight(std::int64_t worstMicros);
    // Chore C32 hard stop on the session clock: keyring.hard_stop (announced as a stop notice, nothing recorded or
    // changed in the ledger) at or after kKeyRingHardStopUtc.
    Status checkHardStop();
    // Moves the reservation: charged = actual cost (reported) or the worst case (unknown/uncertain); released when
    // `released` is true (the request was refused before it was billed).
    Status settle(const std::string& label, std::int64_t worstMicros, std::optional<std::int64_t> chargedMicros, bool released, bool keepReserved);
    // Credit-exhausted refusal on `label`: marks it exhausted and rolls over (announced, recorded) or stops.
    Status creditExhausted(const std::string& label);

private:
    mutable std::mutex m_;
    KeyRingLedger ledger_;
    Persist persist_;
    JournalSink journalSink_;
    NoticeSink noticeSink_;
    Clock clock_;
    HasCredential has_;
    std::vector<KeyRingNotice> notices_;
    std::vector<RolloverRecord> journal_;
    Reload reload_;
    CrossLock crossLock_;
    std::optional<KeyRingLedger> lastWritten_;  // disk sync: the ledger this session last persisted
    bool regressed_ = false;
    std::vector<std::string> subset_;  // empty: every key (the default)
    std::string streamActive_;         // subset only: this session's active key

    bool usable(const RingKey& k) const;
    HasCredential effectiveHasLocked() const;
    // Disk sync: takes the cross-process lock into `held` and reloads ledger_. No-op without disk sync.
    Status syncLocked(std::shared_ptr<void>& held);
    KeyRingLedger viewLocked() const;  // ledger_ with this session's active key (subset) in `active`
    Status persistLocked();
    Status recordLocked(RolloverRecord r, const std::string& noticeKind);
    void noticeLocked(KeyRingNotice n);
};

// Decorator around the Claude adapter whose credential source reads the session's active label. One send() makes at
// most one inner call. Refusals before sending carry FailureKind::SpendLimit and code keyring.<reason>. A real (non-mock)
// inner provider is refused with keyring.hard_stop at or after the hard stop (KeyRingSession::checkHardStop); a mock
// adapter cannot spend and is exempt, so offline tests do not depend on the calendar.
class KeyRolloverProvider : public ModelProvider {
public:
    KeyRolloverProvider(ModelProvider& inner, KeyRingSession& session, PriceTable prices)
        : inner_(inner), session_(session), prices_(std::move(prices)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;  // never throws
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }

private:
    ModelProvider& inner_;
    KeyRingSession& session_;
    PriceTable prices_;
};

// Failure classes of the settlement (plan Design 4).
// Uncertain (the request may have reached the provider; the worst case stays reserved until a person resolves it):
// timeout, network, cancelled, server_error, malformed_response.
bool keyRingFailureUncertain(FailureKind k);
// Refused without billing (reservation released): every other failure kind except refusal (a model refusal is a
// completed, billed answer).
bool keyRingFailureUnbilled(FailureKind k);

}  // namespace mg::ai
