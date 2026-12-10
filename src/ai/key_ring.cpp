// MG-871 multi-key Claude key ring and announced key rollover. See include/midigenesis/ai/key_ring.h and
// specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/contracts/key-ring.md.
#include "midigenesis/ai/key_ring.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/fs.h"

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

Result<std::string> validateKeySecret(std::string_view raw) {
    std::size_t b = 0, e = raw.size();
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; };
    while (b < e && ws(raw[b])) ++b;
    while (e > b && ws(raw[e - 1])) --e;
    const std::string_view key = raw.substr(b, e - b);
    if (key.empty()) return Result<std::string>::fail("cred.empty", "the API key is empty");
    if (key.size() < 20) return Result<std::string>::fail("cred.too_short", "the API key is too short to be valid");
    if (key.size() > 512) return Result<std::string>::fail("cred.too_long", "the API key is too long to be valid");
    for (char c : key) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x21 || u > 0x7e) return Result<std::string>::fail("cred.bad_chars", "the API key contains spaces or characters that are not allowed");
    }
    return std::string(key);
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
        keys.push(o);
    }
    j["keys"] = keys;
    Json rs = Json::array();
    for (const auto& r : l.rollovers) rs.push(rolloverRecordJson(r));
    j["rollovers"] = rs;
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
}  // namespace

Result<KeyRingLedger> ledgerFromJson(const Json& j) {
    auto corrupt = [](const std::string& why) { return Result<KeyRingLedger>::fail("keyring.ledger_corrupt", "the key-ring ledger is damaged (" + why + "); it was not changed or reset"); };
    if (!closedObject(j, {"format", "combined_cap_micros", "active", "keys", "rollovers"})) return corrupt("unexpected or missing fields");
    if (j["format"].asString() != kKeyRingLedgerFormat) return corrupt("unknown format");
    if (!j["combined_cap_micros"].isInt() || j["combined_cap_micros"].asInt() <= 0) return corrupt("combined cap");
    if (!j["active"].isString() || !j["keys"].isArray() || !j["rollovers"].isArray()) return corrupt("field types");
    if (j["keys"].size() > 64) return corrupt("too many keys");
    KeyRingLedger l;
    l.combinedCapMicros = j["combined_cap_micros"].asInt();
    if (l.combinedCapMicros == kLegacyCombinedCapMicros) l.combinedCapMicros = kCombinedCapMicros;  // chore C32 (owner 2026-12-07)
    std::set<std::string> seen;
    for (const auto& o : j["keys"].asArray()) {
        if (!closedObject(o, {"label", "cap_micros", "spent_micros", "reserved_micros", "exhausted", "removed"})) return corrupt("key fields");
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
    fs::path tmp = p;
    tmp += ".partial";
    std::error_code ec;
    if (!p.parent_path().empty()) fs::create_directories(p.parent_path(), ec);
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return bad("keyring.ledger_write", "the key-ring ledger could not be written; nothing was sent");
        out << ledgerToJson(l).dump(2) << "\n";
        out.flush();
        if (!out) return bad("keyring.ledger_write", "the key-ring ledger could not be written; nothing was sent");
    }
    fs::rename(tmp, p, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return bad("keyring.ledger_write", "the key-ring ledger could not be replaced; nothing was sent");
    }
    return okStatus();
}

