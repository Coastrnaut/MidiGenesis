// MG-871 multi-key Claude key ring and announced key rollover. See include/midigenesis/ai/key_ring.h and
// specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/contracts/key-ring.md.
#include "midigenesis/ai/key_ring.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <thread>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"

namespace mg::ai {

namespace fs = std::filesystem;

namespace {

Status bad(const char* code, std::string message) { return Status::fail(code, std::move(message)); }

std::string nowUtc() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()).count();
    const auto dp = floor<days>(now);
    const year_month_day ymd{dp};
    const hh_mm_ss<milliseconds> t{duration_cast<milliseconds>(now - dp)};
    char buf[40];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ", static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()),
                  static_cast<unsigned>(ymd.day()), static_cast<int>(t.hours().count()), static_cast<int>(t.minutes().count()),
                  static_cast<int>(t.seconds().count()), static_cast<int>(ms % 1000));
    return buf;
}

// Worst case: ceil, tolerant of binary rounding (0.05 USD is 50000 micros, not 50001).
std::int64_t worstMicros(double usd) { return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6)); }
std::int64_t chargedMicros(double usd) { return static_cast<std::int64_t>(std::llround(usd * 1e6)); }

std::size_t indexOf(const KeyRingLedger& l, std::string_view label) {
    for (std::size_t i = 0; i < l.keys.size(); ++i)
        if (l.keys[i].label == label) return i;
    return l.keys.size();
}

bool baseUsable(const RingKey& k, const HasCredential& has) {
    return !k.removed && !k.exhausted && (!has || has(k.label)) && k.remainingMicros() > 0;
}

std::map<std::string, std::int64_t> spentMap(const KeyRingLedger& l) {
    std::map<std::string, std::int64_t> m;
    for (const auto& k : l.keys) m[k.label] = k.spentMicros;
    return m;
}

}  // namespace

Status validateKeyLabel(std::string_view label) {
    if (label.empty() || label.size() > 32) return bad("keyring.bad_label", "a key label has 1 to 32 characters");
    for (char c : label)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return bad("keyring.bad_label", "a key label uses only letters, digits, '.', '_' and '-'");
    if (label.substr(0, 3) == "sk-") return bad("keyring.bad_label", "a key label must not start with 'sk-' (it looks like a key; paste the key itself only where a key is asked for)");
    return okStatus();
}

// MG-4060: the one shape check of a Claude key; no second list here.
Result<std::string> validateKeySecret(std::string_view raw) { return validateClaudeKey(raw); }

namespace {
constexpr std::size_t kSaltChars = 16, kMarkChars = kSaltChars + 1 + 32;

std::string markWith(std::string_view salt, std::string_view secret) {
    std::string text = "mg.key_mark/1:" + std::string(salt) + ":" + std::string(secret);
    const std::string hash = sha256Hex(text);
    wipeString(text);
    return std::string(salt) + "-" + hash.substr(0, 32);
}
bool validKeyMark(std::string_view mark) {
    if (mark.size() != kMarkChars || mark[kSaltChars] != '-') return false;
    for (std::size_t i = 0; i < mark.size(); ++i)
        if (i != kSaltChars && !((mark[i] >= '0' && mark[i] <= '9') || (mark[i] >= 'a' && mark[i] <= 'f'))) return false;
    return true;
}
bool sameAnyCase(std::string_view a, std::string_view b) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](char x, char y) { return lower(x) == lower(y); });
}
}  // namespace

std::string makeKeyMark(std::string_view secret) {
    std::random_device rd;
    char salt[kSaltChars + 1];
    std::snprintf(salt, sizeof salt, "%08x%08x", static_cast<unsigned>(rd()), static_cast<unsigned>(rd()));
    return markWith(salt, secret);
}

bool keyHasMark(std::string_view secret, std::string_view mark) {
    return validKeyMark(mark) && markWith(mark.substr(0, kSaltChars), secret) == mark;
}

std::string formatMicrosUsd(std::int64_t micros) {
    const bool neg = micros < 0;
    const std::uint64_t m = neg ? static_cast<std::uint64_t>(-(micros + 1)) + 1u : static_cast<std::uint64_t>(micros);
    char buf[48];
    std::snprintf(buf, sizeof buf, "%s%llu.%06llu USD", neg ? "-" : "", static_cast<unsigned long long>(m / 1'000'000u),
                  static_cast<unsigned long long>(m % 1'000'000u));
    return buf;
}

std::string rolloverReasonName(RolloverReason r) {
    switch (r) {
        case RolloverReason::KeyCapReached: return "key_cap_reached";
        case RolloverReason::CreditExhausted: return "credit_exhausted";
        case RolloverReason::AllKeysExhausted: return "all_keys_exhausted";
        case RolloverReason::CombinedCap: return "combined_cap";
        case RolloverReason::KeyRemoved: return "key_removed";
    }
    return "key_cap_reached";
}

std::optional<RolloverReason> rolloverReasonFromName(std::string_view n) {
    for (auto r : {RolloverReason::KeyCapReached, RolloverReason::CreditExhausted, RolloverReason::AllKeysExhausted, RolloverReason::CombinedCap,
                   RolloverReason::KeyRemoved})
        if (rolloverReasonName(r) == n) return r;
    return std::nullopt;
}

bool isStopReason(RolloverReason r) { return r == RolloverReason::AllKeysExhausted || r == RolloverReason::CombinedCap; }

Json rolloverRecordJson(const RolloverRecord& r) {
    Json j = Json::object();
    j["at"] = Json(r.at);
    j["from"] = Json(r.from);
    j["to"] = Json(r.to);
    j["reason"] = Json(rolloverReasonName(r.reason));
    Json s = Json::object();
    for (const auto& [label, v] : r.spentMicros) s[label] = Json(v);
    j["spent_micros"] = s;
    return j;
}

std::string rolloverNoticeText(const RolloverRecord& r) {
    std::string spent;
    for (const auto& [label, v] : r.spentMicros) spent += (spent.empty() ? "" : ", ") + label + " " + formatMicrosUsd(v);
    if (isStopReason(r.reason))
        return "Paid Claude work stopped (" + rolloverReasonName(r.reason) + "); continuing offline. No other provider is used. Spent: " + spent + ".";
    if (r.reason == RolloverReason::KeyRemoved)
        return "Claude key \"" + r.from + "\" removed; " + (r.to.empty() ? std::string("no key is active, paid Claude work is stopped and the studio continues offline")
                                                                          : "the active key is now \"" + r.to + "\"") +
               ". Spent: " + spent + ".";
    std::string t = "Claude key \"" + r.from + "\" -> \"" + r.to + "\" (" + rolloverReasonName(r.reason) + "). Spent: " + spent + ".";
    if (r.reason == RolloverReason::CreditExhausted) t += " The refused request was not resent.";
    return t;
}

Json carryoverJson(const Carryover& c) {
    Json j = Json::object();
    j["id"] = Json(c.id);
    j["request_sha256"] = Json(c.requestSha256);
    j["from"] = Json(c.from);
    j["to"] = Json(c.to);
    j["refused_at"] = Json(c.refusedAt);
    j["released_micros"] = Json(c.releasedMicros);
    j["state"] = Json(c.state);
    j["used_at"] = Json(c.usedAt);
    j["reserved_micros"] = Json(c.reservedMicros);
    j["outcome"] = Json(c.outcome);
    j["charged_micros"] = Json(c.chargedMicros);
    return j;
}

// ---------------- ledger ----------------
const RingKey* KeyRingLedger::find(std::string_view label) const {
    for (const auto& k : keys)
        if (k.label == label) return &k;
    return nullptr;
}
RingKey* KeyRingLedger::find(std::string_view label) {
    for (auto& k : keys)
        if (k.label == label) return &k;
    return nullptr;
}
const RingKey* KeyRingLedger::findAnyCase(std::string_view label) const {
    for (const auto& k : keys)
        if (sameAnyCase(k.label, label)) return &k;
    return nullptr;
}
std::size_t KeyRingLedger::liveKeys() const {
    return static_cast<std::size_t>(std::count_if(keys.begin(), keys.end(), [](const RingKey& k) { return !k.removed; }));
}
std::int64_t KeyRingLedger::combinedSpentMicros() const {
    std::int64_t s = 0;
    for (const auto& k : keys) s += k.spentMicros;
    return s;
}
std::int64_t KeyRingLedger::combinedReservedMicros() const {
    std::int64_t s = 0;
    for (const auto& k : keys) s += k.reservedMicros;
    return s;
}

namespace {
Status checkCap(std::int64_t cap, bool ownerOverride) {
    if (cap <= 0) return bad("keyring.cap_invalid", "a key cap must be above 0 USD");
    if (cap > kDefaultKeyCapMicros && !ownerOverride)
        return bad("keyring.cap_above_default", "a key cap above 200 USD needs the explicit owner flag");
    return okStatus();
}
}  // namespace

Status addKey(KeyRingLedger& l, std::string_view label, std::int64_t capMicros, bool ownerOverride) {
    if (auto s = validateKeyLabel(label); !s.ok()) return s;
    if (l.find(label)) return bad("keyring.duplicate_label", "a key with this label is or was in the ring; choose another label");
    if (const RingKey* k = l.findAnyCase(label))
        return bad("keyring.duplicate_label", "a key with the label \"" + k->label + "\" is or was in the ring, and some key stores do not tell upper and lower "
                                              "case apart; choose another label");
    if (l.liveKeys() >= kMaxRingKeys) return bad("keyring.too_many_keys", "the ring holds at most 5 keys; remove one first");
    if (auto s = checkCap(capMicros, ownerOverride); !s.ok()) return s;
    RingKey k;
    k.label = std::string(label);
    k.capMicros = capMicros;
    l.keys.push_back(k);
    if (l.active.empty()) l.active = k.label;
    return okStatus();
}

