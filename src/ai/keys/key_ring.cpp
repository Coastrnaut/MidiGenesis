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
#include <set>
#include <sstream>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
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
        const bool withTerms = o.isObject() && o.contains("terms");  // MG-3528
        if (!(withTerms ? closedObject(o, {"label", "cap_micros", "spent_micros", "reserved_micros", "exhausted", "removed", "terms"})
                        : closedObject(o, {"label", "cap_micros", "spent_micros", "reserved_micros", "exhausted", "removed"})))
            return corrupt("key fields");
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
        if (withTerms) {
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
    if (!fs::exists(p, ec)) return KeyRingLedger{};
    std::ifstream in(p, std::ios::binary);
    if (!in) return Result<KeyRingLedger>::fail("keyring.ledger_read", "the key-ring ledger could not be read");
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    if (!j.ok()) return Result<KeyRingLedger>::fail("keyring.ledger_corrupt", "the key-ring ledger is damaged (not JSON); it was not changed or reset");
    return ledgerFromJson(j.value());
}

Status saveKeyRingLedger(const std::string& pathUtf8, const KeyRingLedger& l) {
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
    if (const Status s = platform::replaceFile(tmp, p); !s.ok()) {
        const bool replaced = s.error().code == "io.folder_flush";
        fs::remove(tmp, ec);
        return bad("keyring.ledger_write", "the key-ring ledger " + name +
                                               (replaced ? " was replaced, but the disk did not confirm it" : " could not be replaced"));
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
    if (c == FailureClass::Answered) return KeyRingCost::ChargeWorst;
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
KeyRingSession::KeyRingSession(KeyRingLedger ledger, Persist persist, JournalSink journal, NoticeSink notices, Clock clock)
    : ledger_(std::move(ledger)), persist_(std::move(persist)), journalSink_(std::move(journal)), noticeSink_(std::move(notices)), clock_(std::move(clock)) {
    if (!clock_) clock_ = nowUtc;
}

void KeyRingSession::setCredentialCheck(HasCredential has) {
    std::lock_guard<std::mutex> g(m_);
    has_ = std::move(has);
}
void KeyRingSession::setExtraRecord(ExtraRecord record) {
    std::lock_guard<std::mutex> g(m_);
    extraRecord_ = std::move(record);
}
void KeyRingSession::followFile(std::string pathUtf8, std::chrono::milliseconds wait) {
    std::lock_guard<std::mutex> g(m_);
    file_ = std::move(pathUtf8);
    fileWait_ = wait;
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

Status KeyRingSession::persistLocked() { return persist_ ? persist_(ledger_) : okStatus(); }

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

namespace {
template <class F>
Status mutateAndPersist(KeyRingLedger& ledger, const std::function<Status(const KeyRingLedger&)>& persist, F&& f) {
    KeyRingLedger before = ledger;
    if (auto s = f(ledger); !s.ok()) {
        ledger = std::move(before);
        return s;
    }
    if (persist) {
        if (auto s = persist(ledger); !s.ok()) {
            ledger = std::move(before);
            return bad("keyring.ledger_write", s.error().message + " (" + s.error().code + "); nothing was changed");
        }
    }
    return okStatus();
}
}  // namespace

// An answer's cost, or a key's credit mark, that is not on disk: the ledger still holds the reservation, but this session
// no longer knows what the keys have left, so it sends nothing more.
Status KeyRingSession::blockWhenUnsavedLocked(Status s, const std::string& what, const std::string& outcome) {
    if (!s.ok() && unsaved_.empty()) {
        unsaved_ = keyRingReason(s.error());
        noticeLocked(KeyRingNotice{"ledger_unsaved", "Paid Claude work stopped: " + what + " could not be recorded: " + unsaved_ + ". " + outcome +
                                                         (file_.empty() ? "Start again to continue." : "The run was stopped.")});
    }
    return s;
}

Status KeyRingSession::add(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    return mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return addKey(l, label, capMicros, ownerOverride); });
}
Status KeyRingSession::setKeyCap(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    return mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return setCap(l, label, capMicros, ownerOverride); });
}
Status KeyRingSession::clearKeyExhausted(const std::string& label) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    return mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return clearExhausted(l, label); });
}