// ---------------- hard stop (chore C32) ----------------
bool keyRingHardStopReached(std::string_view t) {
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
    return t.substr(0, shape.size()) >= std::string_view(kKeyRingHardStopUtc).substr(0, shape.size());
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
bool keyRingFailureUncertain(FailureKind k) {
    return k == FailureKind::Timeout || k == FailureKind::Network || k == FailureKind::Cancelled || k == FailureKind::ServerError ||
           k == FailureKind::MalformedResponse;
}
bool keyRingFailureUnbilled(FailureKind k) { return k != FailureKind::None && k != FailureKind::Refusal && !keyRingFailureUncertain(k); }

// ---------------- session ----------------
KeyRingSession::KeyRingSession(KeyRingLedger ledger, Persist persist, JournalSink journal, NoticeSink notices, Clock clock)
    : ledger_(std::move(ledger)), persist_(std::move(persist)), journalSink_(std::move(journal)), noticeSink_(std::move(notices)), clock_(std::move(clock)) {
    if (!clock_) clock_ = nowUtc;
}

void KeyRingSession::setCredentialCheck(HasCredential has) {
    std::lock_guard<std::mutex> g(m_);
    has_ = std::move(has);
}
void KeyRingSession::setDiskSync(Reload reload, CrossLock lock) {
    std::lock_guard<std::mutex> g(m_);
    reload_ = std::move(reload);
    crossLock_ = std::move(lock);
    lastWritten_ = ledger_;  // what this session saw last: a later reload must not go backwards from it
}
Status KeyRingSession::setKeySubset(const std::vector<std::string>& labels) {
    std::lock_guard<std::mutex> g(m_);
    if (labels.empty()) return bad("keyring.bad_label", "a key subset names at least one key label");
    std::set<std::string> seen;
    for (const auto& l : labels) {
        if (auto s = validateKeyLabel(l); !s.ok()) return s;
        if (!seen.insert(l).second) return bad("keyring.duplicate_label", "the key subset names a label twice");
        const RingKey* k = ledger_.find(l);
        if (!k || k->removed) return bad("keyring.unknown_label", "the key subset names a key that is not in the ring");
    }
    subset_ = labels;
    // This session's own active key: the ledger's active key when it belongs to the subset, else none (the first
    // preflight then picks the first usable subset key, as from none: not a recorded rollover).
    streamActive_ = seen.count(ledger_.active) ? ledger_.active : std::string();
    return okStatus();
}
std::vector<std::string> KeyRingSession::keySubset() const {
    std::lock_guard<std::mutex> g(m_);
    return subset_;
}
KeyRingLedger KeyRingSession::snapshot() const {
    std::lock_guard<std::mutex> g(m_);
    return ledger_;
}
std::string KeyRingSession::activeLabel() const {
    std::lock_guard<std::mutex> g(m_);
    return subset_.empty() ? ledger_.active : streamActive_;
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

HasCredential KeyRingSession::effectiveHasLocked() const {
    if (subset_.empty()) return has_;
    return [subset = subset_, has = has_](const std::string& label) {
        return std::find(subset.begin(), subset.end(), label) != subset.end() && (!has || has(label));
    };
}

KeyRingLedger KeyRingSession::viewLocked() const {
    KeyRingLedger v = ledger_;
    if (!subset_.empty()) v.active = streamActive_;
    return v;
}

Status KeyRingSession::syncLocked(std::shared_ptr<void>& held) {
    if (!reload_) return okStatus();
    if (regressed_) return bad("keyring.ledger_regressed", "the key-ring ledger on disk went backwards earlier in this run (another writer replaced it without the lock); paid work stopped, nothing was sent");
    if (crossLock_) {
        held = crossLock_();
        if (!held) return bad("keyring.ledger_lock", "the key-ring ledger's cross-process lock could not be taken; nothing was changed or sent");
    }
    auto r = reload_();
    if (!r.ok()) return r.error();
    KeyRingLedger disk = std::move(r).take();
    if (lastWritten_) {
        bool back = disk.rollovers.size() < lastWritten_->rollovers.size();
        for (const auto& k : lastWritten_->keys) {
            const RingKey* d = disk.find(k.label);
            back = back || !d || d->spentMicros < k.spentMicros;
        }
        if (back) {
            regressed_ = true;
            noticeLocked(KeyRingNotice{"stop", "Paid Claude work stopped: the key-ring ledger on disk lost amounts this run had recorded (another writer replaced it without the lock). Nothing was sent."});
            return bad("keyring.ledger_regressed", "the key-ring ledger on disk lost amounts this run had recorded (another writer replaced it without the lock); paid work stopped, nothing was sent");
        }
    }
    ledger_ = std::move(disk);
    return okStatus();
}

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
            return bad("keyring.ledger_write", "the key-ring ledger could not be written (" + s.error().code + "); nothing was changed or sent");
        }
    }
    return okStatus();
}
}  // namespace

// Disk sync: the lock is held from the reload to the save; lastWritten_ follows every successful save.
#define MG_KEYRING_SYNC()                                         \
    std::shared_ptr<void> held_;                                  \
    if (auto ss_ = syncLocked(held_); !ss_.ok()) return ss_.error()