Status setCap(KeyRingLedger& l, std::string_view label, std::int64_t capMicros, bool ownerOverride) {
    RingKey* k = l.find(label);
    if (!k || k->removed) return bad("keyring.unknown_label", "no key with this label is in the ring");
    if (auto s = checkCap(capMicros, ownerOverride); !s.ok()) return s;
    if (capMicros < k->spentMicros + k->reservedMicros)
        return bad("keyring.cap_below_spent", "the cap would be below what this key has already spent or reserved");
    k->capMicros = capMicros;
    return okStatus();
}

Status clearExhausted(KeyRingLedger& l, std::string_view label) {
    RingKey* k = l.find(label);
    if (!k || k->removed) return bad("keyring.unknown_label", "no key with this label is in the ring");
    k->exhausted = false;
    return okStatus();
}

Status validateKeyTerms(std::string_view text, std::string_view what) {
    const std::string name(what);
    auto invalid = [&](const std::string& why) { return bad("keyring.terms_invalid", "the terms " + name + " " + why + "; nothing was saved"); };
    if (text.empty() || text.size() > kMaxTermsText) return invalid("must be 1 to 200 characters");
    bool blank = true, keyAlphabet = true;
    for (unsigned char c : text) {
        if (c < 0x20 || c == 0x7f) return invalid("contains control characters");
        if (c != ' ') blank = false;
        if (!(std::isalnum(c) || c == '-' || c == '_')) keyAlphabet = false;
    }
    if (blank) return invalid("is blank");
    if (text.substr(0, 3) == "sk-" || (keyAlphabet && text.size() >= 40))
        return invalid("looks like an API key; record the terms version or date and where they were read, never a key");
    return okStatus();
}

Status ownKeyStored(const RingKey& entry, const KeyVault& vault) {
    if (entry.mark.empty() || vault.holdsMarked(entry.label, entry.mark) != std::optional<bool>(false)) return okStatus();
    return bad("keyring.other_key", "The key stored under \"" + entry.label + "\" on this computer isn't the one this ring added. Another key ring or program stored it, "
                                        "so it wasn't used and nothing was sent. Add your key again under a new label, then remove \"" + entry.label +
                                        "\" from this ring. The other key is kept.");
}

Status setKeyTerms(KeyRingLedger& l, std::string_view label, std::string_view version, std::string_view source, std::string recordedAt) {
    RingKey* k = l.find(label);
    if (!k || k->removed) return bad("keyring.unknown_label", "no key with this label is in the ring");
    if (auto s = validateKeyTerms(version, "version"); !s.ok()) return s;
    if (auto s = validateKeyTerms(source, "source"); !s.ok()) return s;
    k->terms = KeyTerms{std::string(version), std::string(source), std::move(recordedAt)};
    return okStatus();
}

std::string termsMissingText(std::string_view label) {
    const std::string l(label);
    return "key " + l + " has no provider terms recorded; run `studio keys terms " + l + " --version ... --source ...` first; nothing was sent";
}

namespace {
Json termsJson(const std::optional<KeyTerms>& t) {
    if (!t) return Json();
    Json o = Json::object();
    o["version"] = Json(t->version);
    o["source"] = Json(t->source);
    o["recorded_at"] = Json(t->recordedAt);
    return o;
}
}  // namespace

Json ledgerToJson(const KeyRingLedger& l) {
    Json j = Json::object();
    j["format"] = Json(kKeyRingLedgerFormat);
    j["combined_cap_micros"] = Json(l.combinedCapMicros);
    j["active"] = Json(l.active);
    Json keys = Json::array();
    for (const auto& k : l.keys) {
        Json o = Json::object();
        o["label"] = Json(k.label);
        o["cap_micros"] = Json(k.capMicros);
        o["spent_micros"] = Json(k.spentMicros);
        o["reserved_micros"] = Json(k.reservedMicros);
        o["exhausted"] = Json(k.exhausted);
        o["removed"] = Json(k.removed);
        if (k.terms) o["terms"] = termsJson(k.terms);  // MG-3528: only when set (old ledgers keep their bytes)
        if (!k.mark.empty()) o["key_mark"] = Json(k.mark);  // MG-4683: only when set, too
        keys.push(o);
    }
    j["keys"] = keys;
    Json rs = Json::array();
    for (const auto& r : l.rollovers) rs.push(rolloverRecordJson(r));
    j["rollovers"] = rs;
    if (!l.carryovers.empty()) {  // MG-1377: only when any exist (a ledger without carry-overs keeps its bytes)
        Json cs = Json::array();
        for (const auto& c : l.carryovers) cs.push(carryoverJson(c));
        j["carryovers"] = cs;
    }
    return j;
}

Json keyRingView(const KeyRingLedger& l, const std::function<bool(const std::string&)>& has) {
    auto usd = [](std::int64_t m) { return Json(static_cast<double>(m) / 1e6); };
    Json j = Json::object();
    Json keys = Json::array();
    for (const auto& k : l.keys) {
        Json o = Json::object();
        o["label"] = Json(k.label);
        o["active"] = Json(!k.removed && k.label == l.active);
        o["cap_usd"] = usd(k.capMicros);
        o["spent_usd"] = usd(k.spentMicros);
        o["reserved_usd"] = usd(k.reservedMicros);
        o["remaining_usd"] = usd(std::max<std::int64_t>(0, k.remainingMicros()));
        o["exhausted"] = Json(k.exhausted);
        o["removed"] = Json(k.removed);
        o["credential_present"] = Json(!k.removed && has && has(k.label));
        if (k.terms) o["terms"] = termsJson(k.terms);  // MG-3528: absent when none
        keys.push(o);
    }
    j["keys"] = keys;
    j["active"] = Json(l.active);
    const std::int64_t spent = l.combinedSpentMicros(), reserved = l.combinedReservedMicros();
    j["combined_cap_usd"] = usd(l.combinedCapMicros);
    j["combined_spent_usd"] = usd(spent);
    j["combined_reserved_usd"] = usd(reserved);
    j["combined_remaining_usd"] = usd(std::max<std::int64_t>(0, l.combinedCapMicros - spent - reserved));
    Json rs = Json::array();
    for (const auto& r : l.rollovers) rs.push(rolloverRecordJson(r));
    j["rollovers"] = rs;
    if (!l.carryovers.empty()) {  // MG-1377: labels, states, times and amounts; no request hash in the person view
        Json cs = Json::array();
        for (const auto& c : l.carryovers) {
            Json o = Json::object();
            o["id"] = Json(c.id);
            o["from"] = Json(c.from);
            o["to"] = Json(c.to);
            o["state"] = Json(c.state);
            o["refused_at"] = Json(c.refusedAt);
            o["used_at"] = Json(c.usedAt);
            o["released_usd"] = usd(c.releasedMicros);
            o["reserved_usd"] = usd(c.reservedMicros);
            o["charged_usd"] = usd(c.chargedMicros);
            o["outcome"] = Json(c.outcome);
            cs.push(o);
        }
        j["carryovers"] = cs;
    }
    return j;
}

