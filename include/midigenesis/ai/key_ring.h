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
#include <chrono>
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
#include "midigenesis/core/platform.h"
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

// MG-4060: the shape check of a Claude key, the same as validateClaudeKey (claude_connect.h): 20..512 printable ASCII
// characters without spaces, no key of another provider, no web address. Codes cred.*; the messages never contain key
// text. Returns the trimmed key.
Result<std::string> validateKeySecret(std::string_view raw);

// True when `utcNow` ("YYYY-MM-DDTHH:MM:SS[.mmm]Z") is at or after kKeyRingHardStopUtc. Fails closed: text that is
// not in that form counts as reached.
bool keyRingHardStopReached(std::string_view utcNow);
// MG-1079b: the same check against another stop instant `stopUtc` (same text shape as kKeyRingHardStopUtc).
bool keyRingHardStopReached(std::string_view utcNow, std::string_view stopUtc);
// MG-4535: what the Claude keys window says the ring governs. The ring's caps and stop govern only the lanes that take their
// keys from it (the real_validation experiment lanes and tests); the studio's own sends use the Claude account key and the
// studio's budget. empty: no key that is not removed; stopped: `utcNow` is at or after the hard stop.
struct KeyRingGovernance {
    bool empty = true;
    bool stopped = false;
    std::string stopText;  // the hard stop as a person reads it
};
// `stopUtc` and `stopText` default to the compiled hard stop (kKeyRingHardStopUtc, kKeyRingHardStopText).
KeyRingGovernance keyRingGovernanceFacts(const struct KeyRingLedger& ledger, std::string_view utcNow,
                                         std::string_view stopUtc = kKeyRingHardStopUtc, std::string_view stopText = kKeyRingHardStopText);

// "12.345678 USD" (six decimals, never rounded up or down beyond the micro unit).
std::string formatMicrosUsd(std::int64_t micros);

// MG-3528: the provider terms that apply to a paid key: their version or date, where they were read and when they were
// recorded (session clock, UTC). Typed in by the person; never fetched. Optional in mg.keyring_ledger/1 and written only
// when set, so a ledger without terms keeps its bytes. Contract: specs/3528-mg-3528-provider-terms-version.
struct KeyTerms {
    std::string version;
    std::string source;
    std::string recordedAt;
};
inline constexpr std::size_t kMaxTermsText = 200;
// 1..200 characters, no control characters, not blank, not key-shaped (starts with "sk-", or 40+ characters of only
// A-Z a-z 0-9 - _). Error keyring.terms_invalid naming `what` (version or source); the value is never repeated.
Status validateKeyTerms(std::string_view text, std::string_view what);

struct RingKey {
    std::string label;
    std::int64_t capMicros = kDefaultKeyCapMicros;
    std::int64_t spentMicros = 0;
    std::int64_t reservedMicros = 0;  // uncertain requests keep their worst case here until resolved
    bool exhausted = false;           // credit-exhausted refusal seen; cleared only by clearExhausted (a person action)
    bool removed = false;             // removed keys keep their spend and never become active
    std::optional<KeyTerms> terms;    // MG-3528: required before a preflight reserves on this key
    std::string mark;                 // MG-4683: makeKeyMark of the key this entry was made for; "" in entries from before
    std::int64_t remainingMicros() const { return capMicros - spentMicros - reservedMicros; }
};

// MG-4683: a check value by which an entry knows its own key again, because several rings use one key store. A random salt and
// a shortened SHA-256 of salt and key; it holds no part of the key. In mg.keyring_ledger/1 it is written only when set.
std::string makeKeyMark(std::string_view secret);
bool keyHasMark(std::string_view secret, std::string_view mark);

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