Status KeyRingSession::recordTerms(const std::string& label, const std::string& version, const std::string& source) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    const std::string at = clock_();
    return mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return setKeyTerms(l, label, version, source, at); });
}

Status KeyRingSession::removeKey(const std::string& label, KeyVault& vault) {
    std::lock_guard<std::mutex> g(m_);
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, false); !s.ok()) return s;
    RingKey* k = ledger_.find(label);
    if (!k || k->removed) return bad("keyring.unknown_label", "no key with this label is in the ring");
    if (auto r = vault.remove(label); !r.ok()) return r.error();
    std::optional<RolloverRecord> rec;
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
        l.find(label)->removed = true;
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
    });
    if (!s.ok()) return s;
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
        return Result<std::string>::fail("keyring.ledger_unsaved", "the cost of an earlier request could not be recorded: " + unsaved_ +
                                                                       "; nothing was sent. Start again, so that the ledger is read again");
    if (refused_) return *refused_;
    std::shared_ptr<void> file;
    if (auto s = takeFileLocked(file, true); !s.ok()) {
        const std::string reason = keyRingReason(s.error());
        refused_ = Error{s.error().code, reason + "; this request was not sent"};
        noticeLocked(KeyRingNotice{"ledger_unsaved", "Paid Claude work stopped: " + reason + ". The run was stopped; this request was not sent."});
        return *refused_;
    }
    const RolloverDecision d = decideRollover(ledger_, RolloverTrigger::Preflight, worst, has_);
    if (d.action != RolloverDecision::Action::Stop) {  // MG-3528: the key to reserve on needs its terms; nothing changes
        const std::string target = d.action == RolloverDecision::Action::Rollover ? d.to : ledger_.active;
        const RingKey* k = ledger_.find(target);
        if (k && !k->terms) return Result<std::string>::fail("keyring.terms_missing", termsMissingText(target));
    }
    std::optional<RolloverRecord> rec;
    std::vector<KeyRingNotice> skipped;
    if (d.action == RolloverDecision::Action::Rollover) {
        // Keys passed over because their credential is missing are announced by label.
        const std::size_t n = ledger_.keys.size();
        const std::size_t ai = indexOf(ledger_, ledger_.active);
        for (std::size_t step = 0, i = ai < n ? (ai + 1) % n : 0; step < n; ++step, i = (i + 1) % n) {
            const RingKey& k = ledger_.keys[i];
            if (k.label == d.to) break;
            if (i == ai || k.removed || k.exhausted || k.remainingMicros() < worst) continue;
            if (has_ && !has_(k.label))
                skipped.push_back(KeyRingNotice{"skipped_missing_credential", "Claude key \"" + k.label + "\" was skipped: its credential is missing from secure storage."});
        }
    }
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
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
    });
    if (!s.ok() && !file_.empty()) return Result<std::string>::fail(s.error().code, keyRingReason(s.error()) + "; this request was not sent");
    if (!s.ok()) return Result<std::string>::fail(s.error().code, s.error().message + (s.error().code == "keyring.ledger_write" ? " or sent" : ""));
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
    return blockWhenUnsavedLocked(mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k) return bad("keyring.unknown_label", "no key with this label is in the ring");
        k->reservedMicros = std::max<std::int64_t>(0, k->reservedMicros - worst);
        k->spentMicros += booked;
        return okStatus();
    }), "the cost of a request", outcome);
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
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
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
            std::none_of(l.carryovers.begin(), l.carryovers.end(), [&](const Carryover& c) { return c.requestSha256 == requestSha256; })) {
            if (l.carryovers.size() >= kMaxCarryoverRecords) {
                full = true;  // the rollover is still written
            } else {
                Carryover c;
                c.id = nextCarryoverId(l);
                c.requestSha256 = requestSha256;
                c.from = label;
                c.to = r.to;
                c.refusedAt = r.at;
                c.releasedMicros = std::max<std::int64_t>(0, worst);
                l.carryovers.push_back(std::move(c));
            }
        }
        return okStatus();
    });
    if (!s.ok()) return blockWhenUnsavedLocked(s, what, outcome);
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
    if (!label.ok())  // MG-3528: missing terms is a policy refusal, never a spend refusal (no key switch follows it)
        return failedResponse(*this, makeFailure(label.error().code == "keyring.terms_missing" ? FailureKind::PolicyRefused : FailureKind::SpendLimit,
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