namespace {
bool closedObject(const Json& j, std::initializer_list<const char*> fields) {
    if (!j.isObject() || j.asObject().size() != fields.size()) return false;
    for (const char* f : fields)
        if (!j.contains(f)) return false;
    return true;
}
// The fields of one key: `terms` (MG-3528) and `key_mark` (MG-4683) may be missing, nothing else may, and no other field is known.
bool keyFields(const Json& j) {
    if (!j.isObject()) return false;
    std::size_t fields = 6;
    for (const char* f : {"terms", "key_mark"}) fields += j.contains(f) ? 1u : 0u;
    if (j.asObject().size() != fields) return false;
    for (const char* f : {"label", "cap_micros", "spent_micros", "reserved_micros", "exhausted", "removed"})
        if (!j.contains(f)) return false;
    return true;
}
bool nonNegInt(const Json& j) { return j.isInt() && j.asInt() >= 0; }
// MG-1377: 64 lowercase hex characters.
bool sha256Text(std::string_view s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
// MG-1377: "co-<n>", n >= 1 without leading zeros.
bool carryoverIdText(std::string_view s) {
    if (s.size() < 4 || s.size() > 22 || s.substr(0, 3) != "co-" || s[3] == '0') return false;
    for (char c : s.substr(3))
        if (c < '0' || c > '9') return false;
    return true;
}
bool carryoverOutcomeText(std::string_view s) {
    return s.empty() || s == "charged" || s == "released" || s == "uncertain" || s == "spend_refused";
}
}  // namespace

Result<KeyRingLedger> ledgerFromJson(const Json& j) {
    auto corrupt = [](const std::string& why) { return Result<KeyRingLedger>::fail("keyring.ledger_corrupt", "the key-ring ledger is damaged (" + why + "); it was not changed or reset"); };
    const bool withCarryovers = j.isObject() && j.contains("carryovers");  // MG-1377: optional, only when not empty
    if (!(withCarryovers ? closedObject(j, {"format", "combined_cap_micros", "active", "keys", "rollovers", "carryovers"})
                         : closedObject(j, {"format", "combined_cap_micros", "active", "keys", "rollovers"})))
        return corrupt("unexpected or missing fields");
    if (j["format"].asString() != kKeyRingLedgerFormat) return corrupt("unknown format");
    if (!j["combined_cap_micros"].isInt() || j["combined_cap_micros"].asInt() <= 0) return corrupt("combined cap");
    if (!j["active"].isString() || !j["keys"].isArray() || !j["rollovers"].isArray()) return corrupt("field types");
    if (j["keys"].size() > 64) return corrupt("too many keys");
    KeyRingLedger l;
    l.combinedCapMicros = j["combined_cap_micros"].asInt();
    if (l.combinedCapMicros == kLegacyCombinedCapMicros) l.combinedCapMicros = kCombinedCapMicros;  // chore C32 (owner 2026-12-07)
    std::set<std::string> seen;
    for (const auto& o : j["keys"].asArray()) {
        if (!keyFields(o)) return corrupt("key fields");
        RingKey k;
        k.label = o["label"].asString();
        if (!o["label"].isString() || !validateKeyLabel(k.label).ok() || !seen.insert(k.label).second) return corrupt("key label");
        if (!o["cap_micros"].isInt() || o["cap_micros"].asInt() <= 0 || !nonNegInt(o["spent_micros"]) || !nonNegInt(o["reserved_micros"]) ||
            !o["exhausted"].isBool() || !o["removed"].isBool())
            return corrupt("key amounts");
        k.capMicros = o["cap_micros"].asInt();
        k.spentMicros = o["spent_micros"].asInt();
        k.reservedMicros = o["reserved_micros"].asInt();
        k.exhausted = o["exhausted"].asBool();
        k.removed = o["removed"].asBool();
        if (o.contains("key_mark")) {
            if (!o["key_mark"].isString() || !validKeyMark(o["key_mark"].asString())) return corrupt("key mark");
            k.mark = o["key_mark"].asString();
        }
        if (o.contains("terms")) {
            const Json& t = o["terms"];
            if (!closedObject(t, {"version", "source", "recorded_at"}) || !t["version"].isString() || !t["source"].isString() ||
                !t["recorded_at"].isString() || !validateKeyTerms(t["version"].asString(), "version").ok() ||
                !validateKeyTerms(t["source"].asString(), "source").ok())
                return corrupt("key terms");
            k.terms = KeyTerms{t["version"].asString(), t["source"].asString(), t["recorded_at"].asString()};
        }
        l.keys.push_back(k);
    }
    if (l.liveKeys() > kMaxRingKeys) return corrupt("too many live keys");
    l.active = j["active"].asString();
    if (!l.active.empty()) {
        const RingKey* a = l.find(l.active);
        if (!a || a->removed) return corrupt("active key");
    }
    if (j["rollovers"].size() > kMaxRolloverRecords) return corrupt("rollover log size");
    for (const auto& o : j["rollovers"].asArray()) {
        if (!closedObject(o, {"at", "from", "to", "reason", "spent_micros"})) return corrupt("rollover fields");
        RolloverRecord r;
        auto reason = rolloverReasonFromName(o["reason"].asString());
        if (!o["at"].isString() || o["at"].asString().empty() || !o["from"].isString() || !o["to"].isString() || !reason || !o["spent_micros"].isObject())
            return corrupt("rollover record");
        r.at = o["at"].asString();
        r.from = o["from"].asString();
        r.to = o["to"].asString();
        r.reason = *reason;
        for (const auto& [label, v] : o["spent_micros"].asObject()) {
            if (!validateKeyLabel(label).ok() || !nonNegInt(v)) return corrupt("rollover spend");
            r.spentMicros[label] = v.asInt();
        }
        l.rollovers.push_back(r);
    }
    if (withCarryovers) {  // MG-1377 (data-model.md): closed objects, unique ids, known labels, whole amounts >= 0
        const Json& cs = j["carryovers"];
        if (!cs.isArray() || cs.size() == 0 || cs.size() > kMaxCarryoverRecords) return corrupt("carry-over list");
        std::set<std::string> ids;
        for (const auto& o : cs.asArray()) {
            if (!closedObject(o, {"id", "request_sha256", "from", "to", "refused_at", "released_micros", "state", "used_at", "reserved_micros",
                                  "outcome", "charged_micros"}))
                return corrupt("carry-over fields");
            for (const char* f : {"id", "request_sha256", "from", "to", "refused_at", "state", "used_at", "outcome"})
                if (!o[f].isString()) return corrupt("carry-over record");
            for (const char* f : {"released_micros", "reserved_micros", "charged_micros"})
                if (!nonNegInt(o[f])) return corrupt("carry-over amounts");
            Carryover c;
            c.id = o["id"].asString();
            c.requestSha256 = o["request_sha256"].asString();
            c.from = o["from"].asString();
            c.to = o["to"].asString();
            c.refusedAt = o["refused_at"].asString();
            c.releasedMicros = o["released_micros"].asInt();
            c.state = o["state"].asString();
            c.usedAt = o["used_at"].asString();
            c.reservedMicros = o["reserved_micros"].asInt();
            c.outcome = o["outcome"].asString();
            c.chargedMicros = o["charged_micros"].asInt();
            if (!carryoverIdText(c.id) || !ids.insert(c.id).second) return corrupt("carry-over id");
            if (!sha256Text(c.requestSha256)) return corrupt("carry-over request identity");
            if (!l.find(c.from) || !l.find(c.to)) return corrupt("carry-over key");
            if ((c.state != "open" && c.state != "used") || !carryoverOutcomeText(c.outcome)) return corrupt("carry-over state");
            l.carryovers.push_back(std::move(c));
        }
    }
    return l;
}

Result<KeyRingLedger> loadKeyRingLedger(const std::string& pathUtf8) {
    const fs::path p = pathFromUtf8(pathUtf8);
    std::error_code ec;
    const bool there = fs::exists(p, ec);
    if (ec) return Result<KeyRingLedger>::fail("keyring.ledger_read", "the key-ring ledger could not be read");  // not an empty ring
    if (!there) return KeyRingLedger{};
    std::ifstream in(p, std::ios::binary);
    for (int attempt = 0; !in && attempt < 5; ++attempt) {  // another program is replacing the file at this moment
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        in.clear();
        in.open(p, std::ios::binary);
    }
    if (!in) return Result<KeyRingLedger>::fail("keyring.ledger_read", "the key-ring ledger could not be read");
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    if (!j.ok()) return Result<KeyRingLedger>::fail("keyring.ledger_corrupt", "the key-ring ledger is damaged (not JSON); it was not changed or reset");
    return ledgerFromJson(j.value());
}

Status saveKeyRingLedger(const std::string& pathUtf8, const KeyRingLedger& l, const platform::SaveOptions& options) {
    const fs::path p = pathFromUtf8(pathUtf8);
    const std::string name = pathToUtf8(p.filename());
    fs::path tmp = p;
    tmp += ".partial";
    std::error_code ec;
    if (!p.parent_path().empty()) fs::create_directories(p.parent_path(), ec);
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return bad("keyring.ledger_write", "the key-ring ledger " + name + " could not be written");
        out << ledgerToJson(l).dump(2) << "\n";
        out.close();
        if (!out) return bad("keyring.ledger_write", "the key-ring ledger " + name + " could not be written");
    }
    // On the disk first, then under the ledger's name: a power cut leaves the old or the new ledger (amendment 001, FR-A05).
    if (const Status s = platform::replaceFile(tmp, p, options); !s.ok()) {
        const bool replaced = s.error().code == "io.folder_flush";
        fs::remove(tmp, ec);
        return replaced ? bad("keyring.ledger_unconfirmed", "the key-ring ledger " + name + " was replaced, but the disk did not confirm it")
                        : bad("keyring.ledger_write", "the key-ring ledger " + name + " could not be replaced");
    }
    return okStatus();
}

namespace {
// The system's lock doesn't keep two holders in one thread apart (Windows), so the files held in this program are listed too.
struct HeldFiles {
    std::mutex m;
    std::condition_variable letGo;
    std::set<std::string> names;
};
HeldFiles& heldFiles() {
    static HeldFiles h;
    return h;
}

struct RingFileLock {
    std::string name;
    std::optional<platform::NamedProcessLock> system;
    ~RingFileLock() {
        system.reset();
        HeldFiles& h = heldFiles();
        {
            std::lock_guard<std::mutex> g(h.m);
            h.names.erase(name);
        }
        h.letGo.notify_all();
    }
};

// True when the file holds less than the session saw: an older copy, or a file that is gone. What a person may change at any time
// (limit, terms, credit mark, active key) doesn't count, and a reservation counts only for a request.
bool holdsLess(const KeyRingLedger& file, const KeyRingLedger& seen, bool forRequest) {
    if (file.rollovers.size() < seen.rollovers.size()) return true;
    return std::any_of(seen.keys.begin(), seen.keys.end(), [&](const RingKey& k) {
        const RingKey* f = file.find(k.label);
        return !f || (k.removed && !f->removed) || f->spentMicros < k.spentMicros || (forRequest && f->reservedMicros < k.reservedMicros);
    });
}
}  // namespace