// MG-1377: one carried-over attempt after a confirmed unprocessed credit refusal. Contract:
// specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist/contracts/carryover.md and data-model.md. Stored in the
// same ledger write as the announced credit_exhausted rollover, at most one per request identity ever (open or used).
// Amounts are whole micro-USD >= 0. Optional in mg.keyring_ledger/1 ("carryovers", written only when not empty, so a
// ledger without carry-overs keeps its bytes).
inline constexpr std::size_t kMaxCarryoverRecords = 10'000;
struct Carryover {
    std::string id;                    // "co-<n>", 1-based sequence in the ledger, never reused
    std::string requestSha256;         // 64 lowercase hex: requestHash(req, 2) of the refused request
    std::string from;                  // the key that refused for credit (attempt 1)
    std::string to;                    // the key the announced credit_exhausted rollover made active
    std::string refusedAt;             // UTC "YYYY-MM-DDTHH:MM:SS.mmmZ", session clock
    std::int64_t releasedMicros = 0;   // attempt 1's worst case, released on `from`
    std::string state = "open";        // open | used
    std::string usedAt;                // "" while open
    std::int64_t reservedMicros = 0;   // attempt 2's worst case reserved on `to`; 0 while open
    std::string outcome;               // "" | charged | released | uncertain | spend_refused
    std::int64_t chargedMicros = 0;    // attempt 2's charged amount; 0 otherwise
};
Json carryoverJson(const Carryover& c);  // the closed ledger object (request_sha256 included)

struct KeyRingLedger {
    std::vector<RingKey> keys;  // ring order (the order keys were added)
    std::string active;         // "" = none
    std::int64_t combinedCapMicros = kCombinedCapMicros;
    std::vector<RolloverRecord> rollovers;
    std::vector<Carryover> carryovers;  // MG-1377: in the order stored

    const RingKey* find(std::string_view label) const;
    RingKey* find(std::string_view label);
    // MG-4683: some key stores (Windows) take "k1" and "K1" for one name, so a ring never gets both.
    const RingKey* findAnyCase(std::string_view label) const;
    std::size_t liveKeys() const;
    std::int64_t combinedSpentMicros() const;     // every key, removed ones included
    std::int64_t combinedReservedMicros() const;
};

// Mutators. Errors: keyring.bad_label, keyring.too_many_keys, keyring.duplicate_label (removed labels and other
// upper and lower case included),
// keyring.unknown_label, keyring.cap_invalid (<= 0), keyring.cap_above_default (> 200 USD without ownerOverride),
// keyring.cap_below_spent (< spent + reserved). addKey makes the key active when none is.
Status addKey(KeyRingLedger& l, std::string_view label, std::int64_t capMicros = kDefaultKeyCapMicros, bool ownerOverride = false);
Status setCap(KeyRingLedger& l, std::string_view label, std::int64_t capMicros, bool ownerOverride = false);
Status clearExhausted(KeyRingLedger& l, std::string_view label);
// MG-3528: records (replaces) the terms of a live key. Errors keyring.unknown_label, keyring.terms_invalid.
Status setKeyTerms(KeyRingLedger& l, std::string_view label, std::string_view version, std::string_view source, std::string recordedAt);
// The preflight refusal text of MG-3528 (keyring.terms_missing), naming the fix.
std::string termsMissingText(std::string_view label);

// Serialised form mg.keyring_ledger/1 (closed objects; no key text exists to serialise).
Json ledgerToJson(const KeyRingLedger& l);
Result<KeyRingLedger> ledgerFromJson(const Json& j);  // keyring.ledger_corrupt
// A missing file is an empty ring. Errors: keyring.ledger_corrupt, keyring.ledger_read.
Result<KeyRingLedger> loadKeyRingLedger(const std::string& pathUtf8);
// Atomic: temp file in the same folder, then rename. Error: keyring.ledger_write. It writes the whole ledger over whatever
// another program saved, so programs change a ledger with updateKeyRingLedger (MG-4756); tests make their files with this.
Status saveKeyRingLedger(const std::string& pathUtf8, const KeyRingLedger& l, const platform::SaveOptions& options = {});

// MG-5239: whoever changes the key ring file holds it: holdKeyRing, change `ledger`, saveKeyRingLedger, let go. No other program and
// no other thread can hold the same file meanwhile, whatever way its path is written. A thread that already holds it doesn't get it
// again. Let go in the thread that took it. Errors: keyring.ledger_busy (not free within `wait`; nothing was changed),
// keyring.lock_failed (the lock can't be made here; no wait) and those of loadKeyRingLedger. Contract: specs/5239-mg-5239-paid-client-books-asked-price/contracts/booking-and-refusals.md.
struct HeldKeyRing {
    std::shared_ptr<void> lock;
    KeyRingLedger ledger;  // the file as it is now
};
inline constexpr std::chrono::milliseconds kKeyRingLockWait{5000};
Result<HeldKeyRing> holdKeyRing(const std::string& pathUtf8, std::chrono::milliseconds wait = kKeyRingLockWait);
// The reason of such an error alone. A run that has sent a request can't say "nothing was changed" (MG-5239 FR-029).
std::string keyRingReason(const Error& e);