#define MG_KEYRING_WRITTEN() \
    if (reload_) lastWritten_ = ledger_

Status KeyRingSession::add(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return addKey(l, label, capMicros, ownerOverride); });
    MG_KEYRING_WRITTEN();
    return s;
}
Status KeyRingSession::setKeyCap(const std::string& label, std::int64_t capMicros, bool ownerOverride) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return setCap(l, label, capMicros, ownerOverride); });
    MG_KEYRING_WRITTEN();
    return s;
}
Status KeyRingSession::clearKeyExhausted(const std::string& label) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) { return clearExhausted(l, label); });
    MG_KEYRING_WRITTEN();
    return s;
}

Status KeyRingSession::removeKey(const std::string& label, KeyVault& vault) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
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
    MG_KEYRING_WRITTEN();
    if (!s.ok()) return s;
    if (rec) recordLocked(*rec, "key_removed");
    return okStatus();
}

Status KeyRingSession::checkHardStop() {
    std::lock_guard<std::mutex> g(m_);
    if (!keyRingHardStopReached(clock_())) return okStatus();
    noticeLocked(KeyRingNotice{"stop", std::string("Paid Claude work stopped: the key-ring hard stop of ") + kKeyRingHardStopText +
                                           " has passed. Nothing was sent; the studio continues offline."});
    return bad("keyring.hard_stop", std::string("the key-ring hard stop of ") + kKeyRingHardStopText +
                                        " has passed; nothing was sent and the studio continues offline");
}

Result<std::string> KeyRingSession::preflight(std::int64_t worst) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    const bool sub = !subset_.empty();
    const HasCredential has = effectiveHasLocked();
    const KeyRingLedger view = viewLocked();
    const RolloverDecision d = decideRollover(view, RolloverTrigger::Preflight, worst, has);
    std::optional<RolloverRecord> rec;
    std::vector<KeyRingNotice> skipped;
    if (d.action == RolloverDecision::Action::Rollover) {
        // Keys passed over because their credential is missing are announced by label (keys outside a subset are not
        // candidates and are not announced).
        const std::size_t n = view.keys.size();
        const std::size_t ai = indexOf(view, view.active);
        for (std::size_t step = 0, i = ai < n ? (ai + 1) % n : 0; step < n; ++step, i = (i + 1) % n) {
            const RingKey& k = view.keys[i];
            if (k.label == d.to) break;
            if (i == ai || k.removed || k.exhausted || k.remainingMicros() < worst) continue;
            if (sub && std::find(subset_.begin(), subset_.end(), k.label) == subset_.end()) continue;
            if (has_ && !has_(k.label))
                skipped.push_back(KeyRingNotice{"skipped_missing_credential", "Claude key \"" + k.label + "\" was skipped: its credential is missing from secure storage."});
        }
    }
    std::string newActive = view.active;
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
        if (d.action != RolloverDecision::Action::Stay) {
            if (!view.active.empty()) {  // from none: no record (the person's add or cap change is the recorded action)
                RolloverRecord r;
                r.at = clock_();
                r.from = view.active;
                r.to = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
                r.reason = d.reason;
                r.spentMicros = spentMap(l);
                if (l.rollovers.size() >= kMaxRolloverRecords) return bad("keyring.log_full", "the rollover log is full; paid work stopped");
                l.rollovers.push_back(r);
                rec = r;
            }
            newActive = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
            if (!sub) l.active = newActive;  // a subset session keeps its active key to itself
        }
        if (d.action != RolloverDecision::Action::Stop) l.find(newActive)->reservedMicros += worst;
        return okStatus();
    });
    MG_KEYRING_WRITTEN();
    if (!s.ok()) return s.error();
    if (sub) streamActive_ = newActive;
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
    return newActive;
}

Status KeyRingSession::settle(const std::string& label, std::int64_t worst, std::optional<std::int64_t> charged, bool released, bool keepReserved) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k) return bad("keyring.unknown_label", "no key with this label is in the ring");
        if (keepReserved) return okStatus();
        k->reservedMicros = std::max<std::int64_t>(0, k->reservedMicros - worst);
        if (!released) k->spentMicros += std::max<std::int64_t>(0, charged.value_or(worst));
        return okStatus();
    });
    MG_KEYRING_WRITTEN();
    return s;
}