Result<HeldKeyRing> holdKeyRing(const std::string& pathUtf8, std::chrono::milliseconds wait) {
    const auto end = std::chrono::steady_clock::now() + wait;
    const Error busy{"keyring.ledger_busy", "another program is using the key list; nothing was changed. Try again"};
    const std::string name = recordLockName(pathFromUtf8(pathUtf8));
    HeldFiles& h = heldFiles();
    {
        std::unique_lock<std::mutex> g(h.m);
        if (!h.letGo.wait_until(g, end, [&] { return h.names.count(name) == 0; })) return busy;
        h.names.insert(name);
    }
    auto lock = std::make_shared<RingFileLock>();  // from here on its end takes the name off the list
    lock->name = name;
    lock->system.emplace(name);
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
    if (!waitForLock(*lock->system, std::max(left, std::chrono::milliseconds{0}))) {
        if (!lock->system->createFailed()) return busy;
        return Error{"keyring.lock_failed", "the lock of the key list could not be made on this computer; nothing was changed"};
    }
    auto l = loadKeyRingLedger(pathUtf8);
    if (!l.ok()) return l.error();
    return HeldKeyRing{std::move(lock), std::move(l).take()};
}

std::string keyRingReason(const Error& e) {
    std::string s = e.message;
    for (const char* outcome : {"; nothing was changed. Try again", "; nothing was changed"})
        if (const auto at = s.find(outcome); at != std::string::npos) s.erase(at, std::string_view(outcome).size());
    return s;
}

// ---------------- one change to the ledger file (MG-4756) ----------------
namespace {

std::string didNotFinish(const std::string& doing, std::chrono::milliseconds wait) {
    return "try again: another program is " + doing + " and did not finish within " +
           std::to_string(std::chrono::duration_cast<std::chrono::seconds>(wait).count()) + " seconds";
}

// One lock for the person's key store, whichever ledger a program uses. Always taken after a ledger's lock, never before.
constexpr const char* kStoreLock = "mgkeyring-store";

// True: deleted; false: nothing was there. A store that says "nothing deleted" or reports a fault is asked again: only its
// "nothing is stored" counts.
Result<bool> deleteStored(KeyVault& vault, const std::string& label) {
    const auto r = vault.remove(label);
    if (r.ok() && r.value()) return true;
    const auto left = vault.stored(label);
    if (left.ok() && !left.value()) return !r.ok();
    if (!r.ok()) return r.error();
    return left.ok() ? Result<bool>::fail("cred.delete_failed", "the key store did not delete the key") : Result<bool>(left.error());
}

Status storeBusy(const platform::NamedProcessLock& lock, std::chrono::milliseconds wait) {
    return bad("keyring.store_busy", lock.createFailed() ? std::string("another change to the key store could not be kept out; try again, and if it keeps failing, restart the computer") : didNotFinish("changing the key store", wait));
}

// Steps 3 to 5 of a removal, under the store's lock: only this entry's own key is deleted. An entry from before the marks
// (mark "") has nothing to compare with; its key is deleted, as the person asked.
Status deleteOwnKey(KeyVault& vault, const std::string& label, const std::string& mark, std::string& told) {
    platform::NamedProcessLock lock(kStoreLock);
    if (!waitForLock(lock, kKeyRingLockWait)) return storeBusy(lock, kKeyRingLockWait);
    const std::string kept = "the key stored under \"" + label + "\" was kept, because it ";
    if (!mark.empty()) {
        const auto own = vault.holdsMarked(label, mark);
        if (!own || !*own) {
            const auto there = vault.stored(label);
            if (!there.ok()) return there.error();
            if (there.value()) told = kept + (own ? "is not the one this ring added" : "could not be compared with the one this ring added");
            return okStatus();
        }
    }
    const auto gone = deleteStored(vault, label);
    if (!gone.ok()) return gone.error();
    if (gone.value()) told = "the key stored under \"" + label + "\" is deleted for every ring on this computer";
    return okStatus();
}

// The live entry, if any, whose stored key may be the one under `label` too.
const RingKey* liveWithSameName(const KeyRingLedger& l, const std::string& label) {
    for (const auto& k : l.keys)
        if (!k.removed && k.label != label && sameAnyCase(k.label, label)) return &k;
    return nullptr;
}

// A change made from an old copy shows here: spend that goes down, a key that is gone or back again.
Status checkNothingLost(const KeyRingLedger& before, const KeyRingLedger& after, bool settles) {
    bool kept = after.keys.size() >= before.keys.size() && after.rollovers.size() >= before.rollovers.size() &&
                after.carryovers.size() >= before.carryovers.size();
    for (std::size_t i = 0; kept && i < before.keys.size(); ++i) {
        const RingKey &b = before.keys[i], &a = after.keys[i];
        kept = a.label == b.label && a.spentMicros >= b.spentMicros && (settles || a.reservedMicros >= b.reservedMicros) && (a.removed || !b.removed);
    }
    return kept ? okStatus() : bad("keyring.spend_lowered", "the change would lower recorded spend or bring back a removed key; nothing was changed");
}

struct Inside {
    explicit Inside(bool& flag) : flag_(flag) { flag_ = true; }
    ~Inside() { flag_ = false; }
    Inside(const Inside&) = delete;
    Inside& operator=(const Inside&) = delete;
    bool& flag_;
};

}  // namespace

Result<KeyRingLedger> updateKeyRingLedger(const std::string& pathUtf8, const KeyRingChange& change, const KeyRingUpdateOptions& options) {
    using R = Result<KeyRingLedger>;
    // The Windows lock lets the thread that holds it in again; the inner change would then be lost.
    thread_local bool inside = false;
    if (inside) return R::fail("keyring.ledger_busy", "the key ring is already being changed by this program; nothing was changed");
    const Inside mark(inside);
    const auto held = holdKeyRing(pathUtf8, options.lockWait);  // the one lock of the file (MG-5239)
    if (!held.ok()) return held.error();
    const KeyRingLedger& fresh = held.value().ledger;
    KeyRingLedger next = fresh;
    if (auto s = change.apply(next); !s.ok()) return s.error();
    if (auto s = checkNothingLost(fresh, next, change.settles); !s.ok()) return s.error();
    const Json written = ledgerToJson(next);
    if (!ledgerFromJson(written).ok()) return R::fail("keyring.change_invalid", "the change would leave the key ring invalid; nothing was changed");

    // The save says itself whether the new ledger is in place; the file is not read again to find out.
    const Status saved = saveKeyRingLedger(pathUtf8, next, options.save);
    const bool unconfirmed = !saved.ok() && saved.error().code == "keyring.ledger_unconfirmed";
    if (!saved.ok() && !unconfirmed) return R::fail(saved.error().code, saved.error().message + "; nothing was changed");
    if (change.credential) {
        if (auto s = change.credential(); !s.ok()) {
            if (change.takeBack) change.takeBack();
            const Status back = saveKeyRingLedger(pathUtf8, fresh, options.putBack);
            const std::string left = change.tell ? change.tell(back.ok() || back.error().code == "keyring.ledger_unconfirmed") : std::string();
            return R::fail(s.error().code, s.error().message + "; " + (left.empty() ? "nothing was changed" : left));
        }
    }
    if (unconfirmed) return R::fail(saved.error().code, saved.error().message + "; the new key-ring record is in place. Check it with studio keys list");
    return next;
}

StoredKey storedUnder(const KeyVault& vault, const std::string& label, const std::string& secret) {
    if (vault.holdsSecret(label, secret)) return StoredKey::ThisKey;
    const auto there = vault.stored(label);
    if (!there.ok()) return StoredKey::CannotSay;
    return there.value() ? StoredKey::Another : StoredKey::Nothing;
}

Result<bool> askStore(const KeyVault& vault, const std::string& label, const std::string& secret) {
    switch (storedUnder(vault, label, secret)) {
        case StoredKey::Nothing: return false;
        case StoredKey::ThisKey: return true;
        case StoredKey::Another:
            return Result<bool>::fail("keyring.label_stored",
                                      "another key is already stored under \"" + label + "\" on this computer, or one that could not be compared with yours; it was "
                                      "not replaced. Choose another label. If no ring uses the old key, you can delete it in the system's key store");
        case StoredKey::CannotSay: break;
    }
    return Result<bool>::fail("keyring.store_unreadable", "the key store could not say whether a key is already stored under \"" + label + "\"; unlock the key store if it is locked, and try again");
}

Status storeNewCredential(KeyVault& vault, const std::string& label, const std::string& secret, std::vector<StoredCredential>& storedNow,
                          std::chrono::milliseconds wait) {
    platform::NamedProcessLock lock(kStoreLock);
    if (!waitForLock(lock, wait)) return storeBusy(lock, wait);
    const auto same = askStore(vault, label, secret);
    if (!same.ok()) return same.error();
    if (same.value()) return okStatus();
    storedNow.push_back({label, secret});
    return vault.put(label, secret);
}

std::string alreadyStoredNotice(const std::string& label) { return "this key was already stored under \"" + label + "\"; the ring now uses it"; }

std::string takeBackCredentials(KeyVault& vault, const std::vector<StoredCredential>& keys, std::chrono::milliseconds wait) {
    if (keys.empty()) return {};
    platform::NamedProcessLock lock(kStoreLock);
    if (waitForLock(lock, wait))
        for (const auto& k : keys)
            if (vault.holdsSecret(k.label, k.secret)) (void)deleteStored(vault, k.label);
    return stillStoredText(vault, keys);
}

namespace {
void addSentence(std::string& text, const std::string& sentence) { text += (text.empty() ? "" : "; ") + sentence; }
}  // namespace