// Person-facing view of the ring (MG-872 `studio keys list` and the keys panel): keys[] = {label, active, cap_usd,
// spent_usd, reserved_usd, remaining_usd, exhausted, removed, credential_present}, active, combined_cap_usd,
// combined_spent_usd, combined_reserved_usd, combined_remaining_usd, rollovers[] (rolloverRecordJson). Labels and
// amounts only; MG-3528: terms {version, source, recorded_at} when recorded. `has` may be empty (every credential_present false).
// MG-1377: carryovers[] = {id, from, to, state, refused_at, used_at, released_usd, reserved_usd, charged_usd, outcome}, only
// when the ledger holds any (the request hash stays in the ledger file, not in the view).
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
    // MG-4683: whether anything is stored under the label, a damaged value included. A fault when the store cannot say.
    virtual Result<bool> stored(const std::string& label) const { return has(label); }
    // True when the credential of `label` holds exactly `secret` (chore C34 duplicate check of `studio keys import`).
    // Compares without printing or keeping the stored key. Vaults that cannot read back answer false.
    virtual bool holdsSecret(const std::string& label, const std::string& secret) const {
        (void)label;
        (void)secret;
        return false;
    }
    // MG-4683: whether the stored key has this mark (keyHasMark). Nothing when no key can be read under the label.
    virtual std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const {
        (void)label;
        (void)mark;
        return std::nullopt;
    }
};
// MG-4882: whether a paid request may use the key stored under this entry's label. keyring.other_key when the stored key is
// not the one the entry was made for: it belongs to another ring or program. An entry without a mark can't tell and passes.
Status ownKeyStored(const RingKey& entry, const KeyVault& vault);

// ---------------- one change to the ledger file (MG-4756) ----------------
// Several programs change one ledger file: `studio keys`, the Keys panel and paid sessions. Each change is made on the
// ledger as it is on disk now, under a lock that belongs to the file, so no program undoes what another one saved.
// Contract: specs/4756-mg-4756-key-ring-lock/contracts/key-ring-update.md.
struct KeyRingChange {
    std::function<Status(KeyRingLedger&)> apply;  // the change, on the fresh ledger; a refusal leaves everything as it was
    // Optional: stores or deletes in the vault, after the changed ledger was saved. A program that ends in between leaves
    // something `studio keys list` shows: an entry without its key, or a removed entry whose key is still stored.
    std::function<Status()> credential;
    std::function<void()> takeBack;  // optional: runs when `credential` failed, before the ledger is put back
    // Optional: runs after that. What the person must know when the ledger was put back (true) or could not be (false), or "".
    std::function<std::string(bool putBack)> tell;
    bool settles = false;  // the change books a cost: only then may a reservation go down
};
struct KeyRingUpdateOptions {
    std::chrono::milliseconds lockWait = kKeyRingLockWait;
    platform::SaveOptions save, putBack;  // test switches only
};
// Lock, fresh read, apply, checks, save, credential, unlock. When `credential` fails, the ledger is put back as it was
// read. Returns the ledger as saved. Never call it while a person is
// asked for something: the lock is for one short change. Errors besides those of `apply`, `credential` and
// holdKeyRing: keyring.spend_lowered, keyring.change_invalid, keyring.ledger_write,
// keyring.ledger_unconfirmed (the whole change is in place, but the disk did not confirm the ledger).
Result<KeyRingLedger> updateKeyRingLedger(const std::string& pathUtf8, const KeyRingChange& change, const KeyRingUpdateOptions& options = {});
// Storing a key (MG-4683). Several ledgers can use one key store, so the store itself is asked, and nothing in it is ever
// replaced. Contract: specs/4683-mg-4683-keys-never-lost/contracts/key-store.md.
struct StoredCredential {
    std::string label, secret;  // the caller wipes `secret`
};
// What the store holds under a label. Another: not this key, or one that cannot be read to compare it.
enum class StoredKey { Nothing, ThisKey, Another, CannotSay };
StoredKey storedUnder(const KeyVault& vault, const std::string& label, const std::string& secret);
// True: exactly this key is stored under the label; false: nothing is. Anything else: keyring.label_stored, or
// keyring.store_unreadable when the store cannot say.
Result<bool> askStore(const KeyVault& vault, const std::string& label, const std::string& secret);
// Asks and stores as one step for all programs of the person (keyring.store_busy after `wait`). What this call may have
// put into the store is added to `storedNow`, also when the store reported a fault; a key that was there already is not.
Status storeNewCredential(KeyVault& vault, const std::string& label, const std::string& secret, std::vector<StoredCredential>& storedNow,
                          std::chrono::milliseconds wait = kKeyRingLockWait);