Status KeyRingSession::creditExhausted(const std::string& label) {
    std::lock_guard<std::mutex> g(m_);
    MG_KEYRING_SYNC();
    const bool sub = !subset_.empty();
    const HasCredential has = effectiveHasLocked();
    std::optional<RolloverRecord> rec;
    std::string newActive = sub ? streamActive_ : ledger_.active;
    RolloverDecision d;
    auto s = mutateAndPersist(ledger_, persist_, [&](KeyRingLedger& l) -> Status {
        RingKey* k = l.find(label);
        if (!k) return bad("keyring.unknown_label", "no key with this label is in the ring");
        k->exhausted = true;
        const std::string active = sub ? streamActive_ : l.active;
        if (active != label) return okStatus();  // another request already moved on
        KeyRingLedger v = l;
        v.active = active;
        d = decideRollover(v, RolloverTrigger::CreditExhausted, 0, has);
        RolloverRecord r;
        r.at = clock_();
        r.from = label;
        r.to = d.action == RolloverDecision::Action::Rollover ? d.to : std::string();
        r.reason = d.action == RolloverDecision::Action::Rollover ? RolloverReason::CreditExhausted : RolloverReason::AllKeysExhausted;
        r.spentMicros = spentMap(l);
        if (l.rollovers.size() >= kMaxRolloverRecords) return bad("keyring.log_full", "the rollover log is full; paid work stopped");
        l.rollovers.push_back(r);
        newActive = r.to;
        if (!sub) l.active = r.to;
        rec = r;
        return okStatus();
    });
    MG_KEYRING_WRITTEN();
    if (!s.ok()) return s;
    if (sub) streamActive_ = newActive;
    if (rec) recordLocked(*rec, isStopReason(rec->reason) ? "stop" : "rollover");
    return okStatus();
}
#undef MG_KEYRING_SYNC
#undef MG_KEYRING_WRITTEN

// ---------------- decorator ----------------
StructuredResponse KeyRolloverProvider::send(const StructuredRequest& req) {
    const PreflightEstimate pre = preflightEstimate(req, prices_, req.model);
    if (!pre.cost.known)
        return failedResponse(*this, makeFailure(FailureKind::SpendLimit, "keyring.unreservable",
                                                 "the worst-case cost of this request is unknown (no complete price for the model), so it cannot be "
                                                 "reserved against the key caps; nothing was sent"));
    if (!inner_.isMock())
        if (auto hs = session_.checkHardStop(); !hs.ok()) return failedResponse(*this, makeFailure(FailureKind::SpendLimit, hs.error().code, hs.error().message));
    const std::int64_t worst = std::max<std::int64_t>(0, worstMicros(pre.cost.amount));
    auto label = session_.preflight(worst);
    if (!label.ok()) return failedResponse(*this, makeFailure(FailureKind::SpendLimit, label.error().code, label.error().message));
    StructuredResponse resp = inner_.send(req);  // exactly one call; never repeated here
    // Every key loaded in this process is a registered session secret; a failure text never carries one onward.
    if (!resp.ok) resp.failure.message = redactText(resp.failure.message, PrivacyPolicy{});
    const std::string& used = label.value();
    auto charge = [&]() -> std::optional<std::int64_t> {
        if (!resp.usage.reported) return std::nullopt;
        const CostEstimate c = estimateCost(resp.usage, prices_, req.model);
        if (!c.known) return std::nullopt;
        return chargedMicros(c.amount);
    };
    const FailureKind k = resp.ok ? FailureKind::None : resp.failure.kind;
    if (resp.ok || k == FailureKind::Refusal) {
        (void)session_.settle(used, worst, charge(), false, false);
    } else if (k == FailureKind::SpendLimit) {
        (void)session_.settle(used, worst, std::nullopt, true, false);
        (void)session_.creditExhausted(used);
    } else if (keyRingFailureUncertain(k)) {
        (void)session_.settle(used, worst, std::nullopt, false, true);  // the worst case stays reserved; never resent
    } else {
        (void)session_.settle(used, worst, std::nullopt, true, false);
    }
    return resp;
}

}  // namespace mg::ai