std::string stillStoredText(const KeyVault& vault, const std::vector<StoredCredential>& storedNow) {
    std::string text;
    for (const auto& k : storedNow) {
        const std::string name = "\"" + k.label + "\"";
        const StoredKey now = storedUnder(vault, k.label, k.secret);
        if (now == StoredKey::ThisKey || now == StoredKey::CannotSay)
            addSentence(text, "the key given for " + name + (now == StoredKey::ThisKey ? " is stored" : " may still be stored") +
                                  " but has no entry in the ring, because it could not be deleted again; add the same key as " + name + " and then remove it");
        if (now == StoredKey::Another) addSentence(text, "a key that is not yours, or could not be compared with it, is stored under " + name + "; it was kept");
    }
    return text;
}

std::string stillListedText(const KeyVault& vault, const std::vector<StoredCredential>& listed, const std::vector<StoredCredential>& storedNow) {
    std::string text;
    for (const auto& k : listed) {
        const std::string name = "\"" + k.label + "\"";
        switch (storedUnder(vault, k.label, k.secret)) {
            case StoredKey::Nothing:
                addSentence(text, name + " is listed in the ring without its key; remove " + name + " and add the key under another label");
                break;
            case StoredKey::ThisKey: {
                const bool now = std::any_of(storedNow.begin(), storedNow.end(), [&](const StoredCredential& s) { return s.label == k.label; });
                addSentence(text, name + (now ? " is listed in the ring and its key is stored" : " is listed in the ring with the key that was already stored before"));
                break;
            }
            case StoredKey::Another:
                addSentence(text, name + " is listed in the ring, but the key stored under it is not yours, or could not be compared with it; do not delete that key");
                break;
            case StoredKey::CannotSay:
                addSentence(text, name + " is listed in the ring, but the key store could not say whether its key is stored; check studio keys list before you remove it");
                break;
        }
    }
    return text;
}

std::vector<std::string> leftoverKeyNotices(const KeyRingLedger& l, const KeyVault& vault) {
    std::vector<std::string> notices;
    std::string notAsked;
    for (const auto& k : l.keys) {
        const std::string name = "\"" + k.label + "\"";
        const auto there = vault.stored(k.label);
        if (!there.ok()) {
            notAsked += (notAsked.empty() ? "" : ", ") + name;
        } else if (there.value() && k.removed && !liveWithSameName(l, k.label)) {
            notices.push_back("a key is still stored under " + name + ", which is removed from this ring; if no other ring uses it, delete it in the system's key store");
        } else if (there.value() && !k.removed && !k.mark.empty() && vault.holdsMarked(k.label, k.mark) == std::optional<bool>(false)) {
            notices.push_back("the key stored under " + name + " is not the one this ring added; if you remove " + name + ", that key is kept");
        }
    }
    if (!notAsked.empty()) notices.push_back("the key store could not say whether keys are stored under " + notAsked);
    if (l.keys.empty()) notices.push_back("this ring has no keys; keys that belong to a lost or another key-ring record are not listed here");
    return notices;
}

std::string removalQuestion(const KeyRingLedger& l, const std::string& label) {
    const RingKey* k = l.find(label);
    if (!k || k->removed || !k->mark.empty() || liveWithSameName(l, label)) return {};
    return "the entry \"" + label + "\" comes from an older version, so MidiGenesis can't tell whose key is stored under this label. Removing it deletes that key "
           "from this computer, also for any other key ring that uses it";
}

Result<AddedKey> addKeyToRing(const std::string& pathUtf8, KeyVault& vault, const std::string& label, const std::string& secret,
                              std::int64_t capMicros, bool ownerOverride, const KeyRingUpdateOptions& options) {
    using R = Result<AddedKey>;
    const std::string notStored = "; the key you gave was not stored";
    auto valid = validateKeySecret(secret);
    if (!valid.ok()) return R::fail(valid.error().code, valid.error().message + notStored);
    std::string key = std::move(valid).take();
    bool asked = false;
    std::vector<StoredCredential> storedNow;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) -> Status {
        if (auto s = addKey(l, label, capMicros, ownerOverride); !s.ok()) return s;
        l.find(label)->mark = makeKeyMark(key);
        const auto free = askStore(vault, label, key);  // before the ledger is written; asked again when the key is stored
        return free.ok() ? okStatus() : Status(free.error());
    };
    c.credential = [&] {
        asked = true;
        return storeNewCredential(vault, label, key, storedNow, options.lockWait);
    };
    c.takeBack = [&] { takeBackCredentials(vault, storedNow, options.lockWait); };
    c.tell = [&](bool putBack) {
        if (putBack) return stillStoredText(vault, storedNow);
        std::vector<StoredCredential> listed{StoredCredential{label, key}};
        std::string text = stillListedText(vault, listed, storedNow);
        wipeString(listed.front().secret);
        return text;
    };
    auto r = updateKeyRingLedger(pathUtf8, c, options);
    wipeString(key);
    for (auto& k : storedNow) wipeString(k.secret);
    if (!r.ok() && (r.error().code == "keyring.ledger_busy" || r.error().code == "keyring.lock_failed")) return r.error();  // says it all
    if (!r.ok()) return R::fail(r.error().code, r.error().message + (!asked ? notStored : r.error().code == "keyring.ledger_unconfirmed" ? "; the key you gave is stored" : ""));
    return AddedKey{std::move(r).take(), storedNow.empty()};
}

KeyRingStore keyRingStore(std::string pathUtf8, KeyRingUpdateOptions options) {
    return KeyRingStore{[path = std::move(pathUtf8), options](const KeyRingChange& c) { return updateKeyRingLedger(path, c, options); }};
}

// ---------------- hard stop (chore C32) ----------------
bool keyRingHardStopReached(std::string_view t) { return keyRingHardStopReached(t, kKeyRingHardStopUtc); }

KeyRingGovernance keyRingGovernanceFacts(const KeyRingLedger& ledger, std::string_view utcNow, std::string_view stopUtc, std::string_view stopText) {
    KeyRingGovernance g;
    g.empty = std::none_of(ledger.keys.begin(), ledger.keys.end(), [](const RingKey& k) { return !k.removed; });
    g.stopped = keyRingHardStopReached(utcNow, stopUtc);
    g.stopText = std::string(stopText);
    return g;
}

bool keyRingHardStopReached(std::string_view t, std::string_view stopUtc) {
    // "YYYY-MM-DDTHH:MM:SS" then optional ".fff..." and a final 'Z'.
    static constexpr std::string_view shape = "dddd-dd-ddTdd:dd:dd";
    if (t.size() < shape.size() + 1 || t.back() != 'Z') return true;
    for (std::size_t i = 0; i < shape.size(); ++i) {
        const char c = t[i];
        if (shape[i] == 'd' ? (c < '0' || c > '9') : c != shape[i]) return true;
    }
    const std::string_view rest = t.substr(shape.size(), t.size() - shape.size() - 1);
    if (!rest.empty()) {
        if (rest.front() != '.' || rest.size() < 2) return true;
        for (std::size_t i = 1; i < rest.size(); ++i)
            if (rest[i] < '0' || rest[i] > '9') return true;
    }
    return t.substr(0, shape.size()) >= stopUtc.substr(0, shape.size());
}

// ---------------- decision ----------------
RolloverDecision decideRollover(const KeyRingLedger& l, RolloverTrigger trigger, std::int64_t worst, const HasCredential& has) {
    RolloverDecision d;
    const bool credit = trigger == RolloverTrigger::CreditExhausted;
    if (!credit && l.combinedSpentMicros() + l.combinedReservedMicros() + worst > l.combinedCapMicros) {
        d.action = RolloverDecision::Action::Stop;
        d.reason = RolloverReason::CombinedCap;
        return d;
    }
    const std::size_t n = l.keys.size();
    const std::size_t ai = indexOf(l, l.active);
    if (!credit && ai < n && baseUsable(l.keys[ai], has) && l.keys[ai].remainingMicros() >= worst) return d;  // Stay
    const std::size_t start = ai < n ? ai + 1 : 0;
    for (std::size_t step = 0; step < n; ++step) {
        const std::size_t i = (start + step) % n;
        if (i == ai) continue;
        const RingKey& k = l.keys[i];
        if (!baseUsable(k, has)) continue;
        if (!credit && k.remainingMicros() < worst) continue;
        d.action = RolloverDecision::Action::Rollover;
        d.to = k.label;
        d.reason = credit ? RolloverReason::CreditExhausted : RolloverReason::KeyCapReached;
        return d;
    }
    d.action = RolloverDecision::Action::Stop;
    d.reason = RolloverReason::AllKeysExhausted;
    return d;
}

// ---------------- failure classes ----------------
namespace {
enum class FailureClass { Answered, CreditRefusal, RefusedByProvider, RefusedHere, Uncertain };

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(default : 4062)  // a failure kind without a case: off by default, an error with /WX
#endif
FailureClass classOf(FailureKind k) {
    switch (k) {  // no default: a new kind needs a decision here and in the amendment's table
        case FailureKind::None:
        case FailureKind::Refusal: return FailureClass::Answered;
        case FailureKind::SpendLimit: return FailureClass::CreditRefusal;
        case FailureKind::InvalidRequest:
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::NotFound:
        case FailureKind::RateLimited:
        case FailureKind::ContextExhausted: return FailureClass::RefusedByProvider;
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::ConsentRequired:
        case FailureKind::CredentialMissing:
        case FailureKind::Unsupported:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::LimitExceeded: return FailureClass::RefusedHere;
        case FailureKind::Overloaded:
        case FailureKind::ServerError:
        case FailureKind::Timeout:
        case FailureKind::Cancelled:
        case FailureKind::Network:
        case FailureKind::MalformedResponse: return FailureClass::Uncertain;
    }
    return FailureClass::Uncertain;  // not a kind at all
}
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
// MG-5240, ruling 457: the closed list of statuses that a service sends without having run the model. A 400 says too little by
// itself: it counts when the service is known not to bill it (knownFree) or when it names a spend limit. Any other status, a new
// one included, keeps the worst case.
bool refusedFree(const ProviderFailure& f) {
    switch (f.httpStatus) {
        case 401:
        case 402:
        case 403:
        case 404:
        case 413:
        case 429: return true;
        case 400: return f.knownFree || f.kind == FailureKind::SpendLimit;
        default: return false;
    }
}
}  // namespace