std::string alreadyStoredNotice(const std::string& label);

struct AddedKey {
    KeyRingLedger ledger;
    bool alreadyStored = false;  // the store held exactly this key before
};
// Adds a key: its credential and its entry, or neither. The caller wipes `secret`.
Result<AddedKey> addKeyToRing(const std::string& pathUtf8, KeyVault& vault, const std::string& label, const std::string& secret,
                                   std::int64_t capMicros = kDefaultKeyCapMicros, bool ownerOverride = false,
                                   const KeyRingUpdateOptions& options = {});
// Deletes each key whose entry is not kept, when the store still holds exactly that key; returns stillStoredText.
std::string takeBackCredentials(KeyVault& vault, const std::vector<StoredCredential>& keys, std::chrono::milliseconds wait = kKeyRingLockWait);
// The texts of a failed add or import, from the store's answer for each label: the ledger was put back, or it was not.
std::string stillStoredText(const KeyVault& vault, const std::vector<StoredCredential>& storedNow);
std::string stillListedText(const KeyVault& vault, const std::vector<StoredCredential>& listed, const std::vector<StoredCredential>& storedNow);
// What `studio keys list` says beside the entries, one sentence each: a key still stored under a removed entry, an entry
// under which another key is stored, labels the store could not be asked about, and what an empty ring does not show.
std::vector<std::string> leftoverKeyNotices(const KeyRingLedger& l, const KeyVault& vault);

// What a person must agree to before `label` is removed, or "". An entry without a mark cannot tell its own key from another
// ring's, so removing it deletes whatever key is stored under its label. removeKey decides by it on the fresh ledger.
std::string removalQuestion(const KeyRingLedger& l, const std::string& label);

// Where a session keeps its ledger when other programs can change it too.
struct KeyRingStore {
    std::function<Result<KeyRingLedger>(const KeyRingChange&)> update;
};
KeyRingStore keyRingStore(std::string pathUtf8, KeyRingUpdateOptions options = {});  // the ledger file, through updateKeyRingLedger

// ---------------- session ----------------
struct KeyRingNotice {
    std::string kind;  // rollover | stop | skipped_missing_credential | key_removed | journal_write_failed | ledger_unsaved | carryover_full
    std::string text;  // labels, reasons and amounts only
};

class KeyRingSession {
public:
    using Persist = std::function<Status(const KeyRingLedger&)>;
    using JournalSink = std::function<Status(const RolloverRecord&)>;
    using NoticeSink = std::function<void(const KeyRingNotice&)>;
    using Clock = std::function<std::string()>;  // UTC text

    // MG-4756: a ledger file that other programs change too. Every change and every decision is made on the ledger as it is
    // on disk then; `ledger` is only what the session shows before its first change.
    KeyRingSession(KeyRingLedger ledger, KeyRingStore store, JournalSink journal = {}, NoticeSink notices = {}, Clock clock = {});
    // A ledger that this session alone holds; `persist` gets the whole ledger after each change.
    KeyRingSession(KeyRingLedger ledger, Persist persist, JournalSink journal = {}, NoticeSink notices = {}, Clock clock = {});