KeyRingCost keyRingCostWithoutUsage(const ProviderFailure& f) {
    const FailureClass c = classOf(f.kind);
    if (c == FailureClass::Answered || f.code == kEmptyReplyCode) return KeyRingCost::ChargeWorst;  // MG-1366: an answer without a word is one
    if (namesTokens(f.usage)) return KeyRingCost::KeepReserved;  // the service counted tokens, so the request ran, whatever the status
    if (c == FailureClass::Uncertain || f.code.starts_with("response.")) return KeyRingCost::KeepReserved;
    if (c == FailureClass::CreditRefusal) return refusedFree(f) ? KeyRingCost::Release : KeyRingCost::KeepReserved;
    // The provider's own error type without an HTTP error status is an error inside an answer that had started.
    const bool insideAnswer = f.httpStatus < 400 && f.code == "claude.invalid_request_error";
    const bool refused = c == FailureClass::RefusedByProvider && refusedFree(f);
    return refused || (failedBeforeSending(f) && !insideAnswer) ? KeyRingCost::Release : KeyRingCost::KeepReserved;
}
bool keyRingFailureUncertain(FailureKind k) { return classOf(k) == FailureClass::Uncertain; }
bool keyRingFailureUnbilled(FailureKind k) { return classOf(k) != FailureClass::Answered && !keyRingFailureUncertain(k); }

// ---------------- session ----------------
KeyRingSession::KeyRingSession(KeyRingLedger ledger, KeyRingStore store, JournalSink journal, NoticeSink notices, Clock clock)
    : KeyRingSession(std::move(ledger), Persist{}, std::move(journal), std::move(notices), std::move(clock)) {
    store_ = std::move(store);
}

KeyRingSession::KeyRingSession(KeyRingLedger ledger, Persist persist, JournalSink journal, NoticeSink notices, Clock clock)
    : ledger_(std::move(ledger)), persist_(std::move(persist)), journalSink_(std::move(journal)), noticeSink_(std::move(notices)), clock_(std::move(clock)) {
    if (!clock_) clock_ = nowUtc;
}

void KeyRingSession::setCredentialCheck(HasCredential has) {
    std::lock_guard<std::mutex> g(m_);
    has_ = std::move(has);
    vault_.reset();
}
void KeyRingSession::setKeyStore(std::shared_ptr<const KeyVault> vault) {
    std::lock_guard<std::mutex> g(m_);
    has_ = [vault](const std::string& label) { return vault && vault->has(label); };
    vault_ = std::move(vault);
}
void KeyRingSession::setExtraRecord(ExtraRecord record) {
    std::lock_guard<std::mutex> g(m_);
    extraRecord_ = std::move(record);
}
void KeyRingSession::followFile(std::string pathUtf8, std::chrono::milliseconds wait) {
    std::lock_guard<std::mutex> g(m_);
    file_ = std::move(pathUtf8);
    fileWait_ = wait;
    store_ = {};  // its update takes the same file and would find it held
    if (!persist_) persist_ = [path = file_](const KeyRingLedger& l) { return saveKeyRingLedger(path, l); };
}

// Takes the followed file until `lock` goes; `ledger_` is then what the file holds. Without a followed file nothing happens.
Status KeyRingSession::takeFileLocked(std::shared_ptr<void>& lock, bool forRequest) {
    if (file_.empty()) return okStatus();
    auto held = holdKeyRing(file_, fileWait_);
    if (!held.ok()) return held.error();
    if (holdsLess(held.value().ledger, ledger_, forRequest))
        return bad("keyring.ledger_changed", "the key list is older than what this program has seen (a key or an amount is missing); it was left as it is");
    ledger_ = std::move(held.value().ledger);
    lock = std::move(held.value().lock);
    return okStatus();
}
KeyRingLedger KeyRingSession::snapshot() const {
    std::lock_guard<std::mutex> g(m_);
    return ledger_;
}
std::string KeyRingSession::activeLabel() const {
    std::lock_guard<std::mutex> g(m_);
    return ledger_.active;
}
std::vector<KeyRingNotice> KeyRingSession::notices() const {
    std::lock_guard<std::mutex> g(m_);
    return notices_;
}
std::vector<RolloverRecord> KeyRingSession::journal() const {
    std::lock_guard<std::mutex> g(m_);
    return journal_;
}

bool KeyRingSession::usable(const RingKey& k) const { return baseUsable(k, has_); }

void KeyRingSession::noticeLocked(KeyRingNotice n) {
    notices_.push_back(n);
    if (noticeSink_) noticeSink_(n);
}

// After the ledger holding `r` was persisted: journal entry and notice.
Status KeyRingSession::recordLocked(RolloverRecord r, const std::string& noticeKind) {
    journal_.push_back(r);
    if (journalSink_) {
        if (auto s = journalSink_(r); !s.ok())
            noticeLocked(KeyRingNotice{"journal_write_failed", "The rollover is recorded in the key-ring ledger, but the workspace journal entry could not be written (" + s.error().code + ")."});
    }
    noticeLocked(KeyRingNotice{noticeKind, rolloverNoticeText(r)});
    return okStatus();
}

// The one way this session changes the ledger. `ledger_` is what is in place; a failed change leaves it as it was. With a followed
// file the caller has taken it (takeFileLocked), so `ledger_` is the file as it is now.
Status KeyRingSession::changeLocked(const KeyRingChange& change) {
    if (store_.update) {
        KeyRingLedger inPlace;
        KeyRingChange seen = change;
        seen.apply = [&](KeyRingLedger& l) {
            const Status s = change.apply(l);
            inPlace = l;
            return s;
        };
        auto saved = store_.update(seen);
        if (!saved.ok()) {
            if (saved.error().code == "keyring.ledger_unconfirmed") ledger_ = std::move(inPlace);
            return saved.error();
        }
        ledger_ = std::move(saved).take();
        return okStatus();
    }
    KeyRingLedger next = ledger_;
    if (auto s = change.apply(next); !s.ok()) return s;
    Status unconfirmed = okStatus();  // MG-4756: the ledger is in place, but the disk did not confirm it
    if (persist_)
        if (auto s = persist_(next); !s.ok()) {
            if (s.error().code != "keyring.ledger_unconfirmed")
                return bad("keyring.ledger_write", s.error().message + " (" + s.error().code + "); nothing was changed");
            unconfirmed = s;
        }
    if (change.credential) {
        if (auto s = change.credential(); !s.ok()) {
            if (change.takeBack) change.takeBack();
            const Status put = persist_ ? persist_(ledger_) : okStatus();
            const std::string left = change.tell ? change.tell(put.ok() || put.error().code == "keyring.ledger_unconfirmed") : std::string();
            return Status::fail(s.error().code, s.error().message + "; " + (left.empty() ? "nothing was changed" : left));
        }
    }
    ledger_ = std::move(next);
    return unconfirmed;
}

// An answer's cost, or a key's credit mark, that is not on disk: the ledger still holds the reservation, but this session
// no longer knows what the keys have left, so it sends nothing more. A cost that is booked but not confirmed by the disk
// stops it too: the next change could be lost the same way.
Status KeyRingSession::blockWhenUnsavedLocked(Status s, const std::string& what, const std::string& outcome) {
    if (!s.ok() && unsaved_.empty()) {
        if (s.error().code == "keyring.ledger_unconfirmed") {
            unsaved_ = "the cost of an earlier request is booked, but the computer could not confirm that it is safely on the disk";
            noticeLocked(KeyRingNotice{"ledger_unsaved", "Paid Claude work stopped: the cost of a request is booked in the key ring, but the computer could "
                                                         "not confirm that it is safely on the disk. Check the disk, then start again."});
        } else {
            const std::string reason = keyRingReason(s.error());
            unsaved_ = "the cost of an earlier request could not be recorded: " + reason;
            noticeLocked(KeyRingNotice{"ledger_unsaved", "Paid Claude work stopped: " + what + " could not be recorded: " + reason + ". " + outcome +
                                                             (file_.empty() ? "Start again to continue." : "The run was stopped.")});
        }
    }
    return s;
}

Status KeyRingSession::add(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) { return addKey(l, label, capMicros, ownerOverride); };
    return changeLocked(c);
}
Status KeyRingSession::setKeyCap(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) { return setCap(l, label, capMicros, ownerOverride); };
    return changeLocked(c);
}
Status KeyRingSession::clearKeyExhausted(const std::string& label) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) { return clearExhausted(l, label); };
    return changeLocked(c);
}

Status KeyRingSession::recordTerms(const std::string& label, const std::string& version, const std::string& source) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    const std::string at = clock_();
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) { return setKeyTerms(l, label, version, source, at); };
    return changeLocked(c);
}

Status KeyRingSession::removeKey(const std::string& label, KeyVault& vault, std::string* told, bool deleteAgreed) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    std::optional<RolloverRecord> rec;
    std::string mark, sharedWith, whatHappened;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k || k->removed) return bad("keyring.unknown_label", "no key with this label is in the ring");
        // Asked of the ledger as it is now: another program may have changed it since the caller looked.
        if (const std::string question = removalQuestion(l, label); !question.empty() && !deleteAgreed) return bad("keyring.confirm_delete", question);
        k->removed = true;
        mark = k->mark;
        const RingKey* other = liveWithSameName(l, label);
        sharedWith = other ? other->label : std::string();
        if (l.active == label) {
            auto d = decideRollover(l, RolloverTrigger::CreditExhausted, 0, has_);  // any usable key after it
            RolloverRecord r;
            r.at = clock_();
            r.from = label;
            r.to = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
            r.reason = RolloverReason::KeyRemoved;
            r.spentMicros = spentMap(l);
            if (l.rollovers.size() >= kMaxRolloverRecords) return bad("keyring.log_full", "the rollover log is full");
            l.rollovers.push_back(r);
            l.active = r.to;
            rec = r;
        }
        return okStatus();
    };
    c.credential = [&]() -> Status {
        if (sharedWith.empty()) return deleteOwnKey(vault, label, mark, whatHappened);
        if (const auto there = vault.stored(label); !there.ok() || there.value())
            whatHappened = "the key stored under \"" + label + "\" was kept, because \"" + sharedWith + "\" in this ring may use the same stored key";
        return okStatus();
    };
    c.tell = [&](bool putBack) {
        if (putBack) return std::string();
        const auto there = vault.stored(label);
        return "\"" + label + "\" is removed from the ring, but its key " + (there.ok() && there.value() ? "is still" : "may still be") +
               " stored on this computer; if no other ring uses it, delete it in the system's key store";
    };
    const Status changed = changeLocked(c);
    if (told) *told = whatHappened;
    // The removal is in place, only not confirmed by the disk: the person must still read what happened to the key.
    if (!changed.ok() && changed.error().code == "keyring.ledger_unconfirmed" && !whatHappened.empty())
        return Status::fail(changed.error().code, changed.error().message + "; " + whatHappened);
    if (!changed.ok()) return changed;
    if (rec) recordLocked(*rec, "key_removed");
    return okStatus();
}

Status KeyRingSession::checkHardStop() {
    std::lock_guard<std::mutex> g(m_);
    if (!keyRingHardStopReached(clock_(), hardStopUtc_)) return okStatus();
    noticeLocked(KeyRingNotice{"stop", std::string("Paid Claude work stopped: the key-ring hard stop of ") + hardStopText_ +
                                           " has passed. Nothing was sent; the studio continues offline."});
    return bad("keyring.hard_stop", std::string("the key-ring hard stop of ") + hardStopText_ +
                                        " has passed; nothing was sent and the studio continues offline");
}

void KeyRingSession::setHardStop(std::string utc, std::string personText) {
    std::lock_guard<std::mutex> g(m_);
    hardStopUtc_ = std::move(utc);
    hardStopText_ = std::move(personText);
}

Result<std::string> KeyRingSession::preflight(std::int64_t worst) {
    std::lock_guard<std::mutex> g(m_);
    if (!unsaved_.empty())
        return Result<std::string>::fail("keyring.ledger_unsaved", unsaved_ + "; nothing was sent. Start again, so that the ledger is read again");
    if (refused_) return *refused_;
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, true); !s.ok()) {
        const std::string reason = keyRingReason(s.error());
        refused_ = Error{s.error().code, reason + "; this request was not sent"};
        noticeLocked(KeyRingNotice{"ledger_unsaved", "Paid Claude work stopped: " + reason + ". The run was stopped; this request was not sent."});
        return *refused_;
    }
    RolloverDecision d;
    std::optional<RolloverRecord> rec;
    std::vector<KeyRingNotice> skipped;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) -> Status {
        d = decideRollover(l, RolloverTrigger::Preflight, worst, has_);
        if (d.action != RolloverDecision::Action::Stop) {  // MG-3528: the key to reserve on needs its terms; nothing changes
            const std::string target = d.action == RolloverDecision::Action::Rollover ? d.to : l.active;
            const RingKey* k = l.find(target);
            if (k && vault_)  // MG-4882: another ring's key is never charged; nothing changes, and no other key takes over
                if (auto own = ownKeyStored(*k, *vault_); !own.ok()) return own;
            if (k && !k->terms) return bad("keyring.terms_missing", termsMissingText(target));
        }
        if (d.action == RolloverDecision::Action::Rollover) {
            // Keys passed over because their credential is missing are announced by label.
            const std::size_t n = l.keys.size();
            const std::size_t ai = indexOf(l, l.active);
            for (std::size_t step = 0, i = ai < n ? (ai + 1) % n : 0; step < n; ++step, i = (i + 1) % n) {
                const RingKey& k = l.keys[i];
                if (k.label == d.to) break;
                if (i == ai || k.removed || k.exhausted || k.remainingMicros() < worst) continue;
                if (has_ && !has_(k.label))
                    skipped.push_back(KeyRingNotice{"skipped_missing_credential", "Claude key \"" + k.label + "\" was skipped: its credential is missing from secure storage."});
            }
        }
        if (d.action != RolloverDecision::Action::Stay) {
            if (!l.active.empty()) {  // from none: no record (the person's add or cap change is the recorded action)
                RolloverRecord r;
                r.at = clock_();
                r.from = l.active;
                r.to = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
                r.reason = d.reason;
                r.spentMicros = spentMap(l);
                if (l.rollovers.size() >= kMaxRolloverRecords) return bad("keyring.log_full", "the rollover log is full; paid work stopped");
                l.rollovers.push_back(r);
                rec = r;
            }
            l.active = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
        }
        if (d.action != RolloverDecision::Action::Stop) l.find(l.active)->reservedMicros += worst;
        return okStatus();
    };
    if (auto s = changeLocked(c); !s.ok()) {
        const std::string& code = s.error().code;
        std::string text = s.error().message;
        if (code == "keyring.ledger_unconfirmed") {  // the reservation is in the ledger, and nothing will settle it
            text += "; nothing was sent";
            if (d.action != RolloverDecision::Action::Stop)
                text += ". " + formatMicrosUsd(worst) + " stay reserved on \"" + ledger_.active + "\", although nothing was sent.";
            unsaved_ = "an earlier change to the key ring is in place, but the computer could not confirm that it is safely on the disk";
        } else if (code == "keyring.terms_missing" || code == "keyring.other_key") {
            // says itself that nothing was sent
        } else if (!file_.empty()) {
            text = keyRingReason(s.error()) + "; this request was not sent";
        } else if (code.starts_with("keyring.ledger_") || code == "keyring.lock_failed") {
            const std::string reason = keyRingReason(s.error());
            text = reason + (reason != text ? "; nothing was changed or sent" : "; nothing was sent");
        }
        return Result<std::string>::fail(code, text);
    }
    for (auto& n : skipped) noticeLocked(std::move(n));
    if (rec) recordLocked(*rec, d.action == RolloverDecision::Action::Stop ? "stop" : "rollover");
    if (d.action == RolloverDecision::Action::Stop) {
        if (!rec) {
            RolloverRecord r;
            r.reason = d.reason;
            r.spentMicros = spentMap(ledger_);
            noticeLocked(KeyRingNotice{"stop", rolloverNoticeText(r)});
        }
        const std::string code = "keyring." + rolloverReasonName(d.reason);
        return Result<std::string>::fail(code, d.reason == RolloverReason::CombinedCap
                                                   ? "the combined Claude cap would be exceeded; nothing was sent and the studio continues offline"
                                                   : "no Claude key in the ring has cap left; nothing was sent and the studio continues offline");
    }
    return ledger_.active;
}

Status KeyRingSession::settle(const std::string& label, std::int64_t worst, std::optional<std::int64_t> charged, bool released, bool keepReserved) {
    if (keepReserved) return okStatus();  // the reservation is on disk since the preflight
    const std::int64_t booked = released ? 0 : std::max<std::int64_t>(0, charged.value_or(worst)), extra = booked - worst;
    ExtraRecord record;
    if (extra > 0) {
        std::lock_guard<std::mutex> g(m_);
        record = extraRecord_;
    }
    // MG-5239 FR-026: only the part above the reservation can go missing, so it is kept elsewhere first. Outside this session's lock: the
    // paid client takes its own locks before this one.
    const bool kept = record && record(label, extra, false).ok();
    const Status s = settleOnFile(label, worst, booked, kept);
    if (kept && s.ok()) (void)record(label, extra, true);  // not noted: the next run books it once more, never too little
    return s;
}

Status KeyRingSession::settleOnFile(const std::string& label, std::int64_t worst, std::int64_t booked, bool extraKept) {
    std::lock_guard<std::mutex> g(m_);
    const std::string onKey = " on key \"" + label + "\"";
    const std::string outcome = booked > worst ? formatMicrosUsd(booked - worst) + (extraKept ? " are not yet counted" : " are not counted") + onKey + (extraKept ? "; the next paid run counts them first. " : ". ")
                                               : "Its worst case stays reserved" + (file_.empty() ? std::string() : onKey) + ". ";
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, true); !s.ok()) return blockWhenUnsavedLocked(s, "the cost of a request", outcome);
    KeyRingChange c;
    c.settles = true;
    c.apply = [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k) return bad("keyring.unknown_label", "no key with this label is in the ring");
        k->reservedMicros = std::max<std::int64_t>(0, k->reservedMicros - worst);
        k->spentMicros += booked;
        return okStatus();
    };
    return blockWhenUnsavedLocked(changeLocked(c), "the cost of a request", outcome);
}