    void setCredentialCheck(HasCredential has);
    // MG-5239: from now on each action below takes the file, reads it and makes its change to what is in it, so nothing that another
    // program wrote is lost. `persist` writes the same file. The file is refused with keyring.ledger_changed, and left as it is, when it
    // holds less than this session saw: a key, the mark "removed", an amount spent, a change-of-key record or, for a request, an amount
    // reserved. A request that can't take the file isn't sent, and neither is a later one of this session.
    void followFile(std::string pathUtf8, std::chrono::milliseconds wait = kKeyRingLockWait);
    // MG-5239 FR-026: called with the key's label and the part of an answer's cost above its reservation, before the file is asked for
    // (booked = false: is the amount kept elsewhere?) and after the amount is in it (booked = true). Set once, before the first request.
    using ExtraRecord = std::function<Status(const std::string& label, std::int64_t extraMicros, bool booked)>;
    void setExtraRecord(ExtraRecord record);
    // MG-4882: the store the paid requests take their keys from. Answers the credential check, and lets preflight refuse
    // a request whose key is another ring's (keyring.other_key), before anything is reserved, recorded or sent.
    void setKeyStore(std::shared_ptr<const KeyVault> vault);
    KeyRingLedger snapshot() const;
    std::string activeLabel() const;
    std::vector<KeyRingNotice> notices() const;      // every notice of this session, in order
    std::vector<RolloverRecord> journal() const;     // every record handed to the journal sink, in order

    // Person actions (MG-872). Each persists before returning.
    Status add(const std::string& label, std::int64_t capMicros = kDefaultKeyCapMicros, bool ownerOverride = false);
    Status setKeyCap(const std::string& label, std::int64_t capMicros, bool ownerOverride = false);
    Status clearKeyExhausted(const std::string& label);
    // MG-3528: records the terms of a key, stamped with the session clock, and persists.
    Status recordTerms(const std::string& label, const std::string& version, const std::string& source);
    // Deletes the credential (vault) once the change is accepted, then marks the key removed (spend kept). When it was the active key, the
    // next usable key becomes active with an announced key_removed record.
    // MG-4683: `told` gets what happened to the stored key ("" when none was stored): deleted for every ring on the computer, or
    // kept because it is not this entry's key, cannot be compared, or another entry uses the same name. The error
    // keyring.ledger_unconfirmed says it in its own message, because the removal is in place then.
    // Without `deleteAgreed` it refuses with keyring.confirm_delete and the removalQuestion as the message, when the ledger as it
    // is under the lock asks for it; nothing is changed then. The caller asks the person and calls again.
    Status removeKey(const std::string& label, KeyVault& vault, std::string* told = nullptr, bool deleteAgreed = false);