// MG-871 behaviour: no carry-over (the MG-1377 overload with confirmedUnprocessed false stores none and changes nothing else).
Status KeyRingSession::creditExhausted(const std::string& label) { return creditExhausted(label, std::string(), 0, false); }

namespace {
// MG-1377: the next carry-over id, one past the highest stored sequence number, so an id is never reused.
std::string nextCarryoverId(const KeyRingLedger& l) {
    std::uint64_t top = 0;
    for (const auto& c : l.carryovers) {
        std::uint64_t n = 0;
        for (char ch : std::string_view(c.id).substr(std::min<std::size_t>(3, c.id.size())))
            if (ch >= '0' && ch <= '9') n = n * 10u + static_cast<std::uint64_t>(ch - '0');
        top = std::max(top, n);
    }
    return "co-" + std::to_string(top + 1u);
}
}  // namespace

Status KeyRingSession::creditExhausted(const std::string& label, const std::string& requestSha256, std::int64_t worst, bool confirmedUnprocessed) {
    std::lock_guard<std::mutex> g(m_);
    const std::string what = file_.empty() ? "the cost of a request" : "key \"" + label + "\" has no credit left, and this";
    const std::string outcome = file_.empty() ? "Its worst case stays reserved. " : "";
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, true); !s.ok()) return blockWhenUnsavedLocked(s, what, outcome);
    std::optional<RolloverRecord> rec;
    RolloverDecision d;
    bool full = false;
    KeyRingChange c;
    c.apply = [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k) return bad("keyring.unknown_label", "no key with this label is in the ring");
        k->exhausted = true;
        if (l.active != label) return okStatus();  // another request already moved on
        d = decideRollover(l, RolloverTrigger::CreditExhausted, 0, has_);
        RolloverRecord r;
        r.at = clock_();
        r.from = label;
        r.to = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
        r.reason = d.action == RolloverDecision::Action::Rollover ? RolloverReason::CreditExhausted : RolloverReason::AllKeysExhausted;
        r.spentMicros = spentMap(l);
        if (l.rollovers.size() >= kMaxRolloverRecords) return bad("keyring.log_full", "the rollover log is full; paid work stopped");
        l.rollovers.push_back(r);
        l.active = r.to;
        rec = r;
        // MG-1377 (FR-001, FR-008): one open carry-over, in this same write, only after a confirmed unprocessed refusal that
        // rolled over to a live key, and never a second one for an identity that has one (open or used).
        if (confirmedUnprocessed && d.action == RolloverDecision::Action::Rollover && sha256Text(requestSha256) &&
            std::none_of(l.carryovers.begin(), l.carryovers.end(), [&](const Carryover& o) { return o.requestSha256 == requestSha256; })) {
            if (l.carryovers.size() >= kMaxCarryoverRecords) {
                full = true;  // the rollover is still written
            } else {
                Carryover o;
                o.id = nextCarryoverId(l);
                o.requestSha256 = requestSha256;
                o.from = label;
                o.to = r.to;
                o.refusedAt = r.at;
                o.releasedMicros = std::max<std::int64_t>(0, worst);
                l.carryovers.push_back(std::move(o));
            }
        }
        return okStatus();
    };
    if (auto s = changeLocked(c); !s.ok()) return blockWhenUnsavedLocked(s, what, outcome);
    if (rec) recordLocked(*rec, isStopReason(rec->reason) ? "stop" : "rollover");
    if (full)  // said, never silent: the send below this call has only the provider's refusal to return
        noticeLocked(KeyRingNotice{"carryover_full", "The list of requests that a Claude key refused for credit is full (" +
                                                         std::to_string(kMaxCarryoverRecords) +
                                                         " entries). The key change was recorded, but this request was not added to the list. Nothing was sent again."});
    if (full)
        return bad("keyring.carryover_full", "the carry-over list holds " + std::to_string(kMaxCarryoverRecords) +
                                                 " records; the rollover was recorded and no carry-over was stored");
    return okStatus();
}

std::optional<Carryover> KeyRingSession::openCarryover(const std::string& requestSha256) const {
    std::lock_guard<std::mutex> g(m_);
    for (const auto& c : ledger_.carryovers)
        if (c.state == "open" && c.requestSha256 == requestSha256) return c;
    return std::nullopt;
}

// ---------------- decorator ----------------
namespace {
thread_local std::string t_lastUsedLabel;  // MG-1337

struct UnderWay {
    const std::string& label;
    std::int64_t worst;
    const PreflightEstimate& reserved;
    const PriceTable& prices;
    const std::string& asked;
    bool mock;
};
thread_local const UnderWay* t_underWay = nullptr;

struct KeyCharge {
    std::optional<std::int64_t> micros;  // the priced usage; empty when no usage or no price is known
    KeyRingCost cost = KeyRingCost::ChargeWorst;
};
// What the key pays for an answer. MG-4969, MG-5240, MG-5239: the price of the model that answered; what isn't known is booked at the
// highest it could have cost.
KeyCharge chargeFor(const UnderWay& u, const StructuredResponse& resp) {
    KeyCharge c;
    if (!resp.usage.reported && !resp.ok) c.cost = keyRingCostWithoutUsage(resp.failure);
    if (c.cost == KeyRingCost::Release) return c;
    const bool nameMissing = resp.model.empty() && !u.mock && (resp.ok || resp.usage.reported);
    const AnswerBooking b = bookAnswer(u.reserved, resp.usage, u.prices, u.asked, resp.model, nameMissing);
    if (resp.usage.reported && !b.priceUnknown) {
        c.micros = chargedMicros(b.cost.amount);
    } else if (b.cost.amount > u.reserved.cost.amount) {
        c.micros = std::max(u.worst, worstMicros(b.cost.amount));
        c.cost = KeyRingCost::ChargeWorst;
    }
    return c;
}
}  // namespace
std::string keyRingLastUsedLabel() { return t_lastUsedLabel; }
std::optional<KeyRingRequest> keyRingRequestUnderWay() {
    if (!t_underWay) return std::nullopt;
    return KeyRingRequest{t_underWay->label, t_underWay->worst};
}
std::int64_t keyRingAboveReservation(const StructuredResponse& answer) {
    if (!t_underWay) return 0;
    const KeyCharge c = chargeFor(*t_underWay, answer);
    return c.micros && c.cost == KeyRingCost::ChargeWorst ? std::max<std::int64_t>(0, *c.micros - t_underWay->worst) : 0;
}

StructuredResponse KeyRolloverProvider::send(const StructuredRequest& req) {
    t_lastUsedLabel.clear();  // MG-1337
    const PreflightEstimate pre = preflightEstimate(req, prices_, req.model);
    if (!pre.cost.known)
        return failedResponse(*this, makeFailure(FailureKind::SpendLimit, "keyring.unreservable",
                                                 "the worst-case cost of this request is unknown (no complete price for the model), so it cannot be "
                                                 "reserved against the key caps; nothing was sent"));
    if (!inner_.isMock())
        if (auto hs = session_.checkHardStop(); !hs.ok()) return failedResponse(*this, makeFailure(FailureKind::SpendLimit, hs.error().code, hs.error().message));
    const std::int64_t worst = std::max<std::int64_t>(0, worstMicros(pre.cost.amount));
    auto label = session_.preflight(worst);
    if (!label.ok())  // MG-3528, MG-4882: missing terms and another ring's key are policy refusals (no key switch follows them)
        return failedResponse(*this, makeFailure(label.error().code == "keyring.terms_missing" || label.error().code == "keyring.other_key" ? FailureKind::PolicyRefused : FailureKind::SpendLimit,
                                                 label.error().code, label.error().message));
    t_lastUsedLabel = label.value();  // MG-1337: the key this request is reserved on
    const UnderWay underWay{label.value(), worst, pre, prices_, req.model, inner_.isMock()};
    StructuredResponse resp;
    {
        struct Mark {  // also when the call throws
            explicit Mark(const UnderWay* now) : before(std::exchange(t_underWay, now)) {}
            ~Mark() { t_underWay = before; }
            const UnderWay* before;
        } mark(&underWay);
        resp = inner_.send(req);  // exactly one call; never repeated here
    }
    // Every key loaded in this process is a registered session secret; a failure text never carries one onward.
    if (!resp.ok) resp.failure.message = redactText(resp.failure.message, PrivacyPolicy{});
    const std::string& used = label.value();
    const auto [charged, cost] = chargeFor(underWay, resp);
    // A write that fails here never loses the answer: the session remembers it, says so in a notice, keeps the worst case
    // reserved and refuses the next request (keyring.ledger_unsaved) until the program is started again.
    (void)session_.settle(used, worst, charged, cost == KeyRingCost::Release, cost == KeyRingCost::KeepReserved);
    if (!resp.ok && resp.failure.kind == FailureKind::SpendLimit) {
        // MG-1377: the request identity is requestHash version 2 (research ruling R168): unlike version 1 it also covers
        // each turn's tool calls and tool results, so two requests that differ only there are different identities. A
        // carry-over is stored only when the refusal is confirmed unprocessed: an HTTP error status, no reported usage
        // (amendment 001 Release). The failure returned keeps the provider's kind, code and message.
        const bool confirmedUnprocessed = !resp.usage.reported && keyRingCostWithoutUsage(resp.failure) == KeyRingCost::Release;
        (void)session_.creditExhausted(used, requestHash(req, 2), worst, confirmedUnprocessed);
    }
    return resp;
}

}  // namespace mg::ai