    // Request lifecycle (KeyRolloverProvider). preflight applies a rollover (announced, recorded) and reserves `worst`
    // on the resulting active key. Errors (nothing may be sent): keyring.combined_cap, keyring.all_keys_exhausted, keyring.other_key,
    // keyring.ledger_write, keyring.ledger_busy, keyring.ledger_unsaved (an earlier settle or creditExhausted could not be written).
    Result<std::string> preflight(std::int64_t worstMicros);
    // Chore C32 hard stop on the session clock: keyring.hard_stop (announced as a stop notice, nothing recorded or
    // changed in the ledger) at or after kKeyRingHardStopUtc.
    Status checkHardStop();
    // MG-1079b: a budget profile's end replaces the compiled hard stop for this session (`utc` in the
    // kKeyRingHardStopUtc shape, `personText` as shown in notices). Unset: the compiled hard stop.
    void setHardStop(std::string utc, std::string personText);
    // Moves the reservation: charged = actual cost (reported) or the worst case (unknown/uncertain); released when
    // `released` is true (the request was refused before it was billed).
    Status settle(const std::string& label, std::int64_t worstMicros, std::optional<std::int64_t> chargedMicros, bool released, bool keepReserved);
    // When settle or creditExhausted cannot be written, the ledger keeps the reservation and this session refuses every
    // further preflight with keyring.ledger_unsaved; only a new session, which reads the ledger again, ends that.
    // Credit-exhausted refusal on `label`: marks it exhausted and rolls over (announced, recorded) or stops.
    Status creditExhausted(const std::string& label);
    // MG-1377: the same, and in the same persisted write one `open` carry-over {requestSha256, from label, to the
    // rollover's target, released worstMicros} when all hold: `confirmedUnprocessed` (a credit refusal with an HTTP error
    // status and no reported usage), the decision is a rollover to a live key, and no carry-over (open or used) with the
    // same requestSha256 exists (at most one per identity, ever). When the list holds kMaxCarryoverRecords, the rollover is
    // still written and keyring.carryover_full is returned. A request that never stores a carry-over gets the two-argument
    // behaviour exactly.
    Status creditExhausted(const std::string& label, const std::string& requestSha256, std::int64_t worstMicros, bool confirmedUnprocessed);
    // MG-1377: the open carry-over stored for this request identity, if any.
    std::optional<Carryover> openCarryover(const std::string& requestSha256) const;

private:
    mutable std::mutex m_;
    KeyRingLedger ledger_;
    KeyRingStore store_;  // empty: the session alone holds the ledger and hands it to persist_
    Persist persist_;
    JournalSink journalSink_;
    NoticeSink noticeSink_;
    Clock clock_;
    HasCredential has_;
    ExtraRecord extraRecord_;
    std::shared_ptr<const KeyVault> vault_;  // MG-4882; empty: no stored key can be compared (mock runs)
    std::string hardStopUtc_ = kKeyRingHardStopUtc;    // MG-1079b setHardStop
    std::string hardStopText_ = kKeyRingHardStopText;
    std::vector<KeyRingNotice> notices_;
    std::vector<RolloverRecord> journal_;
    std::string unsaved_;  // why no further request is sent: a change to the ledger that failed or is not confirmed
    std::optional<Error> refused_;  // a request couldn't take the followed file: every later one gets this answer
    std::string file_;              // followFile; empty: only this session writes
    std::chrono::milliseconds fileWait_{};

    bool usable(const RingKey& k) const;
    Status changeLocked(const KeyRingChange& change);
    Status recordLocked(RolloverRecord r, const std::string& noticeKind);
    void noticeLocked(KeyRingNotice n);
    Status blockWhenUnsavedLocked(Status s, const std::string& what, const std::string& outcome);
    Status settleOnFile(const std::string& label, std::int64_t worst, std::int64_t booked, bool extraKept);
    Status takeFileLocked(std::shared_ptr<void>& lock, bool forRequest);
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
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    ModelProvider& inner_;
    KeyRingSession& session_;
    PriceTable prices_;
};

// What a request without reported usage costs. Reported usage is always charged, whatever the failure. MG-5240: the one rule for
// the key, the window's limit, the verb limit, the request's cost record and batches; the table is in
// specs/5240-mg-5240-limits-count-enough/contracts/cost-decision.md. Release: the closed list of refusals that cost nothing, and
// what this program refused before sending.
enum class KeyRingCost { ChargeWorst, Release, KeepReserved };
KeyRingCost keyRingCostWithoutUsage(const ProviderFailure& f);
// Uncertain kinds (the request may have reached the provider; the worst case stays reserved until a person resolves it):
// timeout, network, cancelled, server_error, malformed_response, overloaded.
bool keyRingFailureUncertain(FailureKind k);
// Kinds that can be a refusal without billing: every other failure kind except refusal (a model refusal is a completed,
// billed answer). Whether one failure was such a refusal is keyRingCostWithoutUsage().
bool keyRingFailureUnbilled(FailureKind k);

// MG-1337: the key label of this thread's last KeyRolloverProvider::send, set right after its preflight reserved on that
// key; "" when this thread made none or its last one was refused before a key was chosen. Read by the cost record.
std::string keyRingLastUsedLabel();

// MG-5239 FR-026: the request that this thread's KeyRolloverProvider has under way, for the provider that it calls: the key and what is
// reserved on it. Nothing before and after that call.
struct KeyRingRequest {
    std::string label;
    std::int64_t reservedMicros = 0;
};
std::optional<KeyRingRequest> keyRingRequestUnderWay();
// What the key ring will book for this answer to that request above its reservation; 0 when no request is under way.
std::int64_t keyRingAboveReservation(const StructuredResponse& answer);

}  // namespace mg::ai
